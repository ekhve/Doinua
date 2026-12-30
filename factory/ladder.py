#!/usr/bin/env python3
"""The cost ladder (#418): each recipe of companion-stress's scenes 20.. built up a layer at a time. For each layer:
the audio interrupt's load on the emulator (cycle-modelled, core 0, % of the budget), and from the host the voices
sounding, the stolen and lost counters over four seconds and the estimate the firmware limits new notes by
(kit_budget_mix, % of the budget; new notes are refused or steal above KIT_CPU_LIMIT). Usage: factory/ladder.py [r ...]"""
import os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
EMU = ROOT / "third_party/fm1-emu/target/release/fm1-live"
APP = ROOT / "build/companion-stress"
BUDGET = 110809185
RECIPES = {
    0: ["USER drums", "+ long sample held", "+ TRAP kit", "+ bass (BS2)", "+ chords (Juno)", "+ lead (OberVave)", "+ sends", "+ FX chain", "+ GLITCH"],
    1: ["chords (Juno)", "+ bass (BS2)", "+ lead (OberVave)", "+ hat in 32nds", "+ drums", "+ pad (FMini drone)", "+ sends", "+ FX chain", "+ GLITCH"],
    2: ["drums in 8ths", "+ bass", "+ chords", "+ melody", "+ sample", "+ reverb", "(same)", "(same)", "(same)"],
    3: ["ENSEMBLE STR chords", "+ Latin drums, 16th hat", "+ TAURUS PEDAL", "+ CLAV SOFT 16ths", "+ Station Bass", "+ SYNTH BRASS", "+ sends", "+ FX chain", "+ GLITCH"],
}
def emu_peak(scene, r):
    """the peak and the mean over 16 windows across one loop (two bars), each 30 ms after an 8th (where it peaks, D-312)"""
    loop = 2 * 4 * 60000 / (85 if r == 3 else 120)
    shots = [int(3000 + i * loop / 16 + 30) for i in range(16)]
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as pool:
        v = [x for x in pool.map(lambda at: emu(scene, at), shots) if x == x]
    return (max(v), sum(v) / len(v)) if v else (float("nan"), float("nan"))
def emu(scene, shot=6000):
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, FM1_STRICT="1", FM1_ISR_WHOLE="14", FM1_BENCH_KEYS=f"800:e6:+{scene}")
        r = subprocess.run([str(EMU), "--usb", "--fwsc", str(APP / "companion-stress.fwsc"), "--shot", str(shot)],
                           env=env, cwd=d, capture_output=True, text=True)
        for ln in r.stdout.splitlines():
            if ln.startswith("FM1_ISR_WHOLE"):
                _, n, tot, cyc, hz = ln.split()[:5]
                return 100.0 * int(n) * int(hz) / int(cyc) / BUDGET
    return float("nan")
def host(scene):
    # Include the 6000 ms report. A run ending exactly there stops before that frame.
    ms = 6050
    with tempfile.TemporaryDirectory() as d:
        subprocess.run([str(APP / "app-host"), "--ms", str(ms), "--keys", f"800:e6:+{scene}", "--out", d], capture_output=True, check=True)
        log = (Path(d) / "log.txt").read_text()
    # D-454 added load between lost and est. Older builds omit it.
    pattern = r"^(\d+) stolen (\d+) voices (\d+) lost (\d+)(?: load \d+)? est (\d+)"
    rows = {int(m[1]): tuple(map(int, m.groups()[1:])) for m in re.finditer(pattern, log, re.M)}
    if not all(t in rows for t in range(2000, 6001, 1000)):
        raise RuntimeError(f"scene {scene}: missing voice counters in companion-stress log")
    after = [rows[t] for t in range(3000, 6001, 1000)]
    stolen = rows[6000][0] - rows[2000][0]
    lost = rows[6000][2] - rows[2000][2]
    return max(r[1] for r in after), stolen, lost, max(r[3] for r in after) / 10.0
for r in [int(a) for a in sys.argv[1:]] or sorted(RECIPES):
    print(f"recipe {r}"); sys.stdout.flush()
    for k, name in enumerate(RECIPES[r]):
        if name == "(same)": continue
        sc = 20 + 10 * r + k
        peak, mean = emu_peak(sc, r); v, st, lost, est = host(sc)
        print(f"  {k + 1}  {name:28s} peak {peak:5.1f} %  mean {mean:5.1f} %   estimate {est:5.1f} %   voices {v:2d}   stolen in 4 s {st:3d}   lost in 4 s {lost:3d}"); sys.stdout.flush()
