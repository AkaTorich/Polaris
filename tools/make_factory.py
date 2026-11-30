# Polaris: writes the factory banks, data/banks/NN_<name>.polarisbank: 128 programs in nine banks, one a kind of
# sound - Brass, Strings, Pads, Keys, Plucks, Leads, Bass, FX, Psytrance - each bank at most one page of the panel's
# programmer (GROUP A ... D, PROGRAM 1 ... 8). Every program is set by hand, knob by knob, as one would set the
# instrument's panel for that sound; nothing is made by a formula.
#   python tools/make_factory.py          (from the project's folder)
# The script checks every value against its range, that something is fed to the filter, that no two programs share
# a name, that there are 128 and that every one stands in exactly one bank.
# PLAIN is the Init sound (src/plugin/param_list.h has the same figures); a program lists only what it changes.
#
# What the knobs mean (src/engine: calibration.h, obx_voice.cpp, control_board.cpp, cem3310.h):
#   osc1_freq          four octave steps: F16 F8 F4 F2 below (F8 is the key's pitch)
#   osc2_freq          half steps: st(n) is n semitones from the key (-12 ... +48)
#   detune             ct(c): c cents (+-33 at the ends; the middle is in tune)
#   pulse_width        50 % at 0, 27 % at 0.5, 14 % at 0.8, 5 % at 1
#   vcf_freq           the natural frequency, 15 Hz * 2^(10 * knob): 0.3 120 Hz, 0.4 240, 0.5 480, 0.6 960, 0.7 1.9k,
#                      0.8 3.8k
#   vcf_res            Q: 0 0.57, 0.5 1.1, 0.7 1.8, 0.8 2.6, 0.9 4.7, 0.95 7.8, 1.0 24 (rings, does not sing)
#   vcf_mod            the filter envelope's top in octaves: 0.2 1.1, 0.3 2.2, 0.4 3.4, 0.5 4.5, 0.6 5.7, 0.8 8, 1.0 10
#   fenv_a, lenv_a     the attack: 0.2 6 ms, 0.3 16 ms, 0.4 40 ms, 0.5 0.1 s, 0.6 0.25 s, 0.7 0.63 s, 0.8 1.6 s, 0.9 4 s
#   *_d, *_r           decay and release (to 5 %): 0.3 38 ms, 0.4 90 ms, 0.5 0.21 s, 0.6 0.5 s, 0.7 1.2 s, 0.8 2.7 s
#   lfo_rate           0.3 0.5 Hz, 0.5 1.4 Hz, 0.6 2.4 Hz, 0.7 4.1 Hz, 0.8 6.9 Hz, 0.9 12 Hz
#   lfo_wave           0 SINE (the triangle), 1 SQUARE, 2 S/H
#   fm_depth           on the VCOs: 0.13 +-15 cents, 0.15 +-33, 0.2 +-0.7 st, 0.3 +-1.5 st, 0.5 +-3 st, 1.0 +-7 st;
#                      on the filter eight times as much in octaves (0.3 +-1 octave)
#   pwm_depth          the pulse's duty swings 0.2 +-5 %, 0.3 +-12 %, 0.4 +-18 %, 0.5 +-24 %
#   portamento         the lag: 0.2 27 ms, 0.3 49 ms, 0.4 89 ms, 0.5 0.16 s, 0.6 0.29 s
#   vcf_osc2, vcf_noise  0 off, 1 HALF, 2 FULL
import os
import xml.sax.saxutils as sax

PLAIN = {
    "portamento": 0.0, "unison": 0, "detune": 0.5,
    "lfo_rate": 0.55, "lfo_wave": 0, "fm_depth": 0.0, "fm_osc1": 0, "fm_osc2": 0, "fm_filter": 0,
    "pwm_depth": 0.0, "pwm_osc1": 0, "pwm_osc2": 0,
    "osc1_freq": 0.375, "osc1_wave": 0, "pulse_width": 0.0, "xmod": 0, "sync": 0, "osc2_freq": 0.205, "osc2_wave": 0,
    "vcf_freq": 0.55, "vcf_res": 0.0, "vcf_mod": 0.45, "vcf_osc1": 1, "vcf_osc2": 2, "vcf_noise": 0, "vcf_kbd": 0,
    "fenv_a": 0.0, "fenv_d": 0.45, "fenv_s": 0.4, "fenv_r": 0.4,
    "lenv_a": 0.0, "lenv_d": 0.5, "lenv_s": 1.0, "lenv_r": 0.4,
}

# the switches' last position; every other parameter is a knob, 0 ... 1
SWITCHES = {"unison": 1, "lfo_wave": 2, "fm_osc1": 1, "fm_osc2": 1, "fm_filter": 1, "pwm_osc1": 1, "pwm_osc2": 1,
            "osc1_wave": 1, "xmod": 1, "sync": 1, "osc2_wave": 1, "vcf_osc1": 1, "vcf_osc2": 2, "vcf_noise": 2,
            "vcf_kbd": 1}

F16, F8, F4, F2 = 0.125, 0.375, 0.625, 0.875
SAW, PULSE = 0, 1
SINE, SQUARE, SH = 0, 1, 2


def st(semitones):
    """OSC 2 FREQUENCY: so many half steps from the key"""
    return round((semitones + 12.5) / 61.0, 4)


def ct(cents):
    """OSC 2 DETUNE: so many cents"""
    return round(0.5 + cents / 67.2, 4)


# The envelopes, as four figures each: attack, decay, sustain, release
def fenv(a, d, s, r):
    return dict(fenv_a=a, fenv_d=d, fenv_s=s, fenv_r=r)


def lenv(a, d, s, r):
    return dict(lenv_a=a, lenv_d=d, lenv_s=s, lenv_r=r)


# A program: its name, its kind (BANKS at the bottom makes the factory banks of the kinds), the parts it is made of and
# the knobs it changes
def p(name, kind, *parts, **knobs):
    changes = {}
    for part in parts:
        changes.update(part)
    changes.update(knobs)
    return (name, kind, changes)


VIBRATO = dict(fm_osc1=1, fm_osc2=1, fm_depth=0.13, lfo_rate=0.68)
BRASS_F = fenv(0.45, 0.62, 0.45, 0.55)
BRASS_L = lenv(0.3, 0.6, 0.9, 0.55)
STRING_L = lenv(0.6, 0.65, 1.0, 0.72)
PAD_L = lenv(0.75, 0.7, 1.0, 0.82)
STAB_L = lenv(0.0, 0.55, 0.25, 0.45)
PLUCK_F = fenv(0.0, 0.45, 0.0, 0.45)
PLUCK_L = lenv(0.0, 0.55, 0.0, 0.45)

