// Polaris: one VCO of the voice card (page 20). The exponential converter's current empties the 1000 pF capacitor
// that hangs from +15 V, so the ramp falls; a JFET and a PNP buffer it; when the buffered ramp has fallen to the
// comparator's threshold, the discharge PNP fills the capacitor again at once. The comparator (18.2K, 16.2K, 28.7K)
// fires at 7.8 V and lets go at 16.8 V: the ramp spans 9 V. Through 44.2K onto 47K and 68.1K to -15 V it becomes the
// sawtooth, 3.5 V from end to end. The pulse is a TL081 comparing that sawtooth with the pulse-width voltage, its
// +-13.5 V cut down by 22K / 3.3K to +-1.76 V: as tall as the sawtooth, about zero. The 4053 passes one of the two.
// OSC 1's reset pulses the reset of OSC 2 when SYNC is on; OSC 2's buffered ramp is what X-MOD sends to OSC 1.
//
// The waves' steps are rounded over two samples (polyBLEP), so high notes stay clean; the voices also run above the
// output's rate. A reset forced by the master oscillator is rounded the same way, wherever in a sample it falls.
#pragma once

#include "calibration.h"
#include "parts.h"

#include <algorithm>
#include <cmath>

namespace polaris
{
    class ObxOscillator
    {
    public:
        // The ramp's ends: where the comparator fires (its output high) and where it lets go (its output low)
        static constexpr double kRampLow = parts::kCompInput * (parts::kRail / parts::kCompPull - cal::kComparatorHigh / parts::kCompFeedback);
        static constexpr double kRampHigh = parts::kCompInput * (parts::kRail / parts::kCompPull - cal::kComparatorLow / parts::kCompFeedback);
        // The sawtooth's network: S = a * ramp + b
        static constexpr double kSawConductance = 1.0 / parts::kSawSeries + 1.0 / parts::kSawGround + 1.0 / parts::kSawOffset;
        static constexpr double kSawA = (1.0 / parts::kSawSeries) / kSawConductance;
        static constexpr double kSawB = (-parts::kRail / parts::kSawOffset) / kSawConductance;
        static constexpr double kSawHigh = kSawA * kRampHigh + kSawB, kSawLow = kSawA * kRampLow + kSawB;
        static constexpr double kSawSpan = kSawHigh - kSawLow, kSawCentre = 0.5 * (kSawHigh + kSawLow);
        // The pulse after 22K / 3.3K
        static constexpr double kPulseVolts = cal::kOpAmpSwing * parts::kPulseShunt / (parts::kPulseSeries + parts::kPulseShunt);

        // What a master oscillator tells the oscillator it syncs: its reset falls `toReset` samples after this
        // sample (0 ... 1], or fell `sinceReset` samples before it [0 ... 1)
        struct Sync
        {
            bool ahead = false, behind = false;
            double toReset = 0.0, sinceReset = 0.0;
        };

        void reset (double phase = 0.0)
        {
            phase_ = phase - std::floor (phase);
            pendingSaw_ = pendingPulse_ = 0.0;
            wrappedLastStep_ = false;
            sinceLastWrap_ = 0.0;
            sync_ = {};
        }

        const Sync& sync() const                    { return sync_; }

