# Polaris

Polaris is a polyphonic synthesizer after the classic American polyphonic keyboard of 1979: a VST3 plugin, an Audio
Unit (macOS) and a standalone app, free for everyone. It has what the instrument had: 4, 6 or 8 voice cards, each with
two VCOs (sawtooth or pulse), X-MOD and SYNC, the two-pole low-pass filter, two ADSR envelopes and the VCA; one LFO with
sample and hold on the oscillators' pitch, the filter and the pulse width; polyphonic portamento, UNISON, HOLD, CHORD,
AUTO tune; the programmer of 32 programs a page; every voice with its own pan. The circuits are modelled from the
instrument's service manual (the voice card, the control board, the mother board), with the part values as the sheets
give them; the voice is built the way Expanse's is, and around it stands the engine of Vital (by Matt Tytel): its voice
handler, smoothed controls and decimator. The name, the mark and the front panel are Polaris's own.

Written on JUCE 8. The engine's framework comes from Vital, the ARP tab (its sequencer, piano roll and the Melody Atoms
generators) from Wanderer and Corpuscular; all are GPL v3, so Polaris is free software under the GNU GPL v3 as well:
whoever is given the plugin may ask for its source. The ARP tab, the memory of presets with its PRESETS tab and the
look made of pictures are shared by the synths of the line (Lyserginum, Wanderer, Expanse, Polaris).

Version 0.1.2. Author: AkaTorich, 2026.

## The panel

The panel is laid out as the instrument's own: a black case, light grey plates - MANUAL, CONTROL and MODULATION the
panel's whole height, OSCILLATORS, FILTER and ENVELOPES beside them with the long PROGRAMMER strip under those - and
the levers' dark plate at the lower left (the instrument has it beside its keyboard). Black knobs with a white line,
square black buttons with a red lamp in them.

- **MANUAL**: VOLUME (a preset keeps it: one voice is far quieter than eight on one key, and the factory programs
  are made equally loud with it); AUTO tunes every oscillator again (the output is off for a moment);
  HOLD keeps the notes played until it is pressed again; CHORD keeps the chord that HOLD holds and plays it from one
  key, moved by as far as the key is above the keyboard's lowest C (MIDI 36), as the owner's manual has it; HOLD
  leaves CHORD. MASTER TUNE: a semitone either way, in tune in its middle.
- **CONTROL:** PORTAMENTO (every voice glides on its own; all the way left none), UNISON (every card on one key, the
  lowest key held leads), OSC 2 DETUNE (a third of a semitone either way; its lamp is lit while it detunes).
- **MODULATION:** the LFO's RATE (0.1 ... 20 Hz) and its wave: SINE (the triangle, rounded by the depth's CA3080),
  SQUARE (it drops the pitch: the circuit's polarity), S/H (a value of the noise at every cycle). FREQUENCY: its DEPTH
  and where it goes, OSC 1, OSC 2, FILTER (the filter gets eight times what the oscillators get, as the resistors
  have it). PULSE WIDTH: its DEPTH, OSC 1, OSC 2.
- **OSCILLATORS:** 1 FREQUENCY in octave steps (16', 8', 4', 2'), its SAW or PULSE; PULSE WIDTH for both, 50 % at
  the left, 5 % at the right; X-MOD (OSC 2's ramp swings OSC 1's pitch, about two octaves); SYNC (OSC 2 starts again
  with OSC 1); 2 FREQUENCY in half steps from an octave below the key to four above; its SAW or PULSE.
- **FILTER:** FREQUENCY (ten octaves from 15 Hz), RESONANCE (all the way it rings long but does not sing by itself),
  MODULATION (how far the filter envelope opens it, up to ten octaves); what goes in: OSC 1, OSC 2 HALF or FULL,
  NOISE HALF or FULL; KBD: the key moves the filter.
- **ENVELOPES:** the filter's ATTACK, DECAY, SUSTAIN, RELEASE above, the loudness' below.
- **PROGRAMMER:** CASSETTE SAVE writes the bank that is playing as a file, LOAD adds a bank file to the banks;
  MANUAL leaves the programs (the panel plays as it stands); GROUP A ... D and PROGRAM 1 ... 8 choose among the 32
  programs of the bank's page that is playing; WRITE, then a GROUP and a PROGRAM, stores the sound in that slot of the
  User bank.
- **The levers' plate:** the pitch lever (springs back), the modulation lever (vibrato from the LFO's triangle),
  OSC 2 ONLY (the pitch lever bends only OSC 2), BEND NARROW (a whole step) or BROAD (an octave), TRANSPOSE (an
  octave down or up).

