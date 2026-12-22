/* SPDX-License-Identifier: GPL-3.0-only */
/* D-324: an invisible glyph has the same advance and dirty rows as a visible one. */
#include <stdio.h>
#include <string.h>
#include "kit_internal.h"

static uint16_t frame[KIT_W * KIT_H], reference[KIT_W * KIT_H];
uint16_t *kit__fb = frame;
extern int kit__dirty_y0, kit__dirty_y1;

int main(void)
{
    for (int font = 0; font < KIT_NFONTS; ++font) {
        memset(frame, 0, sizeof frame);
        kit__dirty_y0 = KIT_H;
        kit__dirty_y1 = -1;
        int advance = kit_text(12, 30, "A", font, KIT_ALIGN_LEFT, 0xffff);
        int y0 = kit__dirty_y0, y1 = kit__dirty_y1;
        if (advance <= 0 || y0 > y1) return 1;
        memset(frame, 0, sizeof frame);
        memset(reference, 0, sizeof reference);
        for (int side = -1; side <= 1; side += 2) {
            kit__dirty_y0 = KIT_H;
            kit__dirty_y1 = -1;
            if (kit_text(side * (KIT_W + 10), 30, "A", font, KIT_ALIGN_LEFT, 0xffff) != advance ||
                kit__dirty_y0 != y0 || kit__dirty_y1 != y1 || memcmp(frame, reference, sizeof frame)) return 1;
        }
        /* The leading glyphs disappear to the left but the last one must still land at x = 0. */
        int width = kit_text_width("AA", font);
        kit_text(-width, 30, "AAA", font, KIT_ALIGN_LEFT, 0xffff);
        memcpy(reference, frame, sizeof frame);
        memset(frame, 0, sizeof frame);
        kit_text(-advance, 30, "AA", font, KIT_ALIGN_LEFT, 0xffff);
        if (memcmp(frame, reference, sizeof frame)) return 1;
    }
    puts("PASS: clipped glyph advance, position and dirty rows");
    return 0;
}
