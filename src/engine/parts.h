// Polaris: the part values of the instrument's boards, as its service manual of 1979 draws them
// (docs/sources/obx/OB-X_Service_Manual_1979-09.pdf: page 20 the voice card, 17 and 18 the control board, 19 the
// mother board). The sheets give no part numbers, so a value is named by what it does and where it stands: the IC it
// belongs to (A1 ... A19 of the voice card) and the signal it carries. "M" on the sheets is a matched 100K, 1 %.
// Ohms, farads, volts. What the sheets do not settle is in calibration.h, not here.
#pragma once

namespace polaris::parts
{
    // ---- the supply: +-15 V, the oscillators' buffers on +19 V
    constexpr double kRail = 15.0;
    constexpr double kMatched = 100e3;                  // "M"

    // ---- a VCO of the voice card (OSC 1: A1, A3, A4, A6, A7; OSC 2: A2, A3, A5, A8, A7 - the same values)
    // The exponential converter's summer (a 741): KEYCV and VCOnF through M, the auto-tune's FTA / FTB through 1.5M,
    // INIT FREQ (T4 / T1, 100K across +-15 V) through 4.7M, -15 V through 715K; M and V/OCT (T8 / T7, 10K) in its
    // feedback. Its output through 57.6K onto 1K (a tempco) into the 3086's pair, 10 uA of reference current
    // (+15 V halved by 18.2K / 18.2K, through 750K), 511K of HF TRACK back into the summer.
    constexpr double kVcoFineTune = 1.5e6;
    constexpr double kExpoTop = 57.6e3, kExpoBottom = 1e3;
    constexpr double kTimingCap = 1000e-12;             // polystyrene, from +15 V to the ramp
    // The reset comparator (two NPN, a PNP into the discharge PNP): the buffered ramp through 18.2K to its input
    // node, 16.2K from there to -15 V, 28.7K back from the comparator's output (its hysteresis)
    constexpr double kCompInput = 18.2e3, kCompPull = 16.2e3, kCompFeedback = 28.7e3;
    // The sawtooth out: the buffered ramp through 44.2K onto 47K to ground and 68.1K to -15 V
    constexpr double kSawSeries = 44.2e3, kSawGround = 47e3, kSawOffset = 68.1e3;
    // The pulse: a TL081 compares the sawtooth with the pulse-width voltage (PW1 / PW2 through 22K, INIT PW - T6 /
    // T3, 10K under 4.7K from +15 V - through 120K); its output through 22K onto 3.3K
    constexpr double kPwInput = 22e3, kPwTrim = 120e3;
    constexpr double kPulseSeries = 22e3, kPulseShunt = 3.3e3;
    // X-MOD: OSC 2's buffered ramp (SAW2) through 0.1 uF and the FET switch onto 10K to ground, through 220K into
    // OSC 1's summer
    constexpr double kXmodCap = 0.1e-6, kXmodShunt = 10e3, kXmodInput = 220e3;

    // ---- the filter's input summer A9 (TL081), 100K in its feedback
    constexpr double kMixFeedback = 100e3;
    constexpr double kMixOsc1 = 82e3;                   // OSC 1 from its 4053
    constexpr double kMixOsc2Series = 47e3, kMixOsc2Input = 33e3;  // OSC 2 from its 4053
    constexpr double kMixOsc2Half = 12e3;               // VCO2L: an NPN pulls the 47K / 33K node down through 12K
    constexpr double kMixNoise = 100e3;                 // NOISE (D7)
    constexpr double kMixLowPass = 68e3;                // the low-pass back into it (10 pF across)

