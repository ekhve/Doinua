#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# D-324: exercise the generator and the actual C decoder against every source pixel.
set -eu
cd "$(dirname "$0")/../.."
d="$(mktemp -d)"
trap 'rm -f "$d/decode.c" "$d/decode.so"; rmdir "$d"' EXIT
cat > "$d/decode.c" <<'C'
#include "kit_internal.h"
static uint16_t frame[KIT_W * KIT_H];
uint16_t *kit__fb = frame;
int kit__fb_top;
void kit__dirty(int a, int b) { (void)a; (void)b; }

const uint16_t *decode(int w, int h, const uint16_t *palette, const uint8_t *stream, int clear)
{
    kit_image_t im = { w, h, palette, stream, clear, 2 };
    for (int i = 0; i < KIT_W * KIT_H; ++i) frame[i] = 0x1234;
    kit_image(0, 0, &im, 1);
    return frame;
}
C
cc -std=c11 -O2 -shared -fPIC -Ifm1kit/include -Ifm1kit/src "$d/decode.c" fm1kit/src/image.c -o "$d/decode.so"
python3 - "$d/decode.so" <<'PY'
import ctypes as c
from pathlib import Path
import sys
from PIL import Image
from tools.gen_images import convert

decode = c.CDLL(sys.argv[1]).decode
decode.argtypes = [c.c_int, c.c_int, c.POINTER(c.c_uint16), c.POINTER(c.c_uint8), c.c_int]
decode.restype = c.POINTER(c.c_uint16)
sources = sorted(Path('apps').glob('*/assets/*.png'))
assert sources
for path in sources:
    w,h,pal,stream,clear = convert(path)
    pixels = decode(w,h,(c.c_uint16*len(pal))(*pal),(c.c_uint8*len(stream))(*stream),clear)
    with Image.open(path) as src:
        rgba = src.convert('RGBA')
        assert rgba.size == (w,h)
        for y in range(min(h,240)):
            for x in range(min(w,240)):
                r,g,b,a = rgba.getpixel((x,y))
                expected = 0x1234 if a < 128 else ((r>>3)<<11) | ((g>>2)<<5) | (b>>3)
                assert pixels[240*y+x] == expected, (path,x,y)
print(f'PASS: compact image round trips for {len(sources)} assets')
PY
