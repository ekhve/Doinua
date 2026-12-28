/* SPDX-License-Identifier: GPL-3.0-only */
/* VOCODER (D-319, #310, R-875..): a track's synth sings a MY KIT slice. The voice here: 0.6 s of a vowel (150 Hz, its
 * harmonics shaped by two formants), 0.3 s of silence, 0.3 s of a vowel again. The carrier: a 110 Hz saw. Checks: nothing
 * sings before a note; after a note the track sings about as loud as the synth; the voice's silence is silence; the
 * bands follow the voice (the meter); ONE SHOT ends with the slice; LOOP keeps on; other tracks are left as they are. */
#define FM1_FEAT_VOCODER 1
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kit_internal.h"
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t k) { (void)k; }
static uint8_t flash[KIT_SMP_RATE * 2];
const uint8_t *kit__smp_base(void) { return flash; }
#include "vocoder.c"

static int fails;
static void check(int ok, const char *what) { printf("  %s %s\n", ok ? "ok  " : "FAIL", what); if (!ok) fails++; }

static double voice_amp = 5000;
static double voice_at(int i)
{
    double t = (double)i / KIT_SMP_RATE, s = 0;
    int h;
    if (t >= 0.6 && t < 0.9) return 0;
    if (t >= 1.2) return 0;
    for (h = 1; h * 150 < 5000; h++) {
        double f = h * 150.0, g = exp(-pow((f - 700) / 250, 2)) + 0.6 * exp(-pow((f - 1200) / 300, 2)) + 0.05;
        s += g * sin(2 * M_PI * f * t);
    }
    return s * voice_amp;
}

static int len;
static void encode(void)
{
    kit_ima_t st = { 0, 0 };
    int i;
    len = (int)(1.2 * KIT_SMP_RATE);
    memset(flash, 0, sizeof flash);
    for (i = 0; i < len; i++) {
        int want = (int)voice_at(i), best = 0, err = 1 << 30, n;
        for (n = 0; n < 16; n++) {
            kit_ima_t c = st;
            int d = abs(kit__ima_decode(&c, n) - want);
            if (d < err) { err = d; best = n; }
        }
        kit__ima_decode(&st, best);
        flash[i >> 1] |= (uint8_t)(best << ((i & 1) * 4));
    }
}
const uint8_t *kit_smp_data_fixture(void) { return flash; }

static double saw_ph;
static double run(int track, double secs, double from, double *rms_carrier)   /* the output's RMS from 'from' seconds */
{
    int32_t x[KIT_BLOCK];
    int n = (int)(secs * 44100 / KIT_BLOCK), b, j, at = 0;
    double s = 0, sc = 0;
    int cnt = 0;
    for (b = 0; b < n; b++) {
        for (j = 0; j < KIT_BLOCK; j++) {
            x[j] = (int32_t)(8000 * (2 * saw_ph - 1));
            saw_ph += 110.0 / 44100; if (saw_ph >= 1) saw_ph -= 1;
        }
        for (j = 0; j < KIT_BLOCK; j++) sc += (double)x[j] * x[j];
        kit__voc_block(track, x);
        if ((double)at / 44100 >= from) { for (j = 0; j < KIT_BLOCK; j++) s += (double)x[j] * x[j]; cnt += KIT_BLOCK; }
        at += KIT_BLOCK;
    }
    if (rms_carrier) *rms_carrier = sqrt(sc / (n * KIT_BLOCK));
    return cnt ? sqrt(s / cnt) : 0;
}

