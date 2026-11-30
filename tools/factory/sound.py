# Polaris: what the factory banks' programs are written with. PLAIN is the Init sound (src/plugin/param_list.h has the
# same figures); a program lists only what it changes. The helpers turn what one means - hertz, seconds, cents,
# octaves - into the knobs' positions, by the laws the engine reads the knobs with (src/engine: calibration.h,
# obx_voice.cpp, control_board.cpp, cem3310.h); a knob can as well be given as it stands, 0 ... 1.
#
# What to keep in mind when setting a program:
#   - the VCA passes nothing until the loudness envelope is above a junction's voltage, an eighth of its height: a
#     sustain under 0.3 is hardly heard, a decay to nothing is silent after 0.7 of its time; db() gives the sustain
#     for a level;
#   - the filter envelope's amount bends at the top: a sustain of 0.4 leaves the filter at 0.7 of the sweep; part()
#     gives the sustain for a share of the sweep;
#   - KBD moves the filter an octave an octave from the keyboard's lowest key (MIDI 36): with it on, FILTER FREQUENCY
#     is the filter's place at that key, two octaves higher at the middle C;
#   - RESONANCE: Q 0.57 at its left end, 24 at its right (rings long, does not sing); a loud input opens the
#     limiter's diodes, so the peak stands out more over one oscillator or OSC 2 at HALF;
#   - X-MOD pushes OSC 1 sharp by two to six half steps, differently on every key, and makes it clang (OSC 2 keeps
#     its pitch): it is for effects and percussion, not for anything that carries a tune; SYNC makes OSC 2 the slave
#     of OSC 1 and stays in tune;
#   - the LFO's SQUARE only pulls the pitch down (and pushes the filter up); S/H is random steps.
import math

PLAIN = {
    "portamento": 0.0, "unison": 0, "detune": 0.5,
    "lfo_rate": 0.55, "lfo_wave": 0, "fm_depth": 0.0, "fm_osc1": 0, "fm_osc2": 0, "fm_filter": 0,
    "pwm_depth": 0.0, "pwm_osc1": 0, "pwm_osc2": 0,
    "osc1_freq": 0.375, "osc1_wave": 0, "pulse_width": 0.0, "xmod": 0, "sync": 0, "osc2_freq": 0.205, "osc2_wave": 0,
    "vcf_freq": 0.55, "vcf_res": 0.0, "vcf_mod": 0.45, "vcf_osc1": 1, "vcf_osc2": 2, "vcf_noise": 0, "vcf_kbd": 0,
    "fenv_a": 0.0, "fenv_d": 0.45, "fenv_s": 0.4, "fenv_r": 0.4,
    "lenv_a": 0.0, "lenv_d": 0.5, "lenv_s": 1.0, "lenv_r": 0.4,
    # what the instrument did not keep in a program and a preset here does: VOLUME, MASTER TUNE, the levers' panel,
    # the voice cards (how many, how far they differ, where each stands between LEFT and RIGHT)
    "volume": 0.35, "master_tune": 0.5, "bend_range": 0, "bend_osc2": 0, "transpose": 1, "voices": 2, "spread": 1,
    "pan1": 0.35, "pan2": 0.65, "pan3": 0.2, "pan4": 0.8, "pan5": 0.45, "pan6": 0.55, "pan7": 0.1, "pan8": 0.9,
}

# the switches' last position; every other parameter is a knob, 0 ... 1
SWITCHES = {"unison": 1, "lfo_wave": 2, "fm_osc1": 1, "fm_osc2": 1, "fm_filter": 1, "pwm_osc1": 1, "pwm_osc2": 1,
            "osc1_wave": 1, "xmod": 1, "sync": 1, "osc2_wave": 1, "vcf_osc1": 1, "vcf_osc2": 2, "vcf_noise": 2,
            "vcf_kbd": 1, "bend_range": 1, "bend_osc2": 1, "transpose": 2, "voices": 2, "spread": 2}

F16, F8, F4, F2 = 0.125, 0.375, 0.625, 0.875        # OSC 1 FREQUENCY's four octave steps; F8 is the key's pitch
SAW, PULSE = 0, 1
SINE, SQUARE, SH = 0, 1, 2                          # the LFO's waves (SINE is the triangle)
OFF, HALF, FULL = 0, 1, 2                           # OSC 2 and NOISE into the filter
V4, V6, V8 = 0, 1, 2                                # the voice cards fitted
EVEN, NEW, AGED = 0, 1, 2                           # how far the cards differ
NARROW, BROAD = 0, 1                                # the pitch lever's range


def _knob(value):
    return round(min(1.0, max(0.0, value)), 4)


