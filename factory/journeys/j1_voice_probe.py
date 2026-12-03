#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay J-1 with default sounds and Sweep I on CHORDS for issue #56."""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image

from profile_j1 import HERE, factory, sample

INTRO_MS = 1000
SWEEP_I = [(950, "e6:+1"), (1070, "e2:+7"), (1190, "e6:+3"),
           (1450, "HOME"), (1510, "HOME^")]
PRESET_SHOT = 1350
WARN = (242, 163, 58)
ISR_WINDOW_MS = 40


def has_voice_warning(frame):
    """Look in the top line, where the allocator warning dot is drawn."""
    header = frame[9:16, 95:225]
    return bool(((abs(header - WARN) <= 8).all(axis=2)).sum() >= 12)


def replay(target, journey, out, sweep, cpu):
    events = [(int(at) + INTRO_MS, key)
              for at, key in (event.split(":", 1) for event in journey["keys"].split(","))]
    if sweep:
        events = SWEEP_I + events
    windows = {phase: [at + INTRO_MS for at in times]
               for phase, times in journey["cpu_samples"].items()}
    snapshots = [at for times in windows.values() for at in times]
    if sweep:
        snapshots.append(PRESET_SHOT)
    scenario = {
        **journey,
        "ms": max(snapshots) + 200,
        "keys": ",".join(f"{at}:{key}" for at, key in events),
        "checks": [{"type": "screen", "at": at} for at in snapshots],
    }
    result = target(scenario, out / "playback")
    frames = {at: result["lcd"](at) for at in snapshots}
    for at, frame in frames.items():
        Image.fromarray(frame.astype("uint8")).save(out / f"screen-{at}.png")
    report = {}
    for phase, times in windows.items():
        seen = [at for at in times if has_voice_warning(frames[at])]
        audio_samples = []
        for at in times:
            start = at - ISR_WINDOW_MS
            audio = factory.window(result["audio"], start, at)
            if len(audio) < ISR_WINDOW_MS * factory.FS // 1000:
                raise RuntimeError(f"{phase} at {at} ms: incomplete audio window")
            audio_samples.append({"from_ms": start, "to_ms": at,
                                  "rms_pcm16": round(float(np.sqrt(np.mean(audio ** 2))), 1),
                                  "peak_pcm16": int(np.max(np.abs(audio)))})
        stats = {"sample_times_ms": times, "warning_times_ms": seen,
                 "mix_audio_samples": audio_samples}
        if cpu:
            stats["cpu_samples"] = [
                sample(scenario["app"], scenario["keys"], phase, at, out / f"isr-{at}")
                for at in times
            ]
        report[phase] = stats
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--target", choices=("host", "emu"), default="emu")
    parser.add_argument("--cpu", action="store_true", help="sample emulated ISR instruction rates")
    args = parser.parse_args()
    if args.cpu and args.target != "emu":
        parser.error("--cpu requires --target emu")
    journey = json.loads(Path(HERE, "journey_j1_song.json").read_text())
    target = factory.run_emu if args.target == "emu" else factory.run_host
    out = factory.ROOT / "work" / f"j1-voice-{args.target}"
    report = {name: replay(target, journey, out / name, sweep, args.cpu)
              for name, sweep in (("default", False), ("sweep-i", True))}
    (out / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
