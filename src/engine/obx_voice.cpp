#include "obx_voice.h"

#include "calibration.h"
#include "control_board.h"
#include "mother_board.h"
#include "parts.h"

#include <algorithm>
#include <cmath>

namespace polaris
{
    namespace
    {
        constexpr double kPi = 3.14159265358979323846;

        // An input through R into a VCO's summer moves the pitch R's share of a volt for each of its volts: M is
        // an octave a volt (V/OCT is trimmed so)
        constexpr double kXmodOctavesPerVolt = parts::kMatched / parts::kXmodInput;
        // The FREQUENCY depth into the VCO summers through 820K (A5's M feedback); an octave a volt after it
        constexpr double kFmOctavesPerVolt = parts::kMatched / parts::kFmToVco;
        // ... and into the VCFF summer through 100K
        constexpr double kFmFilterOctavesPerVolt = parts::kMatched / parts::kFmToFilter;
        // The PULSE WIDTH depth's share of the comparator's threshold: half of it in PW1 (two M and 820K at the 1458's
        // input), 22K against INIT PW's 120K at the comparator
        constexpr double kPwShare = 1.0 / (2.0 + parts::kMatched / parts::kPwOffset);
        constexpr double kThresholdShare = (1.0 / parts::kPwInput) / (1.0 / parts::kPwInput + 1.0 / parts::kPwTrim);
        constexpr double kPwmThreshold = kPwShare * kThresholdShare;
        // The filter's inputs: A9's gain for each (100K over them)
        constexpr double kOsc1Gain = parts::kMixFeedback / parts::kMixOsc1;
        constexpr double kOsc2Full = parts::kMixFeedback / (parts::kMixOsc2Series + parts::kMixOsc2Input);
        // HALF: the 47K / 33K node pulled down through 12K
        constexpr double kOsc2Half = parts::kMixFeedback / parts::kMixOsc2Input
                                   * (1.0 / parts::kMixOsc2Series)
                                   / (1.0 / parts::kMixOsc2Series + 1.0 / parts::kMixOsc2Half + 1.0 / parts::kMixOsc2Input);
        constexpr double kNoiseGain = parts::kMixFeedback / parts::kMixNoise;
        // The filter envelope into A15: the envelope through 47K onto 1K, in units of the pair's 2 kT/q
        constexpr double kEnvAmountInput = parts::kEnvAmountShunt / (parts::kEnvAmountSeries + parts::kEnvAmountShunt) / (2.0 * parts::kThermalVolts);
        // The VCA's CA3080 behind its 100K / 220R: the volts where its tanh bends
        constexpr double kVcaOtaVolts = (parts::kVcaSeries + parts::kVcaShunt) / parts::kVcaShunt * 2.0 * parts::kThermalVolts;
        // The portamento's CA3080 behind 100K / 1K: the volts of difference where its tanh bends, and the time
        // constant the circuit gives at PC's top (the fastest)
        constexpr double kGlideVolts = (parts::kGlideSeries + parts::kGlideShunt) / parts::kGlideShunt * 2.0 * parts::kThermalVolts;
        constexpr double kGlideFastest = parts::kGlideCap * kGlideVolts * parts::kGlideBias / (cal::kDacTop - parts::kVbe);
        // The voice's output into the mother board: 6.8 uF into 1K and the two 150K legs of the PAN pot
        constexpr double kOutLoad = 1e3 + parts::kPanSeries * 0.5;
        // X-MOD's node: 10K to ground beside the 220K into the summer's virtual ground
        constexpr double kXmodLoad = parts::kXmodShunt * parts::kXmodInput / (parts::kXmodShunt + parts::kXmodInput);

        double masterTuneSemitones (double knob)
        {
            const double x = (knob - 0.5) * 2.0;
            const double zone = cal::kMasterTuneDeadZone;
            if (std::abs (x) <= zone)
                return 0.0;
            return (x - std::copysign (zone, x)) / (1.0 - zone) * cal::kMasterTuneSemitones;
        }

