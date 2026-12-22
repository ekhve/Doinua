#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SCRATCH's factory sound (D-321, #314): AHHH, a shouted "ah" made here (no recording: nobody's voice, nobody's record)
-> fm1kit/src/scratch_voice.h.

One period of an "ah" (a shouted glottal source, about -4 dB an octave, through the vowel's four formants, F1 730, F2 1090, F3 2440,
F4 3400 Hz, sung at 180 Hz), band-limited to 26 harmonics so a fast stroke does not alias, 256 points of int8. The shout's
pitch (a quick rise from 190 to 235 Hz, then down to 150 Hz) and loudness (a hard attack, a long fall) every 512 samples at
22 050 Hz as the phase there (turns, Q16) and a level (0..255); scratch.c reads the voice anywhere from them, as a record is
read anywhere. Run it again when this changes; the header is committed (the build does not run it)."""
import math
import pathlib

OUT = pathlib.Path(__file__).resolve().parent.parent / "fm1kit" / "src" / "scratch_voice.h"
RATE, KNOT, KNOTS = 22050, 512, 36             # 36 knots of 512 samples: 0.84 s
FORMANTS = [(730, 90, 1.0), (1090, 110, 0.7), (2440, 170, 0.35), (3400, 250, 0.2)]
F0 = 180.0


def formant_gain(f):
    g = 0.0
    for fc, bw, a in FORMANTS:                 # each a resonance: a / sqrt(1 + ((f - fc) / (bw / 2))^2)
        g += a / math.sqrt(1 + ((f - fc) / (bw / 2)) ** 2)
    return g


def wave():
    xs = []
    for i in range(256):
        s = 0.0
        for h in range(1, 27):
            amp = h ** -0.6 * formant_gain(h * F0) + (0.08 / h if h < 4 else 0)   # a shout: a bright source (-4 dB an octave)
            s += amp * math.sin(2 * math.pi * h * i / 256 - h * 0.5)
        xs.append(s)
    peak = max(abs(x) for x in xs)
    return [round(x / peak * 127) for x in xs]


def contour():
    phase, ph, lev = [], 0.0, []
    for k in range(KNOTS + 1):
        t = k * KNOT / RATE
        phase.append(int(ph * 65536) & 0xFFFFFFFF)
        f0 = 190 + 45 * t / 0.09 if t < 0.09 else 235 - 85 * (t - 0.09) / 0.75
        ph += f0 * KNOT / RATE
        a = min(1.0, t / 0.012) * (1.0 if t < 0.12 else math.exp(-(t - 0.12) / 0.35))
        if t > 0.78: a *= max(0.0, 1 - (t - 0.78) / 0.06)
        lev.append(round(255 * a))
    return phase, lev


def main():
    w = wave()
    phase, lev = contour()
    out = ["/* SPDX-License-Identifier: GPL-3.0-only (tools/gen_scratch_voice.py writes this file) */",
           "/* SCRATCH's factory sound AHHH (D-321): one period of a shouted \"ah\" and the shout's phase and level every",
           " * %d samples at %d Hz. Made by the generator: no recording. Generated: do not edit. */" % (KNOT, RATE),
           "#define SC_VOICE_KNOT %d" % KNOT, "#define SC_VOICE_KNOTS %d" % KNOTS,
           "static const int8_t SC_VOICE_WAVE[256] = {"]
    for k in range(0, 256, 16):
        out.append("    " + ", ".join(str(x) for x in w[k:k + 16]) + ",")
    out.append("};")
    out.append("static const uint32_t SC_VOICE_PHASE[%d] = {" % (KNOTS + 1))
    for k in range(0, KNOTS + 1, 8):
        out.append("    " + ", ".join(str(x) for x in phase[k:k + 8]) + ",")
    out.append("};")
    out.append("static const uint8_t SC_VOICE_LEVEL[%d] = {" % (KNOTS + 1))
    out.append("    " + ", ".join(str(x) for x in lev) + ",")
    out.append("};")
    OUT.write_text("\n".join(out) + "\n")
    print("voice    %s" % OUT)


if __name__ == "__main__":
    main()
