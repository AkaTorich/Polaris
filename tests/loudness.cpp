#include "loudness.h"

#include "engine/cem3310.h"
#include "engine/control_board.h"
#include "engine/engine.h"
#include "plugin/plugin_processor.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

namespace polaris::loudness
{
    namespace
    {
        constexpr double kRate = 48000.0;

        // ---- how a sound is played

        struct Note
        {
            double on, off;                     // seconds
            int key;
        };

        struct Phrase
        {
            std::vector<Note> notes;
            double seconds = 0.0;               // all of it, the tail after the last key included
        };

        // A key or a wheel at its sample
        struct Event
        {
            int sample;
            bool on;
            int key;
        };

        // The phrase a kind of sound is played with, long enough for this sound: a slow attack or a slow LFO is held
        // until it has shown itself, and the release is left to ring
        Phrase phraseFor (const juce::String& play, const Settings& s)
        {
            const juce::String kind = play.upToFirstOccurrenceOf (":", false, false).trim();
            const int move = play.contains (":") ? play.fromFirstOccurrenceOf (":", false, false).getIntValue() : 0;

            const double attack = std::max (Cem3310::attackSeconds (s.attack[1]), 0.8 * Cem3310::attackSeconds (s.attack[0]));
            double hold = 1.3 * attack + 0.6;
            const bool lfoHeard = (s.fmDepth > 0.11f && (s.fmOsc1 || s.fmOsc2 || s.fmFilter))
                               || (s.pwmDepth > 0.11f && (s.pwmOsc1 || s.pwmOsc2));
            if (lfoHeard)
                hold = std::max (hold, std::min (10.0, 1.2 / ControlBoard::rateHertz (s.lfoRate)));
            hold = std::min (hold, 14.0);

            Phrase phrase;
            auto& notes = phrase.notes;
            if (kind == "bass")
                notes = { { 0.0, 0.38, 36 }, { 0.5, 0.88, 36 }, { 1.0, 1.38, 43 }, { 1.5, std::max (1.88, 1.5 + hold), 41 } };
            else if (kind == "roll")
            {
                // sixteenths at 145 beats a minute
                const double step = 60.0 / 145.0 / 4.0;
                const int keys[] = { 36, 36, 36, 36, 36, 36, 39, 39, 36, 36, 43, 41 };
                for (int i = 0; i < 12; ++i)
                    notes.push_back ({ i * step, (i + 0.62) * step, keys[i] });
            }
            else if (kind == "lead")
                notes = { { 0.0, 0.45, 60 }, { 0.5, 0.95, 67 }, { 1.0, 1.45, 72 }, { 1.5, std::max (2.3, 1.5 + hold), 65 } };
            else if (kind == "keys")
            {
                for (const int key : { 48, 55, 60, 64 })
                    notes.push_back ({ 0.0, std::max (0.9, hold), key });
                const double next = std::max (1.0, hold + 0.1);
                notes.push_back ({ next, next + 0.3, 67 });
                notes.push_back ({ next + 0.3, next + 0.6, 72 });
                notes.push_back ({ next + 0.6, next + 1.3, 76 });
            }
            else if (kind == "chord")
            {
                for (const int key : { 48, 55, 60, 64 })
                    notes.push_back ({ 0.0, std::max (2.0, hold), key });
            }
            else if (kind == "pad")
            {
                for (const int key : { 48, 55, 60, 64, 67 })
                    notes.push_back ({ 0.0, std::max (4.0, hold), key });
            }
            else                                // fx: one key held
                notes = { { 0.0, std::max (3.0, hold), 60 } };

            double last = 0.0;
            for (auto& note : notes)
            {
                note.key = std::clamp (note.key + move, 0, 127);
                last = std::max (last, note.off);
            }
            phrase.seconds = last + std::min (3.0, 0.4 + Cem3310::decaySeconds (s.release[1]));
            return phrase;
        }

