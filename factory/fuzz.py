#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Random playing on the simulator, compiled to stop at any memory error (D-511, R-1156).

  factory/fuzz.py [VARIANT ...]           (default: companion companion-learn) the fixed seeds the gate plays
  factory/fuzz.py --seeds 100-150 VARIANT  other seeds, to look for more; --ms, --runs as below

Each seed is a player who presses, turns and holds anything for --ms of the FM-1's time, then again after a power-off
(--runs in all, on the same store); odd seeds also play sound into USB. The app and fm1kit are built with the C
compiler's address and undefined-behaviour checks: a read or write outside an array, an overflow or a hang fails.
A failure prints the seed and keeps its key script in work/fuzz/<variant>_<seed>/keys<run>.txt, to play again with
app-host --keys. The seeds are fixed, so the gate gives the same answer every time."""
import argparse
import os
import random
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "factory")]
import build as b  # noqa: E402
import run  # noqa: E402

OUT = ROOT / "work" / "fuzz"
KEYS = [n + str(o) for o in (3, 4, 5) for n in "C C# D D# E F F# G G# A A# B".split() if 53 <= run.midi_of(n + str(o)) <= 79]
BUTTONS = dict(OCTDN=4, OCTUP=4, FX=9, SCL=8, ENV=8, LFO=10, EDIT=9, GLO=9, HOME=7, SAVE=7, ARP=7, SEQ=9, PLAY=10, REC=9)
# left shifts of negative numbers are how fixed point is written here, and every compiler used does what is meant
CHECKS = ["-fsanitize=address,undefined", "-fno-sanitize=shift", "-fno-omit-frame-pointer"]


def script(seed, ms):
    r = random.Random(seed)
    names, weights = list(BUTTONS), list(BUTTONS.values())
    often = r.choices(names, weights, k=5)
    ev, t = [], 900

    def press(d, key, held, vel=""):
        ev.extend([(t + d, key + vel), (t + d + held, key + "^")])

    while t < ms - 3000:
        c = r.random()
        if c < .30:                                         # a button, tapped or held
            held = r.choice((40, 60, 60, 90, 700))
            press(0, r.choice(often) if r.random() < .5 else r.choices(names, weights)[0], held)
            t += held + r.choice((20, 60, 200))
        elif c < .36:                                       # a button held while another and a key are pressed
            one, two = r.choices(names, weights, k=2)
            press(0, one, 330)
            if one != two:
                press(120, two, 60)
            press(200, r.choice(KEYS), 60, "@90")
            t += 400
        elif c < .72:                                       # a knob
            enc = r.choices(range(7), (5, 4, 5, 5, 5, 5, 2))[0]
            for _ in range(r.choice((1, 1, 2, 5))):
                ev.append((t, f"e{enc}:{r.choice((1, -1, 1, -1, 2, -3, 5, -5, 20, -20, 60)):+d}"))
                t += 20
            t += r.choice((0, 40, 150))
        elif c < .95:                                       # keys, one or a handful, short or long
            for k in r.sample(KEYS, r.choice((1, 1, 1, 2, 3, 4, 7))):
                press(0, k, r.choice((15, 50, 120, 400, 1200)), f"@{r.choice((1, 40, 90, 127))}")
            t += r.choice((30, 120, 400))
        elif c < .97:
            ev.append((t, f"pot:{r.choice((0, 400, 1023))}"))
        else:
            t += r.choice((500, 2000))
    return ",".join(f"{a}:{x}" for a, x in sorted(ev, key=lambda e: e[0]))


def compile_app(variant):
    o = OUT / variant
    o.mkdir(parents=True, exist_ok=True)
    flags = ["-O1", "-g", "-w", "-std=gnu11", *CHECKS,
             *[f"-I{d}" for d in (ROOT / "build" / variant / "gen", b.KIT / "include", b.KIT / "src", ROOT / "build" / "gen",
                                  b.ENGINES / "src") if d.exists()]]
    jobs = [("app.o", [*b.variants.defines(variant), "-c", ROOT / "apps" / b.src_app(variant) / "app.c"])]
    for f in [*b.PORTABLE, "host.c"]:
        own = b.variants.engine_defines(variant) if f in b.ENGINE_SRCS else []
        jobs.append((f[:-2].replace("/", "_") + ".o", [*own, "-c", b.KIT / "src" / f]))
    with ThreadPoolExecutor(os.cpu_count()) as ex:
        list(ex.map(lambda j: b.run("cc", *flags, *j[1], "-o", o / j[0]), jobs))
    b.run("cc", *CHECKS, *[o / j[0] for j in jobs], "-lm", "-o", o / "app")
    return o / "app"


def play(app, variant, seed, ms, runs):
    d = OUT / f"{variant}_{seed}"
    d.mkdir(parents=True, exist_ok=True)
    store = d / "store.bin"
    store.unlink(missing_ok=True)
    env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0", UBSAN_OPTIONS="print_stacktrace=0")
    for i in range(runs):
        keys = script(seed * 100 + i, ms)
        (d / f"keys{i}.txt").write_text(keys)
        cmd = [app, "--ms", ms, "--keys", keys, "--out", d, "--store", store]
        if seed % 2:
            run.make_input({"kind": "break", "bpm": 90, "bars": 2}, d / "input.raw")
            cmd += ["--input", f"{d / 'input.raw'}@3000"]
        try:
            r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, env=env, timeout=170)
        except subprocess.TimeoutExpired:
            return seed, i, ["it hangs: no end after 170 s"]
        (d / "audio.wav").unlink(missing_ok=True)
        bad = re.findall(r"[\w/.]+\.[ch]:\d+:\d+: runtime error: .*|ERROR: AddressSanitizer.*|^SUMMARY: .*", r.stderr, re.M)
        if bad or r.returncode:
            return seed, i, sorted(set(bad)) or [f"exit {r.returncode}: {r.stderr[-300:]}"]
    return seed, 0, []


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("variants", nargs="*", default=["companion", "companion-learn"])
    ap.add_argument("--seeds", default="1-6")
    ap.add_argument("--ms", type=int, default=15000)
    ap.add_argument("--runs", type=int, default=2)
    a = ap.parse_args()
    lo, hi = (int(x) for x in a.seeds.split("-"))
    failed = 0
    for v in a.variants:
        app = compile_app(v)
        with ThreadPoolExecutor(os.cpu_count()) as ex:
            for seed, i, bad in ex.map(lambda s: play(app, v, s, a.ms, a.runs), range(lo, hi + 1)):
                for m in bad[:5]:
                    print(f"FAIL fuzz {v}, seed {seed}, run {i}: {m.replace(str(ROOT) + '/', '')}")
                failed += bool(bad)
        print(f"fuzz {v}: {hi - lo + 1} players, {a.runs} x {a.ms // 1000} s each: {'FAIL' if failed else 'no memory error'}")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
