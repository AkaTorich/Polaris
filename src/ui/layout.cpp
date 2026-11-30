#include "layout.h"

namespace polaris::ui
{
    namespace
    {
        constexpr float kKnob = 44.0f, kButtonW = 34.0f, kButtonH = 26.0f;

        Place centred (float x, float y, float w, float h)     { return { x - w * 0.5f, y - h * 0.5f, w, h }; }

        std::vector<Part> build()
        {
            std::vector<Part> list;
            auto knob = [&] (int param, float x, float y, const char* label)
            {
                Part p;
                p.id = paramId (param);
                p.kind = Kind::Knob;
                p.place = centred (x, y, kKnob, kKnob);
                p.param = param;
                p.label = label;
                list.push_back (p);
            };
            // a lamp button: `position` of `param`; the id is the parameter's, with the position's name when it has
            // several buttons
            auto lamp = [&] (int param, int position, bool toggles, float x, float y, const char* label, const char* suffix = "")
            {
                Part p;
                p.id = paramId (param) + juce::String (suffix);
                p.kind = Kind::Lamp;
                p.place = centred (x, y, kButtonW, kButtonH);
                p.param = param;
                p.position = position;
                p.toggles = toggles;
                p.label = label;
                list.push_back (p);
            };
            auto button = [&] (const juce::String& id, int action, float x, float y, const juce::String& label, bool lit, int sign = 0)
            {
                Part p;
                p.id = id;
                p.kind = Kind::Button;
                p.place = centred (x, y, kButtonW, kButtonH);
                p.action = action;
                p.lamp = lit;
                p.label = label;
                p.sign = sign;
                list.push_back (p);
            };
            auto slide = [&] (int param, float x, float y, float w, const char* label)
            {
                Part p;
                p.id = paramId (param);
                p.kind = Kind::Slide;
                p.place = centred (x, y, w, 22.0f);
                p.param = param;
                p.label = label;
                list.push_back (p);
            };
            auto lever = [&] (const juce::String& id, int action, float x, float y, const char* label)
            {
                Part p;
                p.id = id;
                p.kind = Kind::Lever;
                p.place = centred (x, y, 34.0f, 68.0f);
                p.action = action;
                p.label = label;
                list.push_back (p);
            };

            // ---- the black strip: the display and the arrows through the presets
            {
                Part p;
                p.id = "display";
                p.kind = Kind::Display;
                p.place = { 1046.0f, 22.0f, 352.0f, 52.0f };
                list.push_back (p);
            }
            button ("preset-", kPresetPrevious, 1434.0f, 48.0f, "", false, -1);
            button ("preset+", kPresetNext, 1476.0f, 48.0f, "", false, 1);

            // ---- MANUAL: VOLUME; AUTO, HOLD, CHORD; MASTER TUNE
            knob (kVolume, 113.0f, 166.0f, "VOLUME");
            button ("auto", kAutoTune, 66.0f, 252.0f, "AUTO", true);
            button ("hold", kHold, 113.0f, 252.0f, "HOLD", true);
            button ("chord", kChord, 160.0f, 252.0f, "CHORD", true);
            knob (kMasterTune, 113.0f, 344.0f, "MASTER TUNE");

            // ---- CONTROL: PORTAMENTO, UNISON, OSC 2 DETUNE (its lamp lit while it detunes)
            knob (kPortamento, 272.0f, 166.0f, "PORTAMENTO");
            lamp (kUnison, 1, true, 272.0f, 252.0f, "UNISON");
            knob (kDetune, 272.0f, 344.0f, "OSC 2 DETUNE");
            {
                Part p;
                p.id = "detune_led";
                p.kind = Kind::Led;
                p.place = centred (319.0f, 310.0f, 10.0f, 10.0f);
                p.param = kDetune;
                list.push_back (p);
            }

            // ---- MODULATION: the LFO, the FREQUENCY depth and its destinations, the PULSE WIDTH depth and its
            knob (kLfoRate, 392.0f, 174.0f, "RATE");
            lamp (kLfoWave, 0, false, 392.0f, 246.0f, "SINE", "_sine");
            lamp (kLfoWave, 1, false, 392.0f, 306.0f, "SQUARE", "_square");
            lamp (kLfoWave, 2, false, 392.0f, 366.0f, "S/H", "_sh");
            knob (kFmDepth, 496.0f, 174.0f, "DEPTH");
            lamp (kFmOsc1, 1, true, 496.0f, 246.0f, "OSC 1");
            lamp (kFmOsc2, 1, true, 496.0f, 306.0f, "OSC 2");
            lamp (kFmFilter, 1, true, 496.0f, 366.0f, "FILTER");
            knob (kPwmDepth, 600.0f, 174.0f, "DEPTH");
            lamp (kPwmOsc1, 1, true, 600.0f, 246.0f, "OSC 1");
            lamp (kPwmOsc2, 1, true, 600.0f, 306.0f, "OSC 2");

            // ---- OSCILLATORS: 1 FREQUENCY, PULSE WIDTH, 2 FREQUENCY; the waveforms, X-MOD and SYNC under them
            knob (kOsc1Freq, 712.0f, 174.0f, "FREQUENCY");
            knob (kPulseWidth, 809.0f, 174.0f, "PULSE WIDTH");
            knob (kOsc2Freq, 906.0f, 174.0f, "FREQUENCY");
            lamp (kOsc1Wave, 0, false, 690.0f, 250.0f, "SAW", "_saw");
            lamp (kOsc1Wave, 1, false, 734.0f, 250.0f, "PULSE", "_pulse");
            lamp (kXMod, 1, true, 787.0f, 250.0f, "X-MOD");
            lamp (kSync, 1, true, 831.0f, 250.0f, "SYNC");
            lamp (kOsc2Wave, 0, false, 884.0f, 250.0f, "SAW", "_saw");
            lamp (kOsc2Wave, 1, false, 928.0f, 250.0f, "PULSE", "_pulse");

            // ---- FILTER: FREQUENCY, RESONANCE, MODULATION; what goes in, KBD
            knob (kFilterFreq, 1012.0f, 174.0f, "FREQUENCY");
            knob (kResonance, 1103.0f, 174.0f, "RESONANCE");
            knob (kFilterMod, 1194.0f, 174.0f, "MODULATION");
            lamp (kOsc1On, 1, true, 990.0f, 250.0f, "OSC 1");
            lamp (kOsc2Level, 1, true, 1034.0f, 250.0f, "HALF", "_half");
            lamp (kOsc2Level, 2, true, 1078.0f, 250.0f, "FULL", "_full");
            lamp (kNoiseLevel, 1, true, 1126.0f, 250.0f, "HALF", "_half");
            lamp (kNoiseLevel, 2, true, 1170.0f, 250.0f, "FULL", "_full");
            lamp (kKbd, 1, true, 1216.0f, 250.0f, "KBD");

            // ---- ENVELOPES: the filter's above, the loudness' below
            const int filterEnvelope[] = { kFilterAttack, kFilterDecay, kFilterSustain, kFilterRelease };
            const int loudnessEnvelope[] = { kLoudAttack, kLoudDecay, kLoudSustain, kLoudRelease };
            const char* const names[] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
            for (int k = 0; k < 4; ++k)
            {
                const float x = 1290.0f + 70.0f * (float) k;
                knob (filterEnvelope[k], x, 164.0f, names[k]);
                knob (loudnessEnvelope[k], x, 246.0f, names[k]);
            }

            // ---- PROGRAMMER: the cassette, MANUAL, GROUP A ... D, PROGRAM 1 ... 8, WRITE
            button ("cassette_save", kCassetteSave, 704.0f, 386.0f, "SAVE", false);
            button ("cassette_load", kCassetteLoad, 748.0f, 386.0f, "LOAD", false);
            button ("manual", kManual, 818.0f, 386.0f, "MANUAL", true);
            const char* const groups[] = { "A", "B", "C", "D" };
            for (int g = 0; g < 4; ++g)
                button ("group_" + juce::String (groups[g]).toLowerCase(), kGroupA + g, 890.0f + 44.0f * (float) g, 386.0f, groups[g], true);
            for (int n = 0; n < 8; ++n)
                button ("program_" + juce::String (n + 1), kProgram1 + n, 1088.0f + 44.0f * (float) n, 386.0f, juce::String (n + 1), true);
            button ("write", kWrite, 1478.0f, 386.0f, "WRITE", true);

            // ---- the levers' panel: the pitch and the modulation levers, OSC 2 ONLY, NARROW / BROAD, TRANSPOSE
            lever ("bend_lever", kBendLever, 70.0f, 512.0f, "PITCH");
            lever ("mod_lever", kModLever, 136.0f, 512.0f, "MOD");
            slide (kBendOsc2, 224.0f, 522.0f, 50.0f, "OSC 2 ONLY");
            slide (kBendRange, 294.0f, 522.0f, 50.0f, "BEND");
            slide (kTranspose, 380.0f, 522.0f, 88.0f, "TRANSPOSE");
            return list;
        }

