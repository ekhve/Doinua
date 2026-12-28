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
USB and with a computer recording the FM-1's USB audio (D-130), against factory/cpu.py's budgets."""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EMU = ROOT / "third_party" / "fm1-emu" / "target" / "release" / "fm1-live"
APP = "companion-stress"
FWSC = ROOT / "build" / APP / f"{APP}.fwsc"
BUDGET = 110_809_185                   # factory/cpu.py's (D-142, D-201)
BUDGET_USB = 116_344_716
WHOLE = 14
TURN = 800                             # the scene from here, the song from its top
NAMES = ["synths", "samples + Grain", "vocoder", "SCRATCH", "FX chain", "FX chain + GLITCH", "everything"]
BEATS = [TURN + 4000 + 500 * k for k in range(8)]        # the second loop (4 s at 120 BPM)
SHOTS = sorted(BEATS + [at + 30 for at in BEATS])
work = ROOT / "work" / "cpu_scenes"
work.mkdir(parents=True, exist_ok=True)


def measure(job):
    scene, at, usb = job
    raw = work / f"usb{scene}_{at}.raw"
    keys = f"{TURN}:e6:+{scene}" if scene else f"{TURN}:e6:+1,{TURN}:e6:-1"   # (0: restarted too, the same moments)
    env = dict(os.environ, FM1_STRICT="1", FM1_ISR_WHOLE=str(WHOLE), FM1_BENCH_KEYS=keys)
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
scenes = [int(a) for a in sys.argv[1:]] or list(range(len(NAMES)))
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
print(f"{'PASS' if not fails else 'FAIL'}: cpu scenes, {len(results)} points; {fails} failures")
sys.exit(1 if fails else 0)
