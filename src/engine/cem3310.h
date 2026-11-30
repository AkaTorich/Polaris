// Polaris: one CEM3310, the envelope chip of the voice card (A18 for the filter, A19 for the loudness; 0.047 uF
// each). The gate starts the attack wherever the envelope is: an RC charge towards a level past the peak
// (cal::kAttackAsymptote), cut off at the peak; then the decay, an RC discharge towards SUSTAIN's level; letting the
// key go starts the release, an RC discharge towards zero. The chip's controls are exponential, so the knobs' times
// are too (calibration.h). Values 0 ... 1 of the peak (cal::kEnvelopePeak, 5 V).
#pragma once

#include "calibration.h"

#include <cmath>

namespace polaris
{
    class Cem3310
    {
    public:
        enum Stage { kIdle, kAttack, kDecay, kRelease };

        // The knobs' times in seconds, as calibration.h has them
        static double attackSeconds (double knob)
        {
            return cal::kAttackShortest * std::pow (cal::kAttackLongest / cal::kAttackShortest, knob);
        }
        static double decaySeconds (double knob)
        {
            return cal::kDecayShortest * std::pow (cal::kDecayLongest / cal::kDecayShortest, knob);
        }

        // The settings, once a block: times in seconds (decay and release: to fall 95 %), sustain 0 ... 1
        void set (double attack, double decay, double sustain, double release, double sampleRate)
        {
            // the attack's time constant: from 0 to the peak along a charge towards the asymptote
            const double attackTau = attack / std::log (cal::kAttackAsymptote / (cal::kAttackAsymptote - 1.0));
            attackStep_ = 1.0 - std::exp (-1.0 / (attackTau * sampleRate));
            decayStep_ = 1.0 - std::exp (-3.0 / (decay * sampleRate));
            releaseStep_ = 1.0 - std::exp (-3.0 / (release * sampleRate));
            sustain_ = sustain;
        }

        void gateOn()                               { stage_ = kAttack; }
        void gateOff()                              { if (stage_ != kIdle) stage_ = kRelease; }
        // A voice taken away at once (Vital's kill): a fast release
        void kill (double sampleRate)               { stage_ = kRelease; releaseStep_ = 1.0 - std::exp (-1.0 / (0.004 * sampleRate)); }
        void reset()                                { value_ = 0.0; stage_ = kIdle; }

        Stage stage() const                         { return stage_; }
        double value() const                        { return value_; }

        double next()
        {
            switch (stage_)
            {
                case kAttack:
                    value_ += (cal::kAttackAsymptote - value_) * attackStep_;
                    if (value_ >= 1.0)
                    {
                        value_ = 1.0;
                        stage_ = kDecay;
                    }
                    break;
                case kDecay:
                    value_ += (sustain_ - value_) * decayStep_;
                    break;
                case kRelease:
                    value_ -= value_ * releaseStep_;
                    if (value_ < 1.0e-6)
                    {
                        value_ = 0.0;
                        stage_ = kIdle;
                    }
                    break;
                case kIdle:
                default:
                    break;
            }
            return value_;
        }

    private:
        Stage stage_ = kIdle;
        double value_ = 0.0, attackStep_ = 1.0, decayStep_ = 1.0, releaseStep_ = 1.0, sustain_ = 1.0;
    };
}
