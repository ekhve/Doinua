#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Gate: the six-track stress song's scenes fit the FM-1's time (D-432). The owner, 2026-12-28: "a full performance
check again of all flows and functions ... with usage scenarios as 6 track busy with samples, vocoder, scratch, fx
chain, glitch".

  factory/cpu_scenes.py [SCENE ...]     (after tools/build.py companion-stress; default: every scene)

companion-stress (Studio with apps/companion/stress6.c) takes PRESETS turned n clicks as scene n (stress6.c names them:
0 the synths, 1 samples and Grain, 2 the vocoder, 3 SCRATCH, 4 the FX chain, 5 GLITCH on it, 6 everything). Each scene
is turned to at 800 ms, restarting the song, and measured as factory/cpu_six.py measures it (14 whole audio periods on
the cycle-modelled emulator, D-201), at eight beats over the song's second loop and 30 ms after each (D-312), without
USB and with a computer recording the FM-1's USB audio (D-130), against factory/cpu.py's budgets.

  factory/cpu_scenes.py --smk37 [SCENE ...]     (after tools/build.py companion-smk37stress)

The same for the SMK-37 (D-495), with stress37.c's scenes; there the sounds each scene asks for must exist, and no note may be
lost in it (the host's counters). The Bluetooth radio's own interrupts are not in it: the emulator has no radio."""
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
SMK = "--smk37" in sys.argv             # the SMK-37's build and its own scenes (apps/companion/stress37.c, D-495)
APP = "companion-smk37stress" if SMK else "companion-stress"
FWSC = ROOT / "build" / APP / f"{APP}.fwsc"
BUDGET = 110_809_185                   # factory/cpu.py's (D-142, D-201)
BUDGET_USB = 116_344_716
WHOLE = 14
TURN = 800                             # the scene from here, the song from its top
NAMES = ["synths", "samples + Grain", "vocoder", "SCRATCH", "FX chain", "FX chain + GLITCH", "everything"]
if SMK:
    NAMES = ["the heaviest synths", "the same + FX chain", "two kits, samples + FX chain", "a player's song", "nothing playing",
             "the six synths' heaviest (D-498)", "the same + FX chain", "a player's song on them", "a player's song, six tracks"]
PLAYED = (3, 7, 8)                       # the songs a player would make: 99 % of their sound must be made in time; a late half is a click, so the count is shown
BEATS = [TURN + 4000 + 500 * k for k in range(8)]        # the second loop (4 s at 120 BPM)
if SMK:                                 # the first loop: the same notes, in half the time to run
    BEATS = [TURN + 500 * k for k in range(1, 9)]
SHOTS = sorted(BEATS + [at + 30 for at in BEATS])
work = ROOT / "work" / "cpu_scenes"
work.mkdir(parents=True, exist_ok=True)


def measure(job):
    scene, at, usb = job
    raw = work / f"usb{scene}_{at}.raw"
    keys = f"{TURN}:e6:+{scene}" if scene else f"{TURN}:e6:+1,{TURN}:e6:-1"   # (0: restarted too, the same moments)
    env = dict(os.environ, FM1_STRICT="1", FM1_ISR_WHOLE=str(WHOLE), FM1_BENCH_KEYS=smk_keys(keys) if SMK else keys)
    if usb:
        env["FM1_USB_WAV"] = str(raw)
    r = subprocess.run([str(EMU), "--usb", "--fwsc", str(FWSC), "--shot", str(at)], cwd=work, env=env,
                       capture_output=True, text=True)
    raw.unlink(missing_ok=True)
    m = re.search(r"^FM1_ISR_WHOLE (\d+) (\d+) (\d+) (\d+)$", r.stdout, re.MULTILINE)
    rate = None
    if not r.returncode and m:
        n, total, cycles, hz = map(int, m.groups())
        rate = n * hz / cycles if 0 <= n <= total and total > 0 and cycles > 0 else None
    return scene, at, usb, rate


if not FWSC.exists():
    raise SystemExit(f"cpu_scenes: {FWSC} missing (tools/build.py {APP})")
scenes = [int(a) for a in sys.argv[1:] if a != "--smk37"] or list(range(len(NAMES)))
jobs = [(s, at, usb) for s in scenes for usb in (False, True) for at in SHOTS]
with ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as pool:
    results = list(pool.map(measure, jobs))
fails = 0
for s in scenes:
    for usb in (False, True):
        limit = BUDGET_USB if usb else BUDGET
        rates = [(at, r) for sc, at, u, r in results if sc == s and u == usb]
        bad = [at for at, r in rates if r is None or r > limit]
        fails += len(bad)
        peak = max((r for _, r in rates if r is not None), default=0)
        print(f"  {'ok  ' if not bad else 'FAIL'} scene {s} {NAMES[s]}{', USB' if usb else ''}: peak {peak / 1e6:.3f} M of "
              f"{limit / 1e6:.3f} M ({100 * peak / limit:.1f} %)" + (f"; over or missing at {bad}" if bad else ""))
if SMK:                                 # D-498: halves of the sound not ready in time. The load above is a mean of instructions: it read
                                        # 70 % while a quarter of scene 5 was missing, so the firmware's own count is read too
    SYMS = subprocess.run([str(Path(os.environ["JIELI_TOOLCHAIN"]) / "common" / "bin" / "objdump"), "-t", str(FWSC.with_suffix(".elf"))],
                          capture_output=True, text=True, check=True).stdout

    def counts(job):
        s, at = job
        ram = work / f"ram{s}_{at}.bin"
        keys = f"{TURN}:e6:+{s}" if s else f"{TURN}:e6:+1,{TURN}:e6:-1"
        subprocess.run([str(EMU), "--usb", "--fwsc", str(FWSC), "--shot", str(at)], cwd=work, capture_output=True, check=True,
                       env=dict(os.environ, FM1_STRICT="1", FM1_DUMPRAM=str(ram), FM1_BENCH_KEYS=smk_keys(keys)))
        b = ram.read_bytes()
        ram.unlink()
        return [int.from_bytes(b[a:a + 4], "little") for a in (int(re.search(rf"^([0-9a-f]+) .*\s{n}$", SYMS, re.M).group(1), 16) - 0x01C00000
                                                               for n in ("audio_late", "synth_now"))]
    FROM, TO = TURN + 500, TURN + 2500
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as pool:
        got = list(pool.map(counts, [(s, at) for s in scenes for at in (FROM, TO)]))
    for s, (l0, n0), (l1, n1) in zip(scenes, got[::2], got[1::2]):
        made = 100 * (n1 - n0) / (44.1 * (TO - FROM))
        ok = s not in PLAYED or made >= 99
        fails += not ok
        print(f"  {'ok  ' if ok else 'FAIL'} scene {s} {NAMES[s]}: {l1 - l0} halves late in {(TO - FROM) / 1000:.0f} s, {min(made, 100):.0f} % of the sound made"
              + ("" if s in PLAYED else " (a stress song: reported, not judged)"))
if SMK:                                 # what the emulator's load does not say: notes refused or taken, from the host's counters
    for s in scenes:
        out = work / f"host{s}"
        out.mkdir(exist_ok=True)
        (out / "log.txt").unlink(missing_ok=True)
        subprocess.run([str(ROOT / "build" / APP / "app-host"), "--ms", "9100", "--keys", f"{TURN}:e6:+{s}" if s else f"{TURN}:e6:+1,{TURN}:e6:-1", "--out", str(out)], capture_output=True, check=True)
        log = (out / "log.txt").read_text()
        at = log.rfind(f"stress scene {s}")
        n = re.findall(r"stolen (\d+) voices (\d+) lost (\d+) est (\d+)", log[at:])
        wrong = [ln for ln in log.splitlines() if re.search(r"^\d+ (FULL ORGAN|MIDNIGHT ST|ALIEN CHOIR|SPACE DRONE|SUNSET PAD|STRINGS|TAURUS PEDAL|CLAV SOFT|CLOUD PAD|TXISTU|NEON PAD|CHOIR HYMN|Synth Pad|Soft Reed)$", ln)]
        ok = at >= 0 and len(n) >= 7 and not wrong and n[-1][2] == "0"
        fails += not ok
        print(f"  {'ok  ' if ok else 'FAIL'} scene {s} {NAMES[s]}: " + (f"up to {max(int(x[1]) for x in n)} voices, {n[-1][0]} taken for newer notes, {n[-1][2]} notes lost, the firmware's own estimate up to {max(int(x[3]) for x in n) / 10:.0f} %" if n else "no counters") + "".join(f"; no sound {w}" for w in wrong))
print(f"{'PASS' if not fails else 'FAIL'}: cpu scenes, {len(results)} points; {fails} failures")
sys.exit(1 if fails else 0)
