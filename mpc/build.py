#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build Doinua Vox and Doinua Synth, the MPC Sample plug-ins (mpc/README.md), and the key-tone sample.

  mpc/build.py --sdk DIR      DIR: Akai's MPC Plugin Builder SDK (github.com/inmusic-software/mpc-plugin-builder-sdk)
Needs the ziglang Python package (or ZIG=<path>). Outputs in build/mpc/: PLUGIN-native.so (for mpc/test) and card/, what
goes on the microSD card."""
import argparse, json, math, os, shutil, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import build as kit  # noqa: E402
import variants  # noqa: E402

OUT = ROOT / "build" / "mpc"
ZIG = [os.environ["ZIG"]] if os.environ.get("ZIG") else [sys.executable, "-m", "ziglang"]
TARGETS = {"native": ["-target", "x86_64-linux-gnu.2.31"], "arm64": ["-target", "aarch64-linux-gnu.2.31", "-mcpu=cortex_a55"],
           "arm32": ["-target", "arm-linux-gnueabihf.2.31", "-mcpu=cortex_a17"]}    # the SDK wants both; an MPC Sample loads arm64
PLUGINS = {
    "vox": {"name": "Doinua Vox", "uid": "DnVx", "shortName": "Doinua Vox", "define": "-DVOX=1",
            "description": "A synth sings your voice, in the chords of your song.",
            "knobs": [(1, "Chords"), (2, "Key"), (0, "Sound")], "shiftKnobs": [(3, "Each"), (4, "Voice"), (5, "Mix")]},
    "synth": {"name": "Doinua Synth", "uid": "DnSy", "shortName": "Doinua Syn", "define": "-DVOX=0",
              "description": "Doinua's synths, played from the pads with the key-tone sample.",
              "knobs": [(0, "Sound"), (4, "Tone"), (5, "Space")], "shiftKnobs": [(1, "Chords"), (2, "Key"), (3, "Each")]},
}


def run(cmd):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"{' '.join(str(c) for c in cmd[-4:])}\n{r.stdout}{r.stderr}")


def keys_wav(path, seconds=12, hz=4186.009, peak=0.25):
    """the key tone (src/keytone.h): C8 on note C4, left and right in opposite phase"""
    data = bytearray()
    for i in range(seconds * 44100):
        v = round(32767 * peak * min(1, i / 44, (seconds * 44100 - i) / 441) * math.sin(2 * math.pi * hz * i / 44100))
        data += struct.pack("<hh", v, -v)
    fmt = struct.pack("<HHIIHH", 1, 2, 44100, 176400, 4, 16)
    smpl = struct.pack("<9I", 0, 0, 22676, 60, 0, 0, 0, 0, 0)      # root note C4, for a keygroup
    body = b"WAVE" + b"fmt " + struct.pack("<I", 16) + fmt + b"smpl" + struct.pack("<I", 36) + smpl + b"data" + struct.pack("<I", len(data)) + data
    path.write_bytes(b"RIFF" + struct.pack("<I", len(body)) + body)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sdk", required=True, type=Path)
    a = ap.parse_args()
    gen = ROOT / "build" / "gen"
    kit.generate(gen)
    shutil.rmtree(OUT, ignore_errors=True)
    inc = [f"-I{p}" for p in (kit.KIT / "include", kit.KIT / "src", gen, kit.ENGINES / "src", ROOT / "mpc" / "src", a.sdk / "framework")]
    flags = ["-O2", "-fPIC", "-fvisibility=hidden", "-ffunction-sections", "-fdata-sections", "-fno-sanitize=undefined", *inc]
    csrc = [kit.KIT / "src" / f for f in kit.PORTABLE] + [ROOT / "mpc" / "src" / "doinua_core.c"]
    jobs = []
    for t, tf in TARGETS.items():
        (OUT / t).mkdir(parents=True)
        for s in csrc:
            jobs.append([*ZIG, "cc", *tf, *flags, "-std=gnu11", "-w", *(variants.engine_defines("companion") if s.name in kit.ENGINE_SRCS else []),
                         "-c", s, "-o", OUT / t / (s.stem + ".o")])
        for p, d in PLUGINS.items():
            jobs.append([*ZIG, "c++", *tf, *flags, "-std=c++17", "-Wall", d["define"], "-c", ROOT / "mpc" / "src" / "plugin.cpp", "-o", OUT / t / f"plug_{p}.o"])
    with ThreadPoolExecutor(os.cpu_count()) as ex:
        list(ex.map(run, jobs))
    for t, tf in TARGETS.items():
        for p in PLUGINS:
            run([*ZIG, "c++", *tf, "-shared", "-Wl,--gc-sections", "-Wl,-s", "-o", OUT / f"{p}-{t}.so", OUT / t / f"plug_{p}.o",
                 *[OUT / t / (s.stem + ".o") for s in csrc], "-lm", "-ldl"])
    for p, d in PLUGINS.items():
        folder = OUT / "card" / "VST2 Plugins" / f"Doinua - VST - {d['name']}"
        (folder / "VST").mkdir(parents=True)
        for t in ("arm32", "arm64"):
            shutil.copy(OUT / f"{p}-{t}.so", folder / "VST" / f"doinua-{p}-{t}.so")
        knobs = {k: [{"parameter": i, "label": n} for i, n in d[k]] for k in ("knobs", "shiftKnobs")}
        m = {"name": d["name"], "manufacturer": "Doinua", "version": "0.1.0", "format": "vst2", "kind": "effect", "uid": d["uid"],
             "numInputs": 2, "numOutputs": 2, "category": "Effect", "shortName": d["shortName"], **knobs, "file32": f"VST/doinua-{p}-arm32.so",
             "file64": f"VST/doinua-{p}-arm64.so",
             "description": d["description"], "license": "GPL-3.0-only"}
        (folder / "plugin.json").write_text(json.dumps(m, indent=2) + "\n")
        (folder / "version.xml").write_text('<?xml version="1.0" encoding="utf-8"?>\n<plugincontent version="1.0">\n    <version>0.1.0.0</version>\n</plugincontent>\n')
        shutil.copy(ROOT / "LICENSE", folder / "LICENSE.txt")
    keys_wav(OUT / "card" / "Doinua Keys C4.wav")
    for f in sorted((OUT / "card").rglob("*")):
        if f.is_file():
            print(f"{f.stat().st_size:9d}  {f.relative_to(OUT / 'card')}")


if __name__ == "__main__":
    main()
