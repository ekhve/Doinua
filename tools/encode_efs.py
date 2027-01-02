#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A sound file -> a Grain factory sample (D-424, D-508): 23040 samples at 10 kHz (2.30 s), mono, peak at 89 % of full
scale, evened out by a soft limiter to an RMS of a quarter of full scale (the FELT PIANO's, so grains read anywhere
are about as loud), 10 ms fades at both ends, written as EFB1 blocks (tools/gen_grain_src.py: IMA ADPCM, 256 samples in 132
bytes, each block starting with the decoder's state, so a grain starts anywhere).

    python3 tools/encode_efs.py SOUND START_S OUT.efs
    python3 tools/encode_efs.py OLD.efs OLD_RATE OUT.efs    the same sound at FS, its level kept (D-508 made the 10 kHz
                                                            SOFT CHORDS so, from D-424's at 16 kHz: fm1kit/src/grain in git)

needs ffmpeg and numpy (a tool, not the build)."""
import subprocess
import sys

import numpy as np

N, FS = 23040, 10000
STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
        107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
        876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
        5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385,
        24623, 27086, 29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]


def load(path, start):
    raw = subprocess.run(["ffmpeg", "-loglevel", "error", "-ss", str(start), "-i", path, "-ac", "1", "-ar", str(FS),
                          "-f", "f32le", "-"], capture_output=True, check=True).stdout
    x = np.frombuffer(raw, np.float32)[:N].astype(np.float64)
    assert len(x) == N, "the sound is shorter than 2.30 s from there"
    x -= x.mean()
    x /= np.abs(x).max()
    lo, hi = 0.01, 20.0                              # tanh(g x) / tanh(g): g found so that the RMS is 0.25 / 0.89
    for _ in range(40):
        g = (lo + hi) / 2
        y = np.tanh(g * x) / np.tanh(g)
        lo, hi = (g, hi) if np.sqrt((y * y).mean()) < 0.25 / 0.89 else (lo, g)
    x = y * 0.89
    f = FS // 100
    x[:f] *= np.linspace(0, 1, f)
    x[-f:] *= np.linspace(1, 0, f)
    return [int(v) for v in np.clip(np.round(x * 32767), -32768, 32767)]


def encode(x):
    out, p, ix = bytearray(), 0, 0
    for b in range(0, len(x), 256):
        out += p.to_bytes(2, "little", signed=True) + bytes([ix, 0])
        nib = []
        for s in x[b:b + 256] + [0] * (256 - len(x[b:b + 256])):
            st, d, n = STEP[ix], s - p, 0
            if d < 0:
                n, d = 8, -d
            q = st >> 3
            if d >= st:
                n, d, q = n | 4, d - st, q + st
            if d >= st >> 1:
                n, d, q = n | 2, d - (st >> 1), q + (st >> 1)
            if d >= st >> 2:
                n, q = n | 1, q + (st >> 2)
            p = max(-32768, min(32767, p - q if n & 8 else p + q))
            ix = max(0, min(88, ix + IDX[n & 7]))
            nib.append(n)
        out += bytes(nib[i] | (nib[i + 1] << 4) for i in range(0, 256, 2))
    return bytes(out)


def decode(b):
    x = []
    for k in range(0, len(b), 132):
        p, ix = int.from_bytes(b[k:k + 2], "little", signed=True), b[k + 2]
        for c in b[k + 4:k + 132]:
            for n in (c & 15, c >> 4):
                st = STEP[ix]
                q = (st >> 3) + (st if n & 4 else 0) + ((st >> 1) if n & 2 else 0) + ((st >> 2) if n & 1 else 0)
                p = max(-32768, min(32767, p - q if n & 8 else p + q))
                ix = max(0, min(88, ix + IDX[n & 7]))
                x.append(p)
    return np.array(x, float)


def resample(path, rate):
    x = decode(open(path, "rb").read())
    n = len(x) * FS // rate
    y = np.fft.irfft(np.fft.rfft(x)[:n // 2 + 1], n) * n / len(x)   # the band both rates hold, nothing folded back
    f = FS // 100
    y[:f] *= np.linspace(0, 1, f)
    y[-f:] *= np.linspace(1, 0, f)
    y = y[:N]
    assert len(y) == N, "the sound is shorter than 2.30 s"
    return [int(v) for v in np.clip(np.round(y), -32768, 32767)]


if __name__ == "__main__":
    b = encode(resample(sys.argv[1], int(sys.argv[2])) if sys.argv[1].endswith(".efs") else load(sys.argv[1], float(sys.argv[2])))
    open(sys.argv[3], "wb").write(b)
    print("efs       %s  %d B" % (sys.argv[3], len(b)))