        double detuneSemitones (double knob)
        {
            // DETUNE's voltage about the middle of the DAC's span through 10M into the summer (M): octaves
            if (std::abs (knob - 0.5) <= cal::kDetuneDeadZone)
                return 0.0;
            return (knob - 0.5) * cal::kDacTop * parts::kMatched / parts::kDetuneInput * 12.0;
        }

        // A knob's voltage above the 2N3905's junction, through `bias` ohms: a CA3080's bias current
        double biasCurrent (double volts, double bias)
        {
            return std::fmax (0.0, volts - parts::kVbe) / bias;
        }
    }

    ObxVoice::ObxVoice (std::shared_ptr<const Settings> settings)
        : vital::Processor (kNumInputs, kNumOutputs), settings_ (std::move (settings)), copies_ (std::make_shared<int> (0))
    {
    }

    ObxVoice::ObxVoice (const ObxVoice& other)
        : vital::Processor (other), settings_ (other.settings_), copies_ (other.copies_), pair_ ((*other.copies_)++)
    {
    }

    void ObxVoice::prepare (double sampleRate)
    {
        preparedRate_ = sampleRate;
        for (auto& lane : lanes_)
        {
            lane.count = 0;
            lane.first = -1;
            lane.started = false;
        }
    }

    void ObxVoice::startCard (Card& card, int index)
    {
        card.index = index;
        // the card's own parts: the same numbers from its number every time
        circuit::Random draw (1000u + 17u * (std::uint32_t) index);
        card.unitWidth = draw.normal();
        card.unitCutoff = draw.normal();
        card.unitResonance = draw.normal();
        card.unitEnvelope[0] = draw.normal();
        card.unitEnvelope[1] = draw.normal();
        card.unitVca = draw.normal();
        card.random = circuit::Random (7000u + 31u * (std::uint32_t) index);

        // the instrument as it was left after its last AUTO: in tune but for the DAC's step
        const int spreadSetting = settings_->spread;
        const spread::Amounts& amounts = spreadSetting == 2 ? spread::kAged : spread::kNew;
        const double spreading = spreadSetting == 0 ? 0.0 : 1.0;
        for (int k = 0; k < 2; ++k)
        {
            card.drift[k].prepare (preparedRate_, (std::uint32_t) (index * 7 + 1 + 3 * k));
            card.drifted[k] = card.drift[k].value * spreading * amounts.driftCents;
            card.vco[k].reset (0.5 * (card.random.uniform() + 1.0));
        }
        card.vcf.reset();
        card.envelope[0].reset();
        card.envelope[1].reset();
        card.xmodCap.set (kXmodLoad, parts::kXmodCap, preparedRate_);
        card.vcaCap.set (parts::kVcaSeries + parts::kVcaShunt, parts::kVcaCap, preparedRate_);
        card.outCap.set (kOutLoad, parts::kOutCap, preparedRate_);
        card.xmodCap.reset();
        card.vcaCap.reset();
        card.outCap.reset();
        card.xmod = 0.0;
        tune (card, spreading * amounts.pitchCents);
    }

    void ObxVoice::tune (Card& card, double residueCents)
    {
        // AUTO: the processor counts each oscillator against the crystal and sets its FTA / FTB so that it plays in
        // tune: what has drifted is taken out; what is left is the DAC's step
        for (int k = 0; k < 2; ++k)
        {
            card.correction[k] = card.drifted[k];
            card.residue[k] = card.random.normal() * residueCents;
        }
    }

    void ObxVoice::startCards (Lane& lane, int first, int count)
    {
        lane.first = first;
        lane.count = count;
        for (int c = 0; c < count; ++c)
            startCard (lane.cards[(size_t) c], first + c);
        lane.started = false;
    }

