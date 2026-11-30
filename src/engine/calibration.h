// Polaris: every number that is neither a part value nor a device figure (those are in parts.h). Kept apart:
//   cal::     what the sheets do not settle: levels they do not print, the processor's DAC, the knobs' ranges (the
//             instrument's processor reads the pots and writes the voltages: its program is not on the sheets).
//             Each says where it comes from.
//   spread::  how far the voice cards differ from one another: the parts' tolerances and the trimmers' leftovers.
//   key::     what the keyboard brings.
//   line::    the plugin's output level and how finely the model is stepped, which no sheet gives.
#pragma once

namespace polaris::cal
{
    // ---- levels the sheets do not print
    // An op-amp's output on +-15 V (TL081, 324, 741): where A9 and the buses run out of room, the pulse's comparator
    constexpr double kOpAmpSwing = 13.5;
    // The reset comparator's output node: high (Q2 off) ~14.3 V (1K and 470R to +15 V, less what 28.7K draws), low
    // (Q2 saturated) 0.1 V. With 18.2K / 16.2K / 28.7K they put the ramp's ends at 7.8 V and 16.8 V.
    constexpr double kComparatorHigh = 14.3, kComparatorLow = 0.1;
    // The CEM3310's peak with 24K from pin 10 to pin 2: 5 V (the chip's datasheet)
    constexpr double kEnvelopePeak = 5.0;
    // The CEM3310's attack is an RC charge towards a level past the peak, cut off at the peak: 1.5 times it
    constexpr double kAttackAsymptote = 1.5;
    // The processor's DAC and the pots it reads: 0 ... 5.6 V (the pot board is fed +5.6 V, page 16). With it the
    // sheets give: the filter envelope's amount up to 10.6 octaves, the LFO's FREQUENCY depth up to 0.6 octave on
    // the VCOs and 5 octaves on the filter, RESONANCE down to Q 0.57 at its left end.
    constexpr double kDacTop = 5.6;
    // The LFO's square: the Schmitt trigger's +13.5 V through the diode (0.6 V) onto 10K / 47K
    constexpr double kLfoSquareVolts = (kOpAmpSwing - 0.6) * 47.0 / 57.0;
    // The MM5837's noise as it leaves its 0.1 uF, volts rms (the chip's typical output)
    constexpr double kNoiseRms = 1.2;
    // The S/H's values: the noise through the 1458 (68K / 100K, 2.3 kHz), volts rms
    constexpr double kHoldRms = 1.1;

