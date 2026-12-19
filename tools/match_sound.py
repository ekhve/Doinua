#!/usr/bin/env python3
"""Match a recorded sound with the closest preset our engines play (#170). A factory tool, never in the firmware.

    python3 tools/match_sound.py RECORDING.wav --note C4 --hold 1.2 [--out work/match] [--top 5]
    python3 tools/match_sound.py --selftest "CLOUD PAD"      the tool must find a preset from its own render

It renders every sound of the Sound Browser with the host simulator (the same code as the FM-1: build it first with
`python3 tools/build.py --host-only companion`), the note held as long as in the recording, and scores each one
against the recording: the spectrum over time in 40 log-spaced bands, plus the loudness envelope, both after the onset
and with the overall level taken out. The lowest score is the closest. It writes a ranking (ranking.md, ranking.json)
and an A/B file of the best (the recording, a pause, then ours: ab.wav). The owner decides by ear.

Step 4 of #170 (searching a preset's own Sound Edit parameters) comes after this first step.
"""
import argparse, json, os, re, subprocess, sys, tempfile, wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
FS = 44100
NOTE_AT = 1300                     # ms: the note starts here, after the sound is chosen
NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]


def note_ok(n):
    m = re.fullmatch(r"([A-G]#?)(-?\d)", n)
    if not m or m.group(1) not in NAMES:
        sys.exit(f"match_sound: a note as C4 or F#3, not {n!r}")
    return n


def read_wav(p):
    with wave.open(str(p)) as w:
        ch, sw, fs, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        raw = w.readframes(n)
    if sw == 2:
        x = np.frombuffer(raw, "<i2").astype(np.float64) / 32768
    elif sw == 3:
        b = np.frombuffer(raw, np.uint8).reshape(-1, 3)
        x = ((b[:, 0].astype(np.int32) | (b[:, 1].astype(np.int32) << 8) | (b[:, 2].astype(np.int32) << 16)) << 8 >> 8) / 8388608
    elif sw == 4:
        x = np.frombuffer(raw, "<i4").astype(np.float64) / 2147483648
    else:
        sys.exit(f"match_sound: {sw * 8}-bit WAV is not read; send 16, 24 or 32-bit PCM")
    x = x.reshape(-1, ch).mean(axis=1)
    if fs != FS:                                   # linear resampling is enough for a spectral match
        t = np.arange(int(len(x) * FS / fs)) * fs / FS
        x = np.interp(t, np.arange(len(x)), x)
    return x


