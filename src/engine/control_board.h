// Polaris: what the control board (pages 17, 18) gives every voice card at once: one LFO, one noise, one S/H, and
// the two depths of the MODULATION section.
//   - The LFO: an integrator running between the thresholds of a Schmitt trigger (10K / 47K of a 324's swing: a
//     triangle of +-2.87 V), its rate from an exponential converter; the Schmitt trigger's output through a diode and
//     10K / 47K is the square (0 ... 10.6 V, high while the triangle falls). The panel's SINE is the triangle: the
//     depth's CA3080 rounds it.
//   - The noise: one MM5837 for the whole instrument, through 0.1 uF and 47K onto 27K; OFF, HALF (another 100K) or
//     FULL through a 4051 and a 1458 (100K / 47K) to every voice card's NOISE input.
//   - The S/H: the noise through a 1458 (68K / 100K with 0.001 uF: 2.3 kHz), sampled into 0.1 uF at the square's
//     rising edge.
//   - The depths: the chosen wave through 100K onto 3.3K into a CA3080 (A12 FREQUENCY, A6 PULSE WIDTH) whose bias is
//     the DEPTH voltage through 22K into a 2N3905's emitter; 22K of load: the depth's volts are the bias' volts above
//     a junction times the tanh of the pair. The VCO summers take them through 820K, the VCFF summer through 100K,
//     PW1 / PW2 half of them (the 1458 followers' two M inputs).
// A Vital processor of the voice handler's global part, computed sample by sample at the voices' rate.
#pragma once

#include "calibration.h"
#include "circuit.h"
#include "parts.h"
#include "settings.h"
#include "vital/processor.h"

#include <memory>

namespace polaris
{
    class ControlBoard : public vital::Processor
    {
    public:
        enum Outputs
        {
            kNoise,             // the NOISE line to the voice cards, volts
            kFm,                // the FREQUENCY depth's volts (before the destination switches)
            kPwm,               // the PULSE WIDTH depth's volts
            kTriangle,          // the LFO's triangle, volts (the MODULATION lever's vibrato)
            kNumOutputs
        };

        // The triangle's height: the Schmitt trigger's thresholds
        static constexpr double kTriangleVolts = cal::kOpAmpSwing * parts::kLfoHysteresisIn / parts::kLfoHysteresisBack;

        explicit ControlBoard (std::shared_ptr<const Settings> settings);

        vital::Processor* clone() const override        { return new ControlBoard (*this); }
        void process (int numSamples) override;

        // When nothing sounds the engine does not run: the LFO only moves on, as the instrument's does
        void advance (double seconds);

        static double rateHertz (double knob);

    private:
        std::shared_ptr<const Settings> settings_;
        circuit::Random random_ { 5837 };
        circuit::Coupling noiseCap_;
        double preparedRate_ = 0.0, phase_ = 0.0, held_ = 0.0;
        double fmVolts_ = 0.0, pwmVolts_ = 0.0, noiseGain_ = 0.0;
    };
}
