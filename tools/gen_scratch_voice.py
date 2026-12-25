#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The factory voice RO-BO-TI (D-380; AHHH before it, D-321): made here, no recording (nobody's voice, nobody's record)
-> fm1kit/src/scratch_voice.h. SCRATCH plays it as its factory record, VOCODER sings it as its factory voice.

Three vowels, "o", "a" and "i", each one period of a glottal source (-5 dB an octave) through the vowel's three formants,
band-limited so a fast stroke does not alias, 128 points of int8. The words as knots every 512 samples at 22 050 Hz: the
phase there (turns, Q16), the level (0..255), the vowel and its breath (how much noise, 0..15: the consonants). ahhh.h
reads the voice anywhere from them, as a record is read anywhere. Run it again when this changes; the header is committed
(the build does not run it). The owner picked RO-BO-TI from four made voices, 2026-12-25."""
import math
import pathlib

OUT = pathlib.Path(__file__).resolve().parent.parent / "fm1kit" / "src" / "scratch_voice.h"
RATE, KNOT, N = 22050, 512, 128
VOWELS = {"o": (570, 840, 2410), "a": (730, 1090, 2440), "i": (270, 2290, 3010)}
ORDER = "oai"
BW = (90, 110, 170)
BASE = 130.0                                   # the voice's pitch at 0 semitones
# the words: (ms, vowel, semitones from, to, level from, to, breath)
WORDS = [(40, "o", 0, 0, 0, 1, 0.5), (140, "o", 0, 0, 1, 0.9, 0.02), (60, "o", 0, 0, 0.2, 0.2, 0.3),
         (160, "o", -2, -2, 1, 0.9, 0.02), (80, "o", 0, 0, 0, 0, 0),
         (40, "a", 3, 3, 0, 1, 0.5), (180, "a", 3, 3, 1, 0.9, 0.02), (60, "a", 3, 3, 0.2, 0.2, 0.3),
         (140, "i", 5, 5, 1, 0.8, 0.02), (100, "i", 5, 5, 0.8, 0, 0)]


def period(v):
    f0, out = RATE / N, [0.0] * N
    for h in range(1, int(5500 / f0)):
        f = h * f0
        g = sum(1.0 / math.sqrt(1 + ((f - fc) / bw) ** 2) for fc, bw in zip(VOWELS[v], BW))
        ph = 0 if h % 2 else math.pi / 2
        for n in range(N):
            out[n] += g / h ** 0.9 * math.sin(2 * math.pi * h * n / N + ph)
    m = max(abs(x) for x in out)
    return [round(127 * x / m) for x in out]


def knots():
    ks = []
    for ms, v, p0, p1, l0, l1, nz in WORDS:
        n = max(1, round(ms * RATE / 1000 / KNOT))
        for k in range(n):
            t = k / n
            ks.append((v, p0 + (p1 - p0) * t, l0 + (l1 - l0) * t, nz))
    ks.append((ks[-1][0], ks[-1][1], 0.0, 0.0))
    phase, ph, lev, shape = [], 0.0, [], []
    for v, p, l, nz in ks:
        phase.append(int(ph * 65536) & 0xFFFFFFFF)
        ph += BASE * 2 ** (p / 12) * KNOT / RATE
        lev.append(round(255 * l))
        shape.append(ORDER.index(v) | min(15, round(nz * 15)) << 4)
    return phase, lev, shape


def rows(xs, w):
    return ["    " + ", ".join(str(x) for x in xs[k:k + w]) + "," for k in range(0, len(xs), w)]


def main():
    phase, lev, shape = knots()
    out = ["/* SPDX-License-Identifier: GPL-3.0-only (tools/gen_scratch_voice.py writes this file) */",
           "/* The factory voice RO-BO-TI (D-380): one period each of \"o\", \"a\" and \"i\" (128 points), and every %d samples at"
           % KNOT,
           " * %d Hz the voice's phase, level and shape (bits 0-1 the vowel, 4-7 the breath). Made by the generator: no recording." % RATE,
           " * Generated: do not edit. */",
           "#define SC_VOICE_KNOT %d" % KNOT, "#define SC_VOICE_KNOTS %d" % (len(lev) - 1), "#define SC_VOICE_N %d" % N,
           "static const int8_t SC_VOICE_WAVE[%d][%d] = {" % (len(ORDER), N)]
    for v in ORDER:
        out += ["  {"] + rows(period(v), 16) + ["  },"]
    out.append("};")
    out += ["static const uint32_t SC_VOICE_PHASE[%d] = {" % len(phase)] + rows(phase, 8) + ["};"]
    out += ["static const uint8_t SC_VOICE_LEVEL[%d] = {" % len(lev)] + rows(lev, 24) + ["};"]
    out += ["static const uint8_t SC_VOICE_SHAPE[%d] = {" % len(shape)] + rows(shape, 24) + ["};"]
    OUT.write_text("\n".join(out) + "\n")
    print("voice    %s (%d knots, %.2f s)" % (OUT, len(lev) - 1, (len(lev) - 1) * KNOT / RATE))


if __name__ == "__main__":
    main()