int main(void)
{
    kit_vocoder_t v = { 0, 0, 40, 0, 0, 0 };     /* ONE SHOT, START 0, RELEASE 40 ms, no AIR, no DRY */
    kit_ima_t st0 = { 0, 0 };
    double car, sung, gap, after, other;
    uint8_t m[16];
    int pos, i, lit = 0;
    printf("== vocoder (D-319)\n");
    encode();
    kit_vocoder_set(&v);
    kit_vocoder_track(2);
    check(kit_vocoder_voice(0, 0, len, &st0) == 1, "it takes a MY KIT slice as its voice");
    check(kit_vocoder_track_of() == 2, "one track sings: the one chosen");
    check(kit__voc_cost() == 300, "#347, D-360: on, the voice guard counts it as 300 tenths of % (the factory AHHH on eight VA keys)");
    sung = run(2, 0.3, 0.05, &car);
    check(sung < car * 0.02, "before a note, the track is silent (the voice has not started)");
    kit__voc_note(2);
    sung = run(2, 0.5, 0.1, &car);
    printf("       sung %.0f, the synth alone %.0f (%.2f)\n", sung, car, sung / car);
    check(sung > car * 0.5 && sung < car * 3.0, "after a note the synth sings the voice, about as loud as the synth");
    pos = kit_vocoder_meter(m, 16);
    for (i = 0; i < 16; i++) lit += m[i] > 8;
    check(pos > 300 && pos < 500, "the meter says where the voice reads (about 0.55 s of 1.2 s)");
    check(lit >= 3 && m[3] + m[4] + m[5] > m[13] + m[14] + m[15], "the bands follow the voice: its vowel is low and mid, not high");
    gap = run(2, 0.35, 0.2, 0);      /* the voice 0.5..0.85 s; its silence from 0.6 s: heard from 0.7 */
    printf("       in the voice's silence %.0f\n", gap);
    check(gap < sung * 0.1, "the voice's silence is silence (RELEASE 40 ms)");
    run(2, 0.3, 1, 0);
    after = run(2, 0.4, 0.15, 0);   /* the slice ends at 1.2 s: heard from 1.3 */
    printf("       after the slice %.0f\n", after);
    check(after < sung * 0.05, "ONE SHOT: after the slice's end the track is silent");
    v.loop = 1;
    kit_vocoder_set(&v);
    kit__voc_note(2);
    run(2, 1.3, 1, 0);
    after = run(2, 0.4, 0.05, 0);
    check(after > sung * 0.25, "LOOP: the voice plays again from START");
    {
        double before;
        int32_t x[KIT_BLOCK];
        for (i = 0; i < KIT_BLOCK; i++) x[i] = 1234 + i;
        kit__voc_block(1, x);
        before = 0;
        for (i = 0; i < KIT_BLOCK; i++) before += x[i] != 1234 + i;
        other = before;
    }
    check(other == 0, "another track's sound passes as it is");
    v.loop = 0; v.dry = 100;
    kit_vocoder_set(&v);
    kit_vocoder_track(2);
    kit__voc_note(2);
    sung = run(2, 0.3, 0.1, &car);
    check(sung > 1000, "DRY 100: the voice itself is heard with the synth");
    {   /* a voice four times as loud sings about as loud: the bands follow the voice's shape, not its level */
        double quiet, loud;
        v.dry = 0; v.loop = 1;
        kit_vocoder_set(&v);
        kit__voc_note(2);
        quiet = run(2, 0.4, 0.1, &car);
        voice_amp = 20000;
        encode();
        kit_vocoder_voice(0, 0, len, &st0);
        kit__voc_note(2);
        loud = run(2, 0.4, 0.1, &car);
        printf("       a quiet voice %.0f, four times as loud %.0f\n", quiet, loud);
        check(loud < quiet * 1.6 && loud > quiet * 0.6, "a loud take sings about as loud as a quiet one");
        check(loud < 32768, "the singing track stays within the output");
    }
    {   /* the factory AHHH (API 97, D-358, R-967): no slot, it sings at once, and its vowel sits low and mid */
        int lit2 = 0;
        v.loop = 1; v.dry = 0; v.start = 0;
        kit_vocoder_set(&v);
        check(kit_vocoder_voice(KIT_SCRATCH_AHHH, 0, 0, 0) == 1, "it takes the factory AHHH as its voice, with no slot");
        memset(flash, 0, sizeof flash);           /* (no slice behind it: what sings is the generated shout) */
        kit__voc_note(2);
        sung = run(2, 0.5, 0.1, &car);
        printf("       AHHH sung %.0f, the synth alone %.0f (%.2f)\n", sung, car, sung / car);
        check(sung > car * 0.3 && sung < car * 3.0, "AHHH: the synth sings it, about as loud as the synth");
        {   /* RO-BO-TI (D-380, R-1000): its four voiced parts (ro, bo, a, ti), each loud, a quiet gap between them */
            int parts = 0, loud = 0, c;
            int32_t peak = 0, j;
            for (j = 0; j < KIT_AHHH_LEN; j++) { int32_t a = kit__ahhh(j); if (a < 0) a = -a; if (a > peak) peak = a; }
            for (c = 0; c + 441 <= KIT_AHHH_LEN; c += 441) {          /* 20 ms windows: loud above half the peak, a gap below a quarter */
                int32_t top = 0;
                for (j = c; j < c + 441; j++) { int32_t a = kit__ahhh(j); if (a < 0) a = -a; if (a > top) top = a; }
                if (!loud && top > peak / 2) { loud = 1; parts++; }
                else if (loud && top < peak / 4) loud = 0;
            }
            printf("       the factory voice: %d voiced parts in %.2f s\n", parts, (double)KIT_AHHH_LEN / KIT_SMP_RATE);
            check(parts == 4, "the factory voice is RO-BO-TI: four voiced parts with gaps, not one held vowel");
        }
        pos = kit_vocoder_meter(m, 16);
        for (i = 0; i < 16; i++) lit2 += m[i] > 8;
        check(pos >= 0 && lit2 >= 3, "AHHH: the meter shows it playing and the bands lit");
    }
    kit_vocoder_track(-1);
    sung = run(2, 0.1, 0, &car);
    check(kit_vocoder_track_of() == -1 && fabs(sung - car) < 1, "off: the track is the synth as it is");
    check(kit__voc_cost() == 0, "#347: off, it costs the guard nothing");
    printf("%s: vocoder, %d failed\n", fails ? "FAIL" : "PASS", fails);
    return fails != 0;
}