    void ObxVoice::process (int numSamples)
    {
        if (getSampleRate() != preparedRate_)
            prepare (getSampleRate());

        const vital::poly_mask reset = getResetMask (kReset);
        for (int v = 0; v < 2; ++v)
        {
            auto& lane = lanes_[(size_t) v];
            if (reset[(size_t) (2 * v)])
            {
                // a voice taken up after it had died: its cards' filters, envelopes and capacitors are empty; the
                // oscillators ran on, the key voltage keeps the last key (the next one glides from it)
                for (int c = 0; c < lane.count; ++c)
                {
                    auto& card = lane.cards[(size_t) c];
                    card.vcf.reset();
                    card.envelope[0].reset();
                    card.envelope[1].reset();
                    card.vcaCap.reset();
                    card.outCap.reset();
                }
            }
            if (input (kActive)->at (0)[(size_t) (2 * v)] > 0.5f)
                processLane (lane, v, numSamples, left_[v].data(), right_[v].data(), gain_[v].data());
            else
            {
                std::fill (left_[v].begin(), left_[v].begin() + numSamples, 0.0f);
                std::fill (right_[v].begin(), right_[v].begin() + numSamples, 0.0f);
                std::fill (gain_[v].begin(), gain_[v].begin() + numSamples, 0.0f);
            }
        }

        vital::poly_float* audio = output (kAudio)->buffer;
        vital::poly_float* gain = output (kGain)->buffer;
        for (int i = 0; i < numSamples; ++i)
        {
            audio[i] = vital::poly_float (left_[0][(size_t) i], right_[0][(size_t) i], left_[1][(size_t) i], right_[1][(size_t) i]);
            gain[i] = vital::poly_float (gain_[0][(size_t) i], gain_[0][(size_t) i], gain_[1][(size_t) i], gain_[1][(size_t) i]);
        }
    }

