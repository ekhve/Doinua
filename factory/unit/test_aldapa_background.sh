#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# D-327: decode the opaque Learn backdrop using the production generator and renderer.
set -eu
cd "$(dirname "$0")/../.."
d="$(mktemp -d)"
trap 'rm -f "$d/decode.c" "$d/decode.so"; rmdir "$d"' EXIT
cat > "$d/decode.c" <<'C'
#include "fm1kit.h"
#include "aldapa_background.h"
#include <stdlib.h>
#include <string.h>
static kit_color_t frame[KIT_H][KIT_W];
kit_color_t *kit_row(int y)
{
    if ((unsigned)y >= KIT_H) abort();
    return frame[y];
}
void kit_pixel(int x, int y, kit_color_t c)
{
    if ((unsigned)x >= KIT_W) abort();
    kit_row(y)[x] = c;
}
const kit_color_t *decode(const uint8_t *stream, const kit_color_t *palette)
{
    memset(frame, 0x55, sizeof frame);
    a_background(stream, palette);
    return frame[0];
}
C
cc -std=c11 -O2 -shared -fPIC -Ifm1kit/include -Iapps/companion "$d/decode.c" -o "$d/decode.so"
python3 - "$d/decode.so" <<'PY'
import ctypes as c
from pathlib import Path
import sys
from PIL import Image
from tools.gen_images import convert, lz

decode = c.CDLL(sys.argv[1]).decode
decode.argtypes = [c.POINTER(c.c_uint8), c.POINTER(c.c_uint16)]
decode.restype = c.POINTER(c.c_uint16)

def draw(stream, pal):
    frame = decode((c.c_uint8 * len(stream))(*stream), (c.c_uint16 * len(pal))(*pal))
    return frame[:240*240]

path = Path('apps/companion/assets/ald_bg.png')
w, h, palette, stream, clear = convert(path, compact=True)
assert (w, h, clear) == (240, 240, -1)
assert len(stream) < len(convert(path)[3])
with Image.open(path) as src:
    rgb = src.convert("RGB")
    data = rgb.get_flattened_data() if hasattr(rgb, "get_flattened_data") else rgb.getdata()
    expected = [((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
                for r, g, b in data]
assert draw(stream, palette) == expected

# Distance 1 overlaps, including copies that cross two row boundaries.
solid = [7] * (240 * 240)
assert draw(lz(solid, compact=True), range(8)) == solid
# Two literals and lengths 3, 9, 10 and 265, each at distance 2.
tile = [1, 1, 2, 0x80, 1, 0xe0, 1, 0xf0, 1, 0, 0xf0, 1, 255, 0x8f, 255]
assert draw(tile, range(3))[:290] == ([1, 2] * 145)[:289] + [0x5555]
# Reach 4096 pixels and then copy the first three pixels again.
far = [1, 1, 2] + [0xf0, 0, 246]*15 + [0xf0, 0, 244, 0x8f, 255]
far += [0xf0, 0, 255] * ((240 * 240 - 4099) // 265 + 1)
assert draw(far, range(3))[4096:4099] == [1, 2, 2]
# An invalid first copy must never read before the framebuffer.
assert draw([0x80, 0], range(3))[0] == 0x5555
print('PASS: Aldapa background and overlapping copies')
PY
