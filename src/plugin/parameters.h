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
        kNumSoundParams = kNumParams            // what a preset holds: every parameter but those storedInPreset leaves out
    };

    // Whether a preset keeps the parameter: everything that makes the sound and what is played - the program, the
    // voice cards, their pans, the tuning, the levers' panel - but not HOLD and CHORD, the hands' own switches
    bool storedInPreset (int param);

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

    // VOLUME's knob that sounds now as `knob` did while the buses' full scale was line::kBusVoltsBefore
    float volumeFromBefore (float knob);

    // Sets a parameter from the window, as one gesture
    void setParam (juce::AudioProcessorValueTreeState& state, int param, float value);

    using SoundValues = std::array<float, kNumSoundParams>;

    // The engine's settings for a sound's values, as the audio thread makes them of the host's parameters
    Settings settingsOf (const SoundValues& values);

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
