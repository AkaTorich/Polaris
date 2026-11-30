// Polaris: the engine the plugin talks to. Vital's way: the voice handler (voice_handler.h) runs at a multiple of
// the host's rate and Vital's decimator brings its output down; keys, wheels and the pedal go to the handler at
// their sample in the block. Here as well is what the instrument's processor does with the keys before the cards
// get them: TRANSPOSE, HOLD, CHORD (a chord kept and played from one key) and AUTO (the oscillators tuned again,
// the output off meanwhile); and the mother board's buses with the output VCAs (VOLUME). When nothing sounds nothing
// is computed (the LFO only moves on), so a silent track costs nothing.
#pragma once

#include "settings.h"

#include <array>
#include <memory>

namespace vital
{
    class Decimator;
}

namespace polaris
{
    class PolarisVoiceHandler;

    class Engine
    {
    public:
        // the most host samples render() takes at once (Vital's block)
        static constexpr int kMaxBlock = 128;

        Engine();
        ~Engine();

        // oversample 0: as calibration.h says (line::kVoiceRate); a power of two for the checks or Precision High
        void prepare (double sampleRate, int oversample = 0);
        int oversample() const                          { return oversample_; }
        static int oversampleFor (double sampleRate, bool high);

        // Once a block: the panel and the menu (a change of the number of voices fits the cards anew)
        void setSettings (const Settings& settings);
        const Settings& settings() const                { return *settings_; }

        // `sample`: the host sample in the coming render() block
        void noteOn (int note, float velocity, int sample);
        void noteOff (int note, int sample);
        void allNotesOff (int sample);
        void pitchWheel (float value);                  // -1 ... 1
        void modWheel (float value);                    // 0 ... 1
        void sustain (bool down, int sample);
        // AUTO: every oscillator tuned again; the output is off while it runs
        void autoTune();
        bool tuning() const                             { return muteSamples_ > 0; }

        // `numSamples` (up to kMaxBlock) samples of the LEFT and RIGHT outputs
        void render (float* left, float* right, int numSamples);

        bool silent() const                             { return quietBlocks_ >= kQuietBlocks; }
        int activeVoices() const;

    private:
        static constexpr int kQuietBlocks = 4;          // the decimator's tail has run out by then
        static constexpr int kMaxChord = 16;

        void build (int voices);
        void applySustain();
        void keepChord (int sample);
        void releaseSent (int sample);

        std::shared_ptr<Settings> settings_;
        std::unique_ptr<PolarisVoiceHandler> handler_;
        std::unique_ptr<vital::Decimator> decimator_;
        double sampleRate_ = 48000.0, gain_ = 0.0;
        int oversample_ = 2, quietBlocks_ = kQuietBlocks, autoTune_ = 0, muteSamples_ = 0;

        // the keys: what each key held sounds (a transposed note, or a chord), the chord kept
        bool pedal_ = false, holding_ = false, chording_ = false;
        std::array<std::array<int, kMaxChord>, 128> sent_ {};
        std::array<int, 128> sentCount_ {};
        std::array<bool, 128> sustained_ {};           // notes HOLD or the pedal keeps after their key went up
        std::array<int, kMaxChord> chord_ {};
        int chordCount_ = 0;
    };
}
