/* SPDX-License-Identifier: GPL-3.0-only */
/* #142 host experiment. Compare seeks and a small shared PCM window with
 * uninterrupted decoding. No device buffers or changes to the store. */
#include "kit_internal.h"
#include <assert.h>
#include <stdio.h>

enum { SAMPLES = KIT_SMP_RATE * 7, WINDOW = 128, STRIDE = 512,
       POINTS = (SAMPLES + STRIDE - 1) / STRIDE };
static uint8_t stream[SAMPLES / 2];
static int16_t reference[SAMPLES];
static kit_ima_t points[POINTS];
static int positions[POINTS];
const uint8_t *kit__smp_base(void) { return stream; }

static int sample(kit_ima_t *decoder, int index)
{
    assert(index >= 0 && index < SAMPLES);
    return kit__ima_decode(decoder, (stream[index/2] >> (4*(index%2))) & 15);
}

static kit_ima_t seek_to(int index, int *cost)
{
    int block = index / STRIDE;
    kit_ima_t state = points[block];
    kit_smp_advance(KIT_SMP_KIT1, block*STRIDE, index, &state);
    *cost += index % STRIDE;
    return state;
}

static void compare(int scatter)
{
    int16_t window[WINDOW];
    int first = -1, end = -1, direct = 0, cached = 0, misses = 0;
    for (int grain = 0; grain < 512; ++grain) {
        int start = scatter ? (grain * 7919) % SAMPLES : 10001 + grain%64;
        if (grain == 511) start = SAMPLES-3;
        kit_ima_t state = seek_to(start, &direct);
        for (int i = start; i < start+64 && i < SAMPLES; ++i) {
            assert(sample(&state,i) == reference[i]);
            ++direct;
            if (i < first || i >= end) {
                ++misses;
                first = i;
                end = i+WINDOW < SAMPLES ? i+WINDOW : SAMPLES;
                kit_ima_t reader = seek_to(i,&cached);
                for (int j = first; j < end; ++j) window[j-first] = (int16_t)sample(&reader,j);
                cached += end-first;
            }
            assert(window[i-first] == reference[i]);
        }
    }
    assert(scatter ? cached > direct : cached < direct);
    printf("GRAIN %s: %d direct / %d cached nibble decodes, %d refills\n",
           scatter ? "scattered" : "local",direct,cached,misses);
}

int main(void)
{
    assert(kit_smp_bytes(KIT_SMP_KIT1)*2 >= SAMPLES);
    for (int i = 0; i < POINTS; ++i) positions[i] = i*STRIDE;
    for (int pass = 0; pass < 2; ++pass) {
        /* Replacing the source must rebuild the index and discard the window. */
        uint32_t seed = 142u + pass;
        for (unsigned i = 0; i < sizeof stream; ++i) {
            seed = 1664525u*seed + 1013904223u;
            stream[i] = (uint8_t)(seed >> 24);
        }
        kit_ima_t state = {0,0};
        for (int i = 0; i < SAMPLES; ++i) reference[i] = (int16_t)sample(&state,i);
        kit_smp_states(KIT_SMP_KIT1,positions,POINTS,points);
        for (int i = 0; i < SAMPLES; ++i) {
            int cost = 0;
            kit_ima_t reader = seek_to(i,&cost);
            assert(cost < STRIDE && sample(&reader,i) == reference[i]);
        }
        compare(0);
        compare(1);
    }
    printf("PASS: GRAIN seeks, %zu checkpoint bytes, %zu optional PCM bytes\n",
           sizeof points,WINDOW*sizeof(int16_t));
    return 0;
}
