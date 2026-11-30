// Polaris: the voice card (page 20) as a Vital voice processor. Vital's voice handler gives it the key and the gate;
// the control board (control_board.h) its LFO, noise and depths, sample by sample. Inside are the card's own
// circuits, computed sample by sample: the key voltage's portamento lag (the control board's, one a voice), the two
// VCOs (obx_oscillator.h) with SYNC and X-MOD, the filter's input summer, the VCF (obx_filter.h), the two CEM3310
// envelopes (cem3310.h) with the filter envelope's CA3080, the VCA and the output's coupling; then the card's PAN on
// the mother board (mother_board.h).
// Vital computes two voices at once in one processor (the four lanes of its numbers: left and right of voice one,
// left and right of voice two). Each lane runs one card, or, in UNISON, every card of the instrument on its one key.
// A card is a card of the instrument: number 0 ... 7, with its own spread of parts (drawn from its number, the same
// every time) and its own PAN.
#pragma once

#include "cem3310.h"
#include "circuit.h"
#include "obx_filter.h"
#include "obx_oscillator.h"
#include "settings.h"
#include "vital/processor.h"

#include <array>
#include <memory>

namespace polaris
{
    class ObxVoice : public vital::Processor
    {
    public:
        enum Inputs
        {
            kNote,              // the key, in semitones (MIDI numbers)
            kTrigger,           // the gate: Vital's voice events
            kPitchWheel,        // -1 ... 1: the pitch lever
            kModWheel,          // 0 ... 1: the MODULATION lever
            kNoise, kFm, kPwm, kTriangle,   // from the control board
            kActive,            // 1 for a voice that sounds
            kReset,             // a voice taken up again after it had died
            kNumInputs
        };
        enum Outputs
        {
            kAudio,             // the card's share of the LEFT and RIGHT buses, volts
            kGain,              // the VCA's control: the voice handler lets a released voice go once it is 0
            kNumOutputs
        };

        explicit ObxVoice (std::shared_ptr<const Settings> settings);
        // A copy is one more pair of voices: it takes the next two cards
        ObxVoice (const ObxVoice& other);

        vital::Processor* clone() const override        { return new ObxVoice (*this); }
        void process (int numSamples) override;

    private:
        struct Card
        {
            int index = 0;
            ObxOscillator vco[2];
            ObxFilter vcf;
            Cem3310 envelope[2];                // [0] the filter's (A18), [1] the loudness' (A19)
            circuit::Coupling xmodCap, vcaCap, outCap;
            circuit::Drift drift[2];
            circuit::Random random { 1 };
            double key = 0.0;                   // KEYCV after the portamento's lag: volts, 1 an octave, 0 at the lowest key
            double xmod = 0.0;                  // OSC 2's ramp after X-MOD's coupling, the sample before's
            double drifted[2] {}, correction[2] {}, residue[2] {};  // cents
            // the card's own parts, in units of the spread's standard deviation, drawn once from its number
            double unitWidth = 0.0, unitCutoff = 0.0, unitResonance = 0.0, unitEnvelope[2] {}, unitVca = 0.0;
            double gainLeft = 0.0, gainRight = 0.0, resonanceShare = 1.0;
            double cutoff = 0.01;                   // the filter's coefficient, tan (pi fi / fs), taken every fourth sample
        };

        struct Lane
        {
            std::array<Card, kMaxCards> cards;
            int count = 0, first = -1;          // the cards it runs: `count` from number `first`
            bool started = false;
            int seenAutoTune = 0;
        };

        void prepare (double sampleRate);
        void startCards (Lane& lane, int first, int count);
        void startCard (Card& card, int index);
        static void tune (Card& card, double residueCents);
        void processLane (Lane& lane, int laneIndex, int numSamples, float* left, float* right, float* gain);

        std::shared_ptr<const Settings> settings_;
        std::shared_ptr<int> copies_;           // how many pairs exist: the next copy's number
        int pair_ = 0;
        std::array<Lane, 2> lanes_;
        double preparedRate_ = 0.0;
        std::array<float, vital::kMaxBufferSize * vital::kMaxOversample> left_[2], right_[2], gain_[2];
    };
}
