/* SPDX-License-Identifier: GPL-3.0-only */
#include "kit_internal.h"

/* ---- the measured load (API 109, D-454, R-1053): the device times each audio block and notes it here ----
 * per: the time since the previous block began; used: the block's own; both in the same ticks. A per of 0 or over
 * per_max (the first block, or after a stop) is left out. Every n blocks (a second) the busiest becomes the shown
 * value if it moved by 3 points or more (the timing's own noise is kept off the screen); a rise of 3 points shows at
 * once. Per mille, 32-bit products only (rule 8: per_max < 2^22). */
static uint32_t ld_pk, ld_n, ld_show;
void kit__load_note(uint32_t per, uint32_t used, uint32_t per_max, uint32_t n)
{
    if (per && per < per_max) {
        if (used > per) used = per;
        used = used * 1000u / per;
        if (used > ld_pk) ld_pk = used;
    }
    if (++ld_n >= n) {
        if (ld_pk + 30u <= ld_show || ld_pk >= ld_show + 30u) ld_show = ld_pk;
        ld_pk = 0; ld_n = 0;
    }
}
int kit__load_shown(void)
{
    uint32_t pk = ld_pk, v = pk >= ld_show + 30u ? pk : ld_show;
    return (int)((v + 5u) / 10u);
}