    // ---- the VCF: two CA3080 integrators (A10, A12), each fed through 100K over 220R, 330 pF on each output,
    // TL082 followers (A11) after them; the low-pass is the voice's sound
    constexpr double kOtaSeries = 100e3, kOtaShunt = 220.0;
    constexpr double kIntegratorCap = 330e-12;          // mica
    // The damping: the band-pass through 100K / 220R into A14 (a CA3080), its current through 68K and 0.1 uF into
    // A9; A14's bias through a 2N3905 in common base: RES (E7) through 10K into its emitter
    constexpr double kResonanceBias = 10e3;
    // The limiter beside it: the band-pass through 47K onto 10K to ground, two 1N4148 back to back, 100K into the
    // damping's node
    constexpr double kLimitSeries = 47e3, kLimitShunt = 10e3, kLimitInput = 100e3;
    // The cutoff's summer A16 (741), M in its feedback: VCFF and VCFP (the filter pedal) through M, KEYCV through
    // the 4053 (KBD) and 100K, INIT FREQ (T9) through 330K, -15 V through 330K, and A15's current
    constexpr double kCutoffKey = 100e3;
    // The filter envelope's amount: the envelope through 47K onto 1K into A15 (a CA3080), A15's bias through a
    // 2N3905 in common base from VCFM through 47K
    constexpr double kEnvAmountSeries = 47e3, kEnvAmountShunt = 1e3, kEnvAmountBias = 47e3;

    // ---- the envelopes: two CEM3310 (A18 the filter's, A19 the loudness'), 0.047 uF each, 24K from pin 10 to 2
    constexpr double kEnvelopeCap = 0.047e-6;

    // ---- the VCA: the low-pass through 0.1 uF and 100K over 220R into A13 (a CA3080), its bias through a 2N3905
    // in common base from the loudness envelope through 22K; A17 (TL081) with 100K turns its current into volts;
    // out through 6.8 uF and 1K
    constexpr double kVcaCap = 0.1e-6, kVcaSeries = 100e3, kVcaShunt = 220.0;
    constexpr double kVcaBias = 22e3, kVcaFeedback = 100e3;
    constexpr double kOutCap = 6.8e-6;

    // ---- the control board (pages 17, 18)
    // A voice's key voltage: its sample and hold, a 3240, 100K over 1K into a CA3080 that charges 0.1 uF, a 3240
    // after it: the polyphonic portamento. Its bias from PC (the PORTAMENTO voltage) through 82K.
    constexpr double kGlideSeries = 100e3, kGlideShunt = 1e3, kGlideCap = 0.1e-6, kGlideBias = 82e3;
    // The LFO: an integrator between the thresholds of a Schmitt trigger (a 324 with 10K / 47K), its rate from an
    // exponential converter; its square through a diode, 10K onto 47K
    constexpr double kLfoHysteresisIn = 10e3, kLfoHysteresisBack = 47e3;
    // The two depths: the LFO through 100K onto 3.3K into a CA3080 (A12 FREQUENCY, A6 PULSE WIDTH), the bias from
    // FM CV / PWM CV through 22K into a 2N3905's emitter, 22K of load on the output
    constexpr double kDepthSeries = 100e3, kDepthShunt = 3.3e3, kDepthBias = 22e3, kDepthLoad = 22e3;
    // The depth's voltage into the VCO summers (A5) through 820K, into the VCFF summer (A4) through 100K, M in their
    // feedback
    constexpr double kFmToVco = 820e3, kFmToFilter = 100e3;
    // PW1 / PW2: a 1458 follower whose input is PW CV and the PULSE WIDTH depth through M each, 820K to -15 V
    constexpr double kPwOffset = 820e3;
    // OSC 2 DETUNE into OSC 2's summer A5 through 10M
    constexpr double kDetuneInput = 10e6;
    // The noise: one MM5837 for all the voices, through 0.1 uF and 47K onto 27K; HALF through another 100K; a 4051
    // chooses; a 1458 with 100K over 47K sends it to every voice card
    constexpr double kNoiseSeries = 47e3, kNoiseShunt = 27e3, kNoiseHalf = 100e3;
    constexpr double kNoiseAmpIn = 47e3, kNoiseAmpBack = 100e3;
    // The S/H: the noise through 100K into a 1458 with 68K and 0.001 uF, sampled into 0.1 uF at the LFO square's edge
    constexpr double kHoldIn = 100e3, kHoldBack = 68e3, kHoldCap = 0.001e-6;

    // ---- the mother board (page 19): every voice through 150K into each end of its 50K PAN pot (the wiper to
    // ground), from each end through 47K into the LEFT and RIGHT buses (TL081s with 120K)
    constexpr double kPanSeries = 150e3, kPanPot = 50e3, kPanBus = 47e3, kBusFeedback = 120e3;

    // ---- devices
    constexpr double kThermalVolts = 0.02585;           // kT/q at 27 degrees
    constexpr double kVbe = 0.6;                        // a silicon junction at small currents
}
