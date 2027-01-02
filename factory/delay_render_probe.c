/* SPDX-License-Identifier: GPL-3.0-only */
/* Compile with each revision of fxbus.c and compare stdout. Exercise ring
 * wrap, saturated taps, live time changes, DUB and the full decay to idle. */
#include <stdio.h>
#include "kit_internal.h"
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t k) { (void)k; }

int main(void)
{
    uint32_t seed = 1;
    int type, b, i;
    for (type = 0; type < 4; type++) {
        kit_fx_t bus = {0, 0, 0, type, 0, 0, 0};
        int audible = 0;
        for (b = 0; b < 8192; b++) {
            int32_t mix[KIT_BLOCK] = {0};
            if (b < 4096 && !(b & 15)) {
                int step = b >> 4;
                bus.dly_time = (step * 41) & 127;
                bus.dly_fb = (step * 97) % 121;
                bus.dly_mix = step & 127;
                kit_fx_bus(&bus);
                kit_delay_tone(step < 128 ? step : 127);
            }
            if (b == 1536) kit_perform_fx(0, KIT_PERFORM_DUB, 127, 45);
            if (b == 2048) kit_perform_fx(0, KIT_PERFORM_DUB, 0, 0);
            if (b == 4096) {
                bus.dly_fb = 0;
                bus.dly_mix = 127;
                kit_fx_bus(&bus);
            }
            kit__fx_begin();
            if (b < 4096) {
                int32_t *send = kit__fx_dly_in();
                for (i = 0; i < KIT_BLOCK; i++) {
                    seed = seed * 1664525u + 1013904223u;
                    send[i] = b < 1024 ? (b & 1 ? -131072 : 131072) : (int)(seed >> 14) - 131072;
                }
            }
            kit__fx_buses(mix);
            for (i = 0; i < KIT_BLOCK; i++) audible |= mix[i];
            if (!fwrite(mix, sizeof mix, 1, stdout)) return 1;
        }
        if (!audible) return 1;
    }
    /* Hold each delay long enough to finish its slew. Exercise every
     * panned send combination on both cores while the rings wrap. */
    for (type = 0; type < 4; type++) {
        kit_fx_t bus = {2, 90, 70, type, 43, 95, 110};
        kit_fx_bus(&bus);
        kit_track_pan(0, -30);
        kit_track_pan(1, -50);
        for (b = 0; b < 4096; b++) {
            int32_t mix[KIT_BLOCK] = {0}, x[KIT_BLOCK];
            if (b == 2048) { bus.dly_time = 9; kit_fx_bus(&bus); }
            kit__fx_begin();
            for (int t = 0; t < 2; t++) {
                int mask = (b / 64 + t) & 7;
                kit_track_sends(t, 0, mask & 1 ? 93 : 0, mask & 2 ? 80 : 0, mask & 4 ? 61 : 0);
                for (i = 0; i < KIT_BLOCK; i++) {
                    seed = seed * 1664525u + 1013904223u;
                    x[i] = (int)(seed >> 17) - 16384;
                }
                kit__fx_track(t, x, mix, t);
            }
            kit__fx_merge();
            kit__fx_buses(mix);
            if (!fwrite(mix, sizeof mix, 1, stdout) ||
                !fwrite(kit__fx_rev_in(), sizeof mix, 1, stdout)) return 1;
        }
    }
    return fflush(stdout) != 0;
}
