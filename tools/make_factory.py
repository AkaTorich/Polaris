# Polaris: writes the factory banks, data/banks/NN_<name>.polarisbank: 512 programs in eleven banks, one a kind of
# sound - Brass, Strings, Pads, Keys, Plucks, Leads, Bass, FX, Psytrance, Organs, Bells. Every program is set by hand
# (tools/factory/bNN_<name>.py, written with the helpers of tools/factory/sound.py); nothing is made by a formula but
# its VOLUME: every program is played on the engine and its VOLUME set so that all of them are equally loud.
#   python tools/make_factory.py           writes the banks with the loudness measured before (factory/levels.tsv)
#   python tools/make_factory.py --level   plays every program anew first (needs the built PolarisTest), then writes
#   python tools/make_factory.py --check   plays the factory programs as the built plugin carries them: how far each
#                                          is from the loudness aimed at
# (from the project's folder). The script checks every value against its range, that something is fed to the filter,
# that the loudness envelope lets the sound through, that no two programs share a name and that there are 512.
#
# The loudness: a program is played as its kind is played (the bank's phrase, or its own: tests/loudness.h) with
# VOLUME all the way up; the loudest 200 ms (LUFS) and the peak are kept in factory/levels.tsv beside a stamp of the
# program's knobs. VOLUME is then turned down to TARGET, or as far as keeps the peak under CEILING; a program too
# quiet to reach TARGET stays all the way up. A program whose knobs were changed since has another stamp: --level.
import hashlib
import importlib
import os
import subprocess
import sys
import xml.sax.saxutils as sax

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

from factory.sound import PLAIN, SWITCHES  # noqa: E402

BANKS = ["b01_brass", "b02_strings", "b03_pads", "b04_keys", "b05_plucks", "b06_leads", "b07_bass", "b08_fx",
         "b09_psytrance", "b10_organs", "b11_bells"]
TOTAL = 512
PHRASES = ("bass", "roll", "lead", "keys", "chord", "pad", "fx")

TARGET = -16.0                  # LUFS, the loudest 200 ms of the phrase
CEILING = -1.0                  # dB of full scale, the phrase's peak
LEVELS = os.path.join(HERE, "factory", "levels.tsv")
TEST = os.path.join(PROJECT, "build", "PolarisTest_artefacts", "Release", "PolarisTest.exe")
WORK = os.path.join(PROJECT, "build", "factory")


def value_text(v):
    return ("%.4f" % v).rstrip("0").rstrip(".")


def stamp_of(changes, play):
    """the program's knobs but VOLUME and the phrase it is played with, as a short stamp"""
    sound = dict(PLAIN, **changes)
    text = play + " " + " ".join("%s=%s" % (key, value_text(float(sound[key]))) for key in PLAIN if key != "volume")
    return hashlib.md5(text.encode("ascii")).hexdigest()[:10]


def load(only=None):
    """the banks: (file stem, name, [(program's name, phrase, changes)])"""
    banks = []
    for module_name in BANKS:
        if only and module_name not in only:
            continue
        module = importlib.import_module("factory." + module_name)
        programs = [(name, play or module.PLAY, changes) for name, play, changes in module.PRESETS]
        banks.append((module.FILE, module.NAME, programs))
    return banks


def check(banks, whole=True):
    names = set()
    count = 0
    for stem, bank_name, programs in banks:
        if not 0 < len(programs) <= 64:
            raise SystemExit("the bank %s has %d programs" % (bank_name, len(programs)))
        for name, play, changes in programs:
            count += 1
            if name in names:
                raise SystemExit("two programs are called %s" % name)
            names.add(name)
            if len(name) > 24:
                raise SystemExit("%s: the name is longer than 24 letters" % name)
            if play.split(":")[0] not in PHRASES:
                raise SystemExit("%s: no phrase %s" % (name, play))
            for key, value in changes.items():
                if key not in PLAIN:
                    raise SystemExit("%s: unknown parameter %s" % (name, key))
                top = SWITCHES.get(key, 1.0)
                if not 0.0 <= float(value) <= top:
                    raise SystemExit("%s: %s = %s is out of 0 ... %s" % (name, key, value, top))
                if key in SWITCHES and float(value) != int(value):
                    raise SystemExit("%s: %s is a switch, %s is not one of its positions" % (name, key, value))
            if "volume" in changes:
                raise SystemExit("%s: VOLUME is set by the loudness, not by hand" % name)
            sound = dict(PLAIN, **changes)
            if sound["vcf_osc1"] == 0 and sound["vcf_osc2"] == 0 and sound["vcf_noise"] == 0:
                raise SystemExit("%s: nothing goes into the filter: it makes no sound" % name)
            # the VCA passes nothing under a junction's voltage, 0.12 of the envelope: a held note must stay above
            # it, or die away slowly enough to be heard (the decay's 95 % in at least 0.15 s)
            decay = 0.003 * 5000.0 ** sound["lenv_d"]
            if sound["lenv_s"] < 0.3 and decay < 0.15:
                raise SystemExit("%s: the loudness envelope shuts in %.0f ms: it is a click" % (name, decay * 707))
            if 0.12 < sound["lenv_s"] < 0.3:
                raise SystemExit("%s: the loudness sustain %.2f is hardly heard" % (name, sound["lenv_s"]))
    if whole and count != TOTAL:
        raise SystemExit("there are %d programs, not %d" % (count, TOTAL))