**The display** (in the black strip; the instrument has none) shows the program's slot and name and, while a control
moves, its value. The arrows beside it step through the presets. A click on it opens the menu: the presets, Save
Preset As, **Voice Cards** (how many are fitted, 4, 6 or 8; how far they differ: Off, New, Aged; each card's Pan), the
skin, Export Skin, and Precision (how finely the voices are stepped). A knob: drag up and down (Shift for fine),
wheel, double click for its rest position.

## Playing it

- **Keys** come from the host, the ARP tab or a MIDI keyboard. The voices are taken in turn (a key struck again goes
  back to its voice); a key past the last voice takes one over, which glides on from where it was. The sustain pedal
  and HOLD keep the notes. The pitch wheel and the mod wheel are the two levers (the levers in the window move with
  them).
- **The ARP tab:** an arpeggiator in front of the synth, with the Melody Atoms melody generators and a piano roll.
  With ON lit a held key is the tonic and the pattern plays from it; patterns are saved and loaded as files, and a
  pattern can be dragged out to the DAW as a MIDI clip or dropped in from it.
- **The PRESETS tab:** the memory. Down the left the factory banks, one a kind of sound (Brass, Strings, Pads, Keys,
  Plucks, Leads, Bass, FX, Psytrance, Organs, Bells), and your own; a click loads a place, a right click stores the panel's sound
  there or takes the place out. Under them: a new bank, banks and single presets as files, the panel stored as a new
  place, the plain sound, the factory sounds back. A preset keeps everything that makes the sound and what is played -
  every control, the voice cards, their pans and spread, the tuning, the levers' panel, and the ARP tab whole with its
  ON and LATCH (all but HOLD and CHORD) - so a bank or a preset file handed to someone plays the same. Its messages
  show at the right end of the tab strip.
- **The voice cards differ** as a real instrument's do: every card has its own spread of parts (drawn from its
  number, the same every time): tuning left after AUTO, pulse width, filter frequency and resonance, envelope times,
  VCA gain; and its oscillators slowly drift. AUTO tunes them again. Off makes them alike.
- **The factory banks:** 512 programs in eleven banks, one a kind of sound - Brass, Strings, Pads, Keys, Plucks,
  Leads, Bass, FX, Psytrance (its rolling basses, leads, acid lines, zaps, atmospheres and gated chords), Organs and
  Bells - a bank fills one or two pages of the programmer (GROUP A ... D, PROGRAM 1 ... 8). Every program is set by
  hand, and all of them are equally loud: each was played as its kind is played and its VOLUME turned to where it is
  as loud as the others, so VOLUME stands low on a many-voiced pad and high on a single dark bass.

## A look made of pictures (skins)

The window is a list of parts: every knob, button, slide switch, lever, lamp and the display is a part with a name. A
skin is a folder of pictures with a description of the parts: one still picture of the whole instrument and, for any
part by its name, a place, a size, pictures of its own, or none at all. **Export Skin** in the display's menu writes
the built-in look as such a folder to start from (every picture, a guide picture with every part's place and name, a
note on what to draw and the requests for a picture-making assistant). Draw the pictures in any program, choose the
skin in the menu's **Skin**; while it is on, the window reads its folder again whenever a picture in it changes.

## How it is modelled

Every VCO is the capacitor emptied by the exponential converter and filled again at the comparator's threshold, its
sawtooth and its pulse as the resistors divide them, X-MOD and SYNC as the card wires them; the filter is the two
CA3080 integrators with the damping OTA and its limiting diodes, solved sample by sample by Newton's method on the
zero-delay state-variable skeleton; the envelopes are the CEM3310's RC charge and discharges; the VCA opens a junction
above zero; the control board gives one LFO, one noise and the two depths to every card; the mother board's pans and
buses run out of room as the op-amps do. The voices run at 88 kHz or above and are brought down to the host's rate;
when nothing sounds, nothing is computed. The window repaints only the part that changed.

## Installation

The release holds the plugin for Windows, macOS and Linux and the standalone app.

1. Put the VST3 plugin into the system's VST3 folder; on macOS also the Audio Unit into the Audio Unit folder (the build
   is not signed: open it the first time with a right click and Open, or allow it in the system's security settings).
   The standalone app runs from anywhere.
2. Rescan the plugins in the DAW and load Polaris as an instrument.
3. The factory banks are built into the plugin: at its first start Polaris writes them, as bank files, into a Polaris
   folder in your Documents. Your banks, saved arps and skins are kept there too; WRITE and Save Preset As store into
   the User bank. The release also holds the skin OBX_Studio: put it among the skins there and choose it in the menu's
   Skin.
