#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the panel-timed J-1 baseline and sample strict emulated CPU at matching points in both loops."""
from concurrent.futures import ThreadPoolExecutor
from csv import DictWriter
import json
import os
from pathlib import Path
import re
import subprocess
import sys

from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import run as factory

BUDGET = 110_839_900  # D-142, ordinary playback (USB connected, with no computer audio recording)


def sample(app, keys, phase, at, work):
    work.mkdir(parents=True, exist_ok=True)
    cmd = [str(factory.EMU), "--usb", "--fwsc", str(factory.ROOT / "build" / app / f"{app}.fwsc"),
           "--shot", str(at)]
    result = subprocess.run(cmd, cwd=work, check=True, capture_output=True, text=True,
                            env={**os.environ, "FM1_STRICT": "1", "FM1_LCD_TIMED": "1", "FM1_BENCH_KEYS": keys})
    counts = re.search(r"^FM1_ISR_WINDOW (\d+) (\d+)$", result.stdout, re.MULTILINE)
    if counts is None:
        raise RuntimeError(f"{phase} at {at} ms: emulator did not report its 40 ms ISR window")
    isr, total = map(int, counts.groups())
    if not 0 <= isr <= total or total == 0:
        raise RuntimeError(f"{phase} at {at} ms: invalid instruction counts")
    return {"phase": phase, "ms": at, "isr_per_second": isr * 25,
            "headroom_per_second": BUDGET - isr * 25}


def main():
    scenario = json.loads(HERE.joinpath("journey_j1_song.json").read_text())
    out = factory.ROOT / "work" / "journey-j1"
    emu = factory.run_emu(scenario, out / "playback")
    ok = True
    for check in scenario["checks"]:
        if check["type"] == "screen":
            at = check["at"]
            frame = Image.fromarray(emu["lcd"](at).astype("uint8"))
            frame.save(out / f"screen-{at}.png")
            print(f"  {check['what']}: screen-{at}.png", flush=True)
        else:
            passed, detail = factory.check(check, emu, "emu", scenario, out)
            ok = ok and passed
            print(f"  {check['what']}: {detail} ({'pass' if passed else 'FAIL'})", flush=True)
    tasks = [(phase, at) for phase, times in scenario["cpu_samples"].items() for at in times]
    with ThreadPoolExecutor(max_workers=min(4, len(tasks))) as pool:
        results = list(pool.map(lambda p: sample(scenario["app"], scenario["keys"], *p,
                                                out / f"{p[0]}-{p[1]}" / "work"), tasks))
    with (out / "cpu.csv").open("w", newline="") as fh:
        writer = DictWriter(fh, fieldnames=results[0].keys())
        writer.writeheader()
        writer.writerows(results)
    for phase in scenario["cpu_samples"]:
        peak = max(p["isr_per_second"] for p in results if p["phase"] == phase)
        print(f"  {phase}: peak {peak:,} ISR instructions/s across the sampled windows")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
