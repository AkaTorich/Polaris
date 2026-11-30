# Polaris, the factory bank Bells: bells, chimes, metal bars and a few clangs. A bell here is a pulse with a second
# one far above it at a bell's interval (an octave and a fifth, two octaves and a third ...) or SYNC's hard
# harmonics, struck at once and left to ring for seconds after the key is let go. The clangs use X-MOD, which pushes
# OSC 1 off its pitch: they are percussion, not melody.
from .sound import *

FILE, NAME, PLAY = "11_Bells", "Bells", "keys"

PULSES = dict(osc1_wave=PULSE, osc2_wave=PULSE)
NOISE = dict(vcf_osc1=OFF, vcf_osc2=OFF, vcf_noise=FULL)

PRESETS = [
    # ---- bells and chimes: two pulses a bell's interval apart
    p("Polar Bells", PULSES, fenv(0.001, 1.2, part(0.2), 1.0), lenv(0.001, 3.5, 0.0, 2.5), osc2_freq=st(31),
      vcf_osc2=HALF, vcf_kbd=1, vcf_freq=hz(500), vcf_res=q(0.8), vcf_mod=sweep(1.6)),
    p("Celesta", PULSES, fenv(0.001, 0.3, part(0.2), 0.3), lenv(0.001, 1.4, 0.0, 1.0), osc1_freq=F4,
      osc2_freq=st(24), vcf_osc2=HALF, vcf_kbd=1, vcf_freq=hz(600), vcf_res=q(0.8), vcf_mod=sweep(1.2)),
    p("Glockenspiel", PULSES, fenv(0.001, 0.2, part(0.3), 0.3), lenv(0.001, 1.8, 0.0, 1.4), osc1_freq=F2,
      osc2_freq=st(43), vcf_osc2=HALF, vcf_kbd=1, vcf_freq=hz(1500), vcf_res=q(1.0), vcf_mod=sweep(0.8)),
    p("Vibraphone", PULSES, fenv(0.001, 0.6, part(0.4), 0.5), lenv(0.001, 4.0, 0.0, 2.0), osc2_freq=st(24),
      vcf_osc2=HALF, fm_filter=1, lfo_rate=rate(5.5), fm_depth=wob(0.5), vcf_kbd=1, vcf_freq=hz(350),
      vcf_res=q(0.8), vcf_mod=sweep(1.0)),
    p("Music Box", PULSES, fenv(0.001, 0.25, part(0.3), 0.3), lenv(0.001, 1.6, 0.0, 1.2), osc1_freq=F4,
      pulse_width=duty(30), osc2_freq=st(36), vcf_osc2=HALF, vcf_kbd=1, vcf_freq=hz(900), vcf_res=q(1.2),
      vcf_mod=sweep(1.0)),
    p("Tubular Bells", fenv(0.001, 2.0, part(0.3), 2.0), lenv(0.001, 5.0, 0.0, 3.5), osc1_wave=PULSE,
      pulse_width=duty(30), osc2_freq=st(7), vcf_kbd=1, vcf_freq=hz(520), vcf_res=q(2.0), vcf_mod=sweep(1.5)),
    p("Church Bell", fenv(0.001, 3.0, part(0.2), 3.0), lenv(0.001, 7.0, 0.0, 5.0), osc1_freq=F16,
      osc2_freq=st(-9), detune=ct(6), spread=AGED, vcf_kbd=1, vcf_freq=hz(300), vcf_res=q(1.2),
      vcf_mod=sweep(2.2)),
    p("Hand Bells", PULSES, fenv(0.001, 0.8, part(0.25), 0.8), lenv(0.001, 2.5, 0.0, 2.0), osc1_freq=F4,
      pulse_width=duty(40), osc2_freq=st(19), vcf_osc2=HALF, vcf_kbd=1, vcf_freq=hz(700), vcf_res=q(0.9),
      vcf_mod=sweep(1.2)),
    p("Tine Bell", PULSES, fenv(0.001, 0.4, part(0.2), 0.5), lenv(0.001, 2.0, 0.0, 1.2), osc2_freq=st(36),
      vcf_osc2=HALF, vcf_kbd=1, vcf_freq=hz(450), vcf_res=q(0.8), vcf_mod=sweep(1.4)),
    p("Door Chime", PULSES, fenv(0.001, 1.0, part(0.3), 1.0), lenv(0.001, 3.0, 0.0, 2.5), osc1_freq=F4,
      osc2_freq=st(28), vcf_osc2=HALF, vcf_kbd=1, vcf_freq=hz(650), vcf_res=q(0.8), vcf_mod=sweep(1.0)),
    p("Carillon", PULSES, fenv(0.001, 1.5, part(0.25), 1.5), lenv(0.001, 4.5, 0.0, 3.5), pulse_width=duty(30),
      osc2_freq=st(15), vcf_kbd=1, vcf_freq=hz(480), vcf_res=q(1.2), vcf_mod=sweep(1.6)),
    p("Singing Bowl", PULSES, fenv(0.02, 4.0, part(0.5), 4.0), lenv(0.02, 9.0, 0.0, 6.0), osc2_freq=st(19),
      vcf_osc2=HALF, detune=ct(4), fm_filter=1, lfo_rate=rate(0.8), fm_depth=wob(0.15), spread=EVEN,
      vcf_kbd=1, vcf_freq=hz(180), vcf_res=q(3.0), vcf_mod=sweep(0.8)),
    p("Bronze Bell", fenv(0.001, 1.8, part(0.25), 1.8), lenv(0.001, 5.0, 0.0, 3.5), osc2_wave=PULSE,
      osc2_freq=st(16), detune=ct(8), vcf_kbd=1, vcf_freq=hz(420), vcf_res=q(1.5), vcf_mod=sweep(1.8)),
    p("Tin Bell", PULSES, fenv(0.001, 0.2, part(0.3), 0.2), lenv(0.001, 0.9, 0.0, 0.7), osc1_freq=F4,
      pulse_width=duty(12), osc2_freq=st(34), vcf_osc2=HALF, vcf_kbd=1, vcf_freq=hz(1200), vcf_res=q(2.0),
      vcf_mod=sweep(0.8)),
    # ---- SYNC: metal in tune
    p("Crystal Bells", fenv(0.001, 0.8, part(0.3), 0.8), lenv(0.001, 3.0, 0.0, 2.2), sync=1, osc2_freq=st(31),
      vcf_osc1=OFF, vcf_kbd=1, vcf_freq=hz(600), vcf_res=q(1.2), vcf_mod=sweep(1.4)),
    p("Glass Bells", PULSES, fenv(0.001, 0.6, part(0.3), 0.7), lenv(0.001, 2.6, 0.0, 2.0), sync=1,
      osc2_freq=st(24), vcf_kbd=1, vcf_freq=hz(700), vcf_res=q(1.0), vcf_mod=sweep(1.2)),
    p("Steel Drum", fenv(0.001, 0.2, part(0.3), 0.25), lenv(0.001, 0.9, 0.0, 0.6), sync=1, osc1_wave=PULSE,
      osc2_freq=st(14), vcf_kbd=1, vcf_freq=hz(500), vcf_res=q(2.0), vcf_mod=sweep(1.6)),
    p("Tinkle", fenv(0.001, 0.12, part(0.3), 0.2), lenv(0.001, 0.7, 0.0, 0.6), sync=1, osc1_freq=F4,
      osc2_freq=st(38), vcf_osc1=OFF, vcf_kbd=1, vcf_freq=hz(1500), vcf_res=q(1.4), vcf_mod=sweep(0.8)),
    p("Bell Tower", fenv(0.001, 2.5, part(0.2), 2.5), lenv(0.001, 6.0, 0.0, 4.5), sync=1, osc1_freq=F16,
      osc2_freq=st(16), vcf_kbd=1, vcf_freq=hz(350), vcf_res=q(1.6), vcf_mod=sweep(2.0)),
    # ---- the filter rung: its resonance all the way, standing at a bell's partial over the key
    p("Ping Bell", fenv(0.001, 0.05, 0.0, 0.05), lenv(0.001, 1.5, 0.0, 1.2), vcf_osc2=OFF, spread=EVEN,
      vcf_kbd=1, vcf_freq=hz(477), vcf_res=q(24.0), vcf_mod=sweep(0.5)),
    p("Ice Bell", fenv(0.001, 0.3, 1.0, 0.3), lenv(0.001, 1.2, 0.0, 1.0), osc1_freq=F4, osc1_wave=PULSE,
      pulse_width=duty(10), vcf_osc2=OFF, spread=EVEN, vcf_kbd=1, vcf_freq=hz(706), vcf_res=q(24.0),
      vcf_mod=0.0),
    # ---- with the LFO
    p("Tremolo Bells", PULSES, fenv(0.001, 0.8, part(0.4), 0.8), lenv(0.001, 3.0, 0.0, 2.0), osc2_freq=st(24),
      vcf_osc2=HALF, fm_filter=1, lfo_rate=rate(8), fm_depth=wob(0.8), vcf_kbd=1, vcf_freq=hz(450),
      vcf_res=q(1.0), vcf_mod=sweep(1.2)),
    p("Shimmer Bells", PULSES, fenv(0.001, 1.0, part(0.3), 1.0), lenv(0.001, 3.5, 0.0, 2.5),
      pulse_width=duty(35), pwm_osc2=1, pwm_depth=pwm(10), lfo_rate=rate(6), osc2_freq=st(24), detune=ct(6),
      vcf_kbd=1, vcf_freq=hz(550), vcf_res=q(0.9), vcf_mod=sweep(1.4)),
    p("Star Chimes", PULSES, fenv(0.001, 0.6, part(0.3), 0.6), lenv(0.001, 2.5, 0.0, 2.2), osc1_freq=F4,
      osc2_freq=st(31), vcf_osc2=HALF, fm_osc2=1, lfo_wave=SH, fm_depth=vib(40), lfo_rate=rate(12), vcf_kbd=1,
      vcf_freq=hz(900), vcf_res=q(1.2), vcf_mod=sweep(1.0)),
    p("Bell Choir", PULSES, fenv(0.08, 2.0, part(0.4), 2.0), lenv(0.08, 6.0, db(-9), 3.0), osc2_freq=st(19),
      vcf_osc2=HALF, detune=ct(5), spread=AGED, vcf_kbd=1, vcf_freq=hz(380), vcf_res=q(1.0),
      vcf_mod=sweep(1.4), play="pad"),
    # ---- noise through a ringing filter
    p("Sleigh Bells", NOISE, fenv(0.001, 0.3, 1.0, 0.3), lenv(0.001, 0.5, 0.0, 0.5), fm_filter=1, lfo_wave=SH,
      lfo_rate=rate(20), fm_depth=wob(0.5), vcf_freq=hz(7000), vcf_res=q(14.0), vcf_mod=0.0),
    p("Finger Cymbal", PULSES, fenv(0.001, 0.3, 1.0, 0.3), lenv(0.001, 1.8, 0.0, 1.5), osc1_freq=F2,
      pulse_width=duty(20), osc2_freq=st(47), vcf_osc2=HALF, vcf_noise=HALF, vcf_kbd=1, vcf_freq=hz(3000),
      vcf_res=q(6.0), vcf_mod=0.0),
    # ---- clangs: X-MOD
    p("Anvil", fenv(0.001, 0.15, part(0.3), 0.2), lenv(0.001, 0.6, 0.0, 0.5), xmod=1, osc1_wave=PULSE,
      osc2_freq=st(31), vcf_osc2=OFF, vcf_freq=hz(2500), vcf_res=q(2.0), vcf_mod=sweep(1.0)),
    p("Cow Bell", PULSES, fenv(0.001, 0.1, part(0.5), 0.1), lenv(0.001, 0.35, 0.0, 0.25), xmod=1,
      osc2_freq=st(7), vcf_freq=hz(900), vcf_res=q(3.0), vcf_mod=sweep(0.8)),
    p("Agogo", fenv(0.001, 0.12, part(0.4), 0.15), lenv(0.001, 0.5, 0.0, 0.4), xmod=1, osc1_freq=F4,
      osc2_freq=st(19), vcf_osc2=OFF, vcf_kbd=1, vcf_freq=hz(1200), vcf_res=q(2.5), vcf_mod=sweep(0.8)),
    p("Gamelan", fenv(0.001, 0.8, part(0.2), 1.0), lenv(0.001, 3.0, 0.0, 2.5), xmod=1, osc2_freq=st(26),
      vcf_osc2=HALF, vcf_kbd=1, vcf_freq=hz(400), vcf_res=q(1.5), vcf_mod=sweep(1.8)),
    p("Alarm Bell", fenv(0.001, 0.3, 1.0, 0.3), lenv(0.001, 0.6, 1.0, 0.8), xmod=1, osc1_freq=F4,
      osc2_freq=st(31), vcf_osc2=HALF, fm_filter=1, lfo_wave=SQUARE, lfo_rate=rate(14), fm_depth=wob(1.5),
      vcf_freq=hz(1500), vcf_res=q(2.0), vcf_mod=0.0),
]
