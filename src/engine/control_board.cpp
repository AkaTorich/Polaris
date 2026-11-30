#include "control_board.h"

#include <cmath>

namespace polaris
{
    namespace
    {
        // the chosen wave at the depth CA3080's input pair, in units of its 2 kT/q
        constexpr double kDepthInput = parts::kDepthShunt / (parts::kDepthSeries + parts::kDepthShunt) / (2.0 * parts::kThermalVolts);
        // the NOISE line for a volt of the MM5837: its 47K onto 27K (seen through 47K || 27K), then FULL straight or
        // HALF through another 100K, into the 1458 (100K over 47K)
        constexpr double kNoiseDivide = parts::kNoiseShunt / (parts::kNoiseSeries + parts::kNoiseShunt);
        constexpr double kNoiseSource = parts::kNoiseShunt * parts::kNoiseSeries / (parts::kNoiseSeries + parts::kNoiseShunt);
        constexpr double kNoiseFull = kNoiseDivide * parts::kNoiseAmpBack / (kNoiseSource + parts::kNoiseAmpIn);
        constexpr double kNoiseHalf = kNoiseDivide * parts::kNoiseAmpBack / (kNoiseSource + parts::kNoiseHalf + parts::kNoiseAmpIn);
        // what loads the MM5837's 0.1 uF: the S/H's 100K beside the 47K / 27K
        constexpr double kNoiseLoad = parts::kHoldIn * (parts::kNoiseSeries + parts::kNoiseShunt)
                                    / (parts::kHoldIn + parts::kNoiseSeries + parts::kNoiseShunt);

        // A DEPTH knob's bias: its voltage (the DAC's span) above the 2N3905's junction; with 22K in and 22K of load
        // these are the volts the depth gives at the full swing of its tanh
        double depthVolts (double knob)
        {
            return std::fmax (0.0, cal::kDacTop * knob - parts::kVbe);
        }
    }

    ControlBoard::ControlBoard (std::shared_ptr<const Settings> settings)
        : vital::Processor (0, kNumOutputs), settings_ (std::move (settings))
    {
    }

    double ControlBoard::rateHertz (double knob)
    {
        return cal::kLfoSlowest * std::pow (cal::kLfoFastest / cal::kLfoSlowest, knob);
    }

    void ControlBoard::advance (double seconds)
    {
        phase_ += seconds * rateHertz (settings_->lfoRate);
        phase_ -= std::floor (phase_);
    }

    void ControlBoard::process (int numSamples)
    {
        const double rate = getSampleRate();
        if (rate != preparedRate_)
        {
            preparedRate_ = rate;
            noiseCap_.set (kNoiseLoad, 0.1e-6, rate);
            noiseCap_.reset();
        }
        const Settings& s = *settings_;
        const double increment = rateHertz (s.lfoRate) / rate;
        const double noiseTo = s.noiseLevel == 2 ? kNoiseFull : (s.noiseLevel == 1 ? kNoiseHalf : 0.0);
        const double fmTo = depthVolts (s.fmDepth), pwmTo = depthVolts (s.pwmDepth);
        const double fmFrom = fmVolts_, pwmFrom = pwmVolts_, noiseFrom = noiseGain_;
        const int wave = s.lfoWave;

        vital::poly_float* noise = output (kNoise)->buffer;
        vital::poly_float* fm = output (kFm)->buffer;
        vital::poly_float* pwm = output (kPwm)->buffer;
        vital::poly_float* triangle = output (kTriangle)->buffer;
        const double step = 1.0 / (double) numSamples;
        for (int i = 0; i < numSamples; ++i)
        {
            const double t = (double) (i + 1) * step;

            // the LFO: the triangle rises through the first half of the cycle and falls through the second, the
            // square is high while it falls; the S/H takes a value of the noise as the square rises
            const double before = phase_;
            phase_ += increment;
            if (phase_ >= 1.0)
                phase_ -= 1.0;
            if (before < 0.5 && phase_ >= 0.5)
                held_ = random_.normal() * cal::kHoldRms;
            const double tri = kTriangleVolts * (phase_ < 0.5 ? 4.0 * phase_ - 1.0 : 3.0 - 4.0 * phase_);
            const double chosen = wave == 0 ? tri : (wave == 1 ? (phase_ >= 0.5 ? cal::kLfoSquareVolts : 0.0) : held_);
            const double pair = circuit::tanh (chosen * kDepthInput);

            // the MM5837 through its 0.1 uF
            const double white = noiseCap_ (random_.normal() * cal::kNoiseRms);

            noise[i] = (float) (white * (noiseFrom + (noiseTo - noiseFrom) * t));
            fm[i] = (float) ((fmFrom + (fmTo - fmFrom) * t) * pair);
            pwm[i] = (float) ((pwmFrom + (pwmTo - pwmFrom) * t) * pair);
            triangle[i] = (float) tri;
        }
        fmVolts_ = fmTo;
        pwmVolts_ = pwmTo;
        noiseGain_ = noiseTo;
    }
}
