# Polaris, the factory bank Organs: drawbar, combo and pipe organs and the reeds blown by bellows. An organ here is
# two pulses or sawtooths at an organ's footages (OSC 1: 16' 8' 4' 2'; OSC 2 any interval: +12 is 4', +19 is 2 2/3',
# +7 is 5 1/3'), a filter that stands still, a loudness that is there at once and gone at once; the rotary speaker
# is the LFO on the pitch and the pulse width, the key click a blip of the filter envelope.
from .sound import *

FILE, NAME, PLAY = "10_Organs", "Organs", "chord"

STILL = dict(fenv(0.001, 0.3, 1.0, 0.1), vcf_mod=0.0)
KEYED = lenv(0.003, 0.5, 1.0, 0.04)
PULSES = dict(osc1_wave=PULSE, osc2_wave=PULSE)


def rotary(cents, hertz):
    return dict(fm_osc1=1, fm_osc2=1, fm_depth=vib(cents), lfo_rate=rate(hertz))


PRESETS = [
    # ---- drawbars
    p("Polar Organ", STILL, KEYED, PULSES, osc2_freq=st(12), vcf_freq=hz(1500), vcf_res=q(0.6)),
    p("Full Organ", STILL, KEYED, PULSES, osc1_freq=F16, osc2_freq=st(12), detune=ct(2), vcf_freq=hz(2500),
      vcf_res=q(0.7)),
    p("Jazz Organ", fenv(0.001, 0.03, 0.0, 0.05), lenv(0.002, 0.5, 1.0, 0.03), PULSES, osc1_freq=F16,
      osc2_freq=st(7), vcf_osc2=HALF, vcf_freq=hz(900), vcf_res=q(0.8), vcf_mod=sweep(1.6)),
    p("Rock Organ", STILL, KEYED, rotary(9, 6.6), osc1_wave=PULSE, pwm_osc1=1, pwm_depth=pwm(6),
      osc2_freq=st(12), vcf_freq=hz(3000), vcf_res=q(1.0)),
    p("Percussion Organ", fenv(0.001, 0.25, 0.0, 0.1), KEYED, PULSES, osc2_freq=st(19), vcf_osc2=HALF,
      vcf_freq=hz(800), vcf_res=q(0.9), vcf_mod=sweep(2.2)),
    p("Ballad Organ", STILL, lenv(0.01, 0.5, 1.0, 0.08), PULSES, rotary(5, 0.8), pwm_osc2=1, pwm_depth=pwm(6),
      osc2_freq=st(12), vcf_osc2=HALF, vcf_freq=hz(700), vcf_res=q(0.6)),
    p("Gospel Organ", fenv(0.001, 0.04, 0.0, 0.05), KEYED, PULSES, rotary(10, 6.8), pwm_osc1=1,
      pwm_depth=pwm(8), osc1_freq=F16, osc2_freq=st(12), vcf_freq=hz(2000), vcf_res=q(0.8), vcf_mod=sweep(1.4)),
    p("Drawbar Fifths", STILL, KEYED, PULSES, osc2_freq=st(19), vcf_freq=hz(1800), vcf_res=q(0.7)),
    p("Rotary Slow", STILL, KEYED, PULSES, rotary(6, 0.8), pulse_width=duty(45), pwm_osc1=1, pwm_osc2=1,
      pwm_depth=pwm(6), osc2_freq=st(12), vcf_freq=hz(1600), vcf_res=q(0.7)),
    p("Rotary Fast", STILL, KEYED, PULSES, rotary(10, 6.7), pulse_width=duty(45), pwm_osc1=1, pwm_osc2=1,
      pwm_depth=pwm(8), fm_filter=1, osc2_freq=st(12), vcf_freq=hz(1800), vcf_res=q(0.7)),
    # ---- combo and theatre organs
    p("Combo Organ", STILL, KEYED, PULSES, rotary(12, 6.5), pulse_width=duty(35), osc2_freq=st(12),
      vcf_freq=hz(4000), vcf_res=q(0.8)),
    p("Transistor Organ", STILL, KEYED, rotary(10, 6.0), osc2_freq=st(12), detune=ct(3), vcf_freq=hz(5000),
      vcf_res=q(0.9)),
    p("Theatre Organ", STILL, lenv(0.01, 0.5, 1.0, 0.1), rotary(14, 6.2), fm_filter=1, osc1_freq=F16,
      osc1_wave=PULSE, osc2_freq=st(12), vcf_osc2=HALF, vcf_freq=hz(1200), vcf_res=q(0.8)),
    # ---- pipes
    p("Church Organ", STILL, lenv(0.04, 0.5, 1.0, 0.25), osc2_freq=st(12), detune=ct(3), vcf_freq=hz(2000),
      vcf_res=q(0.7)),
    p("Pipe Organ", STILL, lenv(0.05, 0.5, 1.0, 0.3), osc1_freq=F16, osc2_freq=st(12), vcf_freq=hz(3000),
      vcf_res=q(0.7)),
    p("Cathedral Organ", STILL, lenv(0.06, 0.5, 1.0, 0.9), osc1_freq=F16, osc1_wave=PULSE,
      pulse_width=duty(45), osc2_freq=st(7), vcf_osc2=HALF, spread=AGED, vcf_freq=hz(1600), vcf_res=q(0.7)),
    p("Flute Stop", fenv(0.001, 0.08, 0.0, 0.1), lenv(0.03, 0.5, 1.0, 0.12), osc1_wave=PULSE, vcf_osc2=OFF,
      vcf_noise=HALF, vcf_kbd=1, vcf_freq=hz(140), vcf_res=q(0.9), vcf_mod=sweep(1.5)),
    p("Reed Stop", STILL, lenv(0.02, 0.5, 1.0, 0.1), osc1_wave=PULSE, pulse_width=duty(12), vcf_freq=hz(2500),
      vcf_res=q(1.2)),
    p("Positive", STILL, lenv(0.01, 0.5, 1.0, 0.08), PULSES, osc1_freq=F4, osc2_freq=st(24), vcf_osc2=HALF,
      vcf_freq=hz(3500), vcf_res=q(0.7)),
    p("Calliope", fenv(0.001, 0.1, 0.0, 0.1), lenv(0.02, 0.5, 1.0, 0.08), osc1_freq=F4, osc1_wave=PULSE,
      vcf_osc2=OFF, vcf_noise=HALF, fm_osc1=1, fm_depth=vib(6), lfo_rate=rate(6.5), vcf_kbd=1,
      vcf_freq=hz(600), vcf_res=q(1.2), vcf_mod=sweep(1.0)),
    # ---- bellows and reeds
    p("Harmonium", STILL, lenv(0.06, 0.5, 1.0, 0.12), osc2_wave=PULSE, pulse_width=duty(30), detune=ct(6),
      fm_filter=1, lfo_rate=rate(0.3), fm_depth=wob(0.2), vcf_freq=hz(900), vcf_res=q(0.8)),
    p("Accordion", STILL, lenv(0.04, 0.5, 1.0, 0.1), PULSES, pulse_width=duty(25), osc2_freq=st(12),
      detune=ct(11), vcf_freq=hz(1400), vcf_res=q(1.0)),
    p("Musette", STILL, lenv(0.03, 0.5, 1.0, 0.1), osc1_wave=PULSE, pulse_width=duty(20), detune=ct(18),
      vcf_freq=hz(1800), vcf_res=q(0.9)),
    p("Melodica", STILL, lenv(0.02, 0.5, 1.0, 0.08), CLOSE, osc1_wave=PULSE, pulse_width=duty(18),
      osc2_freq=st(12), vcf_osc2=HALF, fm_osc1=1, fm_osc2=1, fm_depth=vib(5), lfo_rate=rate(5.5), vcf_kbd=1,
      vcf_freq=hz(450), vcf_res=q(1.5)),
]
