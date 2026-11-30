// Polaris: the VCF of the voice card (page 20), the SEM's state-variable filter in the polyphonic instrument's form:
//   - A9, a summing amp (100K in its feedback), takes OSC 1 (82K), OSC 2 (47K + 33K, or HALF), NOISE (100K), the
//     low-pass back through 68K and the damping current; its output is the high-pass;
//   - two CA3080s (A10, A12), 330 pF on each output, are the two integrators; each is fed through 100K over 220R so
//     that its input pair sees a 455th of the signal, and the pair is a tanh: an integrator takes in
//     Vs * tanh(v / Vs), Vs = 455.5 * 2 kT/q = 23.6 V. The first integrator's output is the band-pass, the second's
//     the low-pass - the only output the instrument takes;
//   - the damping: the band-pass through 100K / 220R into A14, a CA3080 whose bias RESONANCE sets: its current,
//     Iabc * tanh(bp / Vs), goes through 68K and 0.1 uF into A9. Beside it the limiter: the band-pass through 47K onto
//     10K, two diodes back to back and 100K, so a loud band-pass opens the diodes and damps itself. With RESONANCE
//     all the way right A14 still has some current: the filter rings long but does not sing by itself.
//   A9 runs out of room at about 13.5 V.
//
// The linear skeleton is the state-variable filter of Vital (Matt Tytel), zero-delay and trapezoidal: each
// integrator is "state + g * input", g = tan(pi fi / fs), fi the integrators' own frequency. The low-pass's 68K makes
// the filter's natural frequency sqrt(100K / 68K) times fi. The integrators' tanh, A14's tanh, the diodes and A9's
// rails make the loop nonlinear, so every sample solves it for the band-pass by Newton's method (two steps, from
// where the linear loop would put it; the second step's values are carried to its end to the first order).
#pragma once

#include "calibration.h"
#include "circuit.h"
#include "parts.h"

namespace polaris
{
    class ObxFilter
    {
    public:
        // The low-pass's share of A9's input: 100K / 68K
        static constexpr double kLowPassGain = parts::kMixFeedback / parts::kMixLowPass;
        // The CA3080's input pair behind its divider: the volts at which its tanh bends, 455.5 * 2 kT/q
        static constexpr double kOtaVolts = (parts::kOtaSeries + parts::kOtaShunt) / parts::kOtaShunt * 2.0 * parts::kThermalVolts;

        void reset()
        {
            s1_ = s2_ = 0.0;
            lp_ = bp_ = 0.0;
        }

        // The natural frequency for the integrators' frequency, and back
        static double naturalOf (double integrators)    { return integrators * kNaturalRatio; }
        static double integratorsOf (double natural)    { return natural / kNaturalRatio; }

        // One sample. `in`: the inputs' share of A9's output, volts (OSC 1 * 100K / 82K + ...); `g`: tan(pi fi / fs);
        // `resonance`: A14's bias current, amps.
        void process (double in, double g, double resonance)
        {
            const double input = -in;
            const double k = kLowPassGain;
            // A14's current for a volt of band-pass, as volts of A9's output, at small signals
            const double linearDamping = parts::kMixFeedback * resonance / kOtaVolts;
            // the band-pass where the linear loop would put it
            double bp = (s1_ + g * (input - k * s2_)) / (1.0 + g * linearDamping + k * g * g);

            for (int step = 0; step < kSteps; ++step)
            {
                // the low-pass the band-pass gives, A9's output, and how each moves with the band-pass
                const double tb = circuit::tanh (bp / kOtaVolts);
                const double lp = s2_ + g * kOtaVolts * tb;
                const double dLp = g * (1.0 - tb * tb);
                double dDamp = 0.0;
                const double damp = dampingVolts (bp, resonance, dDamp);
                const double x = input - k * lp - damp;
                const double tx = circuit::tanh (x / cal::kOpAmpSwing);
                const double hp = cal::kOpAmpSwing * tx;
                const double dHp = (1.0 - tx * tx) * (-k * dLp - dDamp);
                const double th = circuit::tanh (hp / kOtaVolts);
                const double error = s1_ + g * kOtaVolts * th - bp;
                const double slope = g * (1.0 - th * th) * dHp - 1.0;
                const double move = -error / slope;
                bp += move;
                if (step == kSteps - 1)
                {
                    // the loop solved: the last step's values carried to where it moved the band-pass (to the first
                    // order: what is left is the square of an already small step), and the integrators' new states
                    const double v2 = g * kOtaVolts * (tb + (1.0 - tb * tb) * move / kOtaVolts);
                    const double v1 = g * kOtaVolts * (th + (1.0 - th * th) * dHp * move / kOtaVolts);
                    const double lpNow = s2_ + v2;
                    s1_ = bp + v1;
                    s2_ = lpNow + v2;
                    bp_ = bp;
                    lp_ = lpNow;
                }
            }
        }

        double lowPass() const                      { return lp_; }
        double bandPass() const                     { return bp_; }

    private:
        static constexpr int kSteps = 2;
        static inline const double kNaturalRatio = std::sqrt (kLowPassGain);

        // The damping's share of A9's input, in volts of A9's output, for a band-pass of `bp`: A14's current and the
        // diodes' path, which passes only once the divided band-pass is past the diodes' knee. `slope` is its rate
        // of change with the band-pass.
        static double dampingVolts (double bp, double resonance, double& slope)
        {
            constexpr double divide = parts::kLimitShunt / (parts::kLimitShunt + parts::kLimitSeries);
            constexpr double source = parts::kLimitShunt * parts::kLimitSeries / (parts::kLimitShunt + parts::kLimitSeries);
            constexpr double gain = parts::kMixFeedback / (source + parts::kLimitInput);
            const double ta = circuit::tanh (bp / kOtaVolts);
            const double ota = parts::kMixFeedback * resonance * ta;
            const double v = divide * bp;
            const double t = circuit::tanh (v / cal::kDiodeKnee);
            slope = parts::kMixFeedback * resonance * (1.0 - ta * ta) / kOtaVolts + gain * divide * t * t;
            return ota + gain * (v - cal::kDiodeKnee * t);
        }

        double s1_ = 0.0, s2_ = 0.0, lp_ = 0.0, bp_ = 0.0;
    };
}