def plan_line(name, play, changes, volume):
    sound = dict(changes, volume=volume)
    return "%s\t%s\t%s" % (name, play, " ".join("%s=%s" % (key, value_text(float(sound[key])))
                                                  for key in PLAIN if key in sound))


def write_plan(path, banks, volumes=None):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        for stem, bank_name, programs in banks:
            for name, play, changes in programs:
                f.write(plan_line(name, play, changes, 1.0 if volumes is None else volumes[name]) + "\n")


def read_results(path):
    """name -> (loudest LUFS, peak dB, bright dB, heard after s)"""
    results = {}
    with open(path, encoding="utf-8") as f:
        for row in f:
            cells = row.rstrip("\n").split("\t")
            if len(cells) >= 5 and cells[1] != "broken":
                results[cells[0]] = tuple(float(c) for c in cells[1:5])
            elif len(cells) >= 2:
                raise SystemExit("%s: the engine gave no numbers" % cells[0])
    return results


def run_test(mode, plan, out):
    if not os.path.exists(TEST):
        raise SystemExit("PolarisTest is not built: %s" % TEST)
    # the files by their names alone, from their folder: the program reads its arguments in the system's code page
    done = subprocess.run([TEST, mode, os.path.basename(plan), os.path.basename(out)], cwd=WORK)
    if done.returncode != 0:
        raise SystemExit("PolarisTest %s failed" % mode)


def read_levels():
    levels = {}
    if os.path.exists(LEVELS):
        with open(LEVELS, encoding="utf-8") as f:
            for row in f:
                cells = row.rstrip("\n").split("\t")
                if not row.startswith("#") and len(cells) >= 6:
                    levels[cells[0]] = (cells[1],) + tuple(float(c) for c in cells[2:6])
    return levels


def measure(banks, every, keep_others=False):
    """plays the programs with VOLUME all the way up and keeps what was measured (`every`: all of them, not only
    those whose knobs were changed since they were played)"""
    known = read_levels()
    todo = [(stem, bank_name, [program for program in programs
                               if every or known.get(program[0], ("",))[0] != stamp_of(program[2], program[1])])
            for stem, bank_name, programs in banks]
    count = sum(len(programs) for stem, bank_name, programs in todo)
    if count:
        plan, out = os.path.join(WORK, "plan.tsv"), os.path.join(WORK, "loudness.tsv")
        write_plan(plan, todo)
        run_test("--loudness", plan, out)
        results = read_results(out)
        for stem, bank_name, programs in todo:
            for name, play, changes in programs:
                known[name] = (stamp_of(changes, play),) + results[name]
    with open(LEVELS, "w", encoding="utf-8", newline="\n") as f:
        f.write("# name, the stamp of its knobs, and with VOLUME all the way up: the loudest 200 ms (LUFS), the peak "
                "(dB of full scale), the share above 2 kHz (dB), seconds until it is heard\n")
        written = set()
        for stem, bank_name, programs in banks:
            for name, play, changes in programs:
                f.write("%s\t%s\t%s\n" % (name, known[name][0], "\t".join("%.2f" % v for v in known[name][1:])))
                written.add(name)
        # a look at some banks only leaves the others' figures as they are
        for name in sorted(set(known) - written) if keep_others else []:
            f.write("%s\t%s\t%s\n" % (name, known[name][0], "\t".join("%.2f" % v for v in known[name][1:])))
    print("%d programs played" % count)


def volume_for(loudest, peak):
    """VOLUME's knob and the dB it turns the program down by: to TARGET, the peak kept under CEILING"""
    down = min(0.0, TARGET - loudest, CEILING - peak)
    gain = 10.0 ** (down / 20.0)
    return round((5.0 * gain + 0.6) / 5.6, 4), down


def volumes_of(banks):
    levels = read_levels()
    volumes, stale = {}, []
    for stem, bank_name, programs in banks:
        for name, play, changes in programs:
            if name not in levels or levels[name][0] != stamp_of(changes, play):
                stale.append(name)
            else:
                volumes[name] = volume_for(levels[name][1], levels[name][2])[0]
    if stale:
        raise SystemExit("%d programs were not played since they were set (%s ...): python tools/make_factory.py --level"
                         % (len(stale), ", ".join(stale[:5])))
    return volumes


