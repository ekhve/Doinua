"""tools/soundsearch (D-348): a bigger version of a browser sound, searched on its own engine.

    python3 tools/build.py --host-only companion
    python3 tools/soundsearch/search.py ENGINE PRESET TAG      # e.g. Analog STRINGS strings

It renders the sound (render.c: three chords through the whole synth), measures it every 46 ms in 30 bands
(fullness: the bands within 30 dB of the loudest; movement: how much they change), then nudges one native control
or send at a time, keeping a change when the score improves: more bands (up to the original's + 5), movement like
the original's, close to the original's spectrum, not quieter, never clipping. best_TAG.json holds the result.
The same loop matches a recording (tools/match_sound.py ranks the browser's sounds against one)."""
import os, pathlib, sys, subprocess, numpy as np, json, random, re
HERE = pathlib.Path(__file__).resolve().parent; ROOT = HERE.parent.parent; EXE = HERE.parent.parent / "work" / "soundsearch" / "render"
def build():
    EXE.parent.mkdir(parents=True, exist_ok=True)
    B = ROOT / "build" / "companion"
    srcs = [str(ROOT / "fm1kit" / "src" / f"{m}.c") for m in "core gfx music store bank bs2 fxbus midi player image seq smp".split()]
    objs = [str(B / f"app-host-{m}.o") for m in ("engines", "juno", "obervave", "synth")]
    inc = [f"-I{p}" for p in (B / "gen", ROOT / "fm1kit/include", ROOT / "fm1kit/src", ROOT / "build/gen", ROOT / "third_party/felucca-engines/src")]
    subprocess.run(["cc", "-O2", "-w", "-std=gnu11", *inc, str(HERE / "render.c"), str(HERE / "stubs.c"), *srcs, *objs, "-lm", "-o", str(EXE)], check=True)
import sys, subprocess, numpy as np, json, random, re
from concurrent.futures import ThreadPoolExecutor
eng, pre, tag = sys.argv[1], sys.argv[2], sys.argv[3]
build(); os.chdir(EXE.parent)
desc = subprocess.run([str(EXE), eng, pre, "0", "-d"], capture_output=True, text=True).stdout
P = {}
for m in re.finditer(r"e(\d) (\S+) (-?\d+)\.\.(-?\d+) = (-?\d+)", desc):
    P[f"e{m.group(1)}"] = (int(m.group(3)), int(m.group(4)), int(m.group(5)), m.group(2))
s = list(map(int, re.search(r"sends (\d+) (\d+) (\d+) (\d+)", desc).groups()))
for i, v in enumerate(s): P[f"s{i}"] = (0, 127, v, ["DRIVE", "CHORUS", "DELAY", "REVERB"][i])
FS = 44100; EDG = np.geomspace(30, 16000, 31)
def rd(fn): return np.fromfile(fn, np.int16).reshape(-1, 2).astype(float).mean(1) / 32768
def bands(x):
    h = x[int(.2 * FS):int(5.6 * FS)]; win = 4096; fr = np.fft.rfftfreq(win, 1 / FS); bi = np.digitize(fr, EDG); B = []
    for i in range(0, len(h) - win, 2048):
        S = np.abs(np.fft.rfft(h[i:i + win] * np.hanning(win))) ** 2; B.append([S[bi == j].sum() for j in range(1, 31)])
    B = 10 * np.log10(np.array(B) + 1e-14); return B - B.max()
def feats(x):
    B = bands(x); m = B.mean(0); live = m > m.max() - 30
    return dict(bands=int(live.sum()), move=round(float(np.std(B - B.mean(0), 0)[live].mean()), 2),
                db=round(20 * np.log10(np.sqrt((x ** 2).mean()) + 1e-9), 1), clip=float(np.abs(x).max()))
def render(over, fn):
    subprocess.run([str(EXE), eng, pre, "0", fn] + [f"{k}={v}" for k, v in over.items()], check=True)
    return rd(fn)
orig = render({}, f"o_{tag}.raw"); OB = bands(orig); F0 = feats(orig)
TB = min(F0["bands"] + 5, 24)
def J(x):
    f = feats(x); B = bands(x); n = min(len(B), len(OB))
    ident = np.abs(np.maximum(B[:n], -50) - np.maximum(OB[:n], -50)).mean()
    loud = max(0, F0["db"] - 3 - f["db"]) + (5 if f["clip"] > 0.99 else 0)
    return max(0, TB - f["bands"]) + abs(min(f["move"], 6) - max(F0["move"], 2.5)) * 0.5 + 0.2 * ident + loud, f
def ev(a):
    i, d = a; return J(render(d, f"w_{tag}_{i}.raw")) + (d,)
cur = {}; cs, cf = J(orig); print("orig", round(cs, 2), cf, "target bands", TB, flush=True)
rng = random.Random(3)
for it in range(4):
    keys = [k for k in P if not (P[k][3] in ("WAVE", "CHIP", "MODE", "ARP", "REG", "PERC", "ROTR") and it > 0)]
    rng.shuffle(keys); imp = False
    for k in keys:
        lo, hi, v0, _ = P[k]; c0 = cur.get(k, v0); st = max(1, (hi - lo) // (6 * (it + 1)))
        cands = sorted({min(hi, max(lo, c0 + d)) for d in (-2 * st, -st, st, 2 * st)} - {c0})
        with ThreadPoolExecutor(8) as ex: out = list(ex.map(ev, enumerate([dict(cur, **{k: v}) for v in cands])))
        for sc, f, d in out:
            if sc < cs - 1e-3: cs, cf, cur, imp = sc, f, d, True
    print("pass", it, round(cs, 2), cf, cur, flush=True)
    if not imp: break
json.dump({"eng": eng, "pre": pre, "over": cur, "names": {k: P[k][3] for k in cur}, "feat": cf, "orig": F0}, open(f"best_{tag}.json", "w"))
