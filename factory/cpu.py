#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Gate: the sound fits the FM-1's time. Every sound, eight voices held, on the cycle-modelled emulator
(FM1_STRICT: each instruction its measured cycles, the flash cache's misses): the interrupts (audio render,
key scan, USB) must stay below fixed instruction rates calibrated from the old 80% and 82% limits (D-142), counted over
14 whole audio periods (D-201).

  factory/cpu.py [APP]      (hello, companion or companion-smk37; after tools/build.py APP; APP's PRESETS encoder must step through the sounds,
                             starting on Basic's second, as hello does)

Each sound is chosen as a player does, one PRESETS click at a time (D-245: a turn of N clicks in one event reaches
the app as a few, so the sounds were never reached): in the companion through the Sound Browser, whose first click
opens it on the track's group, then every sound a child can pick there, and each drums kit on the drums track; the
sounds come from a run on the host that logs each one chosen, and each choice is checked on the host before it is
measured, so a label is the sound measured. Two passes: every sound with eight keys held; then four tracks at once (D-029): every sound on track 0 with four
keys held, and over MIDI the bass, two melody notes and a hi-hat (hello: channels 2, 3 and 10), eight voices in
four parts, so each part's per-block work is counted too. The SMK-37 has no MIDI IN jack for those notes: there only the
eight keys are played, and its tracks together are factory/cpu_scenes.py --smk37's (D-495)."""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from keyscript import smk_keys  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
EMU = ROOT / "third_party" / "fm1-emu" / "target" / "release" / "fm1-live"
BUDGET = 110_809_185                   # the old 80% line (D-142), measured over whole audio periods (D-201)
BUDGET_USB = 116_344_716               # the old 82% USB line (D-142); whole periods read it at 117,991,179: the stricter kept (D-201)
app = sys.argv[1] if len(sys.argv) > 1 else "hello"
out = ROOT / "build" / app
SMK = app == "companion-smk37"         # the SMK-37's build (D-495): the same sweep, its keys named its way for the emulator
START = 1                              # hello starts on Basic: Piano (index 1)
CLICK = 12                             # ms between two PRESETS clicks, each its own event (D-245)


def clicks(n, at=900):
    """n PRESETS clicks (negative: back), one event each, from `at` ms."""
    return [f"{at + CLICK * k}:e6:{'+1' if n > 0 else '-1'}" for k in range(abs(n))]


def host_sounds(keys, ms):
    """The sounds the app logged as chosen (D-245): [(ms, track, engine, preset)], from a run on the host."""
    d = ROOT / "work" / "cpu" / "host"
    d.mkdir(parents=True, exist_ok=True)
    (d / "log.txt").unlink(missing_ok=True)
    subprocess.run([str(out / "app-host"), "--ms", str(ms), "--keys", ",".join(keys), "--out", str(d)],
                   capture_output=True, check=True)
    got = []
    for ln in (d / "log.txt").read_text().splitlines():
        m = re.match(r"^(\d+) companion: sound (\d+)\t([^\t]*)\t(.*)$", ln)
        if m:
            got.append((int(m.group(1)), int(m.group(2)), m.group(3), m.group(4)))
    return got


def walk(prefix, track, n):
    """Every sound PRESETS reaches on `track` after `prefix` (keys before 1000 ms), one click at a time, until it comes
    round again, each choice checked on the host (the last sound chosen on the track is the one named):
    [(select keys, engine, preset)]."""
    got = [g for g in host_sounds(prefix + clicks(n, 1000), 1000 + CLICK * n + 500) if g[1] == track]
    found = [g[2:] for g in got if g[0] < 1000][-1:] + [g[2:] for g in got if g[0] >= 1000]
    # D-443. The first name alone can repeat before wrap (e.g. Dusty
    # also names the empty sample slots). Require every click and an
    # ordered repeat of at least eight choices, including the first.
    if len(found) != n + 1:
        sys.exit(f"cpu: track {track} logged {len(found)} choices for {n} turns plus the initial choice")
    period = next((k for k in range(1, len(found) - 7) if found[k:] == found[:-k]), None)
    if period is None:
        sys.exit(f"cpu: no verified browser wrap on track {track} in {n} turns")
    found = found[:period]
    sounds = [(prefix + clicks(k, 1000), en, pn) for k, (en, pn) in enumerate(found)]
    for sel, en, pn in sounds:
        last = [g[2:] for g in host_sounds(sel, int(sel[-1].split(":")[0]) + 200) if g[1] == track]
        if not last or last[-1] != (en, pn):
            sys.exit(f"cpu: {en}: {pn} not reached by {','.join(sel)} (got {last[-1] if last else 'nothing'})")
    return sounds


if app == "companion" or SMK:          # the Sound Browser on track 0 (its first click opens it), the kits on the drums track
    sounds = walk(["900:e6:+1"], 0, 300) + walk(["900:e1:+3"], 3, 20)
    if len(sounds) < (60 if SMK else 100):
        sys.exit(f"cpu: only {len(sounds)} sounds reached in the Sound Browser")
else:                                  # hello: PRESETS steps through every engine's presets from Basic: Piano
    sounds = [(clicks(i - START), *ln.split("\t")[2:4]) for i, ln in enumerate(subprocess.run(
        [str(out / "app-host"), "--list-sounds"], capture_output=True, text=True, check=True).stdout.splitlines())]
# D-291: FACTORY_CPU_SHARD=K/N measures every Nth sound from the Kth (CI runs the shards side by side, all N of them, so
# every sound is still measured); the companion's extra workloads run in shard 0. Unset: every sound, as before.
SHARD_K, SHARD_N = (int(v) for v in os.environ.get("FACTORY_CPU_SHARD", "0/1").split("/"))
sounds = sounds[SHARD_K::SHARD_N]
CHORD = ",".join(f"{1200 + 10 * i}:{n}@100" for i, n in enumerate(["C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5"]))
MIX = ",".join([f"{1200 + 10 * i}:{n}@100" for i, n in enumerate(["C4", "E4", "G4", "B4"])]
               + ["1250:m912D64", "1260:m924C64", "1270:m924F64", "1280:m992A64"])
# twelve voices (D-047): eight keys of the sound on track 0 and, over MIDI, the bass, two melody notes and a hi-hat
TWELVE = CHORD + ",1300:m912D64,1310:m924C64,1320:m924F64,1330:m992A64"
work = ROOT / "work" / "cpu"
(work / "work").mkdir(parents=True, exist_ok=True)


WHOLE = 14                             # audio periods measured (128 frames each at 44.1 kHz: 40.6 ms), D-201


def interrupt_rate(result):
    """The interrupts' instructions per second over WHOLE whole audio periods (FM1_ISR_WHOLE, D-201): from the first
    half of the audio buffer that starts in the last 40 ms, for their exact length in cycles, so where the window falls
    among the audio interrupts does not move the number (a 40 ms window cut them anywhere: +-1.5 %)."""
    counts = re.search(r"^FM1_ISR_WHOLE (\d+) (\d+) (\d+) (\d+)$", result.stdout, re.MULTILINE)
    if result.returncode or not counts:
        return None
    interrupts, total, cycles, hz = map(int, counts.groups())
    return interrupts * hz / cycles if 0 <= interrupts <= total and total > 0 and cycles > 0 else None


def rate_label(rate):
    return "missing measurement" if rate is None else f"{rate / 1_000_000:.6f} M ISR instructions/s"


def load(i, held=CHORD, usb=False):
    sel = sounds[i][0]
    late = max((int(e.split(":")[0]) for e in sel), default=900) - 900   # the keys go down once the sound is chosen,
    keys = ",".join(sel + [f"{int(t) + late}:{k}" for t, k in (e.split(":", 1) for e in held.split(","))])   # the window as long after them (D-091)
    # --usb: a cable in, as when the FM-1 is played from a computer: USB's interrupts are counted, and the firmware does
    # not retry the USB once a second (a 25 ms wait the model skips, which made one window in 25 look busier: D-091);
    # with usb the computer also records the FM-1's USB audio as it plays (D-130): its own pass, under BUDGET_USB (D-131)
    r = subprocess.run([str(EMU), "--usb", "--fwsc", str(out / f"{app}.fwsc"), "--shot", str(2000 + late)], cwd=work,
                       env=dict(os.environ, FM1_STRICT="1", FM1_ISR_WHOLE=str(WHOLE), FM1_BENCH_KEYS=smk_keys(keys) if SMK else keys,
                                **({"FM1_USB_WAV": str(work / f"usb{i}-{len(held)}.raw")} if usb else {})),
                       capture_output=True, text=True)   # usb: a computer recording the FM-1 over USB (D-130, D-131)
    (work / f"usb{i}-{len(held)}.raw").unlink(missing_ok=True)   # what the computer recorded: not kept
    return interrupt_rate(r)


with ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as pool:
    loads = list(pool.map(load, range(len(sounds))))
    mixes = list(pool.map(lambda i: load(i, MIX), range(len(sounds)))) if not SMK else []
    twelves = list(pool.map(lambda i: load(i, TWELVE), range(len(sounds)))) if not SMK else []
    usbs = list(pool.map(lambda i: load(i, CHORD, True), range(len(sounds))))
fails = 0
if app == "companion" and SHARD_K == 0:   # R-399 (ST-97): a drums track's four effects, eight keys sending to them all
    KEYS8 = ["F3", "F#3", "G3", "G#3", "A3", "A#3", "B3", "C4"]
    ev = ["900:e1:+3", "1000:F3@100", "1050:F3^"] + [f"{1100 + 60 * i}:EDIT" if j == 0 else f"{1130 + 60 * i}:EDIT^" for i in range(4) for j in range(2)]
    for i, k in enumerate(KEYS8):      # EDIT PAD FX: each key's DELAY and REVERB sends up (PUNCH and COLOR are 10 already)
        t = 1400 + 120 * i
        ev += [f"{t}:{k}@100", f"{t + 30}:{k}^", f"{t + 50}:e4:+5", f"{t + 70}:e5:+5"]
    ev += ["2400:HOME", "2430:HOME^", "2450:FX", "2480:FX^", "2500:e2:+6", "2520:e4:+5",       # PUNCH: COMP 6, CLIP 5
           "2600:FX", "2630:FX^", "2650:e2:+5", "2670:e3:+3", "2690:e4:+5", "2710:e5:+3",     # COLOR: all four
           "2800:FX", "2830:FX^", "2850:e3:+1", "2900:HOME", "2930:HOME^"]                    # SPACE: delay feedback
    for r in range(9):                 # the eight keys struck again every 100 ms, so all eight sound through the window
        ev += [f"{3000 + 100 * r + 5 * i}:{k}@100" for i, k in enumerate(KEYS8)] + [f"{3060 + 100 * r + 5 * i}:{k}^" for i, k in enumerate(KEYS8)]

    def drums_fx_rate(events, usb):
        keys = ",".join(sorted(events, key=lambda e: int(e.split(":")[0])))
        capture = work / "usb-drums-fx.raw"
        env = dict(os.environ, FM1_STRICT="1", FM1_ISR_WHOLE=str(WHOLE), FM1_BENCH_KEYS=keys)
        if usb:
            env["FM1_USB_WAV"] = str(capture)
        result = subprocess.run([str(EMU), "--usb", "--fwsc", str(out / f"{app}.fwsc"), "--shot", "3800"],
                                cwd=work, env=env, capture_output=True, text=True)
        if usb:
            capture.unlink(missing_ok=True)
        return interrupt_rate(result)

    rate = drums_fx_rate(ev, usb=True)
    ok = rate is not None and rate < BUDGET
    fails += not ok
    print(f"  {'ok  ' if ok else 'FAIL'} DRUMS with PUNCH, COLOR, DELAY and REVERB, eight keys sending to all four: {rate_label(rate)}")

    # K3 is reverb type. Send two separate clicks to go Room -> Plate -> Hall
    # before HOME returns to the drums page. Keep the existing workload above.
    hall_events = ev + ["2860:e4:+1", "2880:e4:+1"]
    for usb, limit, suffix in ((False, BUDGET, ""), (True, BUDGET_USB, " over USB")):
        rate = drums_fx_rate(hall_events, usb)
        ok = rate is not None and rate < limit
        fails += not ok
        print(f"  {'ok  ' if ok else 'FAIL'} DRUMS Hall, eight keys sending to all four effects{suffix}: {rate_label(rate)}")
if app == "companion" and SHARD_K == 0:   # R-497 (ST-103): MIX open (its meters on), the four tracks panned with sends,
    ev = ["900:GLO", "950:GLO^"]         # eight voices in four parts, recorded over USB as the computer plays along
    for k, pan in enumerate((-10, 10, -6, 6)):   # TRACK: K2 REVERB, K3 DELAY up, K4 PAN; ALGORITHM the next track
        t = 1000 + 250 * k
        ev += [f"{t}:e3:+10", f"{t + 90}:e4:+6", f"{t + 150}:e5:{pan:+d}", f"{t + 230}:e1:+1"]
    ev += ["2050:e0:+1"] + [f"{2150 + 10 * i}:{n}@100" for i, n in enumerate(["C4", "E4", "G4", "B4"])]
    ev += ["2200:m912D64", "2210:m924C64", "2220:m924F64", "2230:m992A64"]
    rr = subprocess.run([str(EMU), "--usb", "--fwsc", str(out / f"{app}.fwsc"), "--shot", "2900"], cwd=work,
                        env=dict(os.environ, FM1_STRICT="1", FM1_ISR_WHOLE=str(WHOLE), FM1_BENCH_KEYS=",".join(ev),
                                 FM1_USB_WAV=str(work / "usb-mix-pan.raw")),
                        capture_output=True, text=True)
    (work / "usb-mix-pan.raw").unlink(missing_ok=True)
    rate = interrupt_rate(rr)
    ok = rate is not None and rate < BUDGET
    fails += not ok
    print(f"  {'ok  ' if ok else 'FAIL'} MIX open, four tracks panned with their sends, eight voices in four parts: {rate_label(rate)}")
with open(work / "rates.tsv", "w") as f:   # every sound's rate in each workload, for the profile (#104)
    f.write("engine\tpreset\t8 voices\tfour tracks\ttwelve voices\t8 voices over USB\n")
    for k, (_, en, pn) in enumerate(sounds):
        f.write("\t".join([en, pn] + ["" if not g or g[k] is None else f"{g[k]:.0f}" for g in (loads, mixes, twelves, usbs)]) + "\n")
for what, got, budget in (("8 voices", loads, BUDGET), ("four tracks", mixes, BUDGET), ("twelve voices", twelves, BUDGET),
                          ("8 voices, recorded over USB", usbs, BUDGET_USB)):
    if SMK and not got:
        continue
    for (_, en, pn), rate in zip(sounds, got):
        ok = rate is not None and rate < budget
        fails += not ok
        if not ok or rate * 100 >= budget * 80:
            print(f"  {'ok  ' if ok else 'FAIL'} {en}: {pn}: {rate_label(rate)}, {what}")
    worst = max((rate for rate in got if rate is not None), default=None)
    peak = ": ".join(sounds[got.index(worst)][1:3]) if worst is not None else "no preset measured"
    print(f"  {what}: peak {peak}, {rate_label(worst)} (budget {rate_label(budget)})")
print(f"{'PASS' if not fails else 'FAIL'}: cpu, {len(sounds)} sounds{f' (shard {SHARD_K + 1} of {SHARD_N})' if SHARD_N > 1 else ''} across {'both' if SMK else 'all four'} workloads; {fails} failures")
sys.exit(1 if fails else 0)