PRESETS = [
    # ==== page 1, GROUP A: brass
    p("Polar Brass", "Brass", BRASS_F, BRASS_L, detune=ct(6), vcf_freq=0.42, vcf_res=0.3, vcf_mod=0.42),
    p("Fanfare", "Brass", fenv(0.38, 0.6, 0.5, 0.5), lenv(0.25, 0.6, 0.95, 0.5), osc2_freq=st(12), detune=ct(8),
      vcf_freq=0.48, vcf_res=0.25, vcf_mod=0.5),
    p("Low Horns", "Brass", fenv(0.5, 0.65, 0.5, 0.55), lenv(0.35, 0.6, 0.9, 0.5), osc1_freq=F16, osc2_freq=st(0),
      detune=ct(5), vcf_freq=0.36, vcf_res=0.25, vcf_mod=0.38),
    p("Stab Brass", "Brass", fenv(0.1, 0.5, 0.25, 0.4), STAB_L, detune=ct(7), vcf_freq=0.45, vcf_res=0.2, vcf_mod=0.5),
    p("Swell Section", "Brass", fenv(0.75, 0.7, 0.55, 0.65), lenv(0.65, 0.7, 1.0, 0.65), VIBRATO, detune=ct(6),
      vcf_freq=0.4, vcf_res=0.3, vcf_mod=0.45, lfo_rate=0.66),
    p("Pulse Brass", "Brass", BRASS_F, BRASS_L, osc1_wave=PULSE, pulse_width=0.35, detune=ct(5), pwm_osc1=1,
      pwm_depth=0.25, lfo_rate=0.5, vcf_freq=0.43, vcf_res=0.25, vcf_mod=0.45),
    p("Unison Horns", "Brass", BRASS_F, BRASS_L, unison=1, detune=ct(4), vcf_freq=0.4, vcf_res=0.2, vcf_mod=0.45),
    p("Bright Brass", "Brass", fenv(0.4, 0.6, 0.5, 0.5), BRASS_L, detune=ct(7), vcf_freq=0.52, vcf_res=0.45,
      vcf_mod=0.55),
    # ==== page 1, GROUP B: strings
    p("Polar Strings", "Strings", fenv(0.6, 0.7, 0.8, 0.7), STRING_L, VIBRATO, osc2_freq=st(12), detune=ct(5),
      vcf_freq=0.6, vcf_res=0.15, vcf_mod=0.2),
    p("Ensemble", "Strings", fenv(0.62, 0.7, 0.8, 0.7), lenv(0.62, 0.65, 1.0, 0.75), osc1_wave=PULSE,
      pulse_width=0.2, pwm_osc1=1, pwm_depth=0.35, lfo_rate=0.45, detune=ct(10), vcf_freq=0.62, vcf_res=0.1,
      vcf_mod=0.2),
    p("Cello Section", "Strings", fenv(0.58, 0.7, 0.7, 0.65), lenv(0.58, 0.6, 1.0, 0.68), VIBRATO, osc1_freq=F16,
      osc2_freq=st(0), detune=ct(6), vcf_freq=0.5, vcf_res=0.2, vcf_mod=0.25, lfo_rate=0.7),
    p("Violins", "Strings", fenv(0.55, 0.7, 0.8, 0.7), lenv(0.55, 0.65, 1.0, 0.7), VIBRATO, osc2_freq=st(12),
      detune=ct(4), vcf_freq=0.66, vcf_res=0.15, vcf_mod=0.2, vcf_kbd=1, fm_depth=0.14, lfo_rate=0.72),
    p("Slow Strings", "Strings", fenv(0.75, 0.75, 0.8, 0.75), lenv(0.78, 0.7, 1.0, 0.8), osc2_wave=PULSE,
      pwm_osc2=1, pwm_depth=0.3, lfo_rate=0.4, detune=ct(7), vcf_freq=0.55, vcf_res=0.15, vcf_mod=0.15),
    p("Pizzicato", "Strings", fenv(0.0, 0.5, 0.0, 0.45), lenv(0.0, 0.52, 0.0, 0.5), osc2_freq=st(12), detune=ct(5),
      vcf_freq=0.45, vcf_res=0.2, vcf_mod=0.45),
    p("Choir Strings", "Strings", fenv(0.6, 0.7, 0.8, 0.7), STRING_L, osc1_wave=PULSE, osc2_wave=PULSE,
      pulse_width=0.6, pwm_osc1=1, pwm_osc2=1, pwm_depth=0.3, lfo_rate=0.5, vcf_noise=1, detune=ct(6),
      vcf_freq=0.5, vcf_res=0.4, vcf_mod=0.2),
    p("Tremolo Strings", "Strings", fenv(0.5, 0.7, 0.8, 0.7), STRING_L, osc2_freq=st(12), detune=ct(5),
      fm_filter=1, lfo_wave=SQUARE, fm_depth=0.25, lfo_rate=0.8, vcf_freq=0.55, vcf_res=0.2, vcf_mod=0.2),
    # ==== page 1, GROUP C: pads
    p("Aurora", "Pads", fenv(0.8, 0.8, 0.6, 0.8), PAD_L, osc1_wave=PULSE, osc2_wave=PULSE, pulse_width=0.3,
      pwm_osc1=1, pwm_osc2=1, pwm_depth=0.35, lfo_rate=0.35, osc2_freq=st(12), detune=ct(6), vcf_freq=0.5,
      vcf_res=0.35, vcf_mod=0.35),
    p("Ice Field", "Pads", fenv(0.85, 0.85, 0.3, 0.85), lenv(0.8, 0.7, 1.0, 0.85), osc2_freq=st(7), detune=ct(5),
      vcf_freq=0.42, vcf_res=0.55, vcf_mod=0.45),
    p("Polar Night", "Pads", fenv(0.9, 0.85, 0.5, 0.85), lenv(0.8, 0.7, 1.0, 0.88), detune=ct(8), fm_filter=1,
      fm_depth=0.25, lfo_rate=0.25, vcf_freq=0.35, vcf_res=0.45, vcf_mod=0.3),
    p("Glass Pad", "Pads", fenv(0.7, 0.8, 0.6, 0.8), lenv(0.7, 0.7, 1.0, 0.8), xmod=1, osc2_freq=st(19),
      vcf_osc2=1, vcf_freq=0.5, vcf_res=0.3, vcf_mod=0.3),
    p("Breathing Pad", "Pads", fenv(0.7, 0.8, 0.6, 0.8), PAD_L, osc1_wave=PULSE, pulse_width=0.4, pwm_osc1=1,
      pwm_depth=0.3, vcf_noise=1, fm_filter=1, fm_depth=0.2, lfo_rate=0.3, vcf_freq=0.48, vcf_res=0.4,
      vcf_mod=0.25),
    p("Warm Pad", "Pads", fenv(0.75, 0.8, 0.6, 0.8), PAD_L, detune=ct(9), vcf_freq=0.4, vcf_res=0.2, vcf_mod=0.25),
    p("Solar Wind", "Pads", fenv(0.8, 0.8, 0.5, 0.8), PAD_L, vcf_osc2=0, vcf_noise=2, fm_filter=1,
      lfo_wave=SH, fm_depth=0.3, lfo_rate=0.5, vcf_freq=0.45, vcf_res=0.75, vcf_mod=0.3),
    p("Hollow Pad", "Pads", fenv(0.7, 0.8, 0.6, 0.8), PAD_L, osc1_wave=PULSE, osc2_wave=PULSE, osc2_freq=st(12),
      detune=ct(4), vcf_freq=0.48, vcf_res=0.5, vcf_mod=0.3),
    # ==== page 1, GROUP D: keys and stabs
    p("Poly Stab", "Keys", fenv(0.0, 0.5, 0.2, 0.45), STAB_L, detune=ct(7), vcf_freq=0.42, vcf_res=0.35,
      vcf_mod=0.55),
    p("Funk Clav", "Keys", fenv(0.0, 0.38, 0.0, 0.4), lenv(0.0, 0.45, 0.0, 0.4), osc1_wave=PULSE, pulse_width=0.7,
      vcf_osc2=0, vcf_freq=0.45, vcf_res=0.6, vcf_mod=0.55, vcf_kbd=1),
    p("Electric Piano", "Keys", fenv(0.0, 0.62, 0.1, 0.55), lenv(0.0, 0.7, 0.15, 0.55), osc1_wave=PULSE,
      pulse_width=0.4, osc2_wave=PULSE, osc2_freq=st(12), vcf_osc2=1, vcf_freq=0.5, vcf_res=0.1, vcf_mod=0.35,
      vcf_kbd=1),
    p("Organ", "Keys", lenv(0.0, 0.5, 1.0, 0.35), osc1_wave=PULSE, osc2_wave=PULSE, osc2_freq=st(12),
      vcf_freq=0.62, vcf_res=0.0, vcf_mod=0.0),
    p("Sync Keys", "Keys", fenv(0.0, 0.55, 0.2, 0.5), lenv(0.0, 0.6, 0.4, 0.5), sync=1, osc2_freq=st(17),
      vcf_osc1=0, vcf_freq=0.6, vcf_res=0.2, vcf_mod=0.3),
    p("Harpsi", "Keys", fenv(0.0, 0.55, 0.0, 0.5), lenv(0.0, 0.62, 0.0, 0.5), osc1_wave=PULSE, pulse_width=0.85,
      osc2_freq=st(12), vcf_osc2=1, vcf_freq=0.65, vcf_res=0.3, vcf_mod=0.3),
    p("Mallet", "Keys", fenv(0.0, 0.45, 0.0, 0.45), lenv(0.0, 0.58, 0.0, 0.55), xmod=1, osc2_freq=st(19),
      vcf_osc2=0, vcf_freq=0.55, vcf_res=0.2, vcf_mod=0.3),
    p("Bell Tower", "Keys", fenv(0.0, 0.7, 0.0, 0.75), lenv(0.0, 0.78, 0.0, 0.78), xmod=1, osc2_freq=st(31),
      osc1_wave=PULSE, vcf_osc2=0, vcf_freq=0.75, vcf_res=0.1, vcf_mod=0.15),

    # ==== page 2, GROUP A: leads
    p("Polar Lead", "Leads", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.45), VIBRATO, detune=ct(8),
      vcf_freq=0.5, vcf_res=0.55, vcf_mod=0.4, portamento=0.35),
    p("Fifth Lead", "Leads", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.45), osc2_freq=st(7), vcf_freq=0.55,
      vcf_res=0.5, vcf_mod=0.4, portamento=0.3),
    p("Square Lead", "Leads", fenv(0.0, 0.6, 0.6, 0.5), lenv(0.0, 0.6, 1.0, 0.45), osc1_wave=PULSE,
      osc2_wave=PULSE, osc2_freq=st(12), detune=ct(4), vcf_freq=0.55, vcf_res=0.4, vcf_mod=0.35),
    p("Soft Lead", "Leads", fenv(0.35, 0.6, 0.6, 0.5), lenv(0.35, 0.6, 1.0, 0.5), VIBRATO, osc1_wave=PULSE,
      pulse_width=0.5, vcf_osc2=1, vcf_freq=0.45, vcf_res=0.3, vcf_mod=0.3, portamento=0.25),
    p("Unison Lead", "Leads", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.45), unison=1, detune=ct(6),
      vcf_freq=0.55, vcf_res=0.45, vcf_mod=0.45, portamento=0.3),
    p("Screamer", "Leads", fenv(0.0, 0.6, 0.6, 0.5), lenv(0.0, 0.6, 1.0, 0.45), sync=1, osc2_freq=st(12),
      vcf_freq=0.62, vcf_res=0.6, vcf_mod=0.4, fm_osc2=1, fm_depth=0.2, lfo_rate=0.72),
    p("Glide Lead", "Leads", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.5), osc2_freq=st(-12), detune=ct(3),
      vcf_freq=0.5, vcf_res=0.6, vcf_mod=0.45, portamento=0.55),
    p("Pulse Lead", "Leads", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.45), osc1_wave=PULSE, pwm_osc1=1,
      pwm_depth=0.3, lfo_rate=0.6, osc2_freq=st(12), vcf_freq=0.6, vcf_res=0.35, vcf_mod=0.35),
    # ==== page 2, GROUP B: bass
    p("Polar Bass", "Bass", fenv(0.0, 0.48, 0.2, 0.4), lenv(0.0, 0.6, 0.8, 0.35), osc1_freq=F16,
      osc2_freq=st(-12), detune=ct(4), vcf_freq=0.35, vcf_res=0.45, vcf_mod=0.42, vcf_kbd=1),
    p("Deep Bass", "Bass", fenv(0.0, 0.5, 0.3, 0.4), lenv(0.0, 0.6, 1.0, 0.4), osc1_freq=F16, osc1_wave=PULSE,
      vcf_osc2=0, vcf_freq=0.28, vcf_res=0.2, vcf_mod=0.3, vcf_kbd=1),
    p("Funk Bass", "Bass", fenv(0.0, 0.42, 0.05, 0.4), lenv(0.0, 0.5, 0.6, 0.35), osc1_freq=F16,
      osc2_freq=st(0), osc2_wave=PULSE, vcf_osc2=1, vcf_freq=0.33, vcf_res=0.7, vcf_mod=0.5),
    p("Unison Bass", "Bass", fenv(0.0, 0.45, 0.15, 0.4), lenv(0.0, 0.6, 0.9, 0.35), unison=1, osc1_freq=F16,
      osc2_freq=st(-12), detune=ct(5), vcf_freq=0.32, vcf_res=0.5, vcf_mod=0.45),
    p("Sync Bass", "Bass", fenv(0.0, 0.45, 0.2, 0.4), lenv(0.0, 0.55, 0.8, 0.35), osc1_freq=F16, sync=1,
      osc2_freq=st(-5), vcf_freq=0.4, vcf_res=0.4, vcf_mod=0.4),
    p("Pluck Bass", "Bass", fenv(0.0, 0.38, 0.0, 0.35), lenv(0.0, 0.5, 0.3, 0.35), osc1_freq=F16, vcf_osc2=0,
      vcf_freq=0.3, vcf_res=0.75, vcf_mod=0.55, vcf_kbd=1),
    p("Wobble Bass", "Bass", lenv(0.0, 0.6, 1.0, 0.35), osc1_freq=F16, osc2_freq=st(-12), detune=ct(6),
      vcf_freq=0.3, vcf_res=0.65, vcf_mod=0.2, fm_filter=1, fm_depth=0.35, lfo_rate=0.55),
    p("Sub Pulse", "Bass", fenv(0.0, 0.5, 0.3, 0.4), lenv(0.0, 0.6, 1.0, 0.4), osc1_freq=F16, osc1_wave=PULSE,
      pulse_width=0.5, osc2_freq=st(-12), vcf_osc2=1, vcf_freq=0.33, vcf_res=0.3, vcf_mod=0.35),
    # ==== page 2, GROUP C: sync and X-MOD
    p("Sync Sweep", "Sync & X-Mod", fenv(0.0, 0.6, 0.6, 0.5), lenv(0.0, 0.6, 1.0, 0.5), sync=1, osc2_freq=st(19),
      vcf_osc1=0, fm_osc2=1, fm_depth=0.9, lfo_rate=0.3, vcf_freq=0.65, vcf_res=0.3, vcf_mod=0.25),
    p("Sync Lead", "Sync & X-Mod", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.45), sync=1, osc2_freq=st(14),
      vcf_osc1=0, fm_osc1=1, fm_depth=0.13, lfo_rate=0.7, vcf_freq=0.62, vcf_res=0.4, vcf_mod=0.35,
      portamento=0.2),
    p("X-Mod Growl", "Sync & X-Mod", fenv(0.0, 0.5, 0.3, 0.45), lenv(0.0, 0.6, 0.9, 0.4), xmod=1,
      osc2_freq=st(-5), vcf_freq=0.45, vcf_res=0.55, vcf_mod=0.45),
    p("X-Mod Bell", "Sync & X-Mod", fenv(0.0, 0.7, 0.0, 0.7), lenv(0.0, 0.75, 0.0, 0.75), xmod=1,
      osc2_freq=st(26), vcf_osc2=0, vcf_freq=0.7, vcf_res=0.1, vcf_mod=0.2),
    p("Ring Metal", "Sync & X-Mod", fenv(0.0, 0.6, 0.3, 0.6), lenv(0.0, 0.65, 0.6, 0.6), xmod=1, sync=1,
      osc2_freq=st(17), vcf_osc2=0, vcf_freq=0.6, vcf_res=0.3, vcf_mod=0.3),
    p("Sync Brass", "Sync & X-Mod", BRASS_F, BRASS_L, sync=1, osc2_freq=st(12), vcf_freq=0.42, vcf_res=0.3,
      vcf_mod=0.45),
    p("Cross Pad", "Sync & X-Mod", fenv(0.75, 0.8, 0.6, 0.8), PAD_L, xmod=1, osc2_freq=st(7), vcf_osc2=1,
      vcf_freq=0.45, vcf_res=0.35, vcf_mod=0.3),
    p("Laser Sync", "Sync & X-Mod", fenv(0.0, 0.55, 0.4, 0.5), lenv(0.0, 0.6, 0.8, 0.5), sync=1, osc2_freq=st(31),
      vcf_osc1=0, fm_osc2=1, lfo_wave=SH, fm_depth=0.6, lfo_rate=0.75, vcf_freq=0.62, vcf_res=0.4, vcf_mod=0.3),
    # ==== page 2, GROUP D: unison
    p("Unison Saw", "Unison", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.5), unison=1, detune=ct(9),
      vcf_freq=0.6, vcf_res=0.3, vcf_mod=0.35),
    p("Unison Square", "Unison", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.5), unison=1, osc1_wave=PULSE,
      osc2_wave=PULSE, osc2_freq=st(12), vcf_freq=0.55, vcf_res=0.3, vcf_mod=0.35),
    p("Unison Sync", "Unison", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.5), unison=1, sync=1,
      osc2_freq=st(17), vcf_freq=0.62, vcf_res=0.35, vcf_mod=0.35),
    p("Unison Brass", "Unison", BRASS_F, BRASS_L, unison=1, detune=ct(5), vcf_freq=0.42, vcf_res=0.25,
      vcf_mod=0.48),
    p("Unison Sub", "Unison", fenv(0.0, 0.5, 0.3, 0.4), lenv(0.0, 0.6, 1.0, 0.4), unison=1, osc1_freq=F16,
      osc2_freq=st(-12), vcf_freq=0.3, vcf_res=0.4, vcf_mod=0.4),
    p("Unison X-Mod", "Unison", fenv(0.0, 0.55, 0.4, 0.45), lenv(0.0, 0.6, 1.0, 0.45), unison=1, xmod=1,
      osc2_freq=st(7), vcf_freq=0.5, vcf_res=0.45, vcf_mod=0.4),
    p("Unison Glide", "Unison", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.5), unison=1, detune=ct(7),
      portamento=0.45, vcf_freq=0.55, vcf_res=0.45, vcf_mod=0.4),
    p("Unison Pulse", "Unison", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.5), unison=1, osc1_wave=PULSE,
      pwm_osc1=1, pwm_depth=0.3, lfo_rate=0.5, vcf_freq=0.55, vcf_res=0.3, vcf_mod=0.35),

    # ==== page 3, GROUP A: psy bass
    p("Rolling Bass", "Psy Bass", fenv(0.0, 0.32, 0.0, 0.3), lenv(0.0, 0.4, 0.0, 0.3), osc1_freq=F16, vcf_osc2=0,
      vcf_freq=0.3, vcf_res=0.6, vcf_mod=0.5, vcf_kbd=1),
    p("Night Roller", "Psy Bass", fenv(0.0, 0.3, 0.0, 0.3), lenv(0.0, 0.38, 0.0, 0.3), osc1_freq=F16,
      osc2_freq=st(-12), detune=ct(3), vcf_freq=0.28, vcf_res=0.7, vcf_mod=0.48, vcf_kbd=1),
    p("Tight Kick Bass", "Psy Bass", fenv(0.0, 0.25, 0.0, 0.25), lenv(0.0, 0.35, 0.0, 0.25), osc1_freq=F16,
      osc1_wave=PULSE, vcf_osc2=0, vcf_freq=0.25, vcf_res=0.3, vcf_mod=0.55),
    p("Morning Bass", "Psy Bass", fenv(0.0, 0.35, 0.0, 0.3), lenv(0.0, 0.42, 0.0, 0.3), osc1_freq=F16,
      osc2_freq=st(-12), osc2_wave=PULSE, vcf_osc2=1, vcf_freq=0.33, vcf_res=0.55, vcf_mod=0.45, vcf_kbd=1),
    p("Acid Line", "Psy Bass", fenv(0.0, 0.42, 0.0, 0.4), lenv(0.0, 0.5, 0.5, 0.35), vcf_osc2=0, vcf_freq=0.32,
      vcf_res=0.95, vcf_mod=0.55, vcf_kbd=1, portamento=0.15),
    p("Squelch", "Psy Bass", fenv(0.0, 0.45, 0.0, 0.4), lenv(0.0, 0.5, 0.4, 0.35), osc1_wave=PULSE,
      pulse_width=0.3, vcf_osc2=0, vcf_freq=0.3, vcf_res=0.97, vcf_mod=0.6),
    p("Goa Bass", "Psy Bass", fenv(0.0, 0.36, 0.05, 0.3), lenv(0.0, 0.42, 0.0, 0.3), osc1_freq=F16,
      osc2_freq=st(-12), detune=ct(5), vcf_freq=0.34, vcf_res=0.75, vcf_mod=0.52, vcf_kbd=1),
    p("Psy Sub Pluck", "Psy Bass", fenv(0.0, 0.3, 0.0, 0.3), lenv(0.0, 0.36, 0.0, 0.3), osc1_freq=F16,
      osc1_wave=PULSE, pulse_width=0.5, vcf_osc2=0, vcf_freq=0.27, vcf_res=0.5, vcf_mod=0.6),
    # ==== page 3, GROUP B: psy leads
    p("Goa Lead", "Psy Leads", fenv(0.0, 0.55, 0.4, 0.5), lenv(0.0, 0.6, 1.0, 0.5), VIBRATO, osc2_freq=st(7),
      detune=ct(5), vcf_freq=0.55, vcf_res=0.7, vcf_mod=0.45, portamento=0.25),
    p("Hypnotic Sync", "Psy Leads", fenv(0.0, 0.6, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.5), sync=1, osc2_freq=st(19),
      vcf_osc1=0, fm_osc2=1, fm_depth=0.55, lfo_rate=0.62, vcf_freq=0.65, vcf_res=0.4, vcf_mod=0.3),
    p("Twisted Lead", "Psy Leads", fenv(0.0, 0.55, 0.4, 0.5), lenv(0.0, 0.6, 1.0, 0.45), xmod=1,
      osc2_freq=st(12), vcf_freq=0.6, vcf_res=0.6, vcf_mod=0.4, portamento=0.2),
    p("Screaming Sync", "Psy Leads", fenv(0.0, 0.6, 0.6, 0.5), lenv(0.0, 0.6, 1.0, 0.5), unison=1, sync=1,
      osc2_freq=st(24), vcf_freq=0.7, vcf_res=0.5, vcf_mod=0.35),
    p("Laser Lead", "Psy Leads", fenv(0.0, 0.55, 0.5, 0.5), lenv(0.0, 0.6, 1.0, 0.45), osc1_wave=PULSE,
      pulse_width=0.8, osc2_wave=PULSE, osc2_freq=st(12), pwm_osc1=1, pwm_depth=0.3, lfo_rate=0.62,
      vcf_freq=0.65, vcf_res=0.55, vcf_mod=0.35, portamento=0.3),
    p("Acid Lead", "Psy Leads", fenv(0.0, 0.5, 0.2, 0.45), lenv(0.0, 0.6, 1.0, 0.45), vcf_osc2=0, vcf_freq=0.4,
      vcf_res=0.92, vcf_mod=0.5, vcf_kbd=1, portamento=0.3),
    p("Alien Voice", "Psy Leads", lenv(0.1, 0.6, 1.0, 0.5), xmod=1, osc2_freq=st(-7), fm_filter=1, lfo_wave=SH,
      fm_depth=0.3, lfo_rate=0.75, vcf_freq=0.5, vcf_res=0.7, vcf_mod=0.2),
    p("Trance Gate Lead", "Psy Leads", lenv(0.0, 0.6, 1.0, 0.4), detune=ct(8), fm_filter=1, lfo_wave=SQUARE,
      fm_depth=0.45, lfo_rate=0.75, vcf_freq=0.42, vcf_res=0.45, vcf_mod=0.15),
    # ==== page 3, GROUP C: psy atmospheres
    p("Dark Forest", "Psy Atmospheres", fenv(0.85, 0.85, 0.5, 0.85), lenv(0.8, 0.7, 1.0, 0.88), vcf_noise=1,
      detune=ct(8), fm_filter=1, fm_depth=0.35, lfo_rate=0.3, vcf_freq=0.33, vcf_res=0.7, vcf_mod=0.3),
    p("Deep Space", "Psy Atmospheres", fenv(0.85, 0.85, 0.6, 0.85), lenv(0.8, 0.75, 1.0, 0.9), osc2_freq=st(7),
      osc1_wave=PULSE, pwm_osc1=1, pwm_depth=0.4, lfo_rate=0.25, vcf_freq=0.42, vcf_res=0.5, vcf_mod=0.35),
    p("Temple", "Psy Atmospheres", fenv(0.8, 0.8, 0.6, 0.8), lenv(0.75, 0.7, 1.0, 0.85), xmod=1, osc2_freq=st(5),
      vcf_osc2=1, vcf_freq=0.5, vcf_res=0.4, vcf_mod=0.3),
    p("Shimmer", "Psy Atmospheres", fenv(0.7, 0.8, 0.6, 0.8), lenv(0.7, 0.7, 1.0, 0.85), osc2_freq=st(24),
      detune=ct(6), fm_filter=1, lfo_wave=SH, fm_depth=0.18, lfo_rate=0.85, vcf_freq=0.7, vcf_res=0.5,
      vcf_mod=0.2),
    p("Morning Mist", "Psy Atmospheres", fenv(0.8, 0.8, 0.6, 0.8), lenv(0.8, 0.7, 1.0, 0.85), vcf_osc1=0,
      vcf_osc2=0, vcf_noise=2, fm_filter=1, fm_depth=0.45, lfo_rate=0.2, vcf_freq=0.45, vcf_res=0.85,
      vcf_mod=0.2),
    p("Cave Drone", "Psy Atmospheres", fenv(0.85, 0.85, 0.5, 0.85), lenv(0.85, 0.75, 1.0, 0.9), osc1_freq=F16,
      osc2_freq=st(-5), xmod=1, vcf_freq=0.3, vcf_res=0.6, vcf_mod=0.35),
    p("Liquid Pad", "Psy Atmospheres", fenv(0.75, 0.8, 0.6, 0.8), PAD_L, osc1_wave=PULSE, osc2_wave=PULSE,
      pulse_width=0.4, pwm_osc1=1, pwm_osc2=1, pwm_depth=0.45, lfo_rate=0.3, osc2_freq=st(12), detune=ct(5),
      vcf_freq=0.55, vcf_res=0.6, vcf_mod=0.3),
    p("Ritual", "Psy Atmospheres", fenv(0.8, 0.8, 0.6, 0.8), lenv(0.75, 0.7, 1.0, 0.85), sync=1, osc2_freq=st(12),
      fm_osc2=1, fm_depth=0.4, lfo_rate=0.2, vcf_freq=0.5, vcf_res=0.45, vcf_mod=0.3),
    # ==== page 3, GROUP D: psy effects
    p("Noise Riser", "Psy FX", fenv(0.95, 0.9, 1.0, 0.8), lenv(0.6, 0.7, 1.0, 0.8), vcf_osc1=0, vcf_osc2=0,
      vcf_noise=2, vcf_freq=0.2, vcf_res=0.7, vcf_mod=0.8),
    p("Noise Sweep Down", "Psy FX", fenv(0.0, 0.85, 0.0, 0.8), lenv(0.0, 0.85, 0.0, 0.8), vcf_osc1=0, vcf_osc2=0,
      vcf_noise=2, vcf_freq=0.2, vcf_res=0.75, vcf_mod=0.8),
    p("Zap", "Psy FX", fenv(0.0, 0.35, 0.0, 0.35), lenv(0.0, 0.5, 0.0, 0.4), vcf_osc2=0, vcf_freq=0.2,
      vcf_res=0.9, vcf_mod=0.9),
    p("S/H Bleeps", "Psy FX", lenv(0.0, 0.6, 1.0, 0.45), osc1_wave=PULSE, osc2_wave=PULSE, osc2_freq=st(12),
      fm_osc1=1, fm_osc2=1, lfo_wave=SH, fm_depth=0.6, lfo_rate=0.8, vcf_freq=0.6, vcf_res=0.4, vcf_mod=0.2),
    p("S/H Filter", "Psy FX", lenv(0.0, 0.6, 1.0, 0.45), detune=ct(6), fm_filter=1, lfo_wave=SH, fm_depth=0.4,
      lfo_rate=0.75, vcf_freq=0.45, vcf_res=0.85, vcf_mod=0.15),
    p("Laser Shot", "Psy FX", fenv(0.0, 0.5, 0.0, 0.4), lenv(0.0, 0.55, 0.0, 0.4), sync=1, osc2_freq=st(36),
      vcf_osc1=0, fm_osc2=1, lfo_wave=SQUARE, fm_depth=0.6, lfo_rate=0.85, vcf_freq=0.6, vcf_res=0.5,
      vcf_mod=0.4),
    p("Cosmic Drip", "Psy FX", fenv(0.0, 0.4, 0.0, 0.4), lenv(0.0, 0.5, 0.0, 0.45), xmod=1, osc2_freq=st(31),
      vcf_osc2=0, vcf_freq=0.6, vcf_res=0.9, vcf_mod=0.35),
    p("Siren", "Psy FX", lenv(0.0, 0.6, 1.0, 0.5), fm_osc1=1, fm_osc2=1, fm_depth=0.8, lfo_rate=0.45,
      vcf_freq=0.6, vcf_res=0.3, vcf_mod=0.2),

    # ==== page 4, GROUP A: brass again
    p("Eighties Brass", "Brass II", fenv(0.35, 0.55, 0.55, 0.5), lenv(0.25, 0.6, 0.95, 0.5), detune=ct(8),
      vcf_freq=0.46, vcf_res=0.2, vcf_mod=0.5),
    p("Soft Horns", "Brass II", fenv(0.55, 0.65, 0.5, 0.55), lenv(0.4, 0.6, 0.9, 0.55), detune=ct(5),
      vcf_freq=0.38, vcf_res=0.15, vcf_mod=0.35),
    p("Synth Trumpet", "Brass II", fenv(0.42, 0.6, 0.5, 0.5), lenv(0.3, 0.6, 0.95, 0.45), VIBRATO,
      osc2_freq=st(12), vcf_osc2=1, vcf_freq=0.45, vcf_res=0.35, vcf_mod=0.5, portamento=0.12),
    p("Brass Pad", "Brass II", fenv(0.7, 0.7, 0.55, 0.65), lenv(0.6, 0.7, 1.0, 0.65), detune=ct(7),
      vcf_freq=0.4, vcf_res=0.2, vcf_mod=0.45),
    p("Punch Brass", "Brass II", fenv(0.2, 0.45, 0.4, 0.45), lenv(0.15, 0.55, 0.85, 0.45), detune=ct(6),
      vcf_freq=0.42, vcf_res=0.3, vcf_mod=0.6),
    p("Brass Octaves", "Brass II", BRASS_F, BRASS_L, osc1_freq=F16, osc2_freq=st(0), detune=ct(6),
      vcf_freq=0.45, vcf_res=0.25, vcf_mod=0.5),
    p("Overtone Brass", "Brass II", BRASS_F, BRASS_L, osc2_freq=st(19), vcf_osc2=1, vcf_freq=0.44, vcf_res=0.3,
      vcf_mod=0.45),
    p("Wide Brass", "Brass II", BRASS_F, BRASS_L, detune=ct(14), vcf_freq=0.44, vcf_res=0.2, vcf_mod=0.45),
    # ==== page 4, GROUP B: strings and pads again
    p("Analog Strings", "Strings & Pads II", fenv(0.6, 0.7, 0.8, 0.7), STRING_L, osc1_wave=PULSE,
      pulse_width=0.2, pwm_osc1=1, pwm_depth=0.3, lfo_rate=0.45, detune=ct(7), vcf_freq=0.6, vcf_res=0.1,
      vcf_mod=0.15),
    p("Arctic Choir", "Strings & Pads II", fenv(0.7, 0.8, 0.6, 0.8), PAD_L, osc1_wave=PULSE, pwm_osc1=1,
      pwm_depth=0.35, lfo_rate=0.4, vcf_noise=1, vcf_freq=0.52, vcf_res=0.55, vcf_mod=0.25),
    p("Glacier", "Strings & Pads II", fenv(0.8, 0.85, 0.5, 0.85), PAD_L, osc2_freq=st(12), detune=ct(5),
      fm_filter=1, fm_depth=0.2, lfo_rate=0.25, vcf_freq=0.5, vcf_res=0.5, vcf_mod=0.3),
    p("Silk Pad", "Strings & Pads II", fenv(0.7, 0.8, 0.6, 0.8), PAD_L, osc1_wave=PULSE, osc2_wave=PULSE,
      pwm_osc2=1, pwm_depth=0.4, lfo_rate=0.35, detune=ct(6), vcf_freq=0.45, vcf_res=0.2, vcf_mod=0.25),
    p("Fifth Pad", "Strings & Pads II", fenv(0.75, 0.8, 0.6, 0.8), PAD_L, osc2_freq=st(7), detune=ct(4),
      vcf_freq=0.46, vcf_res=0.3, vcf_mod=0.3),
    p("Dusk Pad", "Strings & Pads II", fenv(0.9, 0.85, 0.4, 0.85), PAD_L, detune=ct(8), vcf_freq=0.32,
      vcf_res=0.65, vcf_mod=0.5),
    p("Wide Strings", "Strings & Pads II", fenv(0.6, 0.7, 0.8, 0.7), STRING_L, osc2_freq=st(12), detune=ct(12),
      vcf_freq=0.62, vcf_res=0.15, vcf_mod=0.2),
    p("Frozen Lake", "Strings & Pads II", fenv(0.8, 0.8, 0.6, 0.8), PAD_L, fm_filter=1, lfo_wave=SH,
      fm_depth=0.2, lfo_rate=0.3, detune=ct(6), vcf_freq=0.5, vcf_res=0.5, vcf_mod=0.25),
    # ==== page 4, GROUP C: plucks and arps
    p("Pluck", "Plucks", PLUCK_F, PLUCK_L, detune=ct(6), vcf_freq=0.4, vcf_res=0.4, vcf_mod=0.55),
    p("Arp Pluck", "Plucks", fenv(0.0, 0.42, 0.0, 0.4), lenv(0.0, 0.5, 0.0, 0.4), osc1_wave=PULSE,
      pulse_width=0.6, vcf_osc2=0, vcf_freq=0.45, vcf_res=0.55, vcf_mod=0.5),
    p("Glass Pluck", "Plucks", fenv(0.0, 0.5, 0.0, 0.5), lenv(0.0, 0.6, 0.0, 0.55), xmod=1, osc2_freq=st(24),
      vcf_osc2=0, vcf_freq=0.65, vcf_res=0.2, vcf_mod=0.3),
    p("Sync Pluck", "Plucks", fenv(0.0, 0.45, 0.0, 0.45), lenv(0.0, 0.55, 0.0, 0.45), sync=1, osc2_freq=st(12),
      vcf_osc1=0, vcf_freq=0.5, vcf_res=0.35, vcf_mod=0.4),
    p("Marimba", "Plucks", fenv(0.0, 0.42, 0.0, 0.4), lenv(0.0, 0.52, 0.0, 0.45), osc1_wave=PULSE,
      osc2_wave=PULSE, osc2_freq=st(24), vcf_osc2=1, vcf_freq=0.55, vcf_res=0.3, vcf_mod=0.25),
    p("Harp", "Plucks", fenv(0.0, 0.6, 0.0, 0.6), lenv(0.0, 0.75, 0.0, 0.7), osc2_freq=st(12), vcf_osc2=1,
      vcf_freq=0.5, vcf_res=0.2, vcf_mod=0.45),
    p("Kalimba", "Plucks", fenv(0.0, 0.42, 0.0, 0.4), lenv(0.0, 0.52, 0.0, 0.45), xmod=1, osc2_freq=st(19),
      vcf_osc2=0, vcf_freq=0.5, vcf_res=0.5, vcf_mod=0.3),
    p("Square Arp", "Plucks", fenv(0.0, 0.4, 0.0, 0.4), lenv(0.0, 0.5, 0.0, 0.4), osc1_wave=PULSE, vcf_osc2=0,
      vcf_freq=0.5, vcf_res=0.6, vcf_mod=0.4),
    # ==== page 4, GROUP D: effects
    p("Wind", "Effects", lenv(0.7, 0.7, 1.0, 0.85), vcf_osc1=0, vcf_osc2=0, vcf_noise=2, fm_filter=1,
      fm_depth=0.35, lfo_rate=0.25, vcf_freq=0.5, vcf_res=0.85, vcf_mod=0.0),
    p("Surf", "Effects", lenv(0.5, 0.7, 1.0, 0.8), vcf_osc1=0, vcf_osc2=0, vcf_noise=2, fm_filter=1,
      fm_depth=0.5, lfo_rate=0.15, vcf_freq=0.45, vcf_res=0.3, vcf_mod=0.0),
    p("Thunder", "Effects", fenv(0.0, 0.9, 0.0, 0.9), lenv(0.0, 0.9, 0.0, 0.9), vcf_noise=2, osc1_freq=F16,
      osc1_wave=PULSE, vcf_osc2=0, vcf_freq=0.25, vcf_res=0.4, vcf_mod=0.6),
    p("Computer", "Effects", lenv(0.0, 0.6, 1.0, 0.4), osc1_wave=PULSE, osc2_wave=PULSE, osc2_freq=st(7),
      fm_osc1=1, fm_osc2=1, lfo_wave=SH, fm_depth=0.7, lfo_rate=0.9, vcf_freq=0.6, vcf_res=0.3, vcf_mod=0.2),
    p("UFO", "Effects", lenv(0.3, 0.6, 1.0, 0.6), xmod=1, osc2_freq=st(7), fm_osc1=1, fm_osc2=1, fm_depth=0.6,
      lfo_rate=0.75, vcf_freq=0.6, vcf_res=0.5, vcf_mod=0.2),
    p("Steam", "Effects", lenv(0.2, 0.7, 0.0, 0.6), vcf_osc1=0, vcf_osc2=0, vcf_noise=2, vcf_freq=0.8,
      vcf_res=0.3, vcf_mod=0.0),
    p("Bubbles", "Effects", lenv(0.0, 0.6, 1.0, 0.45), osc1_wave=PULSE, vcf_osc2=0, fm_filter=1, lfo_wave=SH,
      fm_depth=0.5, lfo_rate=0.85, vcf_freq=0.45, vcf_res=0.9, vcf_mod=0.0),
    p("Space Station", "Effects", fenv(0.8, 0.85, 0.6, 0.85), lenv(0.75, 0.75, 1.0, 0.85), xmod=1, sync=1,
      osc2_freq=st(31), fm_osc2=1, fm_depth=0.5, lfo_rate=0.3, vcf_noise=1, vcf_freq=0.5, vcf_res=0.6,
      vcf_mod=0.3),
]


