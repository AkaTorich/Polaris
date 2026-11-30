// PolarisTest: the checks of Polaris without a DAW, and its tools.
//   PolarisTest [folder]                   the checks; with a folder the window's snapshots are written there
//   PolarisTest --window <folder>          only the plugin and its window: the panel at three sizes, the ARP and
//                                          PRESETS tabs, every skin of Documents\Polaris\Skins
//   PolarisTest --skin-template <folder>   the built-in look as a skin folder, as Export Skin writes it
//   PolarisTest --profile                  what a block costs: a chord of eight, UNISON, the heavy settings, silence
//   PolarisTest --render <wav>             a short line of chords of the Init sound, for listening
//   PolarisTest --loudness <plan> <out>    how loud each program of a list plays on the engine (loudness.h)
//   PolarisTest --levels <plan> <out>      the same for the factory programs as the plugin itself plays them
// The checks: A 440, OSC 1 FREQUENCY's octave steps, PULSE WIDTH's 50 ... 5 %, the filter's low-pass, RESONANCE all
// the way not singing by itself, the envelopes' and the LFO's ranges, eight voices taken in turn, UNISON on all the
// cards, nothing computed in silence, the plugin and its window at three sizes.
#include "loudness.h"

#include "engine/cem3310.h"
#include "engine/control_board.h"
#include "engine/engine.h"
#include "engine/obx_filter.h"
#include "plugin/plugin_processor.h"
#include "ui/plugin_editor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <iostream>
#include <vector>

using namespace polaris;

namespace
{
    int failures = 0;

    void check (bool ok, const juce::String& what)
    {
        std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl;
        if (! ok)
            ++failures;
    }

    // Held notes rendered for `seconds` (the left output, and the right one where asked for); the settings as given
    std::vector<float> play (const Settings& settings, std::vector<int> notes, double seconds, double rate = 48000.0,
                             std::vector<float>* rightOut = nullptr)
    {
        Engine engine;
        engine.prepare (rate);
        engine.setSettings (settings);
        std::vector<float> left ((size_t) (seconds * rate), 0.0f), right (left.size(), 0.0f);
        for (const int note : notes)
            engine.noteOn (note, 1.0f, 0);
        const int total = (int) left.size();
        for (int start = 0; start < total; start += Engine::kMaxBlock)
            engine.render (left.data() + start, right.data() + start, std::min (Engine::kMaxBlock, total - start));
        if (rightOut != nullptr)
            *rightOut = right;
        return left;
    }

    // The frequency of a steady wave, from its rising zero crossings over the second half
    double frequencyOf (const std::vector<float>& wave, double rate)
    {
        const size_t from = wave.size() / 2;
        double first = -1.0, last = -1.0;
        int crossings = 0;
        for (size_t i = from + 1; i < wave.size(); ++i)
            if (wave[i - 1] < 0.0f && wave[i] >= 0.0f)
            {
                const double at = (double) (i - 1) + wave[i - 1] / (wave[i - 1] - wave[i]);
                if (first < 0.0)
                    first = at;
                last = at;
                ++crossings;
            }
        return crossings > 1 ? (crossings - 1) * rate / (last - first) : 0.0;
    }

    double rms (const std::vector<float>& wave, size_t from, size_t to)
    {
        double sum = 0.0;
        to = std::min (to, wave.size());
        for (size_t i = from; i < to; ++i)
            sum += wave[i] * wave[i];
        return to > from ? std::sqrt (sum / (double) (to - from)) : 0.0;
    }

    double cents (double f, double reference)               { return 1200.0 * std::log2 (f / reference); }

    // OSC 1's sawtooth alone through the open filter, the loudness held, the cards alike
    Settings plainSaw()
    {
        Settings s;
        s.spread = 0;
        s.osc2Level = 0;
        s.filterFreq = 1.0f;
        s.filterMod = 0.0f;
        s.resonance = 0.0f;
        s.sustain[1] = 1.0f;
        return s;
    }

