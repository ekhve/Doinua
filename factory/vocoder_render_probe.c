/* SPDX-License-Identifier: GPL-3.0-only */
/* Compile against each tree with fm1kit/src/smp.c and compare stdout.
 * Exercise the real decoder, all formant shifts and both playback modes. */
#define FM1_FEAT_VOCODER 1
#include <stdio.h>
#include "kit_internal.h"
static uint8_t flash[KIT_SMP_RATE * 2];
const uint8_t *kit__smp_base(void) { return flash; }
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t k) { (void)k; }
#include "vocoder.c"

static uint32_t seed = 1;
static uint32_t draw(void) { return seed = 1664525u * seed + 1013904223u; }

int main(void)
{
    kit_ima_t initial = {0, 0};
    int i, pass, b, audible = 0;
    for (i = 0; i < (int)sizeof flash; i++) flash[i] = draw() >> 24;
    for (pass = 0; pass < 50; pass++) {
        kit_vocoder_t settings = {pass & 1, (pass * 17) % 100, pass & 2 ? 200 : 5,
                                   pass & 4 ? 100 : 0, pass & 8 ? 100 : 0, pass % 25 - 12};
        kit_vocoder_track(2);
        if (!kit_vocoder_voice(pass < 25 ? KIT_SCRATCH_AHHH : 0, 0, 4093, &initial)) return 1;
        kit_vocoder_set(&settings);
        for (b = 0; b < 1024; b++) {
            int32_t x[KIT_BLOCK];
            if (b == 0 || b == 73 || b == 973) kit__voc_note(2);
            if (b == 301) {
                settings.formant = -settings.formant;
                kit_vocoder_set(&settings);
            }
            for (i = 0; i < KIT_BLOCK; i++)
                x[i] = b >= 452 && b < 973 ? 0 : (int)(draw() >> 17) - 16384;
            kit__voc_block(2, x);
            for (i = 0; i < KIT_BLOCK; i++) audible |= x[i];
            if (!fwrite(x, sizeof x, 1, stdout) ||
                !fwrite(vc_target, sizeof vc_target, 1, stdout)) return 1;
        }
        kit_vocoder_track(-1);
    }
    return !audible || fflush(stdout);
}
