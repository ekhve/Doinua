#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Gate: six tracks playing a dense song fit the FM-1's time (#166, D-296). The owner, 2026-12-19: "The stress tests
for load should be with a dense song, i am mostly worried about synths more than samples, but you can measure that."

  factory/cpu_six.py      (after tools/build.py companion-stress)

companion-stress is Studio with apps/companion/stress6.c: at power-on it puts the heaviest synths on all six of the
kit's tracks (the Juno, Bass Something 2 in 16ths, OberVave UNISON LD in two-note 8ths, 16th drums, FMini SPACE
DRONE, CoralFlower VA stabs), every track sending to DRIVE, CHORUS, DELAY and REVERB, and plays a dense two-bar song,
looping (4 s at 120 BPM). On the cycle-modelled emulator (FM1_STRICT), as factory/cpu.py measures (14 whole audio
periods, D-201), at eight points over two loops and 30 ms after each of them (D-312: a note's start, the drums'
attack and the song player's work peak 30 to 60 ms after a beat): the interrupts must stay under factory/cpu.py's budgets, without USB
and with a computer recording the FM-1's USB audio (D-130)."""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
ROOT = Path(__file__).resolve().parent.parent
EMU = ROOT / "third_party" / "fm1-emu" / "target" / "release" / "fm1-live"
APP = "companion-stress"
FWSC = ROOT / "build" / APP / f"{APP}.fwsc"
BUDGET = 110_809_185                   # factory/cpu.py's (D-142, D-201)
BUDGET_USB = 116_344_716
WHOLE = 14
BEATS = [2500, 3000, 3500, 4000, 4500, 5000, 5500, 6000]   # the song starts at power-on: two loops after the first
SHOTS = sorted(BEATS + [at + 30 for at in BEATS])           # D-312: and just after each beat, where it peaks
work = ROOT / "work" / "cpu_six"
work.mkdir(parents=True, exist_ok=True)


def interrupt_rate(stdout, code):
    import re
    m = re.search(r"^FM1_ISR_WHOLE (\d+) (\d+) (\d+) (\d+)$", stdout, re.MULTILINE)
    if code or not m:
        return None
    interrupts, total, cycles, hz = map(int, m.groups())
    return interrupts * hz / cycles if 0 <= interrupts <= total and total > 0 and cycles > 0 else None


def measure(job):
    at, usb = job
    raw = work / f"usb{at}.raw"
    env = dict(os.environ, FM1_STRICT="1", FM1_ISR_WHOLE=str(WHOLE), FM1_BENCH_KEYS="")
    if usb:
        env["FM1_USB_WAV"] = str(raw)
    r = subprocess.run([str(EMU), "--usb", "--fwsc", str(FWSC), "--shot", str(at)], cwd=work, env=env,
                       capture_output=True, text=True)
    raw.unlink(missing_ok=True)
    return at, usb, interrupt_rate(r.stdout, r.returncode)


if not FWSC.exists():
    raise SystemExit(f"cpu_six: {FWSC} missing (tools/build.py {APP})")
jobs = [(at, usb) for usb in (False, True) for at in SHOTS]
with ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as pool:
    results = list(pool.map(measure, jobs))
fails = 0
for usb in (False, True):
    limit = BUDGET_USB if usb else BUDGET
    rates = [(at, r) for at, u, r in results if u == usb]
    for at, r in rates:
        ok = r is not None and r <= limit
        fails += not ok
        what = "missing measurement" if r is None else f"{r / 1e6:.6f} M ISR instructions/s"
        print(f"  {'ok  ' if ok else 'FAIL'} six tracks, dense song{', recorded over USB' if usb else ''}, at {at} ms: {what}")
    peak = max((r for _, r in rates if r is not None), default=None)
    if peak is not None:
        print(f"  six tracks{', USB' if usb else ''}: peak {peak / 1e6:.6f} M of {limit / 1e6:.6f} M "
              f"({100 * peak / limit:.1f} % of the budget)")
print(f"{'PASS' if not fails else 'FAIL'}: cpu six tracks, {len(results)} points; {fails} failures")
sys.exit(1 if fails else 0)
