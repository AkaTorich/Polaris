// Polaris: the settings as the engine reads them: the instrument's panel (knobs 0 ... 1 as turned, switches as
// positions), the levers' panel beside the keyboard and what the display's menu sets (the voice cards, their pans,
// how far they differ). One copy is shared by every voice; the audio thread fills it once a block from the host's
// parameters (plugin/parameters.cpp).
#pragma once

namespace polaris
{
    constexpr int kMaxCards = 8;

    struct Settings
    {
        // ---- CONTROL
        float portamento = 0.0f;
        bool unison = false;
        float detune = 0.5f;                        // OSC 2 DETUNE: 0.5 is in tune

        // ---- MODULATION: the LFO, the FREQUENCY depth and its destinations, the PULSE WIDTH depth and its
        int lfoWave = 0;                            // 0 SINE (the triangle), 1 SQUARE, 2 S/H
        float lfoRate = 0.5f;
        float fmDepth = 0.0f;
        bool fmOsc1 = false, fmOsc2 = false, fmFilter = false;
        float pwmDepth = 0.0f;
        bool pwmOsc1 = false, pwmOsc2 = false;

        // ---- OSCILLATORS
        float osc1Freq = 0.375f;                    // four octave steps: the second one is the key's pitch
        int osc1Wave = 0;                           // 0 SAW, 1 PULSE
        float pulseWidth = 0.0f;
        bool xmod = false, sync = false;
        float osc2Freq = 0.2f;                      // half steps from an octave below: 12 of 60 is the key's pitch
        int osc2Wave = 0;

        // ---- FILTER
        float filterFreq = 0.6f, resonance = 0.0f, filterMod = 0.5f;
        bool osc1On = true;
        int osc2Level = 2;                          // 0 off, 1 HALF, 2 FULL
        int noiseLevel = 0;
        bool kbd = false;

        // ---- ENVELOPES: [0] the filter's, [1] the loudness'
        float attack[2] { 0.0f, 0.0f }, decay[2] { 0.5f, 0.5f }, sustain[2] { 0.5f, 1.0f }, release[2] { 0.4f, 0.4f };

        // ---- MANUAL (not kept in programs)
        float volume = 0.35f, masterTune = 0.5f;
        bool hold = false, chord = false;

        // ---- the levers' panel
        bool bendBroad = false, bendOsc2Only = false;
        int transpose = 1;                          // 0 down an octave, 1 normal, 2 up

        // ---- the menu: the voice cards
        int voices = 8;                             // 4, 6 or 8
        int spread = 1;                             // 0 off, 1 new, 2 aged
        float pan[kMaxCards] { 0.35f, 0.65f, 0.2f, 0.8f, 0.45f, 0.55f, 0.1f, 0.9f };    // 0 left ... 1 right

        // ---- set by the engine, not by the panel: AUTO's count (each press tunes the oscillators again)
        int autoTune = 0;
    };
}