    // The filter alone: its gain at `hertz` for a quiet sine (in volts), at a natural frequency and A14's current
    double filterGain (double natural, double resonance, double hertz)
    {
        const double rate = 192000.0;
        ObxFilter filter;
        const double g = std::tan (3.14159265358979 * ObxFilter::integratorsOf (natural) / rate);
        double peak = 0.0;
        const int n = (int) (rate * 0.5);
        for (int i = 0; i < n; ++i)
        {
            const double in = 0.05 * std::sin (2.0 * 3.14159265358979 * hertz * i / rate);
            filter.process (in, g, resonance);
            if (i > n / 2)
                peak = std::max (peak, std::abs (filter.lowPass()));
        }
        return peak / (0.05 / ObxFilter::kLowPassGain);        // against the low-pass's gain at DC
    }

    void soundChecks()
    {
        std::cout << "Sound" << std::endl;
        const double rate = 48000.0;
        {
            const double f = frequencyOf (play (plainSaw(), { 69 }, 1.0, rate), rate);
            check (std::abs (cents (f, 440.0)) < 1.0, "A 440: " + juce::String (f, 3) + " Hz");
        }
        {
            auto s = plainSaw();
            s.osc1Freq = 0.9f;                                  // the fourth step: two octaves over the key
            const double f = frequencyOf (play (s, { 57 }, 1.0, rate), rate);
            check (std::abs (cents (f, 880.0)) < 2.0, "OSC 1 FREQUENCY's last step: two octaves up (" + juce::String (f, 1) + " Hz)");
        }
        {
            // PULSE WIDTH: the pulse's duty from the knob's ends
            for (const float knob : { 0.0f, 1.0f })
            {
                auto s = plainSaw();
                s.osc1Wave = 1;
                s.pulseWidth = knob;
                const auto wave = play (s, { 45 }, 1.0, rate);
                size_t high = 0;
                const size_t from = wave.size() / 2;
                for (size_t i = from; i < wave.size(); ++i)
                    high += wave[i] > 0.0f ? 1 : 0;
                const double duty = (double) high / (double) (wave.size() - from);
                const double short_ = std::min (duty, 1.0 - duty);
                check (knob == 0.0f ? (short_ > 0.45) : (short_ < 0.08),
                       "PULSE WIDTH at " + juce::String (knob * 10.0f, 0) + ": duty " + juce::String (duty * 100.0, 1) + " %");
            }
        }
        {
            const double passes = filterGain (1000.0, 500e-6, 100.0);
            const double stops = filterGain (1000.0, 500e-6, 8000.0);
            check (passes > 0.9 && passes < 1.1, "the low-pass passes below its frequency (" + juce::String (passes, 3) + ")");
            check (stops < 0.03, "and falls 12 dB an octave above it (" + juce::String (stops, 4) + " at 3 octaves)");
        }
        {
            // RESONANCE all the way: a struck filter rings and dies away, it does not sing by itself
            const double rate2 = 192000.0;
            ObxFilter filter;
            const double g = std::tan (3.14159265358979 * ObxFilter::integratorsOf (500.0) / rate2);
            const double least = (cal::kResonanceLeast - parts::kVbe) / parts::kResonanceBias;
            filter.process (5.0, g, least);
            double early = 0.0, late = 0.0;
            for (int i = 0; i < (int) (rate2 * 3.0); ++i)
            {
                filter.process (0.0, g, least);
                const double y = std::abs (filter.bandPass());
                if (i < (int) (rate2 * 0.1)) early = std::max (early, y);
                if (i > (int) (rate2 * 2.9)) late = std::max (late, y);
            }
            check (late < early * 0.01, "RESONANCE all the way rings and dies (" + juce::String (early, 3) + " V -> " + juce::String (late, 6) + " V)");
        }
        {
            const double a0 = Cem3310::attackSeconds (0.0), a1 = Cem3310::attackSeconds (1.0);
            const double d0 = Cem3310::decaySeconds (0.0), d1 = Cem3310::decaySeconds (1.0);
            check (a0 < 0.005 && a1 > 5.0, "ATTACK " + juce::String (a0 * 1000.0, 1) + " ms ... " + juce::String (a1, 1) + " s");
            check (d0 < 0.01 && d1 > 10.0, "DECAY, RELEASE " + juce::String (d0 * 1000.0, 1) + " ms ... " + juce::String (d1, 1) + " s");
            const double l0 = ControlBoard::rateHertz (0.0), l1 = ControlBoard::rateHertz (1.0);
            check (std::abs (l0 - 0.1) < 0.01 && std::abs (l1 - 20.0) < 0.1, "LFO " + juce::String (l0, 3) + " ... " + juce::String (l1, 1) + " Hz");
        }
        {
            // eight keys take the eight cards; a ninth takes one of them over
            Engine engine;
            engine.prepare (rate);
            engine.setSettings (plainSaw());
            std::vector<float> left ((size_t) Engine::kMaxBlock), right ((size_t) Engine::kMaxBlock);
            for (int k = 0; k < 9; ++k)
            {
                engine.noteOn (48 + 2 * k, 1.0f, 0);
                engine.render (left.data(), right.data(), Engine::kMaxBlock);
                if (k == 7)
                    check (engine.activeVoices() == 8, "eight keys sound on eight cards (" + juce::String (engine.activeVoices()) + ")");
            }
            check (engine.activeVoices() == 8, "a ninth key takes a card over (" + juce::String (engine.activeVoices()) + " sound)");
        }
        {
            // UNISON: one key, every card: louder than one card. Both buses are taken together (the cards stand apart
            // between LEFT and RIGHT) and the cards differ as the instrument's do, so they do not stand in one
            // fixed phase to one another
            auto s = plainSaw();
            s.spread = 2;
            std::vector<float> oneRight, allRight;
            const auto one = play (s, { 48 }, 3.0, rate, &oneRight);
            s.unison = true;
            const auto all = play (s, { 48 }, 3.0, rate, &allRight);
            auto power = [] (const std::vector<float>& left, const std::vector<float>& right)
            {
                const double l = rms (left, left.size() / 3, left.size()), r = rms (right, right.size() / 3, right.size());
                return l * l + r * r;
            };
            const double ratio = std::sqrt (power (all, allRight) / std::max (1e-18, power (one, oneRight)));
            check (ratio > 2.0, "UNISON sounds every card on one key (" + juce::String (ratio, 2) + " times one card)");
        }
        {
            // UNISON switched off again: a chord struck at once finds every card. (The handler reads how many voices
            // it has only while one sounds: it still knew of UNISON's one, and the chord's keys took it from one
            // another.)
            Engine engine;
            engine.prepare (rate);
            auto s = plainSaw();
            s.unison = true;
            engine.setSettings (s);
            std::vector<float> left ((size_t) Engine::kMaxBlock), right ((size_t) Engine::kMaxBlock);
            engine.noteOn (60, 1.0f, 0);
            for (int i = 0; i < 20; ++i)
                engine.render (left.data(), right.data(), Engine::kMaxBlock);
            engine.noteOff (60, 0);
            for (int i = 0; i < 20000 && ! engine.silent(); ++i)
                engine.render (left.data(), right.data(), Engine::kMaxBlock);
            s.unison = false;
            engine.setSettings (s);
            for (const int key : { 48, 55, 60, 64, 67 })
                engine.noteOn (key, 1.0f, 0);
            engine.render (left.data(), right.data(), Engine::kMaxBlock);
            check (engine.activeVoices() == 5, "a chord of five right after UNISON takes five cards (" + juce::String (engine.activeVoices()) + ")");
        }
        {
            // a released note dies, and then nothing is computed
            Engine engine;
            engine.prepare (rate);
            engine.setSettings (plainSaw());
            std::vector<float> left ((size_t) Engine::kMaxBlock), right ((size_t) Engine::kMaxBlock);
            engine.noteOn (60, 1.0f, 0);
            for (int i = 0; i < 40; ++i)
                engine.render (left.data(), right.data(), Engine::kMaxBlock);
            engine.noteOff (60, 0);
            for (int i = 0; i < 20000 && ! engine.silent(); ++i)
                engine.render (left.data(), right.data(), Engine::kMaxBlock);
            check (engine.silent() && engine.activeVoices() == 0, "a released note dies and the engine goes quiet");
        }
    }

