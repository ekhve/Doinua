#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Grain engine's factory sources (#142, D-300): fm1kit/src/grain/*.efs -> fm1kit/src/grain/grain_src.h.

The two sounds are ECHOFIELD's (CC0-1.0, fm1kit/src/grain/LICENSE), kept as ECHOFIELD keeps them (EFB1): IMA ADPCM, a
block of 256 samples in 132 bytes, its first four the decoder's state before the block (pred, little-endian int16; the
step index; a pad byte), then 128 bytes of nibbles, the low one first. Any block decodes on its own, so a grain starts
anywhere. Run it again when a .efs changes; the header is committed (the build does not run it)."""
import pathlib
import zlib

HERE = pathlib.Path(__file__).resolve().parent.parent / "fm1kit" / "src" / "grain"
# name, file, rate, frames, CRC-32 (ECHOFIELD's factory.json at 5ad3e187), tune: the semitones that bring the sound's
# strongest pitch class to C, so a key plays its own note (D-300; measured by its chroma: FELT PIANO C with A, an A minor
# seventh, kept; VOX CHOIR F#, six down)
SOURCES = [("FELT PIANO", "felt-piano.efs", 16000, 37120, 1796032180, 0),
           ("VOX CHOIR", "vox-choir.efs", 16000, 37120, 3674386768, -6)]


def main():
    out = ["/* SPDX-License-Identifier: CC0-1.0 (the sounds; tools/gen_grain_src.py writes this file) */",
           "/* The Grain engine's factory sources (D-300): ECHOFIELD's FELT PIANO and VOX CHOIR, EFB1 blocks (see the",
           " * generator). Generated: do not edit. */",
           "#define GRAIN_NFACTORY %d" % len(SOURCES)]
    for i, (name, fn, rate, frames, crc, tune) in enumerate(SOURCES):
        b = (HERE / fn).read_bytes()
        blocks = (frames + 255) // 256
        assert len(b) == blocks * 132, (fn, len(b))
        assert zlib.crc32(b) & 0xFFFFFFFF == crc, (fn, "not the CRC-32 in ECHOFIELD's factory.json")
        out.append("static const uint8_t GRAIN_SRC%d[%d] = {   /* %s */" % (i, len(b), name))
        for k in range(0, len(b), 24):
            out.append("    " + ",".join("0x%02x" % x for x in b[k:k + 24]) + ",")
        out.append("};")
    out.append("static const struct { const char *name; const uint8_t *data; uint32_t frames; uint16_t rate; int8_t tune; } GRAIN_FACTORY[] = {")
    for i, (name, fn, rate, frames, crc, tune) in enumerate(SOURCES):
        out.append('    { "%s", GRAIN_SRC%d, %d, %d, %d },' % (name, i, frames, rate, tune))
    out.append("};")
    (HERE / "grain_src.h").write_text("\n".join(out) + "\n")
    print("grain     %s (%d sources)" % (HERE / "grain_src.h", len(SOURCES)))


if __name__ == "__main__":
    main()
