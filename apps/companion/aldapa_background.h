/* SPDX-License-Identifier: GPL-3.0-only */
/* D-327. This full-screen opaque backdrop is drawn before any foreground.
 * As in Vibe, use the screen itself for the copy window. The level is
 * never visible during a sample take, when rows could be lent to audio. */
static void a_background(const uint8_t *p, const kit_color_t *pal)
{
    int written = 0, col = 0, y = 0;
    while (written < KIT_W * KIT_H) {
        int tag = *p++, count = tag + 1, distance = 0;
        if (tag >= 128) {
            distance = 1 + (((tag & 15) << 8) | *p++);
            count = 3 + ((tag >> 4) & 7);
            if (count == 10) count += *p++;
            if (distance > written) return;
        }
        if (count > KIT_W * KIT_H - written) return;
        /* Split at either row edge. Earlier pixels in this very run can
         * become the source, so copies must proceed left to right. */
        while (count) {
            int run = count < KIT_W - col ? count : KIT_W - col;
            if (distance) {
                int src = written - distance, x = src % KIT_W;
                const kit_color_t *from = kit_row(src / KIT_W) + x;
                if (run > KIT_W - x) run = KIT_W - x;
                for (int i = 0; i < run; i++) kit_pixel(col + i, y, from[i]);
            } else {
                for (int i = 0; i < run; i++) kit_pixel(col + i, y, pal[*p++]);
            }
            written += run;
            count -= run;
            col += run;
            if (col == KIT_W) { y++; col = 0; }
        }
    }
}
