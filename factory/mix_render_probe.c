/* SPDX-License-Identifier: GPL-3.0-only */
/* Compare the two cores' merged mid, side and reverb, including silent blocks,
 * a late impulse in each possible slot, pan and fader glides, and tails. */
#include <stdio.h>
#include "kit_internal.h"
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t k) { (void)k; }

static uint32_t seed = 42;
static int sample(void)
{
    seed = seed * 1664525u + 1013904223u;
    return (int)(seed >> 17) - 16384;
}

int main(void)
{
    int b, t, i, mid_on = 0, side_on = 0, reverb_on = 0;
    int32_t x[KIT_BLOCK], diff[KIT_BLOCK];
    if (!kit__sloop_init()) return 1;
    for (b = 0; b < 16384; b++) {
        int32_t mix[KIT_BLOCK] = {0}, side[KIT_BLOCK] = {0};
        int32_t *rev, *s;
        if (!(b % 512)) {
            kit_fx_t bus = {(b / 512) % 3, (b / 512 * 21) % 128, 127, 0, 0, 0, 0};
            kit_fx_bus(&bus);
        }
        kit__fx_begin();
        for (t = 0; t < KIT_NTRACKS; t++) {
            int k = b / 96 + t;
            if (!(b % 96)) {
                kit_track_pan(t, (k * 37) % 101 - 50);
                kit_track_volume(t, KIT_VOL_OFF + k % 48);
                kit_track_sends(t, k % 3 ? 0 : 25, 127, 0, 60);
                kit_track_mix_filter(t, k % 4 ? 127 : 100, 25);
            }
            for (i = 0; i < KIT_BLOCK; i++) {
                x[i] = b >= 12288 || b % 128 < 32 ? 0 :
                    b % 128 < 64 ? (i == b % 32 ? -8000 : 0) : sample();
                diff[i] = x[i] ? sample() : 0;
            }
            if (t & 2) kit__track_side(t, diff, t & 1);
            kit__fx_track(t, x, mix, t & 1);
        }
        kit__fx_merge();
        kit__fx_buses(mix);
        s = kit__fx_side();
        rev = kit__fx_rev_in();
        kit__sloop_block(rev, KIT_BLOCK, 24576, 8192);
        for (i = 0; i < KIT_BLOCK; i++) {
            side[i] = s ? s[i] : 0;
            mid_on |= mix[i];
            side_on |= side[i];
            reverb_on |= rev[i];
        }
        if (!fwrite(mix, sizeof mix, 1, stdout) || !fwrite(side, sizeof side, 1, stdout) ||
            !fwrite(rev, sizeof mix, 1, stdout)) return 1;
    }
    return !mid_on || !side_on || !reverb_on || fflush(stdout);
}
