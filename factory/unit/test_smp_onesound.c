/* SPDX-License-Identifier: GPL-3.0-only */
/* ONE SOUND (API 114, D-499, #475, R-1116..R-1121): kit_smp_drum makes a kit from a take (a hit with a pitch, after
 * half a second of silence), for plain and other versions, in every tonic:
 *   - 12 sounds, each heard at once, as long as it says before (slot -1), nothing written outside it
 *   - the same numbers give the same bytes, another number others
 *   - the short note, the long note and the bass are on the tonic, its fifth or its octave, within 20 cents */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "kit_internal.h"

#include "kit_sine_here.h"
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
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#define SVF_G OB_SVF_G
#include "obervave/dsp.h"                      /* kit__tanh_q15 (D-206) */
#undef SVF_G
#include "../../fm1kit/src/kitmake.c"

static int fails;
static void check(int ok, const char *what, int a, int b) { if (!ok) { printf("  FAIL %s (sound %d, version %d)\n", what, a, b); fails++; } }
#define LEN (2 * KIT_SMP_RATE)
static int16_t x[40000];
static uint8_t first[12][20000];
static int cents(int n, double f0)              /* how far its strongest partial is from the nearest octave or fifth of f0 */
{
    double best = 0, at = 0, f, c, d, near = 1e9;
    int i, k, m = n < 6000 ? n : 6000;
    for (f = f0 * 0.45; f < f0 * 4.3; f *= 1.002) {
        double a = 0, b = 0;
        for (i = 0; i < m; i++) { double w = 2 * M_PI * f * i / KIT_SMP_RATE; a += x[i] * cos(w); b += x[i] * sin(w); }
        if (a * a + b * b > best) { best = a * a + b * b; at = f; }
    }
    c = 1200 * log2(at / f0);
    for (k = -2400; k <= 3600; k += 1200) for (i = 0; i < 2; i++) { d = fabs(c - k - 700 * i); if (d < near) near = d; }
    return (int)(near + 0.5);
}
int main(void)
{
    static const uint32_t SEED[3] = { 0, 64, 7 };
    kit_ima_t e = { 0, 0 };
    kit_smp_drum_t m = { KIT_SMP_SAMPLE, 0, LEN, { 0, 0 }, 40, 50, 15, 0 };
    uint8_t *s = (uint8_t *)kit_smp_data(KIT_SMP_SAMPLE);
    int i, v, r, far = 0;
    memset(fl, 0xFF, sizeof fl);
    for (i = 0; i < LEN; i++) {                 /* a wooden hit at 311 Hz */
        double t = (double)(i - LEN / 4) / KIT_SMP_RATE;
        int g = kit__ima_encode(&e, t < 0 ? 0 : (int)(12000 * exp(-t * 6) * (sin(2 * M_PI * 311 * t) + 0.5 * sin(2 * M_PI * 840 * t))));
        if (i & 1) s[i >> 1] |= (uint8_t)(g << 4); else s[i >> 1] = (uint8_t)g;
    }
    for (v = 0; v < 6; v++) for (r = 0; r < 12; r++) {
        int k = v % 3, n, l, pk = 0, off = 256;
        double en = 0;
        kit_ima_t d = { 0, 0 };
        const uint8_t *q = kit_smp_data(KIT_SMP_KIT1);
        m.tonic = (uint8_t)(v * 5 % 12);
        for (i = 0; i < 19; i++) kit_smp_erase_sector(KIT_SMP_KIT1, i);
        n = kit_smp_drum(&m, r, SEED[k], -1, 0);
        l = kit_smp_drum(&m, r, SEED[k], KIT_SMP_KIT1, off);
        check(n == l && l > 1000 && l <= 40000, "its length", r, k);
        check(q[off - 1] == 0xFF && q[off + l / 2] == 0xFF, "written outside it", r, k);
        for (i = 0; i < l; i++) { int p = off * 2 + i; x[i] = (int16_t)kit__ima_decode(&d, (q[p >> 1] >> ((p & 1) * 4)) & 15); if (abs(x[i]) > pk) pk = abs(x[i]); if (i < 2205) en += (double)x[i] * x[i]; }
        check(pk > 6000 && sqrt(en / 2205) > 400, "heard at once", r, k);
        if (v == 0) memcpy(first[r], q + off, (size_t)l / 2);
        if (v == 1 && r != 7) check(memcmp(first[r], q + off, 400) != 0, "another version is another sound", r, k);
        if (r >= 9) { int c = cents(l, (r == 11 ? 65.406 : 261.626) * pow(2, m.tonic / 12.0)); if (c > far) far = c; check(c <= 20, "in tune", r, m.tonic); }
    }
    m.tonic = 0;
    for (r = 0; r < 12; r++) {
        int l;
        for (i = 0; i < 19; i++) kit_smp_erase_sector(KIT_SMP_KIT1, i);
        l = kit_smp_drum(&m, r, 0, KIT_SMP_KIT1, 256);
        check(!memcmp(first[r], kit_smp_data(KIT_SMP_KIT1) + 256, (size_t)l / 2), "the same again", r, 0);
    }
    printf("%s: ONE SOUND: 12 sounds, 6 kits, the notes within %d cents\n", fails ? "FAIL" : "PASS", far);
    return fails != 0;
}
