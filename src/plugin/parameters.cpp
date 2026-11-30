#include "parameters.h"

#include "engine/calibration.h"
#include "engine/parts.h"

namespace polaris
{
    namespace
    {
        const ParamInfo kInfo[kNumParams] = {
           #define POLARIS_PARAM(Name, id, lo, hi, def, kind, shown, choices) { id, (float) lo, (float) hi, (float) def, kind, shown, choices },
           #include "param_list.h"
           #undef POLARIS_PARAM
        };

        // the knobs whose rest is in the middle: shown from -5 to +5
        bool centred (int param)
        {
            return param == kDetune || param == kMasterTune;
        }
    }

    bool storedInPreset (int param)             { return param != kHold && param != kChord; }

    int osc1Step (float knob)                   { return juce::jlimit (0, cal::kOsc1Steps - 1, (int) std::floor (knob * (float) cal::kOsc1Steps)); }
    int osc2Step (float knob)                   { return juce::jlimit (0, cal::kOsc2Steps - 1, (int) std::floor (knob * (float) cal::kOsc2Steps)); }

    const ParamInfo& info (int param)           { return kInfo[juce::jlimit (0, (int) kNumParams - 1, param)]; }
    juce::String paramId (int param)            { return info (param).id; }

    juce::StringArray choicesOf (int param)
    {
        return juce::StringArray::fromTokens (info (param).choices, "|", "");
    }

    juce::String valueText (int param, float value)
    {
        const auto& p = info (param);
        if (p.kind == kSwitch)
        {
            const auto names = choicesOf (param);
            return names[juce::jlimit (0, names.size() - 1, juce::roundToInt (value))];
        }
        if (param == kOsc1Freq)
        {
            // the octave steps, as an organ's feet
            const char* const feet[] = { "16'", "8'", "4'", "2'" };
            return feet[osc1Step (value)];
        }
        if (param == kOsc2Freq)
        {
            const int semitones = osc2Step (value) + juce::roundToInt (cal::kOsc2Lowest);     // from the key
            return (semitones > 0 ? "+" : "") + juce::String (semitones) + " st";
        }
        if (param >= kPan1 && param <= kPan8)
        {
            const int side = juce::roundToInt ((value - 0.5f) * 200.0f);
            return side == 0 ? juce::String ("C") : (side < 0 ? "L" + juce::String (-side) : "R" + juce::String (side));
        }
        if (p.kind == kNumber)
            return juce::String (juce::roundToInt (value));
        if (centred (param))
        {
            const float signedValue = (value - 0.5f) * 10.0f;
            return (signedValue > 0.05f ? "+" : "") + juce::String (signedValue, 1);
        }
        return juce::String (value * 10.0f, 1);             // a knob's scale: 0 ... 10
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (int i = 0; i < kNumParams; ++i)
        {
            const auto& p = kInfo[i];
            const juce::ParameterID id (p.id, 1);
            if (p.kind == kSwitch)
                layout.add (std::make_unique<juce::AudioParameterChoice> (id, p.shown, choicesOf (i), juce::roundToInt (p.initial)));
            else
            {
                const float step = p.kind == kNumber ? 1.0f : 0.0f;
                layout.add (std::make_unique<juce::AudioParameterFloat> (id, p.shown,
                    juce::NormalisableRange<float> (p.minimum, p.maximum, step), p.initial,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                        [i] (float value, int) { return valueText (i, value); })));
            }
        }
        return layout;
    }

    float volumeFromBefore (float knob)
    {
        // the output VCAs' bias is the knob's voltage above a junction (engine.cpp): the same sound needs that
        // bias smaller by as much as the full scale is
        const double above = cal::kDacTop * knob - parts::kVbe;
        if (above <= 0.0)
            return knob;
        return (float) ((above * line::kBusVoltsAtFullScale / line::kBusVoltsBefore + parts::kVbe) / cal::kDacTop);
    }

    void setParam (juce::AudioProcessorValueTreeState& state, int param, float value)
    {
        if (auto* p = state.getParameter (paramId (param)))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            p->endChangeGesture();
        }
    }

    void ParamReader::attach (juce::AudioProcessorValueTreeState& state)
    {
        for (int i = 0; i < kNumParams; ++i)
            raw_[(size_t) i] = state.getRawParameterValue (paramId (i));
    }

    namespace
    {
        // The engine's settings from the parameters' values, wherever they are read from
        template <typename Get>
        Settings settingsFrom (Get get)
        {
            auto position = [&] (int param) { return juce::roundToInt (get (param)); };
            auto on = [&] (int param) { return position (param) > 0; };
            Settings s;
            s.portamento = get (kPortamento);
            s.unison = on (kUnison);
            s.detune = get (kDetune);
            s.lfoRate = get (kLfoRate);
            s.lfoWave = position (kLfoWave);
            s.fmDepth = get (kFmDepth);
            s.fmOsc1 = on (kFmOsc1);
            s.fmOsc2 = on (kFmOsc2);
            s.fmFilter = on (kFmFilter);
            s.pwmDepth = get (kPwmDepth);
            s.pwmOsc1 = on (kPwmOsc1);
            s.pwmOsc2 = on (kPwmOsc2);
            s.osc1Freq = get (kOsc1Freq);
            s.osc1Wave = position (kOsc1Wave);
            s.pulseWidth = get (kPulseWidth);
            s.xmod = on (kXMod);
            s.sync = on (kSync);
            s.osc2Freq = get (kOsc2Freq);
            s.osc2Wave = position (kOsc2Wave);
            s.filterFreq = get (kFilterFreq);
            s.resonance = get (kResonance);
            s.filterMod = get (kFilterMod);
            s.osc1On = on (kOsc1On);
            s.osc2Level = position (kOsc2Level);
            s.noiseLevel = position (kNoiseLevel);
            s.kbd = on (kKbd);
            s.attack[0] = get (kFilterAttack);
            s.decay[0] = get (kFilterDecay);
            s.sustain[0] = get (kFilterSustain);
            s.release[0] = get (kFilterRelease);
            s.attack[1] = get (kLoudAttack);
            s.decay[1] = get (kLoudDecay);
            s.sustain[1] = get (kLoudSustain);
            s.release[1] = get (kLoudRelease);
            s.volume = get (kVolume);
            s.masterTune = get (kMasterTune);
            s.hold = on (kHold);
            s.chord = on (kChord);
            s.bendBroad = on (kBendRange);
            s.bendOsc2Only = on (kBendOsc2);
            s.transpose = position (kTranspose);
            s.voices = 4 + 2 * juce::jlimit (0, 2, position (kVoices));
            s.spread = position (kSpread);
            for (int k = 0; k < kMaxCards; ++k)
                s.pan[k] = get (kPan1 + k);
            return s;
        }
    }

    Settings settingsOf (const SoundValues& values)
    {
        return settingsFrom ([&values] (int param) { return values[(size_t) param]; });
    }

    Settings ParamReader::settings() const
    {
        return settingsFrom ([this] (int param) { return get (param); });
    }
}
