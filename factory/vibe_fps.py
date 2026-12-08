#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Gate (R-609, ST-107): the Vibe scene keeps its frame rate on the cycle-modelled emulator (FM1_STRICT, the LCD at
the panel's real SPI speed, the flash cache's misses). SCL held on the CHORDS page opens the scene, then:
  one sound   a chord of four keys held on the CHORDS track         at least 10 frames a second
  the song    factory/cpu_timeline.py's four tracks (drums, bass,   at least 6 frames a second
              chords, melody) over MIDI, all together
The frames are counted by the scene itself (vibe.c's vb_frames), read from the RAM the emulator dumps at two
moments of the same run; each moment is its own run, the runs are the same up to their end.

  factory/vibe_fps.py [APP]      (after tools/build.py APP; default companion)"""
import os
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "factory"))
import cpu_timeline  # noqa: E402

EMU = ROOT / "third_party" / "fm1-emu" / "target" / "release" / "fm1-live"
RAM = 0x01C00000
app = sys.argv[1] if len(sys.argv) > 1 else "companion"
out = ROOT / "build" / app
OPEN = "1000:SCL,1700:SCL^"                     # held 700 ms: the scene (R-511)
CHORD = ",".join(f"{2000 + 10 * i}:{n}@100" for i, n in enumerate(["C4", "E4", "G4", "B4"]))
SONG_FROM, SONG_TO = 15000, 15000 + 3000        # cpu_timeline's "all together"
PASSES = [("one sound", OPEN + "," + CHORD, 3000, 6000, 10),
          ("the song", ",".join(sorted((OPEN + "," + cpu_timeline.song(SONG_TO + 100, 0)).split(","),
                                       key=lambda e: int(e.split(":", 1)[0]))), SONG_FROM, SONG_TO, 6)]


def symbol(name):
    # the JieLi toolchain's nm (as tools/build.py finds the toolchain): CI has no llvm-nm
    tc = Path(os.environ.get("JIELI_TOOLCHAIN", Path.home() / ".jieli" / "toolchain"))
    for ln in subprocess.run([str(tc / "pi32v2" / "bin" / "nm"), str(out / f"{app}.elf")], capture_output=True, text=True, check=True).stdout.splitlines():
        f = ln.split()
        if len(f) == 3 and f[2] == name:
            return int(f[0], 16)
    sys.exit(f"vibe_fps: no {name} in {app}.elf")


def frames(args):
    label, keys, t = args
    work = ROOT / "work" / "vibe_fps" / f"{label.replace(' ', '_')}_{t}"
    work.mkdir(parents=True, exist_ok=True)
    dump = work / "ram.bin"
    r = subprocess.run([str(EMU), "--usb", "--fwsc", str(out / f"{app}.fwsc"), "--shot", str(t)], cwd=work,
                       env=dict(os.environ, FM1_STRICT="1", FM1_BENCH_KEYS=keys, FM1_DUMPRAM=str(dump)),
                       capture_output=True, text=True)
    if r.returncode or not dump.exists():
        return None
    return struct.unpack_from("<I", dump.read_bytes(), ADDR - RAM)[0]


ADDR = symbol("vb_frames")
jobs = [(label, keys, t) for label, keys, a, b, _ in PASSES for t in (a, b)]
with ThreadPoolExecutor(len(jobs)) as pool:
    got = list(pool.map(frames, jobs))
fail = 0
for k, (label, _, a, b, need) in enumerate(PASSES):
    fa, fb = got[2 * k], got[2 * k + 1]
    if fa is None or fb is None:
        print(f"FAIL  vibe fps, {label}: the emulator did not run")
        fail = 1
        continue
    fps = (fb - fa) * 1000 / (b - a)
    ok = fa > 0 and fps >= need
    fail |= not ok
    print(f"{'ok  ' if ok else 'FAIL'}  vibe fps, {label}: {fps:.1f} frames a second from {a} to {b} ms (at least {need}, R-609)")
sys.exit(fail)