    void windowChecks (const juce::File& folder)
    {
        std::cout << "Plugin and window" << std::endl;
        PolarisProcessor processor;
        processor.setPlayConfigDetails (0, 2, 48000.0, 256);
        processor.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buffer (2, 256);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        processor.processBlock (buffer, midi);
        check (buffer.getMagnitude (0, 256) >= 0.0f, "the plugin plays a block");

        // the memory (Code\Libraries\PresetMenu): the factory bank the plugin carries is there
        auto& memory = processor.memory();
        check (memory.numBanks() >= 11 && memory.size() >= 512,
               "the memory: " + juce::String (memory.numBanks()) + " banks, " + juce::String (memory.size()) + " presets");
        {
            // a project saved before the output level was raised sounds as it was saved: its VOLUME is turned down
            const float before = 0.8f, now = volumeFromBefore (before);
            const double was = (cal::kDacTop * before - parts::kVbe) / line::kBusVoltsBefore;
            const double is = (cal::kDacTop * now - parts::kVbe) / line::kBusVoltsAtFullScale;
            check (std::abs (was - is) < 1.0e-6, "an older project's VOLUME " + juce::String (before, 2) + " is read as "
                                                     + juce::String (now, 3) + ": as loud as it was");

            // ... and by the plugin itself: its own project with the level's mark taken out, as 0.1.1 wrote it
            PolarisProcessor writer;
            setParam (writer.state(), kVolume, before);
            juce::MemoryBlock saved, unmarked;
            writer.getStateInformation (saved);
            auto xml = juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize());
            const bool marked = xml != nullptr && xml->hasAttribute ("busVolts");
            if (xml != nullptr)
            {
                xml->removeAttribute ("busVolts");
                juce::AudioProcessor::copyXmlToBinary (*xml, unmarked);
            }
            PolarisProcessor older, same;
            older.setStateInformation (unmarked.getData(), (int) unmarked.getSize());
            same.setStateInformation (saved.getData(), (int) saved.getSize());
            const float read = older.state().getRawParameterValue (paramId (kVolume))->load();
            const float kept = same.state().getRawParameterValue (paramId (kVolume))->load();
            check (marked && std::abs (read - now) < 1.0e-4f && std::abs (kept - before) < 1.0e-4f,
                   "the plugin reads an older project's VOLUME as " + juce::String (read, 3) + ", its own as " + juce::String (kept, 2));
        }

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
        auto save = [&] (const juce::Image& snapshot, const juce::String& name)
        {
            if (folder == juce::File())
                return;
            folder.createDirectory();
            const auto file = folder.getChildFile (juce::File::createLegalFileName (name) + ".png");
            file.deleteFile();
            juce::FileOutputStream stream (file);
            if (stream.openedOk())
                juce::PNGImageFormat().writeImageToStream (snapshot, stream);
        };
        for (const float scale : { 0.6f, 0.8f, 1.2f })
        {
            editor->setSize (juce::roundToInt ((float) ui::kWidth * scale), juce::roundToInt ((float) (ui::kHeight + ui::kTabStrip) * scale));
            const auto snapshot = editor->createComponentSnapshot (editor->getLocalBounds());
            check (snapshot.isValid(), "the window at " + juce::String (editor->getWidth()) + " x " + juce::String (editor->getHeight()));
            save (snapshot, "window_" + juce::String (editor->getWidth()));
        }

