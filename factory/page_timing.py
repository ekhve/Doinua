#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Measure (D-246, #145; not a gate): per page, with the usual test's song playing, how late the song player's notes
come, the longest gap between its polls, frames a second, the longest draw and LCD send, and the audio interrupt's
load. The FM-1 is emulated cycle by cycle (FM1_STRICT, the flash cache's misses).

The usual test is recorded on the host first: a 2-bar break taken, chopped in 4, put on MY KIT 1 (F4..G#4); the song
1 bar long; four tracks recorded (drums with the kit's samples and kick/snare/hat, melody 16ths, bass 8ths, chords
held) and kept. That store, bank and samples go into the flash next to this build's app, then each page runs with the
song playing. The firmware counts in kit__timing (device.c, seq.c); the emulator dumps the RAM at the end.

  factory/page_timing.py [--json OUT]     (after tools/build.py companion and tools/build.py --host companion)

With --gate (#223, R-802, R-803; in factory/check.sh) it runs the sequencer's pages only and fails a page that
redraws fewer than 6 times a second with the song playing (R-609's figure for the song) or whose audio interrupt
goes over cpu.py's USB budget (this run records over USB, D-131): the existing thresholds, nothing new."""
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "factory"))
import run  # noqa: E402

EMU = ROOT / "third_party" / "fm1-emu" / "target" / "release" / "fm1-live"
OUT = ROOT / "build" / "companion"
WORK = ROOT / "work" / "page_timing"
RAM = 0x01C00000
STORE, BANK_END, SAMPLES, SAMPLES_END = 0x93000, 0x9F000, 0x9F000, 0xE0000
OPEN, PLAY, END = 1200, 2200, 10200


def tap(t, b):
    return [f"{t}:{b}", f"{t + 50}:{b}^"]


def every(t0, t1, step, s):
    return [f"{t}:{s}" for t in range(t0, t1, step)]


PAGES = [
    ("Chords PLAY", []),
    ("Drums PLAY", [f"{OPEN}:e1:+3"]),
    # the sequencer's pages (#223): SEQ tapped: the track's sequence, again: STEPS; SEQ held: SEQUENCE, then tapped: SONG
    ("TRACK, chords", tap(OPEN, "SEQ")),
    ("TRACK, drums", [f"{OPEN}:e1:+3"] + tap(OPEN + 200, "SEQ")),
    ("STEPS, melody", [f"{OPEN}:e1:+2"] + tap(OPEN + 200, "SEQ") + tap(OPEN + 400, "SEQ")),
    ("STEPS, drums", [f"{OPEN}:e1:+3"] + tap(OPEN + 200, "SEQ") + tap(OPEN + 400, "SEQ")),
    ("MOTION, melody, recording", [f"{OPEN}:e1:+2"] + tap(OPEN + 200, "SEQ") + tap(OPEN + 400, "SCL") + tap(OPEN + 600, "REC")
     + [f"{t}:e{2 + (t // 160) % 4}:{'+' if (t // 640) % 2 else '-'}2" for t in range(PLAY + 300, END, 160)]),
    ("MOTION, drums", [f"{OPEN}:e1:+3"] + tap(OPEN + 200, "SEQ") + tap(OPEN + 400, "SCL")),
    ("SEQUENCE", [f"{OPEN}:SEQ", f"{OPEN + 700}:SEQ^"]),
    ("SONG", [f"{OPEN}:SEQ", f"{OPEN + 700}:SEQ^"] + tap(OPEN + 900, "SEQ")),
    ("Sound Edit", tap(OPEN, "EDIT")),
    ("Sound Edit, a knob turning", tap(OPEN, "EDIT") + every(PLAY + 300, END, 80, "e2:+1")),
    ("FX", tap(OPEN, "FX")),
    ("Mixer", tap(OPEN, "GLO")),
    ("Song page", tap(OPEN, "GLO") + tap(OPEN + 300, "GLO")),
    ("Vibe", [f"{OPEN}:SCL", f"{OPEN + 700}:SCL^"]),
    ("Sampler", [f"{OPEN}:e1:+3"] + tap(OPEN + 200, "LFO")),
    ("Drum EDIT", [f"{OPEN}:e1:+3"] + tap(OPEN + 200, "EDIT")),
    ("Sound browser, browsing", every(PLAY + 300, END, 600, "e6:+1")),
]


def usual_test(out):
    """Record the usual test on the host; returns the host store file (store + bank, then the samples)."""
    ev = []

    def k(t, s):
        ev.append(f"{t}:{s}")

    def tp(t, b):
        k(t, b)
        k(t + 50, b + "^")

    def hit(t, n, length=80, v=100):
        k(t, f"{n}@{v}")
        k(t + length, f"{n}^")

    k(900, "e1:+3"); tp(1200, "LFO"); tp(1500, "REC"); tp(7400, "REC")            # the sampler: take the break
    tp(7600, "LFO"); k(7800, "e5:+2"); tp(8000, "REC"); k(8200, "e5:+1")          # chop in 4, PUT on F4
    hit(8400, "F4"); hit(8900, "F4"); tp(9400, "HOME")
    tp(9800, "GLO"); tp(10000, "GLO"); k(10200, "e3:+6"); k(10400, "e4:-3"); tp(10600, "HOME")   # the song: 1 bar

    def take(t0, fn):       # (REC stays armed) PLAY, one bar of fn's notes, PLAY stops
        tp(t0 + 200, "PLAY"); fn(t0 + 300); tp(t0 + 2250, "PLAY")
        return t0 + 2800

    def drums(t):
        pat = ["F3", "F#3", "F4", "F#3", "G3", "F#4", "G4", "F#3", "F3", "G#4", "F4", "F#3", "G3", "F#3", "G#4", "F#4"]
        for i, n in enumerate(pat):
            hit(t + i * 125, n)

    def bass(t):
        for i in range(8):
            hit(t + i * 250, ["C4", "C4", "G3", "C4", "D#4", "C4", "G3", "A#3"][i], 200)

    def chords(t):
        for j, ch in enumerate([["C4", "D#4", "G4"], ["G#3", "C4", "D#4"]]):
            for i, n in enumerate(ch):
                k(t + j * 1000 + i * 5, f"{n}@100")
            for n in ch:
                k(t + j * 1000 + 900, f"{n}^")

    def melody(t):
        for i in range(16):
            hit(t + i * 125, ["C5", "D#5", "G5", "D5"][i % 4], 100)

    tp(10900, "REC")
    t = take(11000, drums)
    k(t, "e1:-1"); t = take(t + 200, melody)
    k(t, "e1:-1"); t = take(t + 200, bass)
    k(t, "e1:-1"); t = take(t + 200, chords)
    k(t, "e1:+3")
    ms = t + 4000                       # the bank keeps the song ~3 s after a stop
    keys = ",".join(sorted(ev, key=lambda e: int(e.split(":", 1)[0])))
    run.make_input({"kind": "break", "bpm": 90, "bars": 2, "at": 2500}, out / "input.raw")
    subprocess.run([str(ROOT / "build" / "companion" / "app-host"), "--ms", str(ms), "--keys", keys, "--out", str(out),
                    "--input", f"{out / 'input.raw'}@2500", "--store", str(out / "store.bin")],
                   check=True, capture_output=True)
    return (out / "store.bin").read_bytes()


def symbol(name):
    # the JieLi toolchain's nm (as tools/build.py finds the toolchain): CI has no llvm-nm
    tc = Path(os.environ.get("JIELI_TOOLCHAIN", Path.home() / ".jieli" / "toolchain"))
    for ln in subprocess.run([str(tc / "pi32v2" / "bin" / "nm"), str(OUT / "companion.elf")],
                             capture_output=True, text=True, check=True).stdout.splitlines():
        f = ln.split()
        if len(f) == 3 and f[2] == name:
            return int(f[0], 16)
    sys.exit(f"page_timing: no {name} in companion.elf")


def flash(store):
    """This build's app with the usual test's store, bank and samples (the emulator's restore replaces the app too)."""
    b = WORK / "base.bin"
    subprocess.run([str(EMU), "--fwsc", str(OUT / "companion.fwsc"), "--flash", str(b), "--shot", "300"],
                   cwd=WORK, capture_output=True, check=True)
    img = bytearray(b.read_bytes())
    n = (BANK_END - STORE) // 4096
    assert len(store) == (BANK_END - STORE) + (SAMPLES_END - SAMPLES), len(store)
    img[STORE:BANK_END] = store[:n * 4096]
    img[SAMPLES:SAMPLES_END] = store[n * 4096:]
    return bytes(img)


def page(args):
    (label, keys), img, at = args
    w = WORK / re.sub(r"\W+", "_", label)
    shutil.rmtree(w, ignore_errors=True)
    (w / "work").mkdir(parents=True)
    (w / "flash.bin").write_bytes(img)
    ev = sorted(keys + tap(PLAY, "PLAY"), key=lambda e: int(e.split(":", 1)[0]))
    env = dict(os.environ, FM1_STRICT="1", FM1_ISR_WHOLE="14", FM1_BENCH_KEYS=",".join(ev), FM1_DUMPRAM=str(w / "ram.bin"))
    r = subprocess.run([str(EMU), "--usb", "--fwsc", str(OUT / "companion.fwsc"), "--flash", str(w / "flash.bin"),
                        "--shot", str(END)], cwd=w, env=env, capture_output=True, text=True)
    m = re.search(r"^FM1_ISR_WHOLE (\d+) (\d+) (\d+) (\d+)$", r.stdout, re.M)
    if not m or not (w / "ram.bin").exists():
        sys.exit(f"page_timing: {label}: the emulator gave no figures\n{r.stdout[-2000:]}{r.stderr[-2000:]}")
    frames, dmax, smax, gap, lmax, lsum, ln, _, sends, px = struct.unpack_from("<10I", (w / "ram.bin").read_bytes(), at - RAM)
    i, _, c, hz = map(int, m.groups())
    return dict(page=label, notes=ln, late_avg=round(lsum / ln, 2) if ln else None, late_max=lmax, gap_max=gap,
                fps=round(frames * 1000 / END, 1), draw_max=dmax, send_max=smax, isr_m=round(i * hz / c / 1e6, 1),
                upd=round(sends * 1000 / END, 1), upd_pct=round(px * 100 / sends / (240 * 240), 1) if sends else 0)


SEQ_PAGES = ("TRACK", "STEPS", "MOTION", "SEQUENCE", "SONG")   # the sequencer's pages (#223)
FPS_SONG = 6                                    # R-609: at least 6 frames a second with the four-track song


def budget_usb():
    """cpu.py's BUDGET_USB, read from it so the two never differ."""
    m = re.search(r"^BUDGET_USB = ([\d_]+)", (ROOT / "factory" / "cpu.py").read_text(), re.M)
    return int(m.group(1).replace("_", ""))


def gate(rows):
    fail = 0
    b = budget_usb()
    for r in rows:
        ok = r["notes"] > 0 and r["fps"] >= FPS_SONG and r["isr_m"] * 1e6 < b
        fail |= not ok
        print(f"{'ok  ' if ok else 'FAIL'}  {r['page']}: {r['fps']} frames a second (at least {FPS_SONG}), audio interrupt "
              f"{r['isr_m']} M instructions a second (budget {b / 1e6:.1f} M), {r['notes']} notes, the latest {r['late_max']} ms")
    return fail


def main():
    out = Path(sys.argv[sys.argv.index("--json") + 1]) if "--json" in sys.argv else None
    pages = [p for p in PAGES if p[0].startswith(SEQ_PAGES)] if "--gate" in sys.argv else PAGES
    shutil.rmtree(WORK, ignore_errors=True)
    WORK.mkdir(parents=True)
    img = flash(usual_test(WORK))
    at = symbol("kit__timing")
    with ThreadPoolExecutor(min(len(pages), os.cpu_count() or 4)) as p:
        rows = list(p.map(page, [(pg, img, at) for pg in pages]))
    if "--gate" in sys.argv:
        sys.exit(gate(rows))
    if out:
        out.write_text(json.dumps(rows, indent=1) + "\n")
    print(f"{'page':28} notes late avg/max  gap  fps  draw send  ISR M  upd/s  upd %   (ms; M instructions a second; upd: frames that sent pixels, and the"
          " part of the screen each sent on average, D-256)")
    for r in rows:
        print(f"{r['page']:28} {r['notes']:5} {r['late_avg']!s:>6} {r['late_max']:4} {r['gap_max']:4} {r['fps']:5} "
              f"{r['draw_max']:4} {r['send_max']:4} {r['isr_m']:6} {r['upd']:6} {r['upd_pct']:6}")


if __name__ == "__main__":
    main()
