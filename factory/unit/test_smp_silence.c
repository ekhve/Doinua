/* SPDX-License-Identifier: GPL-3.0-only */
/* SILENCE (API 91, D-320, #315, R-884..): a part of a slot made silent in flash. A voice-like take (vowels with pauses
 * and room hiss) in MY KIT 1's slot, then 200 random cuts, each checked:
 *   - the rewrite ends a few samples after to + fade (the landing), within the limit
 *   - the decoder's state there is the take's own, and every sample after it decodes exactly as before
 *   - no byte outside the rewrite changes
 *   - the part is silent (after the encoder settles, within 4 ms), the fades have no click
 *   - with the screen's rows lent to a take, nothing is done (-1) */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kit_internal.h"

static uint16_t fbm[KIT_W * KIT_H];
uint16_t *kit__fb = fbm;
int kit__fb_top;
void kit__screen_lend(int rows) { (void)rows; }
void kit__dirty(int y0, int y1) { (void)y0; (void)y1; }
static uint8_t fl[65 * 4096];
const uint8_t *kit__smp_base(void) { return fl; }
int kit__smp_erase(int sector) { memset(fl + sector * 4096, 0xFF, 4096); return 0; }
int kit__smp_write(int off, const void *src, int n) { int i; for (i = 0; i < n; i++) fl[off + i] &= ((const uint8_t *)src)[i]; return 0; }
int kit__smp_save(int off, const void *src, int n) { return kit__smp_write(off, src, n); }

static int fails;
static void check(int ok, const char *what) { if (!ok) { printf("  FAIL %s\n", what); fails++; } }

#define LEN (6 * KIT_SMP_RATE)                  /* 6 s of take */
static int16_t before[LEN], after[LEN];
static uint8_t copy[19 * 4096];
static double voice(int i)
{
    double t = (double)i / KIT_SMP_RATE, s = 0, w = fmod(t, 1.0);
    int h;
    s = ((double)rand() / RAND_MAX - 0.5) * 700;   /* the room's hiss, always */
    if (w < 0.6) {                              /* a word, then a pause */
        double f0 = 140 + 30 * sin(t * 3), env = sin(M_PI * w / 0.6);
        for (h = 1; h * f0 < 5000; h++) {
            double f = h * f0, g = exp(-pow((f - 600 - 300 * sin(t * 5)) / 250, 2)) + 0.5 * exp(-pow((f - 1800) / 400, 2)) + 0.03;
            s += 9000 * env * g * sin(2 * M_PI * f * t);
        }
    }
    return s > 32000 ? 32000 : s < -32000 ? -32000 : s;
}
static void decode_all(int16_t *out)
{
    const uint8_t *d = kit_smp_data(KIT_SMP_KIT1);
    kit_ima_t st = { 0, 0 };
    int i;
    for (i = 0; i < LEN; i++) out[i] = (int16_t)kit__ima_decode(&st, (d[i >> 1] >> ((i & 1) * 4)) & 15);
}
static void write_take(void)
{
    kit_ima_t st = { 0, 0 };
    int i;
    uint8_t *buf = calloc(LEN / 2, 1);
    for (i = 0; i < LEN; i++) {                  /* the take as the sampler would write it: the nearest nibble each */
        int want = (int)voice(i), best = 0, err = 1 << 30, n;
        for (n = 0; n < 16; n++) { kit_ima_t c = st; int e = abs(kit__ima_decode(&c, n) - want); if (e < err) { err = e; best = n; } }
        kit__ima_decode(&st, best);
        buf[i >> 1] |= (uint8_t)(best << ((i & 1) * 4));
    }
    kit_smp_erase(KIT_SMP_KIT1);
    kit_smp_write(KIT_SMP_KIT1, 0, buf, LEN / 2);
    free(buf);
}

int main(void)
{
    int trial, landed = 0, worst = 0;
    printf("== silence (D-320)\n");
    srand(7);
    write_take();
    for (trial = 0; trial < 200; trial++) {
        int fade = (rand() % 4 == 0) ? 441 : 110, from = 2000 + rand() % (LEN - 30000), to = from + 300 + rand() % 20000, e, i;
        int changed_out = 0, loud = 0, ok_after = 1, click = 0;
        kit_ima_t st;
        const uint8_t *d = kit_smp_data(KIT_SMP_KIT1);
        decode_all(before);
        memcpy(copy, d, sizeof copy);
        kit_smp_state_at(KIT_SMP_KIT1, from - fade, &st);
        e = kit_smp_silence(KIT_SMP_KIT1, from, to, fade, &st, LEN);
        if (e < 0) { check(0, "a landing is found"); continue; }
        landed++;
        if (e - (to + fade) > worst) worst = e - (to + fade);
        decode_all(after);
        for (i = e; i < LEN; i++) if (after[i] != before[i]) { ok_after = 0; break; }
        for (i = 0; i < (int)sizeof copy; i++)
            if (copy[i] != d[i] && (i < (from - fade) >> 1 || i > (e - 1) >> 1)) changed_out++;
        for (i = from + 88; i < to; i++) if (abs(after[i]) > 4) loud++;   /* 4 ms for the encoder to settle */
        for (i = from - fade + 1; i < e; i++) {  /* a click: a step well past the take's own largest steps round it */
            int step = abs(after[i] - after[i - 1]), own = 0, j;
            for (j = i - 16; j <= i + 16; j++) if (j > 0 && j < LEN && abs(before[j] - before[j - 1]) > own) own = abs(before[j] - before[j - 1]);
            if (step > own * 3 / 2 + 2000) { if (!click) printf("       click at %d (from %d to %d e %d fade %d) step %d own %d\n", i, from, to, e, fade, step, own); click++; }
        }
        check(e >= to + fade + 12 && e <= to + fade + 12 + 96, "the rewrite ends just after the fade in");
        check(ok_after, "after the landing every sample is the take's own");
        check(!changed_out, "no byte outside the rewrite changes");
        check(!loud, "the part is silent");
        check(!click, "the fades have no click");
    }
    printf("       200 cuts: %d landed, the end at most %d samples after the fade in\n", landed, worst - 12);
    {   /* the screen's rows lent to a take: nothing done */
        kit_ima_t st;
        const uint8_t *d = kit_smp_data(KIT_SMP_KIT1);
        memcpy(copy, d, sizeof copy);
        kit_smp_state_at(KIT_SMP_KIT1, 5000, &st);
        kit__fb_top = 40;
        check(kit_smp_silence(KIT_SMP_KIT1, 5100, 9000, 100, &st, LEN) == -1 && !memcmp(copy, d, sizeof copy), "with the screen lent to a take nothing changes");
        kit__fb_top = 0;
        check(kit_smp_silence(KIT_SMP_KIT1, 50, 9000, 100, &st, LEN) == -1, "a fade before the slot's start is refused");
    }
    printf("%s: silence, %d failed\n", fails ? "FAIL" : "PASS", fails);
    return fails != 0;
}
