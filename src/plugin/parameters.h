// Polaris: the host's parameters, made from param_list.h, and how the audio thread reads them.
#pragma once

#include "engine/settings.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>

namespace polaris
{
    enum ParamKind { kKnob, kSwitch, kNumber };

    enum Param
    {
       #define POLARIS_PARAM(Name, id, lo, hi, def, kind, shown, choices) k##Name,
       #include "param_list.h"
       #undef POLARIS_PARAM
        kNumParams,
        kNumSoundParams = kVolume               // the program: a preset holds the parameters before Volume
    };

    // OSC 1 FREQUENCY's octave step (0 ... 3) and OSC 2 FREQUENCY's half step (0 ... 60) for a knob's value
    int osc1Step (float knob);
    int osc2Step (float knob);

    struct ParamInfo
    {
        const char* id;
        float minimum, maximum, initial;
        ParamKind kind;
        const char* shown;
        const char* choices;
    };

    const ParamInfo& info (int param);
    juce::String paramId (int param);
    juce::StringArray choicesOf (int param);
    // The value as the display shows it while a control is moved
    juce::String valueText (int param, float value);

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Sets a parameter from the window, as one gesture
    void setParam (juce::AudioProcessorValueTreeState& state, int param, float value);

    using SoundValues = std::array<float, kNumSoundParams>;

    // The audio thread's view of the parameters: the atomics are looked up once
    class ParamReader
    {
    public:
        void attach (juce::AudioProcessorValueTreeState& state);
        float get (int param) const             { return raw_[(size_t) param]->load (std::memory_order_relaxed); }
        Settings settings() const;

    private:
        std::array<std::atomic<float>*, kNumParams> raw_ {};
    };
}