        std::vector<Section> buildSections()
        {
            return {
                { "MANUAL", { 22.0f, 104.0f, 182.0f, 340.0f } },
                { "CONTROL", { 212.0f, 104.0f, 120.0f, 340.0f } },
                { "MODULATION", { 340.0f, 104.0f, 312.0f, 340.0f } },
                { "OSCILLATORS", { 660.0f, 104.0f, 298.0f, 188.0f } },
                { "FILTER", { 966.0f, 104.0f, 274.0f, 188.0f } },
                { "LOUDNESS ENVELOPE", { 1248.0f, 104.0f, 290.0f, 188.0f } },
                { "PROGRAMMER", { 660.0f, 300.0f, 878.0f, 144.0f } },
            };
        }

        std::vector<Caption> buildCaptions()
        {
            return {
                { "LFO", 392.0f, 122.0f, 11.0f },
                { "FREQUENCY", 496.0f, 122.0f, 11.0f },
                { "PULSE WIDTH", 600.0f, 122.0f, 11.0f },
                { "1", 712.0f, 122.0f, 12.0f },
                { "2", 906.0f, 122.0f, 12.0f },
                { "WAVEFORM", 712.0f, 220.0f, 8.5f },
                { "WAVEFORM", 906.0f, 220.0f, 8.5f },
                { "OSC 2", 1056.0f, 220.0f, 8.5f },
                { "NOISE", 1148.0f, 220.0f, 8.5f },
                { "FILTER ENVELOPE", 1395.0f, 118.0f, 11.0f },
                { "CASSETTE", 726.0f, 352.0f, 8.5f },
                { "GROUP", 956.0f, 340.0f, 9.5f },
                { "PROGRAM", 1242.0f, 340.0f, 9.5f },
            };
        }
    }

    const std::vector<Part>& parts()
    {
        static const std::vector<Part> list = build();
        return list;
    }

    const std::vector<Section>& sections()
    {
        static const std::vector<Section> list = buildSections();
        return list;
    }

    const std::vector<Caption>& captions()
    {
        static const std::vector<Caption> list = buildCaptions();
        return list;
    }

    const Part* partFor (const juce::String& id)
    {
        for (const auto& part : parts())
            if (part.id == id)
                return &part;
        return nullptr;
    }

    int positionsOf (const Part& part)
    {
        if (part.param < 0)
            return 2;
        return juce::roundToInt (info (part.param).maximum - info (part.param).minimum) + 1;
    }
}