    // ---- the knobs
    // OSC 1 FREQUENCY: four steps of an octave; the owner's manual: at 11 o'clock (the second step) one octave above
    // its base pitch. The second step is the key's own pitch (8'), the first an octave below.
    constexpr int kOsc1Steps = 4;
    constexpr double kOsc1Lowest = -12.0;               // semitones from the key
    // OSC 2 FREQUENCY: half steps over five octaves, from the same octave below the key
    constexpr int kOsc2Steps = 61;
    constexpr double kOsc2Lowest = -12.0;
    // OSC 2 DETUNE: its voltage (the DAC's span about its middle) through 10M into OSC 2's summer: +-0.028 octave;
    // the LED is off in a small dead zone at the middle
    constexpr double kDetuneDeadZone = 0.02;
    // PULSE WIDTH: 50 % at its left end, 5 % at its right (owner's manual)
    constexpr double kWidthAtRight = 0.05;
    // FILTER FREQUENCY: the natural frequency over ten octaves from 15 Hz (the SEM's filter, the same circuit)
    constexpr double kVcfLowestHertz = 15.0, kVcfOctaves = 10.0;
    // RESONANCE: RES runs from the DAC's top (left) down to this many volts (right): A14 keeps 12 uA, Q about 24 -
    // the filter rings long and "cannot be put into oscillation" (owner's manual)
    constexpr double kResonanceLeast = 0.72;
    // The envelopes' times, exponential in the knob (the CEM3310's controls are exponential): ATTACK to the peak,
    // DECAY and RELEASE the time to fall 95 % of the way (three time constants)
    constexpr double kAttackShortest = 0.001, kAttackLongest = 10.0;
    constexpr double kDecayShortest = 0.003, kDecayLongest = 15.0;
    // The LFO's RATE: 0.1 ... 20 Hz (owner's manual), exponential (its converter is)
    constexpr double kLfoSlowest = 0.1, kLfoFastest = 20.0;
    // PORTAMENTO: the lag's time constant for a small step, exponential in the knob from what the circuit gives at
    // PC's top (0.1 uF * 101 * 2 kT/q / 61 uA = 8.6 ms) to 3 s; all the way left the processor lets the key through
    constexpr double kGlideSlowest = 3.0;
    // MASTER TUNE: +-1 semitone, a dead zone in its middle (owner's manual: A-440 there)
    constexpr double kMasterTuneSemitones = 1.0, kMasterTuneDeadZone = 0.04;
    // The MODULATION lever: the LFO's triangle into both VCOs, this many semitones at its top
    constexpr double kVibratoSemitones = 1.0;
    // The pitch lever: NARROW a whole step, BROAD an octave (owner's manual)
    constexpr double kBendNarrow = 2.0, kBendBroad = 12.0;
    // AUTO: the output is off while the processor tunes (owner's manual), this long
    constexpr double kAutoTuneSeconds = 0.6;
    // The 1N4148s of the filter's limiter begin to pass at about this many volts
    constexpr double kDiodeKnee = 0.5;
}

namespace polaris::spread
{
    // Every voice card is drawn once from its own seed (the same instrument every time). "New": the trimmers set
    // and the auto-tune just run; "Aged": the parts drifted from where they were set. Each figure is the spread's
    // standard deviation.
    struct Amounts
    {
        double pitchCents;          // an oscillator's tuning left after AUTO (the DAC's step and the drift)
        double driftCents;          // the slow wandering of an oscillator's pitch
        double widthShare;          // INIT PW's leftover, a share of the sawtooth's span
        double cutoffOctaves;       // INIT FREQ / V/OCT of the filter (T9, T10) left over
        double resonanceShare;      // A14's divider and bias (5 % parts)
        double envelopeShare;       // the CEM3310's 0.047 uF (10 %) and its current
        double vcaShare;            // the VCA's divider and bias
    };
    constexpr Amounts kNew  { 0.8, 1.5, 0.01, 0.04, 0.04, 0.06, 0.03 };
    constexpr Amounts kAged { 2.5, 6.0, 0.03, 0.15, 0.10, 0.15, 0.08 };
    constexpr double kDriftSeconds = 2.5;               // how slowly the drift wanders
}

namespace polaris::key
{
    // The keyboard's lowest key (C of the five octaves): KEYCV is 0 V there; the filter's KBD tracking and the
    // CHORD's transposition count from it
    constexpr int kLowestKey = 36;
}

namespace polaris::line
{
    // The LEFT and RIGHT buses, so many volts to the plugin's full scale. One card alone puts about half a volt on
    // a bus, eight of them on one key about four: at one volt a single voice is as loud as other instruments are,
    // and VOLUME (which every preset keeps) takes the many-voiced sounds down to it. The factory programs' VOLUME
    // is set by their measured loudness (tools/make_factory.py).
    constexpr double kBusVoltsAtFullScale = 1.0;
    // ... and what it was up to version 0.1.1, when a single voice came out some 18 dB quieter: a project saved
    // then has its VOLUME turned down by as much when it is read, so it sounds as it was saved
    constexpr double kBusVoltsBefore = 8.0;
    // How finely the model is stepped: the voices run at about this rate or above (a power of two times the host's
    // rate), High in the display's menu twice that
    constexpr double kVoiceRate = 88000.0;
}
