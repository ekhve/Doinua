#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The MPC Sample plug-ins do what mpc/README.md says, on this computer (after mpc/build.py; about half a minute).

  mpc/test/check.py --sdk DIR [--arm64] [--gains] [--demo DIR]
--arm64: the files that go on the card, through qemu-aarch64-static, play what the PC build plays. --gains: print the gain
each sound needs (src/sounds.inc). --demo: write what the checks played, as WAV files. Needs g++ and espeak-ng."""
import argparse, re, subprocess, sys, tempfile, wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent.parent
OUT, HERE, FS = ROOT / "build" / "mpc", ROOT / "mpc" / "test", 44100
INC = (ROOT / "mpc" / "src" / "sounds.inc").read_text()
SOUNDS = [(m[0], float(m[1]), m[2] == "true") for m in re.findall(r'\{"([^"]+)", *\d+, *\d+, *([\d.]+)f, *(\w+)\}', INC)]
HELD = [s for s in SOUNDS if s[2]]
SRC = ["Pads", "Hold", "Pop", "Sad", "Doo-wop", "Jazz", "Soul", "Two", "Dark"]
bad = 0


def check(what, ok, got=""):
    global bad
    bad += not ok
    print(f"{'ok  ' if ok else 'FAIL'} {what}{'  (' + str(got) + ')' if got != '' else ''}")


class Rig:
    def __init__(self, sdk):
        self.tmp = Path(tempfile.mkdtemp(prefix="doinua-mpc-"))
        cc = [["g++", "-std=c++17", "-O2", f"-I{sdk}/framework", HERE / "render.cpp", "-o", self.tmp / "render", "-ldl"],
              ["g++", "-std=c++17", "-O2", HERE / "keytone_test.cpp", "-o", self.tmp / "keytone"],
              ["g++", "-std=c++17", "-O2", f"{sdk}/tools/host-sim/host_sim.cpp", "-o", self.tmp / "host_sim", "-ldl"]]
        self.arm = ["aarch64-linux-gnu-g++", "-std=c++17", "-O2", f"-I{sdk}/framework", HERE / "render.cpp", "-o", self.tmp / "render-arm", "-ldl"]
        with ThreadPoolExecutor(3) as ex:
            list(ex.map(lambda c: subprocess.run(c, check=True), cc))
        self.n = 0

    def go(self, plug, x, *params, bpm=0, copies=1, block=128, arm=False):
        """x through the plug-in; params "INDEX=0..1" or "COPY:INDEX=0..1" """
        self.n += 1
        i, o = self.tmp / f"{self.n}.in", self.tmp / f"{self.n}.out"
        x.astype("<f4").tofile(i)
        cmd = ["qemu-aarch64-static", "-L", "/usr/aarch64-linux-gnu", self.tmp / "render-arm"] if arm else [self.tmp / "render"]
        r = subprocess.run([*cmd, OUT / f"{plug}-{'arm64' if arm else 'native'}.so", i, o, str(block), str(bpm), str(copies), *params], capture_output=True, text=True)
        if r.returncode:
            raise SystemExit(f"{plug}: {r.returncode} {r.stderr}")
        y = np.fromfile(o, "<f4").reshape(copies, -1, 2)
        i.unlink(), o.unlink()
        self.cpu, self.again = float(r.stdout.split()[0]), r.stdout.split()[1] == "1"
        return y if copies > 1 else y[0]


def at(i, n): return i / (n - 1)
def snd(name, vox=False): names = [s[0] for s in (HELD if vox else SOUNDS)]; return f"0={at(names.index(name), len(names)):.6f}"
def chords(name): return f"1={at(SRC.index(name), len(SRC)):.6f}"
def key(k): return f"2={at(k, 24):.6f}"


def speech(tmp):
    f = tmp / "voice.wav"
    subprocess.run(["espeak-ng", "-s", "130", "-w", f, "Good morning. We make music together, all day and all night."], check=True)
    with wave.open(str(f)) as w:
        v, r = np.frombuffer(w.readframes(w.getnframes()), "<i2") / 32768, w.getframerate()
    v = np.interp(np.arange(int(len(v) * FS / r)) * r / FS, np.arange(len(v)), v) * 0.7
    return np.stack([v, v], 1)


def pads(notes, secs):
    """the key-tone sample from the card, played at each (from, to, note), as a sampler repitches it"""
    with wave.open(str(OUT / "card" / "Doinua Keys C4.wav")) as w:
        s = np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, 2) / 32768
    x = np.zeros((int(secs * FS), 2))
    for a, b, n in notes:
        t = np.arange(int((b - a) * FS)) * 2 ** ((n - 60) / 12)
        seg = np.stack([np.interp(t, np.arange(len(s)), s[:, c]) for c in (0, 1)], 1)
        env = np.minimum(1, np.minimum(np.arange(len(t)) / 44, (len(t) - np.arange(len(t))) / 220))
        x[int(a * FS):int(a * FS) + len(t)] += seg * env[:, None]
    return x


def chroma(y):
    y = y.mean(1)
    f = np.abs(np.fft.rfft(y * np.hanning(len(y)), 1 << 17))
    hz = np.fft.rfftfreq(1 << 17, 1 / FS)
    use = (hz > 100) & (hz < 1100)
    c = np.zeros(12)
    np.add.at(c, np.round(69 + 12 * np.log2(hz[use] / 440)).astype(int) % 12, f[use] ** 2)
    return c / c.max()


def has(y, pcs):                                # the chord's notes are the loudest pitch classes
    return set(np.argsort(chroma(y))[-len(pcs):]) == set(pcs)


def bands(y):
    y = y.mean(1)
    fr = np.lib.stride_tricks.sliding_window_view(y, 1024)[::512] * np.hanning(1024)
    p = np.abs(np.fft.rfft(fr)) ** 2
    e = np.geomspace(3, 200, 13).astype(int)
    return np.stack([np.sqrt(p[:, a:b].mean(1)) for a, b in zip(e, e[1:])], 1)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sdk", required=True)
    ap.add_argument("--arm64", action="store_true")
    ap.add_argument("--gains", action="store_true")
    ap.add_argument("--demo", type=Path)
    a = ap.parse_args()
    g = Rig(a.sdk)
    quiet = np.zeros((2 * FS, 2))

    def level(s):
        y = Rig.go(g, "synth", quiet, snd(s[0]), chords("Hold"))
        y = np.arctanh(np.clip(y, -0.9999, 0.9999))
        return max(y[i:i + 11025].std() for i in (4410, 22050, 44100))
    if a.gains:
        for s in SOUNDS:
            print(f"{s[0]:9s} {s[1] * 0.16 / level(s):.2f}f")
        return
    demo = {}
    r = subprocess.run([g.tmp / "keytone"], capture_output=True, text=True)
    check("key tones: the notes played are the notes heard", r.returncode == 0, r.stdout.strip().splitlines()[-1])
    for p in ("vox", "synth"):
        r = subprocess.run([g.tmp / "host_sim", OUT / f"{p}-native.so", "test", "--playing"], capture_output=True, text=True)
        check(f"{p}: Akai's host simulator", r.returncode == 0, r.stdout.strip().splitlines()[-1])

    lv = [level(s) for s in SOUNDS]
    check("every sound sounds, about as loud as the others", all(0.1 < x < 0.24 for x in lv), f"{min(lv):.2f} to {max(lv):.2f}")

    v = speech(g.tmp)
    secs = len(v) / FS
    y = demo["vox-pop"] = g.go("vox", v, snd("Saws", True), chords("Pop"), bpm=120)
    cpu = g.cpu
    half = np.concatenate([v, v, v, v])[:FS * 8]
    z = g.go("vox", half, snd("Saws", True), chords("Pop"), key(0), bpm=120)
    ok = [has(z[int((2 * i + 0.3) * FS):int((2 * i + 1.9) * FS)], c) for i, c in enumerate([(0, 4, 7), (7, 11, 2), (9, 0, 4), (5, 9, 0)])]
    check("Vox: Pop in C sings C, G, Am, F, a bar each", all(ok), ok)
    z = g.go("vox", half, snd("Saws", True), chords("Sad"), key(21), bpm=0)
    check("Vox: song stopped: it holds the first chord (Sad in Am: F)", has(z[FS:], (5, 9, 0)))
    bv, by = bands(v), bands(y)
    corr = [np.corrcoef(bv[:, i], by[:, i])[0, 1] for i in range(12)]
    check("Vox: the words: each band moves as the voice's", np.mean(corr) > 0.75, f"{np.mean(corr):.2f}")
    check("Vox: about as loud as the voice", 0.6 < y.std() / v.std() < 1.6, f"{y.std() / v.std():.2f}")
    check("Vox: no voice, no sound", abs(g.go("vox", quiet)).max() < 1e-4)
    check("Vox: MIX 0 is the voice alone", abs(g.go("vox", v, "5=0") - v).max() < 0.06)
    k = pads([(0.2, 2.2, n) for n in (62, 65, 69)] + [(2.2, secs, n) for n in (60, 64, 67)], secs)
    y = demo["vox-pads"] = g.go("vox", v + k, snd("Saws", True), chords("Pads"))
    check("Vox: voice and keys on one submix: the chords come from the pads (Dm, C)", has(y[int(0.5 * FS):int(2.1 * FS)], (2, 5, 9)) and has(y[int(2.5 * FS):], (0, 4, 7)))

    tune = [(0.25 * i, 0.25 * i + 0.2, n) for i, n in enumerate([60, 64, 67, 72, 71, 67, 64, 62])] + [(2, 3.5, n) for n in (48, 60, 64, 67)]
    y = demo["synth-pads"] = g.go("synth", pads(tune, 4.5), snd("JunoPad"), "5=0.3")
    check("Synth: pads play the synth (a C chord)", has(y[int(2.3 * FS):int(3.4 * FS)], (0, 4, 7)))
    k = pads([(0.2, 1.8, n) for n in (60, 64, 67)], 2)         # (its pitch is an overtone of the note it plays: compare, not measure)
    same = [g.go("synth", x, snd("JunoPad"), chords("Hold")) for x in (k, quiet)]
    check("Synth: the key tone itself never gets through", np.array_equal(*same))
    check("Synth: let go, it falls silent", abs(y[int(4.4 * FS):]).max() < 0.25 * abs(y).max())

    solo = [g.go("synth", quiet, snd(s), chords("Hold"), key(q)) for s, q in (("Saws", 0), ("JunoOrg", 2), ("Reese", 5))]
    both = g.go("synth", quiet, *[f"{i}:{p}" for i, (s, q) in enumerate((("Saws", 0), ("JunoOrg", 2), ("Reese", 5))) for p in (snd(s), key(q))], chords("Hold"), copies=3)
    check("three at once: each plays as it does alone", all(abs(both[i] - solo[i]).max() < 1e-6 for i in range(3)) and g.again)
    b = [g.go("vox", v, bpm=97, block=n) for n in (32, 128, 512)]
    check("any block size", all(abs(x).max() < 1 and abs(x.std() / b[0].std() - 1) < 0.02 for x in b))
    check("light: a small share of one core of this PC", cpu < 0.1, f"Vox {cpu * 100:.1f} %")
    if a.arm64:
        subprocess.run(g.arm, check=True)
        for p, x, q in (("vox", v, [snd("JunoPad", True), chords("Soul")]), ("synth", pads(tune, 4.5), [snd("Solina")])):
            m, n = g.go(p, x, *q, bpm=97), g.go(p, x, *q, bpm=97, arm=True)
            check(f"{p}: the card's arm64 file plays as the PC build", abs(m - n).max() < 0.01, f"differs by {abs(m - n).max():.5f}")
    if a.demo:
        demo["voice"] = v
        a.demo.mkdir(parents=True, exist_ok=True)
        for n, y in demo.items():
            with wave.open(str(a.demo / f"{n}.wav"), "wb") as w:
                w.setnchannels(2), w.setsampwidth(2), w.setframerate(FS)
                w.writeframes((np.clip(y * min(1, 0.9 / abs(y).max()) if abs(y).max() > 0.9 else y, -1, 1) * 32767).astype("<i2").tobytes())
    print(f"{bad} failed" if bad else "all passed")
    sys.exit(bad != 0)


if __name__ == "__main__":
    main()
