/* SPDX-License-Identifier: GPL-3.0-only */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "kit_internal.h"

static uint8_t sample_flash[KIT_SMP_RATE];
const uint8_t *kit__smp_base(void) { return sample_flash; }

static void encode_fixture(int fixture)
{
    kit_ima_t state = {0, 0};
    unsigned random = 17;
    for (int i = 0; i < KIT_SMP_RATE * 2; ++i) {
        double seconds = (double)i / KIT_SMP_RATE - .3;
        int target = 0;
        if (seconds >= 0 && seconds < .85) {
            double phase = seconds * 6.283185307179586 * 220;
            if (fixture == 1) target = (int)(12000 * sin(phase));
            if (fixture == 2) target = (int)(12000 * sin(phase) * exp(-2.2 * seconds));
            if (fixture == 3 && seconds < .06) target = (int)(8000 * sin(phase));
            if (fixture == 4) {
                random = random * 1664525u + 1013904223u;
                target = (int)((random >> 16) & 32767u) - 16384;
            }
        }
        /* Choose the nibble nearest the test signal using the real decoder. */
        int code = 0, error = 65536;
        for (int nibble = 0; nibble < 16; ++nibble) {
            kit_ima_t candidate = state;
            int delta = abs(kit__ima_decode(&candidate, nibble) - target);
            if (delta < error) {
                error = delta;
                code = nibble;
            }
        }
        kit__ima_decode(&state, code);
        if (i & 1) sample_flash[i / 2] |= (uint8_t)(code << 4);
        else sample_flash[i / 2] = (uint8_t)code;
    }
}

int main(void)
{
    const int from = KIT_SMP_RATE / 10;
    const int to = KIT_SMP_RATE * 3 / 2;
    const int expected[] = {0, KIT__LOOP_FORWARD, KIT__LOOP_PING_PONG, 0, 0};
    for (int fixture = 0; fixture < 5; ++fixture) {
        kit_ima_t initial;
        kit__loop_t loop;
        encode_fixture(fixture);
        kit_smp_state_at(0, from, &initial);
        int found = kit__smp_loop_find(0, from, to, &initial, &loop);
        printf("fixture %d: mode %d, loop %d..%d, fade %d\n",
               fixture, loop.mode, loop.first, loop.end, loop.fade);
        if (found != (expected[fixture] != 0) || loop.mode != expected[fixture]) return 1;
        if (found && (loop.first < KIT_SMP_RATE * 4 / 10 ||
                     loop.end > KIT_SMP_RATE * 115 / 100 || loop.first >= loop.end ||
                     loop.fade < 0 || loop.fade * 2 >= loop.end - loop.first)) return 1;
    }
    const kit_ima_t invalid = {0, 89};
    const kit_ima_t initial = {0, 0};
    kit__loop_t loop;
    if (kit__smp_loop_find(0, -1, to, &initial, &loop) ||
        kit__smp_loop_find(0, from, kit_smp_bytes(0) * 2 + 1, &initial, &loop) ||
        kit__smp_loop_find(0, from, from + 10, &initial, &loop) ||
        kit__smp_loop_find(0, from, to, &invalid, &loop) ||
        kit__smp_loop_find(0, from, to, &initial, NULL)) return 1;
    puts("sample loop analysis: ok");
    return 0;
}