def value_text(v):
    return ("%.4f" % v).rstrip("0").rstrip(".")


def write_bank(path, name, presets):
    lines = ['<?xml version="1.0" encoding="UTF-8"?>', '', '<PolarisBank name="%s">' % sax.escape(name)]
    for preset_name, kind, changes in presets:
        lines.append('  <Preset name="%s">' % sax.escape(preset_name))
        for key in PLAIN:
            if key in changes and abs(float(changes[key]) - float(PLAIN[key])) > 1e-6:
                lines.append('    <p id="%s" v="%s"/>' % (key, value_text(float(changes[key]))))
        lines.append('  </Preset>')
    lines.append('</PolarisBank>')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("written %s (%d presets)" % (path, len(presets)))


def check(presets):
    names = set()
    for preset_name, kind, changes in presets:
        if preset_name in names:
            raise SystemExit("two presets are called %s" % preset_name)
        names.add(preset_name)
        for key, value in changes.items():
            if key not in PLAIN:
                raise SystemExit("%s: unknown parameter %s" % (preset_name, key))
            top = SWITCHES.get(key, 1.0)
            if not 0.0 <= float(value) <= top:
                raise SystemExit("%s: %s = %s is out of 0 ... %s" % (preset_name, key, value, top))
            if key in SWITCHES and float(value) != int(value):
                raise SystemExit("%s: %s is a switch, %s is not one of its positions" % (preset_name, key, value))
        sound = dict(PLAIN, **changes)
        if sound["vcf_osc1"] == 0 and sound["vcf_osc2"] == 0 and sound["vcf_noise"] == 0:
            raise SystemExit("%s: nothing goes into the filter: it makes no sound" % preset_name)
    if len(presets) != 128:
        raise SystemExit("the bank has %d presets, not 128" % len(presets))


