/* SPDX-License-Identifier: GPL-3.0-only */
/* Standalone comparison against the same probe compiled with a base checkout.
 * Exercise partial reads, mono/stereo switches and each core handoff result. */
#include <stdio.h>
#include "obervave.c"

static int split, bend;
int32_t *volatile kit__side_dst[KIT_NTRACKS];
volatile uint8_t kit__side_got[KIT_NTRACKS];
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t key) { (void)key; }
int kit__track_bend_raw(int t) { return bend; }
int kit__eng_edit_pitch(int t) { return 0; }
int kit__core2_on(void) { return split != 0; }
int kit__core2_run(kit_job_fn job, uint32_t arg)
{
    if (split == 2) return 0;
    if (split == 1) job(arg);
    return 1;
}
int kit__core2_wait(void) { return split == 3; }

int main(void)
{
    static const int sizes[] = {32, 1, 15, 17, 7, 33, 16, 5};
    int presets = kit__obv_npresets(), audible = 0, stereo = 0;
    for (int p = 0; p < presets + 25; p++) {
        int k = p - presets;
        kit__obv_select(2, k < 0 ? p : KIT__INIT_PRESET);
        if (k > 0) {
            kit_obv_voice_t v = {k % 4, k * 5, 1 + (k / 4) % 6, 127};
            if (!kit_track_obv_voice(2, &v)) return 1;
            uint8_t *params = tracks[2].params;
            params[P_FTYPE] = k % 6;
            params[P_O1_WAVE] = k % 4;
            params[P_O2_WAVE] = 3;
            params[P_SYNC] = k & 1;
            params[P_NOISE] = k & 2 ? 127 : 0;
            params[P_XMOD] = k & 4 ? 75 : 0;
        }
        for (int b = 0; b < 2048; b++) {
            int32_t mix[33] = {23}, side[33] = {-37};
            int n = sizes[b % 8];
            split = b / 17 % 4;
            bend = (b % 129 - 64) * 64;
            if (b == 3 || b == 489) kit__obv_note_on(2, 36, 101);
            if (b == 67) kit__obv_note_on(2, 55, 75);
            if (b == 149) kit__obv_note_on(2, 80, 127);
            if (b == 315) kit__obv_note_off(2, 80);
            if (b == 452) kit__obv_note_off(2, 55);
            if (b == 633) kit__obv_note_off(2, 36);
            if (b == 1500) kit__obv_all_off(2);
            kit__side_dst[2] = b % 3 ? side : NULL;
            kit__side_got[2] = 0;
            kit__obv_render(2, mix, n);
            for (int i = 1; i < n; i++) { audible |= mix[i]; stereo |= side[i]; }
            if (!fwrite(mix, sizeof mix, 1, stdout) || !fwrite(side, sizeof side, 1, stdout) ||
                putchar(kit__side_got[2]) == EOF) return 1;
        }
    }
    fprintf(stderr, "%d factory sounds, Init and 24 custom edits\n", presets);
    return !audible || !stereo || fflush(stdout);
}
