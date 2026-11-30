// Polaris: every parameter, once. The host's parameters, the presets, the window's controls and the engine's controls
// (vital/synth_parameters.cpp) are made from this list; new ones go to the end of their group so saved projects keep
// reading.
//   POLARIS_PARAM(Name, "id", minimum, maximum, default, kind, "Name shown", "choices|for|a|switch")
// kinds: kKnob (0 ... 1 of a rotation), kSwitch (positions), kNumber (a plain number).
// The first group is the instrument's program, in the order its owner's manual lists the panel's sections (CONTROL,
// MODULATION, OSCILLATORS, FILTER, ENVELOPES). From Volume on is what the instrument did not store in a program: the
// MANUAL section, the levers' panel beside the keyboard, and what the display's menu sets (how many voice cards, how
// far they differ, every card's PAN, as the trimmers inside the instrument). A preset here keeps all of them, but HOLD
// and CHORD (storedInPreset, parameters.h), so a preset handed on sounds the same.
// OSC 1 FREQUENCY and OSC 2 FREQUENCY are knobs the engine reads in steps (octaves, half steps), as the instrument's
// processor does.
// The Init sound: OSC 1 and OSC 2 sawtooths in unison through the filter, opened by the filter envelope.

POLARIS_PARAM (Portamento,   "portamento",  0.0, 1.0, 0.0,   kKnob,   "Portamento",          "")
POLARIS_PARAM (Unison,       "unison",      0.0, 1.0, 0.0,   kSwitch, "Unison",              "Off|On")
POLARIS_PARAM (Detune,       "detune",      0.0, 1.0, 0.5,   kKnob,   "Osc 2 Detune",        "")
POLARIS_PARAM (LfoRate,      "lfo_rate",    0.0, 1.0, 0.55,  kKnob,   "LFO Rate",            "")
POLARIS_PARAM (LfoWave,      "lfo_wave",    0.0, 2.0, 0.0,   kSwitch, "LFO Wave",            "Sine|Square|S/H")
POLARIS_PARAM (FmDepth,      "fm_depth",    0.0, 1.0, 0.0,   kKnob,   "Frequency Depth",     "")
POLARIS_PARAM (FmOsc1,       "fm_osc1",     0.0, 1.0, 0.0,   kSwitch, "Frequency Osc 1",     "Off|On")
POLARIS_PARAM (FmOsc2,       "fm_osc2",     0.0, 1.0, 0.0,   kSwitch, "Frequency Osc 2",     "Off|On")
POLARIS_PARAM (FmFilter,     "fm_filter",   0.0, 1.0, 0.0,   kSwitch, "Frequency Filter",    "Off|On")
POLARIS_PARAM (PwmDepth,     "pwm_depth",   0.0, 1.0, 0.0,   kKnob,   "Pulse Width Depth",   "")
POLARIS_PARAM (PwmOsc1,      "pwm_osc1",    0.0, 1.0, 0.0,   kSwitch, "Pulse Width Osc 1",   "Off|On")
POLARIS_PARAM (PwmOsc2,      "pwm_osc2",    0.0, 1.0, 0.0,   kSwitch, "Pulse Width Osc 2",   "Off|On")
POLARIS_PARAM (Osc1Freq,     "osc1_freq",   0.0, 1.0, 0.375, kKnob,   "Osc 1 Frequency",     "")
POLARIS_PARAM (Osc1Wave,     "osc1_wave",   0.0, 1.0, 0.0,   kSwitch, "Osc 1 Waveform",      "Saw|Pulse")
POLARIS_PARAM (PulseWidth,   "pulse_width", 0.0, 1.0, 0.0,   kKnob,   "Pulse Width",         "")
POLARIS_PARAM (XMod,         "xmod",        0.0, 1.0, 0.0,   kSwitch, "X-Mod",               "Off|On")
POLARIS_PARAM (Sync,         "sync",        0.0, 1.0, 0.0,   kSwitch, "Sync",                "Off|On")
POLARIS_PARAM (Osc2Freq,     "osc2_freq",   0.0, 1.0, 0.205, kKnob,   "Osc 2 Frequency",     "")
POLARIS_PARAM (Osc2Wave,     "osc2_wave",   0.0, 1.0, 0.0,   kSwitch, "Osc 2 Waveform",      "Saw|Pulse")
POLARIS_PARAM (FilterFreq,   "vcf_freq",    0.0, 1.0, 0.55,  kKnob,   "Filter Frequency",    "")
POLARIS_PARAM (Resonance,    "vcf_res",     0.0, 1.0, 0.0,   kKnob,   "Resonance",           "")
POLARIS_PARAM (FilterMod,    "vcf_mod",     0.0, 1.0, 0.45,  kKnob,   "Filter Modulation",   "")
POLARIS_PARAM (Osc1On,       "vcf_osc1",    0.0, 1.0, 1.0,   kSwitch, "Filter Osc 1",        "Off|On")
POLARIS_PARAM (Osc2Level,    "vcf_osc2",    0.0, 2.0, 2.0,   kSwitch, "Filter Osc 2",        "Off|Half|Full")
POLARIS_PARAM (NoiseLevel,   "vcf_noise",   0.0, 2.0, 0.0,   kSwitch, "Filter Noise",        "Off|Half|Full")
POLARIS_PARAM (Kbd,          "vcf_kbd",     0.0, 1.0, 0.0,   kSwitch, "Filter Kbd",          "Off|On")
POLARIS_PARAM (FilterAttack, "fenv_a",      0.0, 1.0, 0.0,   kKnob,   "Filter Attack",       "")
POLARIS_PARAM (FilterDecay,  "fenv_d",      0.0, 1.0, 0.45,  kKnob,   "Filter Decay",        "")
POLARIS_PARAM (FilterSustain,"fenv_s",      0.0, 1.0, 0.4,   kKnob,   "Filter Sustain",      "")
POLARIS_PARAM (FilterRelease,"fenv_r",      0.0, 1.0, 0.4,   kKnob,   "Filter Release",      "")
POLARIS_PARAM (LoudAttack,   "lenv_a",      0.0, 1.0, 0.0,   kKnob,   "Loudness Attack",     "")
POLARIS_PARAM (LoudDecay,    "lenv_d",      0.0, 1.0, 0.5,   kKnob,   "Loudness Decay",      "")
POLARIS_PARAM (LoudSustain,  "lenv_s",      0.0, 1.0, 1.0,   kKnob,   "Loudness Sustain",    "")
POLARIS_PARAM (LoudRelease,  "lenv_r",      0.0, 1.0, 0.4,   kKnob,   "Loudness Release",    "")