def write_wav(p, x):
    y = np.clip(x, -1, 1)
    with wave.open(str(p), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(FS)
        w.writeframes((y * 32767).astype("<i2").tobytes())


def onset(x):                                      # the first sample above -40 dB of the peak
    pk = np.max(np.abs(x)) if len(x) else 0
    if pk == 0:
        return 0
    i = np.argmax(np.abs(x) > pk * 0.01)
    return max(0, i - 64)


BANDS = np.geomspace(40, 16000, 41)
FLOOR = 50                         # dB under the peak: below it is noise (a recording has some), not the sound


def features(x, secs):
    """[frames, 40] band levels in dB and [frames] loudness in dB, from the onset, the overall level taken out"""
    x = x[onset(x):][: int(secs * FS)]
    n, hop = 2048, 512
    if len(x) < n:
        x = np.pad(x, (0, n - len(x)))
    win = np.hanning(n)
    fr = np.lib.stride_tricks.sliding_window_view(x, n)[::hop] * win
    sp = np.abs(np.fft.rfft(fr, axis=1)) ** 2
    f = np.fft.rfftfreq(n, 1 / FS)
    idx = np.searchsorted(f, BANDS)
    bands = np.stack([sp[:, a:max(b, a + 1)].sum(axis=1) for a, b in zip(idx[:-1], idx[1:])], axis=1)
    loud = 10 * np.log10(sp.sum(axis=1) + 1e-12)
    bdb = 10 * np.log10(bands + 1e-12)
    ref = np.max(loud)
    return np.maximum(bdb - ref, -FLOOR), np.maximum(loud - ref, -FLOOR)


def score(a, b):
    (ba, la), (bb, lb) = a, b
    k = min(len(la), len(lb))
    if k == 0:
        return 1e9
    w = np.clip(la[:k] + FLOOR, 0, FLOOR) / FLOOR + 0.1     # frames that sound count more than the tail
    spec = np.sum(w[:, None] * np.abs(ba[:k] - bb[:k])) / (np.sum(w) * ba.shape[1])
    env = np.mean(np.abs(la[:k] - lb[:k]))
    tail = abs(len(la) - len(lb)) / max(len(la), len(lb)) * 20
    return float(spec + 0.5 * env + tail)


def render(app_host, k, note, hold, work):
    """the browser's k-th sound after the one the list opens on, the note held hold s: (engine, name, audio)"""
    up = NOTE_AT + int(hold * 1000)
    move = f"1040:e6:+{k}," if k else ""          # the list opens a step on; a turn of k moves k (it wraps round)
    keys = f"900:e1:+2,1000:e6:+1,{move}{NOTE_AT}:{note}@100,{up}:{note}^"
    out = Path(work) / f"s{k:03d}"
    out.mkdir(parents=True, exist_ok=True)
    subprocess.run([str(app_host), "--ms", str(up + 2500), "--keys", keys, "--out", str(out)], capture_output=True, check=True)
    eng = name = "?"
    for line in (out / "log.txt").read_text().splitlines():
        m = re.match(r"(\d+) companion: sound 2\t([^\t]+)\t(.+)", line)
        if m:
            eng, name = m.group(2), m.group(3)
    x = read_wav(out / "audio.wav")[int(NOTE_AT * FS / 1000):]
    return eng, name, x


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("recording", nargs="?")
    ap.add_argument("--note", default="C4")
    ap.add_argument("--hold", type=float, default=1.2, help="how long the note is held in the recording, s")
    ap.add_argument("--out", default=str(ROOT / "work" / "match"))
    ap.add_argument("--top", type=int, default=5)
    ap.add_argument("--count", type=int, default=0, help="sounds to try (default: the browser's SB_NALL)")
    ap.add_argument("--selftest", metavar="NAME", help="use our own render of NAME as the recording; it must rank first")
    a = ap.parse_args()
    note_ok(a.note)
    app_host = ROOT / "build" / "companion" / "app-host"
    if not app_host.exists():
        sys.exit("match_sound: build the host simulator first: python3 tools/build.py --host-only companion")
    n = a.count or int(re.search(r"#define SB_NALL (\d+)", (ROOT / "apps/companion/sb_data.h").read_text()).group(1))
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    work = tempfile.mkdtemp(dir=out)
    with ThreadPoolExecutor(os.cpu_count() or 4) as ex:
        res = list(ex.map(lambda k: (k,) + render(app_host, k, a.note, a.hold, work), range(n)))
    seen, uniq = set(), []                         # the list wraps round: each sound once
    for r in res:
        if r[1] != "Drums" and (r[1], r[2]) not in seen:   # a drum kit is not a held note
            seen.add((r[1], r[2])); uniq.append(r)
    res = uniq
    if a.selftest:
        hit = [r for r in res if r[2].upper() == a.selftest.upper()]
        if not hit:
            sys.exit(f"match_sound: no sound named {a.selftest!r}")
        rng = np.random.default_rng(1)             # another level and a little noise: the score takes the level out
        x = hit[0][3]
        target = x * 0.7 + rng.normal(0, 0.001 * np.max(np.abs(x)), len(x))   # noise 60 dB under the peak
    else:
        if not a.recording:
            sys.exit("match_sound: a recording (WAV), or --selftest NAME")
        target = read_wav(a.recording)
    secs = a.hold + 1.5
    ft = features(target, secs)
    ranked = sorted(((score(ft, features(x, secs)), k, eng, name, x) for k, eng, name, x in res), key=lambda r: r[0])
    rows = [{"score": round(s, 2), "engine": eng, "preset": name, "browser_step": k} for s, k, eng, name, _ in ranked]
    (out / "ranking.json").write_text(json.dumps(rows, indent=1) + "\n")
    best_eng = {}
    for r in rows:
        best_eng.setdefault(r["engine"], r)
    md = [f"# Closest presets to {a.selftest or Path(a.recording).name} ({a.note}, held {a.hold} s)", "",
          "| # | score | engine | preset |", "|---|---|---|---|"]
    md += [f"| {i + 1} | {r['score']} | {r['engine']} | {r['preset']} |" for i, r in enumerate(rows[: a.top])]
    md += ["", "Best of each engine:", "", "| engine | score | preset |", "|---|---|---|"]
    md += [f"| {e} | {r['score']} | {r['preset']} |" for e, r in sorted(best_eng.items(), key=lambda kv: kv[1]["score"])]
    (out / "ranking.md").write_text("\n".join(md) + "\n")
    t, b = target[onset(target):][: int(secs * FS)], ranked[0][4][onset(ranked[0][4]):][: int(secs * FS)]
    norm = lambda y: y / (np.max(np.abs(y)) + 1e-9) * 0.7
    write_wav(out / "ab.wav", np.concatenate([norm(t), np.zeros(FS // 2), norm(b)]))
    print("\n".join(md[: 4 + a.top]))
    print(f"\nA/B: {out / 'ab.wav'} (the recording, then {ranked[0][3]})")
    if a.selftest and rows[0]["preset"].upper() != a.selftest.upper():
        sys.exit(f"match_sound: self-test failed, {rows[0]['preset']} ranked first, not {a.selftest}")


if __name__ == "__main__":
    main()
