/* SPDX-License-Identifier: GPL-3.0-only */
/* D-327. This full-screen opaque backdrop is drawn before any foreground.
 * As in Vibe, use the screen itself for the copy window. The level is
 * never visible during a sample take, when rows could be lent to audio. */
static void a_background(const uint8_t *p, const kit_color_t *pal)
{
    int written = 0, col = 0;
    kit_color_t *row = kit_row(0);
    while (written < KIT_W * KIT_H) {
        int tag = *p++, count = tag + 1, distance = 0;
        if (tag >= 128) {
            distance = 1 + (((tag & 15) << 8) | *p++);
            count = 3 + ((tag >> 4) & 7);
            if (count == 10) count += *p++;
            if (distance > written) return;
        }
        if (count > KIT_W * KIT_H - written) return;
        int src = written - distance, x = src % KIT_W;
        kit_color_t *from = distance ? kit_row(src / KIT_W) : 0;
        while (count--) {
            if (col == KIT_W) { row = kit_row(written / KIT_W); col = 0; }
            if (distance) {
                if (x == KIT_W) { from = kit_row((written - distance) / KIT_W); x = 0; }
                row[col++] = from[x++];
            } else {
                row[col++] = pal[*p++];
            }
            written++;
        }
    }
}