# The factory banks, one a kind of sound: a file, a name, the kinds of the list above it is made of, and the programs
# of the mixed kinds (Sync & X-Mod, Unison, Strings & Pads II) that go to it by their sound
BANKS = [
    ("01_Brass", "Brass", ["Brass", "Brass II"], ["Sync Brass", "Unison Brass"]),
    ("02_Strings", "Strings", ["Strings"], ["Analog Strings", "Wide Strings", "Arctic Choir"]),
    ("03_Pads", "Pads", ["Pads"], ["Glacier", "Silk Pad", "Fifth Pad", "Dusk Pad", "Frozen Lake", "Cross Pad"]),
    ("04_Keys", "Keys", ["Keys"], ["X-Mod Bell"]),
    ("05_Plucks", "Plucks", ["Plucks"], []),
    ("06_Leads", "Leads", ["Leads"], ["Sync Sweep", "Sync Lead", "Laser Sync", "Unison Saw", "Unison Square",
                                      "Unison Sync", "Unison X-Mod", "Unison Glide", "Unison Pulse"]),
    ("07_Bass", "Bass", ["Bass"], ["X-Mod Growl", "Unison Sub"]),
    ("08_FX", "FX", ["Effects"], ["Ring Metal"]),
    ("09_Psytrance", "Psytrance", ["Psy Bass", "Psy Leads", "Psy Atmospheres", "Psy FX"], []),
]


if __name__ == "__main__":
    check(PRESETS)
    by_name = {preset[0]: preset for preset in PRESETS}
    placed = []
    for stem, name, kinds, more in BANKS:
        bank = [preset for kind in kinds for preset in PRESETS if preset[1] == kind]
        for program in more:
            if program not in by_name:
                raise SystemExit("the bank %s names %s, which is not in the list" % (name, program))
            bank.append(by_name[program])
        # a bank is one page of the programmer at most: GROUP A ... D, PROGRAM 1 ... 8
        if not 0 < len(bank) <= 32:
            raise SystemExit("the bank %s has %d programs" % (name, len(bank)))
        placed += [preset[0] for preset in bank]
        write_bank(os.path.join("data", "banks", stem + ".polarisbank"), name, bank)
    twice = sorted(set(n for n in placed if placed.count(n) > 1))
    missing = sorted(set(by_name) - set(placed))
    if twice or missing:
        raise SystemExit("in two banks: %s; in none: %s" % (", ".join(twice) or "-", ", ".join(missing) or "-"))