def report(banks, each=False):
    levels = read_levels()
    print("%-10s %4s  %-18s %-15s" % ("bank", "", "LUFS at full VOLUME", "VOLUME"))
    for stem, bank_name, programs in banks:
        rows = [(name, play) + levels[name][1:] + volume_for(levels[name][1], levels[name][2]) for name, play, changes in programs]
        loud = [r[2] for r in rows]
        knobs = [r[6] for r in rows]
        short = [(r[0], TARGET - r[2]) for r in rows if r[2] < TARGET - 0.05]
        capped = [r[0] for r in rows if CEILING - r[3] < min(0.0, TARGET - r[2]) - 0.05]
        print("%-10s %4d  %6.1f ... %6.1f   %5.2f ... %4.2f   %d under the target, %d held by the peak"
              % (bank_name, len(rows), min(loud), max(loud), min(knobs), max(knobs), len(short), len(capped)))
        if each:
            for name, play, loudest, peak, bright, heard, knob, down in rows:
                print("      %-24s %-8s %6.1f LUFS  peak %6.1f  bright %6.1f  heard %4.2f s  VOLUME %.2f"
                      % (name, play, loudest, peak, bright, heard, knob))
        else:
            for name, by in sorted(short, key=lambda s: -s[1]):
                print("      %-24s %.1f dB under" % (name, by))


def write_bank(path, bank_name, programs, volumes):
    lines = ['<?xml version="1.0" encoding="UTF-8"?>', '', '<PolarisBank name="%s">' % sax.escape(bank_name)]
    for name, play, changes in programs:
        sound = dict(changes, volume=volumes[name])
        lines.append('  <Preset name="%s">' % sax.escape(name))
        for key in PLAIN:
            if key in sound and abs(float(sound[key]) - float(PLAIN[key])) > 1e-6:
                lines.append('    <p id="%s" v="%s"/>' % (key, value_text(float(sound[key]))))
        lines.append('  </Preset>')
    lines.append('</PolarisBank>')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("written %s (%d programs)" % (os.path.relpath(path, PROJECT), len(programs)))


def check_built(banks, volumes):
    """the factory programs as the built plugin plays them, against what was aimed at"""
    plan, out = os.path.join(WORK, "plan_built.tsv"), os.path.join(WORK, "levels_built.tsv")
    write_plan(plan, banks, volumes)
    run_test("--levels", plan, out)
    results = read_results(out)
    levels = read_levels()
    worst = []
    for stem, bank_name, programs in banks:
        for name, play, changes in programs:
            aimed = levels[name][1] + volume_for(levels[name][1], levels[name][2])[1]
            worst.append((abs(results[name][0] - aimed), name, results[name][0], aimed))
    worst.sort(reverse=True)
    loud = [results[name][0] for stem, bank_name, programs in banks for name, play, changes in programs]
    off = sorted(w[0] for w in worst)
    middle, most = off[len(off) // 2], off[len(off) * 95 // 100]
    print("as the plugin plays them: %.1f ... %.1f LUFS; half of them within %.2f dB of what was aimed at, "
          "95 of 100 within %.2f dB; the furthest:" % (min(loud), max(loud), middle, most))
    for apart, name, got, aimed in worst[:8]:
        print("      %-24s %.2f LUFS, aimed at %.2f" % (name, got, aimed))
    # A program is not as loud twice: the plugin goes on from the program before it - the LFO where it stood, other
    # cards, oscillators in other phases - and a random LFO or a resonance swept over two beating oscillators lands
    # a few dB apart every time. So the whole is judged, not the single program.
    if middle > 0.7 or most > 3.0 or worst[0][0] > 6.0:
        raise SystemExit("the plugin does not play the banks as they were levelled: build it with these banks first")


if __name__ == "__main__":
    # --only b01_brass,b02_strings: a look at some banks while they are being set (nothing is written)
    only = None
    if "--only" in sys.argv:
        only = sys.argv[sys.argv.index("--only") + 1].split(",")
    banks = load(only)
    check(banks, whole=only is None)
    os.makedirs(WORK, exist_ok=True)
    if "--level" in sys.argv or only:
        measure(banks, every="--all" in sys.argv, keep_others=only is not None)
    volumes = volumes_of(banks)
    if only:
        report(banks, each=True)
    elif "--check" in sys.argv:
        check_built(banks, volumes)
    else:
        for stem, bank_name, programs in banks:
            write_bank(os.path.join(PROJECT, "data", "banks", stem + ".polarisbank"), bank_name, programs, volumes)
        report(banks)