    void ObxVoice::processLane (Lane& lane, int laneIndex, int numSamples, float* left, float* right, float* gain)
    {
        const Settings& s = *settings_;
        const double rate = preparedRate_;
        const size_t at = (size_t) (2 * laneIndex);

        // ---- the cards this lane runs: its own, or in UNISON all of them
        const int voices = std::clamp (s.voices, 1, kMaxCards);
        const int count = s.unison ? voices : 1;
        const int first = s.unison ? 0 : std::min (2 * pair_ + laneIndex, kMaxCards - 1);
        if (count != lane.count || first != lane.first)
            startCards (lane, first, count);
        const double target = (input (kNote)->at (0)[at] - (float) key::kLowestKey) / 12.0;
        if (! lane.started)
        {
            for (int c = 0; c < count; ++c)
                lane.cards[(size_t) c].key = target;
            lane.started = true;
        }

        // ---- the spread and AUTO
        const spread::Amounts& amounts = s.spread == 2 ? spread::kAged : spread::kNew;
        const double spreading = s.spread == 0 ? 0.0 : 1.0;
        const bool retune = s.autoTune != lane.seenAutoTune;
        lane.seenAutoTune = s.autoTune;

        // ---- what is set once a block: the knobs and the levers
        const double bend = input (kPitchWheel)->at (0)[at] * (s.bendBroad ? cal::kBendBroad : cal::kBendNarrow);
        const double lever = input (kModWheel)->at (0)[at] * cal::kVibratoSemitones / ControlBoard::kTriangleVolts;
        const double tuneSemis = masterTuneSemitones (s.masterTune);
        const double pitch1 = cal::kOsc1Lowest + 12.0 * std::clamp (std::floor ((double) s.osc1Freq * cal::kOsc1Steps), 0.0, cal::kOsc1Steps - 1.0)
                            + tuneSemis + (s.bendOsc2Only ? 0.0 : bend);
        const double pitch2 = cal::kOsc2Lowest + std::clamp (std::floor ((double) s.osc2Freq * cal::kOsc2Steps), 0.0, cal::kOsc2Steps - 1.0)
                            + detuneSemitones (s.detune) + tuneSemis + bend;
        // PULSE WIDTH: the threshold that leaves the pulse high for 50 % (left) ... 5 % (right) of the cycle
        const double duty = 0.5 - (0.5 - cal::kWidthAtRight) * s.pulseWidth;
        const double widthKnob = ObxOscillator::kSawLow + ObxOscillator::kSawSpan * duty;
        const double off = ObxOscillator::kSawHigh + 1.0;   // an oscillator switched off: PW pulled to +5 V
        const double fm1 = s.fmOsc1 ? -kFmOctavesPerVolt : 0.0, fm2 = s.fmOsc2 ? -kFmOctavesPerVolt : 0.0;
        const double fmFilter = s.fmFilter ? kFmFilterOctavesPerVolt : 0.0;
        const double pwm1 = s.pwmOsc1 ? kPwmThreshold : 0.0, pwm2 = s.pwmOsc2 ? kPwmThreshold : 0.0;
        const double osc2Gain = s.osc2Level == 1 ? kOsc2Half : kOsc2Full;
        const double cutoffBase = s.filterFreq * cal::kVcfOctaves;
        // the filter envelope's amount: A15's bias from VCFM; at its full swing so many octaves into A16
        const double envAmount = parts::kMatched * biasCurrent (cal::kDacTop * s.filterMod, parts::kEnvAmountBias);
        // RESONANCE: RES from the DAC's top down to its least, A14's bias through 10K
        const double resonance = biasCurrent (cal::kDacTop - s.resonance * (cal::kDacTop - cal::kResonanceLeast), parts::kResonanceBias);
        // PORTAMENTO: the lag's current; all the way left the key goes straight through
        const bool glides = s.portamento > 0.002f;
        const double glideTau = kGlideFastest * std::pow (cal::kGlideSlowest / kGlideFastest, (double) s.portamento);
        const double glideStep = kGlideVolts / glideTau / rate;     // volts a sample at the tanh's full swing
        const double highest = 0.3 * rate;                  // the integrators' frequency stays below a third of the rate
        const double toIntegrators = 1.0 / std::sqrt (ObxFilter::kLowPassGain);

        for (int c = 0; c < count; ++c)
        {
            auto& card = lane.cards[(size_t) c];
            const double envelopes[2] = { 1.0 + spreading * amounts.envelopeShare * card.unitEnvelope[0],
                                          1.0 + spreading * amounts.envelopeShare * card.unitEnvelope[1] };
            for (int e = 0; e < 2; ++e)
                card.envelope[e].set (Cem3310::attackSeconds (s.attack[e]) * envelopes[e], Cem3310::decaySeconds (s.decay[e]) * envelopes[e],
                                      s.sustain[e], Cem3310::decaySeconds (s.release[e]) * envelopes[e], rate);
            mother::panGains (s.pan[(size_t) card.index], card.gainLeft, card.gainRight);
            card.resonanceShare = 1.0 + spreading * amounts.resonanceShare * card.unitResonance;
            for (int k = 0; k < 2; ++k)
                card.drifted[k] = card.drift[k].advance (numSamples) * spreading * amounts.driftCents;
            if (retune)
                tune (card, spreading * amounts.pitchCents);
        }

        // ---- the gate: Vital's event for this lane, at its sample in the block
        const auto* gate = input (kTrigger)->source;
        const int gateAt = gate->trigger_mask[at] ? (int) gate->trigger_offset[at] : -1;
        const int event = gateAt >= 0 ? (int) std::lround (gate->trigger_value[at]) : 0;

        const vital::poly_float* noiseIn = input (kNoise)->source->buffer;
        const vital::poly_float* fmIn = input (kFm)->source->buffer;
        const vital::poly_float* pwmIn = input (kPwm)->source->buffer;
        const vital::poly_float* triangleIn = input (kTriangle)->source->buffer;

        for (int i = 0; i < numSamples; ++i)
        {
            if (i == gateAt)
                for (int c = 0; c < count; ++c)
                {
                    auto& card = lane.cards[(size_t) c];
                    for (auto& envelope : card.envelope)
                    {
                        if (event == vital::kVoiceOn)
                            envelope.gateOn();
                        else if (event == vital::kVoiceOff)
                            envelope.gateOff();
                        else if (event == vital::kVoiceKill)
                            envelope.kill (rate);
                    }
                }

            const double noise = noiseIn[i][0] * kNoiseGain;
            const double fm = fmIn[i][0];
            const double pwm = pwmIn[i][0];
            const double vibrato = triangleIn[i][0] * lever;
            double outLeft = 0.0, outRight = 0.0, control = 0.0;

            for (int c = 0; c < count; ++c)
            {
                auto& card = lane.cards[(size_t) c];

                // ---- the key voltage through the portamento's CA3080 onto 0.1 uF
                if (! glides)
                    card.key = target;
                else if (card.key != target)
                {
                    const double difference = target - card.key;
                    const double move = glideStep * circuit::tanh (difference / kGlideVolts);
                    card.key = std::abs (move) >= std::abs (difference) ? target : card.key + move;
                }
                const double keyNote = 12.0 * card.key + (double) key::kLowestKey;

                // ---- the two VCOs
                const double cents1 = card.residue[0] + card.drifted[0] - card.correction[0];
                const double cents2 = card.residue[1] + card.drifted[1] - card.correction[1];
                const double note1 = keyNote + pitch1 + vibrato + 0.01 * cents1
                                   + 12.0 * (fm1 * fm + kXmodOctavesPerVolt * (s.xmod ? card.xmod : 0.0));
                const double note2 = keyNote + pitch2 + vibrato + 0.01 * cents2 + 12.0 * fm2 * fm;
                const double increment1 = std::min (0.45, 440.0 * circuit::exp2 ((note1 - 69.0) / 12.0) / rate);
                const double increment2 = std::min (0.45, 440.0 * circuit::exp2 ((note2 - 69.0) / 12.0) / rate);
                const double widthSpread = spreading * amounts.widthShare * card.unitWidth * ObxOscillator::kSawSpan;
                const double threshold1 = s.osc1On ? widthKnob + widthSpread + pwm1 * pwm : off;
                const double threshold2 = s.osc2Level > 0 ? widthKnob + widthSpread + pwm2 * pwm : off;
                double saw1, pulse1, ramp1, saw2, pulse2, ramp2;
                card.vco[0].process (increment1, threshold1, nullptr, saw1, pulse1, ramp1);
                card.vco[1].process (increment2, threshold2, s.sync ? &card.vco[0].sync() : nullptr, saw2, pulse2, ramp2);
                // X-MOD: OSC 2's ramp through 0.1 uF onto 10K and 220K (the FET passes it when X-MOD is on)
                card.xmod = card.xmodCap (ramp2);

                // ---- the 4053s and the filter's input summer
                const double wave1 = (s.osc1On && s.osc1Wave == 0) ? saw1 : pulse1;
                const double wave2 = (s.osc2Level > 0 && s.osc2Wave == 0) ? saw2 : pulse2;
                const double in = kOsc1Gain * wave1 + osc2Gain * wave2 + noise;

                // ---- the VCF: VCFF (the knob and the FREQUENCY depth), KBD, the filter envelope through A15; the
                // cutoff's voltage is taken every fourth sample (a quarter of the voices' rate is still far above
                // anything the envelope or the LFO does)
                const double filterEnvelope = card.envelope[0].next() * cal::kEnvelopePeak;
                if ((i & 3) == 0)
                {
                    const double amount = envAmount * circuit::tanh (filterEnvelope * kEnvAmountInput);
                    const double octaves = cutoffBase + fmFilter * fm + (s.kbd ? card.key : 0.0) + amount
                                         + spreading * amounts.cutoffOctaves * card.unitCutoff;
                    const double natural = cal::kVcfLowestHertz * circuit::exp2 (octaves);
                    const double integrators = std::clamp (natural * toIntegrators, 2.0, highest);
                    card.cutoff = circuit::tan (kPi * integrators / rate);
                }
                card.vcf.process (in, card.cutoff, resonance * card.resonanceShare);

                // ---- the VCA: the loudness envelope through the 2N3905 and 22K sets the CA3080's current (nothing
                // below a junction's voltage); A17 turns it into volts
                const double loudness = card.envelope[1].next() * cal::kEnvelopePeak;
                const double current = biasCurrent (loudness, parts::kVcaBias) * (1.0 + spreading * amounts.vcaShare * card.unitVca);
                const double vcaIn = card.vcaCap (card.vcf.lowPass());
                const double out = card.outCap (parts::kVcaFeedback * current * circuit::tanh (vcaIn / kVcaOtaVolts));

                outLeft += out * card.gainLeft;
                outRight += out * card.gainRight;
                control = std::max (control, current * parts::kVcaFeedback);
            }
            left[i] = (float) outLeft;
            right[i] = (float) outRight;
            gain[i] = (float) control;
        }
    }
}