        std::vector<Event> eventsOf (const Phrase& phrase)
        {
            std::vector<Event> events;
            for (const auto& note : phrase.notes)
            {
                events.push_back ({ (int) std::lround (note.on * kRate), true, note.key });
                events.push_back ({ (int) std::lround (note.off * kRate), false, note.key });
            }
            // a key let go before the next one is struck at the same sample
            std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& b)
            {
                return a.sample != b.sample ? a.sample < b.sample : (! a.on && b.on);
            });
            return events;
        }

        // ---- the meter

        struct Biquad
        {
            double b0, b1, b2, a1, a2, z1 = 0.0, z2 = 0.0;

            double operator() (double x)
            {
                const double y = b0 * x + z1;
                z1 = b1 * x - a1 * y + z2;
                z2 = b2 * x - a2 * y;
                return y;
            }
        };

        // ITU-R BS.1770's K-weighting at 48 kHz: the head's shelf, then the low cut
        Biquad shelf()          { return { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 }; }
        Biquad lowCut()         { return { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 }; }

        // A high-pass of two poles at `hertz` (Butterworth)
        Biquad highPass (double hertz)
        {
            const double w = 2.0 * 3.14159265358979323846 * hertz / kRate;
            const double alpha = std::sin (w) / std::sqrt (2.0), c = std::cos (w), a0 = 1.0 + alpha;
            return { (1.0 + c) / 2.0 / a0, -(1.0 + c) / a0, (1.0 + c) / 2.0 / a0, -2.0 * c / a0, (1.0 - alpha) / a0 };
        }

        struct Measured
        {
            double loudest = -200.0;            // LUFS, the loudest 200 ms
            double peak = -200.0;               // dB of full scale
            double bright = -200.0;             // the share above 2 kHz, dB
            double heardAfter = 0.0;            // seconds until it is within 20 dB of its loudest
            double seconds = 0.0;
            bool broken = false;                // a sample that is no number
        };

        Measured measure (const std::vector<float>& left, const std::vector<float>& right)
        {
            Measured m;
            m.seconds = (double) left.size() / kRate;
            Biquad shelves[2] { shelf(), shelf() }, cuts[2] { lowCut(), lowCut() }, highs[2] { highPass (2000.0), highPass (2000.0) };
            const size_t hop = (size_t) (0.1 * kRate), slice = (size_t) (0.02 * kRate);
            std::vector<double> hops, slices;
            double hopSum = 0.0, sliceSum = 0.0, all = 0.0, high = 0.0, peak = 0.0;
            for (size_t i = 0; i < left.size(); ++i)
            {
                const double in[2] = { left[i], right[i] };
                if (! std::isfinite (in[0]) || ! std::isfinite (in[1]))
                {
                    m.broken = true;
                    return m;
                }
                for (int c = 0; c < 2; ++c)
                {
                    const double weighted = cuts[c] (shelves[c] (in[c]));
                    hopSum += weighted * weighted;
                    const double above = highs[c] (in[c]);
                    high += above * above;
                    all += in[c] * in[c];
                    sliceSum += in[c] * in[c];
                    peak = std::max (peak, std::abs (in[c]));
                }
                if ((i + 1) % hop == 0)
                {
                    hops.push_back (hopSum / (double) hop);
                    hopSum = 0.0;
                }
                if ((i + 1) % slice == 0)
                {
                    slices.push_back (sliceSum / (double) slice);
                    sliceSum = 0.0;
                }
            }
            // the loudest 200 ms: two hops together, the two channels' mean squares added (the ear takes about that
            // long to hear how loud a sound is: a longer window would take a short pluck for a quiet one)
            double loudest = 0.0;
            for (size_t i = 1; i < hops.size(); ++i)
                loudest = std::max (loudest, 0.5 * (hops[i] + hops[i - 1]));
            if (loudest > 0.0)
                m.loudest = -0.691 + 10.0 * std::log10 (loudest);
            if (peak > 0.0)
                m.peak = 20.0 * std::log10 (peak);
            if (all > 0.0 && high > 0.0)
                m.bright = 10.0 * std::log10 (high / all);
            double top = 0.0;
            for (const double value : slices)
                top = std::max (top, value);
            for (size_t i = 0; i < slices.size(); ++i)
                if (slices[i] >= top * 0.01)
                {
                    m.heardAfter = (double) i * 0.02;
                    break;
                }
            return m;
        }

        // ---- the plan

        struct Line
        {
            juce::String name, play;
            SoundValues values;
        };

        std::vector<Line> readPlan (const juce::File& plan)
        {
            std::vector<Line> lines;
            juce::StringArray rows;
            rows.addLines (plan.loadFileAsString());
            for (const auto& row : rows)
            {
                const auto cells = juce::StringArray::fromTokens (row, "\t", "");
                if (cells.size() < 2 || cells[0].trim().isEmpty())
                    continue;
                Line line;
                line.name = cells[0].trim();
                line.play = cells[1].trim();
                for (int i = 0; i < kNumSoundParams; ++i)
                    line.values[(size_t) i] = info (i).initial;
                for (const auto& pair : juce::StringArray::fromTokens (cells[2], " ", ""))
                {
                    const juce::String id = pair.upToFirstOccurrenceOf ("=", false, false);
                    bool known = false;
                    for (int i = 0; i < kNumSoundParams && ! known; ++i)
                        if (id == info (i).id)
                        {
                            line.values[(size_t) i] = juce::jlimit (info (i).minimum, info (i).maximum,
                                                                    pair.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
                            known = true;
                        }
                    if (! known && id.isNotEmpty())
                        std::cout << "  " << line.name << ": no parameter " << id << std::endl;
                }
                lines.push_back (line);
            }
            return lines;
        }

        juce::String rowOf (const juce::String& name, const Measured& m)
        {
            if (m.broken)
                return name + "\tbroken";
            return name + "\t" + juce::String (m.loudest, 2) + "\t" + juce::String (m.peak, 2) + "\t" + juce::String (m.bright, 1)
                 + "\t" + juce::String (m.heardAfter, 2) + "\t" + juce::String (m.seconds, 1);
        }

        int finish (const juce::File& out, const juce::StringArray& rows, int count, int broken)
        {
            out.deleteFile();
            const bool written = out.replaceWithText (rows.joinIntoString ("\n") + "\n", false, false, "\n");
            std::cout << count << " programs played, " << broken << " broken; " << (written ? "written " : "NOT written ")
                      << out.getFullPathName() << std::endl;
            return written && broken == 0 ? 0 : 1;
        }
    }

    int measurePlan (const juce::File& plan, const juce::File& out)
    {
        juce::StringArray rows;
        int broken = 0, count = 0;
        for (const auto& line : readPlan (plan))
        {
            const Settings settings = settingsOf (line.values);
            const Phrase phrase = phraseFor (line.play, settings);
            const auto events = eventsOf (phrase);
            Engine engine;
            engine.prepare (kRate);
            engine.setSettings (settings);
            const int total = (int) std::lround (phrase.seconds * kRate);
            std::vector<float> left ((size_t) total, 0.0f), right ((size_t) total, 0.0f);
            // one silent block first: the output's VOLUME stands where its knob is
            float quiet[2][Engine::kMaxBlock];
            engine.render (quiet[0], quiet[1], Engine::kMaxBlock);
            size_t next = 0;
            for (int start = 0; start < total; start += Engine::kMaxBlock)
            {
                const int size = std::min (Engine::kMaxBlock, total - start);
                for (; next < events.size() && events[next].sample < start + size; ++next)
                {
                    const auto& event = events[next];
                    if (event.on)
                        engine.noteOn (event.key, 1.0f, std::max (0, event.sample - start));
                    else
                        engine.noteOff (event.key, std::max (0, event.sample - start));
                }
                engine.render (left.data() + start, right.data() + start, size);
            }
            const Measured m = measure (left, right);
            broken += m.broken ? 1 : 0;
            ++count;
            rows.add (rowOf (line.name, m));
        }
        return finish (out, rows, count, broken);
    }

    int measureFactory (const juce::File& plan, const juce::File& out)
    {
        constexpr int kBlock = 512;
        PolarisProcessor processor;
        processor.setPlayConfigDetails (0, 2, kRate, kBlock);
        processor.prepareToPlay (kRate, kBlock);
        auto& memory = processor.memory();
        juce::AudioBuffer<float> buffer (2, kBlock);
        juce::MidiBuffer midi;

        juce::StringArray rows;
        int broken = 0, count = 0, missing = 0;
        for (const auto& line : readPlan (plan))
        {
            int place = -1;
            for (int i = 0; i < memory.size() && place < 0; ++i)
                if (memory.get (i).name == line.name)
                    place = i;
            if (place < 0)
            {
                std::cout << "  not in the memory: " << line.name << std::endl;
                ++missing;
                continue;
            }
            processor.loadPreset (place);
            const Phrase phrase = phraseFor (line.play, settingsOf (processor.sound()));
            const auto events = eventsOf (phrase);
            const int total = (int) std::lround (phrase.seconds * kRate);
            std::vector<float> left ((size_t) total, 0.0f), right ((size_t) total, 0.0f);
            // a silent block first: the new program's knobs reach the engine, its VOLUME stands
            buffer.clear();
            processor.processBlock (buffer, midi);
            size_t next = 0;
            for (int start = 0; start < total; start += kBlock)
            {
                const int size = std::min (kBlock, total - start);
                juce::AudioBuffer<float> block (buffer.getArrayOfWritePointers(), 2, size);
                block.clear();
                for (; next < events.size() && events[next].sample < start + size; ++next)
                {
                    const auto& event = events[next];
                    const int at = std::max (0, event.sample - start);
                    midi.addEvent (event.on ? juce::MidiMessage::noteOn (1, event.key, (juce::uint8) 100)
                                            : juce::MidiMessage::noteOff (1, event.key), at);
                }
                processor.processBlock (block, midi);
                std::copy (block.getReadPointer (0), block.getReadPointer (0) + size, left.begin() + start);
                std::copy (block.getReadPointer (1), block.getReadPointer (1) + size, right.begin() + start);
            }
            // what still rings is let die before the next program
            midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
            for (int i = 0; i < 2000 && (i == 0 || ! processor.engineForTests().silent()); ++i)
            {
                buffer.clear();
                processor.processBlock (buffer, midi);
            }
            const Measured m = measure (left, right);
            broken += m.broken ? 1 : 0;
            ++count;
            rows.add (rowOf (line.name, m));
        }
        if (missing > 0)
            std::cout << missing << " programs of the plan are not in the memory" << std::endl;
        const int result = finish (out, rows, count, broken);
        return missing == 0 ? result : 1;
    }
}