# ---- the oscillators
def st(semitones):
    """OSC 2 FREQUENCY: so many half steps from the key (-12 ... +48)"""
    return round((semitones + 12.5) / 61.0, 4)


def ct(cents):
    """OSC 2 DETUNE: so many cents (+-33)"""
    return _knob(0.5 + cents / 67.2)


def duty(percent):
    """PULSE WIDTH: the pulse's duty, 50 ... 5 %"""
    return _knob((50.0 - percent) / 45.0)


def tune(cents):
    """MASTER TUNE: so many cents (+-100); the knob rests in a dead zone at its middle"""
    if abs(cents) < 0.01:
        return 0.5
    return _knob(0.5 + (cents / 100.0 * 0.96 + math.copysign(0.04, cents)) / 2.0)


def glide(seconds):
    """PORTAMENTO: the lag's time constant, 9 ms ... 3 s"""
    return _knob(math.log(seconds / 0.0085636) / math.log(3.0 / 0.0085636))


# ---- the filter
def hz(hertz):
    """FILTER FREQUENCY: the natural frequency, 15 Hz ... 15 kHz"""
    return _knob(math.log2(hertz / 15.0) / 10.0)


def q(quality):
    """RESONANCE: the filter's Q, 0.57 ... 24"""
    return _knob((5.0 - 2.85606 / quality) / 4.88)


def sweep(octaves):
    """FILTER MODULATION: the envelope's top, so many octaves over FILTER FREQUENCY (up to 10)"""
    return _knob((octaves / 2.05328 + 0.6) / 5.6) if octaves > 0 else 0.0


def part(share):
    """the filter envelope's SUSTAIN that leaves the filter at this share of the sweep"""
    return _knob(math.atanh(min(0.999, 0.96504 * share)) / 2.01483)


# ---- the envelopes: seconds in, knobs out
def _attack(seconds):
    return _knob(math.log(max(seconds, 0.001) / 0.001) / math.log(10000.0))


def _decay(seconds):
    return _knob(math.log(max(seconds, 0.003) / 0.003) / math.log(5000.0))


def db(level):
    """the loudness envelope's SUSTAIN for a level in dB under its top"""
    return _knob((4.4 * 10.0 ** (level / 20.0) + 0.6) / 5.0)


def fenv(attack, decay, sustain, release):
    """the filter envelope: attack to the top, decay and release (to fall 95 %) in seconds; sustain as the knob"""
    return dict(fenv_a=_attack(attack), fenv_d=_decay(decay), fenv_s=sustain, fenv_r=_decay(release))


def lenv(attack, decay, sustain, release):
    """the loudness envelope, the same way"""
    return dict(lenv_a=_attack(attack), lenv_d=_decay(decay), lenv_s=sustain, lenv_r=_decay(release))


# ---- the LFO and its two depths
def rate(hertz):
    """the LFO's RATE, 0.1 ... 20 Hz"""
    return _knob(math.log(hertz / 0.1) / math.log(200.0))


def _depth(volts):
    return _knob((volts + 0.6) / 5.6)


def vib(cents):
    """FREQUENCY depth for a vibrato of +-cents on the VCOs (the triangle); the filter, if it is switched in, moves
    eight times as far"""
    return _depth(cents / 1200.0 / (0.94418 * 0.121951))


def step(semitones):
    """FREQUENCY depth for the SQUARE's step down on the VCOs, up to 7 half steps (S/H wanders about as far)"""
    return _depth(semitones / 12.0 / 0.121951)


def wob(octaves):
    """FREQUENCY depth for +-octaves on the filter (the triangle; the SQUARE steps up as far, once); up to 4.7"""
    return _depth(octaves / 0.94418)


def pwm(percent):
    """PULSE WIDTH depth: the duty swings +-percent (the triangle)"""
    return _depth(percent / 100.0 / 0.108129)


# ---- the voice cards between LEFT and RIGHT
def pans(*places):
    return {"pan%d" % (i + 1): place for i, place in enumerate(places)}


CENTRE = pans(0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5)
CLOSE = pans(0.44, 0.56, 0.4, 0.6, 0.47, 0.53, 0.36, 0.64)
WIDE = pans(0.25, 0.75, 0.1, 0.9, 0.4, 0.6, 0.0, 1.0)


# A program: its name, the parts it is made of and the knobs it changes. play= names the phrase the loudness is
# measured with when it is not the bank's own (tests/loudness.h of the project has them).
def p(name, *parts, **knobs):
    changes = {}
    for one in parts:
        changes.update(one)
    play = knobs.pop("play", None)
    changes.update(knobs)
    return (name, play, changes)