POLARIS_PARAM (Volume,       "volume",      0.0, 1.0, 0.35,  kKnob,   "Volume",              "")
POLARIS_PARAM (MasterTune,   "master_tune", 0.0, 1.0, 0.5,   kKnob,   "Master Tune",         "")
POLARIS_PARAM (Hold,         "hold",        0.0, 1.0, 0.0,   kSwitch, "Hold",                "Off|On")
POLARIS_PARAM (Chord,        "chord",       0.0, 1.0, 0.0,   kSwitch, "Chord",               "Off|On")
POLARIS_PARAM (BendRange,    "bend_range",  0.0, 1.0, 0.0,   kSwitch, "Bend Range",          "Narrow|Broad")
POLARIS_PARAM (BendOsc2,     "bend_osc2",   0.0, 1.0, 0.0,   kSwitch, "Bend Osc 2 Only",     "Off|On")
POLARIS_PARAM (Transpose,    "transpose",   0.0, 2.0, 1.0,   kSwitch, "Transpose",           "Down|Normal|Up")
POLARIS_PARAM (Voices,       "voices",      0.0, 2.0, 2.0,   kSwitch, "Voices",              "4|6|8")
POLARIS_PARAM (Spread,       "spread",      0.0, 2.0, 1.0,   kSwitch, "Voice Spread",        "Off|New|Aged")
POLARIS_PARAM (Pan1,         "pan1",        0.0, 1.0, 0.35,  kKnob,   "Pan Voice 1",         "")
POLARIS_PARAM (Pan2,         "pan2",        0.0, 1.0, 0.65,  kKnob,   "Pan Voice 2",         "")
POLARIS_PARAM (Pan3,         "pan3",        0.0, 1.0, 0.2,   kKnob,   "Pan Voice 3",         "")
POLARIS_PARAM (Pan4,         "pan4",        0.0, 1.0, 0.8,   kKnob,   "Pan Voice 4",         "")
POLARIS_PARAM (Pan5,         "pan5",        0.0, 1.0, 0.45,  kKnob,   "Pan Voice 5",         "")
POLARIS_PARAM (Pan6,         "pan6",        0.0, 1.0, 0.55,  kKnob,   "Pan Voice 6",         "")
POLARIS_PARAM (Pan7,         "pan7",        0.0, 1.0, 0.1,   kKnob,   "Pan Voice 7",         "")
POLARIS_PARAM (Pan8,         "pan8",        0.0, 1.0, 0.9,   kKnob,   "Pan Voice 8",         "")