        // One sample. `increment`: cycles a sample; `threshold`: volts at the pulse comparator's + input; `master`:
        // null when the oscillator runs free. Gives the sawtooth and the pulse as they leave for the 4053 and the
        // buffered ramp (the X-MOD source), volts.
        void process (double increment, double threshold, const Sync* master, double& saw, double& pulse, double& ramp)
        {
            // the pulse is high while the sawtooth (falling through the cycle) is under the threshold: from `rise`
            // of the cycle to its end
            const double rise = (kSawHigh - threshold) / kSawSpan;
            const bool pulses = rise > 0.0 && rise < 1.0;
            const double high = rise <= 0.0 ? kPulseVolts : -kPulseVolts;     // the level that holds when it does not pulse

            ramp = kRampHigh - (kRampHigh - kRampLow) * phase_;
            saw = kSawHigh - kSawSpan * phase_;
            pulse = pulses ? (phase_ >= rise ? kPulseVolts : -kPulseVolts) : high;

            if (increment > 1.0e-9 && increment < 0.5)
            {
                const bool ahead = master != nullptr && master->ahead;
                const bool behind = master != nullptr && master->behind;

                // the cycle's own start (the reset): the sawtooth jumps up by its span, the pulse falls. Next to a
                // reset forced by the master the start is the master's, rounded below.
                const double atStart = samplesFrom (phase_, 0.0, increment);
                if (atStart < 2.0 && (atStart < 0.0 ? ! ahead : ! behind))
                {
                    saw += kSawSpan * blep (atStart);
                    if (pulses)
                        pulse -= 2.0 * kPulseVolts * blep (atStart);
                }
                // the pulse's rise
                if (pulses)
                {
                    const double atRise = samplesFrom (phase_, rise, increment);
                    if (atRise < 2.0)
                        pulse += 2.0 * kPulseVolts * blep (atRise);
                }
                // a reset by the master: both waves jump from where they were to their start
                if (ahead)
                {
                    const double atReset = wrap (phase_ + increment * master->toReset);
                    pendingSaw_ = kSawSpan * atReset;
                    pendingPulse_ = pulses && atReset >= rise ? -2.0 * kPulseVolts : 0.0;
                    const double t = -master->toReset;
                    saw += pendingSaw_ * blep (t);
                    pulse += pendingPulse_ * blep (t);
                }
                else if (behind)
                {
                    const double t = master->sinceReset;
                    saw += pendingSaw_ * blep (t);
                    pulse += pendingPulse_ * blep (t);
                    pendingSaw_ = pendingPulse_ = 0.0;
                }
            }
            advance (increment, master);
        }

    private:
        static double wrap (double phase)           { return phase - std::floor (phase); }

        // The rounding of a step of height 1 at time 0; t in samples, -1 ... 1 (negative: the step is still ahead)
        static double blep (double t)
        {
            if (t < 0.0)
                return 0.5 * (t + 1.0) * (t + 1.0);
            return -0.5 * (1.0 - t) * (1.0 - t);
        }

        // How many samples the point `at` of the cycle lies from this sample (-1 ... 1), or 2 when further
        static double samplesFrom (double phase, double at, double increment)
        {
            double distance = phase - at;
            if (distance >= 0.5)
                distance -= 1.0;
            else if (distance < -0.5)
                distance += 1.0;
            const double t = distance / increment;
            return (t > -1.0 && t < 1.0) ? t : 2.0;
        }

        void advance (double increment, const Sync* master)
        {
            // the sync signal for the sample just made: a wrap in the step before it lies behind it, a wrap in the
            // step now being made lies ahead of it
            sync_.behind = wrappedLastStep_;
            sync_.sinceReset = sinceLastWrap_;
            sync_.ahead = false;
            wrappedLastStep_ = false;

            if (master != nullptr && master->ahead)
            {
                // the master resets inside this step: the cycle starts again for the rest of it
                phase_ = wrap (increment * (1.0 - master->toReset));
                return;
            }
            const double next = phase_ + increment;
            if (increment > 0.0 && next >= 1.0)
            {
                sync_.ahead = true;
                sync_.toReset = std::clamp ((1.0 - phase_) / increment, 1.0e-9, 1.0);
                wrappedLastStep_ = true;
                sinceLastWrap_ = 1.0 - sync_.toReset;
            }
            phase_ = wrap (next);
        }

        double phase_ = 0.0, pendingSaw_ = 0.0, pendingPulse_ = 0.0, sinceLastWrap_ = 0.0;
        bool wrappedLastStep_ = false;
        Sync sync_;
    };
}