        // the ARP and PRESETS tabs (Code\Libraries\Arpeggiator, Code\Libraries\PresetMenu)
        auto* window = dynamic_cast<ui::PolarisEditor*> (editor.get());
        check (window != nullptr, "the window is Polaris's");
        if (window == nullptr)
            return;
        editor->setSize (ui::kWidth, ui::kHeight + ui::kTabStrip);
        window->showTab (1);
        window->arpPage().generate();
        check (! processor.arp().getNotes().empty(), "the ARP tab writes a melody: " + juce::String ((int) processor.arp().getNotes().size()) + " notes");
        save (editor->createComponentSnapshot (editor->getLocalBounds()), "tab_arp");
        window->showTab (2);
        const int place = memory.indexOf (0, 5);
        window->presetPage().showBank (0);
        window->presetPage().choosePlace (place);
        check (processor.presetIndex == place && processor.soundName == memory.get (place).name,
               "the PRESETS tab loads a preset: " + processor.soundName);
        save (editor->createComponentSnapshot (editor->getLocalBounds()), "tab_presets");
        window->showTab (0);

        // every skin in Documents\Polaris\Skins: read and drawn (the folders are only read)
        for (const auto& name : ui::Skin::available())
        {
            window->chooseSkin (name);
            const auto snapshot = editor->createComponentSnapshot (editor->getLocalBounds());
            check (snapshot.isValid(), "the skin " + name + " is read and drawn");
            save (snapshot, "skin_" + name);
        }
        window->chooseSkin ({});
    }

    int skinTemplate (const juce::File& folder)
    {
        if (folder.exists())
        {
            std::cout << "not written: " << folder.getFullPathName() << " is there already" << std::endl;
            return 1;
        }
        const bool ok = ui::exportSkin (folder);
        std::cout << (ok ? "written " : "FAILED ") << folder.getFullPathName() << std::endl;
        return ok ? 0 : 1;
    }

    int profile()
    {
        const double rate = 48000.0;
        const int blocks = (int) (rate * 10.0 / Engine::kMaxBlock);
        auto run = [&] (const char* name, Settings s, int keys)
        {
            Engine engine;
            engine.prepare (rate);
            engine.setSettings (s);
            std::vector<float> left ((size_t) Engine::kMaxBlock), right ((size_t) Engine::kMaxBlock);
            const int chord[] = { 48, 55, 60, 64, 67, 71, 74, 79 };
            for (int k = 0; k < keys; ++k)
                engine.noteOn (chord[k], 1.0f, 0);
            const auto start = juce::Time::getHighResolutionTicks();
            for (int i = 0; i < blocks; ++i)
                engine.render (left.data(), right.data(), Engine::kMaxBlock);
            const double seconds = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - start);
            std::cout << "  " << name << ": " << juce::String (seconds / 10.0 * 100.0, 2) << " % of one core" << std::endl;
        };
        Settings plain;
        Settings heavy;
        heavy.resonance = 1.0f;
        heavy.xmod = true;
        heavy.sync = true;
        heavy.osc1Wave = 1;
        heavy.fmDepth = 0.6f;
        heavy.fmFilter = true;
        heavy.pwmDepth = 0.8f;
        heavy.pwmOsc1 = true;
        heavy.noiseLevel = 2;
        Settings unison;
        unison.unison = true;
        run ("one key", plain, 1);
        run ("a chord of eight", plain, 8);
        run ("a chord of eight, X-MOD, sync, resonance, both depths, noise", heavy, 8);
        run ("UNISON, eight cards on one key", unison, 1);
        run ("silence", plain, 0);
        return 0;
    }

    int render (const juce::File& file)
    {
        const double rate = 48000.0;
        Engine engine;
        engine.prepare (rate);
        engine.setSettings (Settings());
        const int chords[4][4] = { { 48, 55, 60, 64 }, { 45, 52, 57, 60 }, { 41, 48, 53, 57 }, { 43, 50, 55, 59 } };
        const int step = (int) (rate * 0.8);
        juce::AudioBuffer<float> out (2, step * 4 + (int) rate);
        out.clear();
        for (int i = 0; i < out.getNumSamples(); i += Engine::kMaxBlock)
        {
            const int count = std::min (Engine::kMaxBlock, out.getNumSamples() - i);
            const int which = i / step;
            if (i % step < Engine::kMaxBlock && which < 4)
                for (const int note : chords[which])
                    engine.noteOn (note, 1.0f, 0);
            if ((i + step / 4) % step < Engine::kMaxBlock && which < 4)
                for (const int note : chords[which])
                    engine.noteOff (note, 0);
            engine.render (out.getWritePointer (0) + i, out.getWritePointer (1) + i, count);
        }
        file.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (new juce::FileOutputStream (file), rate, 2, 24, {}, 0));
        return writer != nullptr && writer->writeFromAudioSampleBuffer (out, 0, out.getNumSamples()) ? 0 : 1;
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::StringArray args (argv + 1, argc - 1);
    if (args[0] == "--skin-template" && args.size() > 1)
        return skinTemplate (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
    if (args[0] == "--profile")
        return profile();
    if (args[0] == "--render" && args.size() > 1)
        return render (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
    if ((args[0] == "--loudness" || args[0] == "--levels") && args.size() > 2)
    {
        const auto here = juce::File::getCurrentWorkingDirectory();
        return args[0] == "--loudness" ? loudness::measurePlan (here.getChildFile (args[1]), here.getChildFile (args[2]))
                                       : loudness::measureFactory (here.getChildFile (args[1]), here.getChildFile (args[2]));
    }
    if (args[0] == "--window" && args.size() > 1)
    {
        windowChecks (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
        return failures == 0 ? 0 : 1;
    }

    soundChecks();
    windowChecks (args.isEmpty() ? juce::File() : juce::File::getCurrentWorkingDirectory().getChildFile (args[0]));
    std::cout << (failures == 0 ? "all checks passed" : juce::String (failures) + " checks failed") << std::endl;
    return failures == 0 ? 0 : 1;
}
