/* SPDX-License-Identifier: GPL-3.0-only */
/* The measured load (API 109, D-454, R-1053): what TRACKS shows as CPU from the audio blocks' timings
 *   - the busiest block of a second, as % of a block's time (not the mean)
 *   - a rise of 3 points shows at once, also in the first second; a smaller move waits and is kept off the screen
 *   - it falls after a quieter second; a late block reads 100; the first block and a stop are left out */
#include <stdio.h>
#include "kit_internal.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

#define PER 69660u                 /* a half of 128 frames at 44.1 kHz, in TIMER4 ticks (24 a us) */
#define MAX (4000u * 24u)
#define N 344u                     /* halves a second */

static void second(uint32_t used, uint32_t peak)   /* a second of blocks taking used, one of them peak */
{
    uint32_t i;
    for (i = 0; i < N; i++) kit__load_note(PER, i == 100 ? peak : used, MAX, N);
}

int main(void)
{
    uint32_t i;
    CHECK(kit__load_shown() == 0, "nothing measured: %d, not 0", kit__load_shown());
    kit__load_note(0, 50000u, MAX, N);                      /* the first block: no time before it */
    kit__load_note(200000u, 50000u, MAX, N);                /* after a stop: longer than a block can be */
    CHECK(kit__load_shown() == 0, "the first block and a stop count: %d", kit__load_shown());
    for (i = 0; i < 10; i++) kit__load_note(PER, PER * 30u / 100u, MAX, N);
    CHECK(kit__load_shown() == 30, "a rise in the first second shows at once: %d, not 30", kit__load_shown());
    for (i = 12; i < N; i++) kit__load_note(PER, PER * 30u / 100u, MAX, N);   /* the rest of the first second */
    CHECK(kit__load_shown() == 30, "after the first second: %d, not 30", kit__load_shown());
    second(PER * 30u / 100u, PER * 62u / 100u);
    CHECK(kit__load_shown() == 62, "the busiest block, not the mean: %d, not 62", kit__load_shown());
    second(PER * 60u / 100u, PER * 61u / 100u);
    CHECK(kit__load_shown() == 62, "a 1-point move is kept off the screen: %d, not 62", kit__load_shown());
    second(PER * 40u / 100u, PER * 45u / 100u);
    CHECK(kit__load_shown() == 45, "a quieter second shows: %d, not 45", kit__load_shown());
    for (i = 0; i < 5; i++) kit__load_note(PER, PER * 2u, MAX, N);
    CHECK(kit__load_shown() == 100, "a late block shows at once as 100: %d", kit__load_shown());
    if (fails) { printf("test_load: %d failed\n", fails); return 1; }
    printf("test_load: ok\n");
    return 0;
}
