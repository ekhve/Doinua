#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""An app's images for fm1kit (D-028): every PNG in apps/<app>/assets/ becomes IMG_<name> (a kit_image_t).
  tools/gen_images.py ASSETS_DIR OUT.h
And the user kit (ST-35, D-056): kits/user/NN-name.wav (or the folder FM1_USER_KIT names) becomes USER_KIT, each
sound on the key its number names (01 is F3, 27 G5), named the rest of its file name ("01-kick1.wav" is kick1),
mono, 22 050 Hz, a second at most each, stored as 4-bit IMA ADPCM (D-134). Sound files without a LICENSE file (LICENSE, LICENSE.txt or
LICENSE.md: whose sounds they are and on what terms) stop the build.
Palette-indexed (at most 255 colours: pixel art, or quantise first) and LZ coded (D-089, fm1kit.h KIT_IMAGE_LZ):
literal runs and copies of the last 4096 indices, row after row, about half the size of run-length pairs. Pixels with alpha below 128 use index 0, the transparent one; an image without such pixels
has no transparent index.
The opaque Learn backdrop ald_bg.png uses private compact copies (D-327, aldapa_background.h)."""
import os
import re
import struct
import sys
import wave
from collections import deque
from pathlib import Path

from PIL import Image


def rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def convert(path, compact=False):
    im = Image.open(path).convert("RGBA")
    w, h = im.size
    px = list(im.get_flattened_data() if hasattr(im, "get_flattened_data") else im.getdata())
    clear = any(a < 128 for *_, a in px)
    pal, index = ([None] if clear else []), {}
    idx = []
    for r, g, b, a in px:
        if a < 128:
            idx.append(0)
            continue
        c = rgb565(r, g, b)
        if c not in index:
            index[c] = len(pal)
            pal.append(c)
        idx.append(index[c])
    if len(pal) > 255:
        raise SystemExit(f"gen_images: {path.name} has {len(pal)} colours (255 at most: quantise it)")
    pal = [0 if c is None else c for c in pal]
    return w, h, pal, lz(idx, compact), 0 if clear else -1


LZ_WIN = 4096


def longest_copy(data, start, max_length=130):
    """Return the longest encodable copy and its backward distance."""
    window = max(0, start - LZ_WIN)
    lo, hi = 3, min(max_length, len(data) - start)
    best, distance = 0, 0
    while lo <= hi:
        length = (lo + hi) // 2
        # The search end lets a match begin at start - 1, even if the copy overlaps.
        previous = data.rfind(data[start:start + length], window, start + length - 1)
        if previous < 0:
            hi = length - 1
        else:
            best, distance = length, start - previous
            lo = length + 1
    return best, distance


def lz(indices, compact=False):
    """Minimise output bytes for the kit format or the Aldapa background (D-327).

    Literals cover 1..128 indices and cost their length plus one byte. Copies
    normally cost three bytes for 3..130 indices. In compact mode they
    cover 3..9 indices in two bytes or 10..265 in three bytes.
    Each prefix of a match can reuse its distance, so one search gives
    the available lengths in both price ranges.
    """
    data = bytes(indices)
    n = len(data)
    cost = [0] * (n + 1)
    tokens = [0] * n
    distances = [0] * n
    literal_ends = deque()

    for start in range(n - 1, -1, -1):
        end = start + 1
        while literal_ends and literal_ends[0] > start + 128:
            literal_ends.popleft()
        while literal_ends and cost[literal_ends[-1]] + literal_ends[-1] >= cost[end] + end:
            literal_ends.pop()
        literal_ends.append(end)
        end = literal_ends[0]
        tokens[start] = end - start
        cost[start] = cost[end] + tokens[start] + 1

        length, distance = longest_copy(data, start, 265 if compact else 130)
        if length:
            first, last = start + 3, start + length + 1
            ranges = ((first, last, 3),)
            if compact:
                ranges = ((first, min(last, start + 10), 2), (start + 10, last, 3))
            for begin, stop, size in ranges:
                if begin >= stop:
                    continue
                best = min(cost[begin:stop])
                if best + size < cost[start]:
                    end = cost.index(best, begin, stop)
                    tokens[start] = start - end
                    distances[start] = distance
                    cost[start] = best + size

    out = bytearray()
    start = 0
    while start < n:
        token = tokens[start]
        if token > 0:
            out.append(token - 1)
            out.extend(data[start:start + token])
            start += token
        elif not compact:
            distance = distances[start]
            out.extend((0x80 | (-token - 3), distance & 255, distance >> 8))
            start -= token
        else:
            length = -token
            distance = distances[start] - 1
            out.extend((0x80 | (min(7, length - 3) << 4) | (distance >> 8), distance & 255))
            if length >= 10:
                out.append(length - 10)
            start += length
    return out


USER_RATE = 22050
USER_TOTAL = 240 * 1024                     # bytes in all: the firmware's room


def read_wav(path):
    """mono floats at USER_RATE, at most a second"""
    with wave.open(str(path)) as w:
        ch, width, rate, n = w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()
        raw = w.readframes(n)
    if width == 1:
        xs = [(b - 128) / 128 for b in raw]
    elif width == 2:
        xs = [v / 32768 for v in struct.unpack("<%dh" % (len(raw) // 2), raw)]
    elif width == 3:
        xs = [int.from_bytes(raw[i:i + 3], "little", signed=True) / 8388608 for i in range(0, len(raw), 3)]
    else:
        raise SystemExit(f"gen_images: {path.name}: {8 * width}-bit sound (8, 16 or 24 bits, PCM)")
    mono = [sum(xs[i:i + ch]) / ch for i in range(0, len(xs), ch)]
    out, step, pos = [], rate / USER_RATE, 0.0
    while pos < len(mono) - 1 and len(out) < USER_RATE:     # linear resampling
        i = int(pos)
        f = pos - i
        out.append(mono[i] * (1 - f) + mono[i + 1] * f)
        pos += step
    return out


IMA_STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
            107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
            876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
            5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
            27086, 29794, 32767]
IMA_IDX = [-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8]


def ima_encode(pcm):
    """the user kit's sounds as 4-bit IMA ADPCM (D-134), low nibble first, from the state {0, 0}: fm1kit's own coder
    (smp.c ima_encode and kit__ima_decode), so the FM-1 decodes exactly what was meant"""
    pred, idx, nibs = 0, 0, []
    for x in pcm:
        step, diff, nib = IMA_STEP[idx], x - pred, 0
        if diff < 0:
            nib, diff = 8, -diff
        if diff >= step:
            nib |= 4
            diff -= step
        step >>= 1
        if diff >= step:
            nib |= 2
            diff -= step
        step >>= 1
        if diff >= step:
            nib |= 1
        step = IMA_STEP[idx]
        d = step >> 3
        if nib & 4: d += step
        if nib & 2: d += step >> 1
        if nib & 1: d += step >> 2
        pred = max(-32768, min(32767, pred - d if nib & 8 else pred + d))
        idx = max(0, min(88, idx + IMA_IDX[nib]))
        nibs.append(nib)
    if len(nibs) & 1:
        nibs.append(0)
    return [nibs[i] | (nibs[i + 1] << 4) for i in range(0, len(nibs), 2)]


QUIET = 8    # of 32767: -72 dB, under what the 16-bit output and its ADPCM leave audible


def user_kit(lines):
    kdir = Path(os.environ.get("FM1_USER_KIT", Path(__file__).resolve().parent.parent / "kits" / "user"))
    if not kdir.is_dir():
        return 0
    files = sorted(p for p in kdir.iterdir() if p.suffix.lower() == ".wav")
    if not files:
        return 0
    if not any((kdir / n).is_file() for n in ("LICENSE", "LICENSE.txt", "LICENSE.md")):
        raise SystemExit(f"gen_images: {kdir}: {len(files)} sound files and no LICENSE file. Add one saying whose the "
                         "sounds are and on what terms they may be used (R-138)")
    pads, total = [], 0
    for p in files:
        m = re.match(r"^(\d\d)-(.+)$", p.stem)
        if not m or not 1 <= int(m.group(1)) <= 27:
            raise SystemExit(f"gen_images: {p.name}: name it NN-name.wav, NN from 01 (F3) to 27 (G5)")
        pad, name = int(m.group(1)) - 1, m.group(2)[:10]
        if any(q[0] == pad for q in pads):
            raise SystemExit(f"gen_images: two sound files for key {pad + 1:02d}")
        pcm = [max(-32767, min(32767, round(v * 32767))) for v in read_wav(p)]
        last = max((i for i, v in enumerate(pcm) if abs(v) > QUIET), default=0)
        pcm = pcm[:min(len(pcm), (last + 65) & ~1)]   # the silence after the sound takes flash and plays nothing
        total += 2 * len(pcm)
        if total > USER_TOTAL:
            raise SystemExit(f"gen_images: kits/user: over {USER_TOTAL // 1024} KB of sound in all (shorten some)")
        pads.append((pad, name, pcm))
    for pad, name, pcm in pads:
        adp = ima_encode(pcm)
        lines.append(f"static const uint8_t USER_KIT_{pad}[{len(adp)}] = {{ {', '.join(map(str, adp))} }};")
    lines.append("static const kit_sample_t USER_KIT[] = {")
    for pad, name, pcm in pads:
        lines.append(f'    {{ {pad}, "{name}", USER_KIT_{pad}, {len(pcm)} }},')
    lines.append("};")
    lines.append(f"#define USER_KIT_N {len(pads)}")
    lines.append("")
    return total


def main():
    src, out = Path(sys.argv[1]), Path(sys.argv[2])
    lines = ["/* generated by tools/gen_images.py from %s: do not edit */" % src.as_posix().split("/apps/")[-1],
             "#pragma once", '#include "fm1kit.h"', ""]
    total = 0
    same = {}                                   # an image identical to an earlier one shares its data (D-207)
    for png in sorted(src.glob("*.png")) if src.exists() else []:
        name = re.sub(r"\W", "_", png.stem).upper()
        compact = name in ("ALD_BG", "STARTUP") and src.parent.name == "companion"   # D-327, D-330
        w, h, pal, rle, clear = convert(png, compact)
        if compact:
            if (w, h, clear) != (240, 240, -1):
                raise SystemExit(f"{png.name} must be opaque and fill the screen")
            total += len(rle) + 2 * len(pal)
            lines.append(f"static const kit_color_t IMG_{name}_pal[] = {{ " + ", ".join(map(str, pal)) + " };")
            lines.append(f"static const uint8_t IMG_{name}_compact[] = {{ " + ", ".join(map(str, rle)) + " };")
            continue
        key = (w, h, tuple(pal), bytes(rle), clear)
        if key in same:
            lines.append(f"static const kit_image_t IMG_{name} = {{ {w}, {h}, IMG_{same[key]}_pal, IMG_{same[key]}_rle, {clear}, 1 }};   /* = IMG_{same[key]} */")
            lines.append("")
            continue
        same[key] = name
        total += len(rle) + 2 * len(pal)
        lines.append(f"static const kit_color_t IMG_{name}_pal[] = {{ {', '.join(f'0x{c:04X}' for c in pal)} }};")
        body = ", ".join(str(b) for b in rle)
        lines.append(f"static const uint8_t IMG_{name}_rle[] = {{ {body} }};")
        lines.append(f"static const kit_image_t IMG_{name} = {{ {w}, {h}, IMG_{name}_pal, IMG_{name}_rle, {clear}, 1 }};")
        lines.append("")
    kit = user_kit(lines)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("\n".join(lines) + "\n")
    print(f"images   {out} ({total} B)" + (f", the user kit {kit} B" if kit else ""))


if __name__ == "__main__":
    main()
