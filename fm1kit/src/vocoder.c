/* SPDX-License-Identifier: GPL-3.0-only */
/* VOCODER (API 90, D-319, #310): one track's sound sings a voice, a MY KIT slice. Included by synth.c (an engine source: it
 * gets the variant's FM1_FEAT_VOCODER, variants.py); Studio only. Design C of the measure on #310: the voice's 16 band
 * levels come from a 256-point FFT of each 256 voice samples (22.05 kHz, 11.6 ms), work spread across blocks so no block
 * carries it all; the carrier (the track's own synth) is filtered by 16 state-variable bands at 22.05 kHz, each scaled by
 * its voice level. AIR adds the voice's own top as it is and DRY the voice itself: the sample's harmonics stay. The voice
 * runs while the track sounds; a note starts it at START (ONCE: every note; LOOP: a note after silence). 32-bit
 * integer arithmetic only (no 64-bit multiplies, felucca-bsp docs/CPU.md). */
#ifndef FM1_FEAT_VOCODER
#define FM1_FEAT_VOCODER 0
#endif
#if FM1_FEAT_VOCODER
#include "ahhh.h"                               /* the factory voice AHHH (API 97, D-358) */
#define KIT_VOC_BANDS 16
#define VC_GAIN 4000                            /* the track gain to start from, Q8 (then it follows the synth, below) */
#define VC_AIR_K 11141                          /* AIR's high pass, about 4 kHz at 22.05 kHz, Q14 */
#define VC_FLOOR 6000                           /* the quietest voice heard at full level (the bands' sum) */
#ifndef VC_DAMP
#define VC_DAMP 3500                            /* the carrier bands' damping, Q14 (1/Q) */
#endif
#ifndef VC_HOP
#define VC_HOP 128                              /* voice samples between analyses (128: frames overlap by half) */
#endif
#ifndef VC_BRIGHT
#define VC_BRIGHT 123                            /* BRIGHT: the output's top lifted, Q8 (the lab's 0.48) */
#endif
#ifndef VC_PRE
#define VC_PRE 28180                               /* the voice's pre-emphasis before the analysis, Q15 (0: none) */
#endif
#define VC_GATE 413                             /* blocks the voice runs on after the carrier falls silent (0.3 s) */
static const int16_t VC_COS[256] = {32767, 32757, 32728, 32678, 32609, 32521, 32412, 32285, 32137, 31971, 31785, 31580, 31356, 31113, 30852, 30571, 30273, 29956, 29621, 29268, 28898, 28510, 28105, 27683, 27245, 26790, 26319, 25832, 25329, 24811, 24279, 23731, 23170, 22594, 22005, 21403, 20787, 20159, 19519, 18868, 18204, 17530, 16846, 16151, 15446, 14732, 14010, 13279, 12539, 11793, 11039, 10278, 9512, 8739, 7962, 7179, 6393, 5602, 4808, 4011, 3212, 2410, 1608, 804, 0, -804, -1608, -2410, -3212, -4011, -4808, -5602, -6393, -7179, -7962, -8739, -9512, -10278, -11039, -11793, -12539, -13279, -14010, -14732, -15446, -16151, -16846, -17530, -18204, -18868, -19519, -20159, -20787, -21403, -22005, -22594, -23170, -23731, -24279, -24811, -25329, -25832, -26319, -26790, -27245, -27683, -28105, -28510, -28898, -29268, -29621, -29956, -30273, -30571, -30852, -31113, -31356, -31580, -31785, -31971, -32137, -32285, -32412, -32521, -32609, -32678, -32728, -32757, -32767, -32757, -32728, -32678, -32609, -32521, -32412, -32285, -32137, -31971, -31785, -31580, -31356, -31113, -30852, -30571, -30273, -29956, -29621, -29268, -28898, -28510, -28105, -27683, -27245, -26790, -26319, -25832, -25329, -24811, -24279, -23731, -23170, -22594, -22005, -21403, -20787, -20159, -19519, -18868, -18204, -17530, -16846, -16151, -15446, -14732, -14010, -13279, -12539, -11793, -11039, -10278, -9512, -8739, -7962, -7179, -6393, -5602, -4808, -4011, -3212, -2410, -1608, -804, 0, 804, 1608, 2410, 3212, 4011, 4808, 5602, 6393, 7179, 7962, 8739, 9512, 10278, 11039, 11793, 12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530, 18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594, 23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790, 27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956, 30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971, 32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757};
static const uint16_t VC_HZ[KIT_VOC_BANDS] = {160, 205, 262, 335, 428, 547, 700, 895, 1144, 1463, 1871, 2393, 3060, 3914, 5005, 6400};
static const uint8_t VC_EDGE[KIT_VOC_BANDS + 1] = {2, 3, 4, 5, 6, 7, 8, 9, 12, 15, 19, 25, 31, 40, 51, 66, 84};
static const uint16_t VC_SEMI[25] = {2048, 2170, 2299, 2435, 2580, 2734, 2896, 3069, 3251, 3444, 3649, 3866, 4096, 4340, 4598, 4871, 5161, 5468, 5793, 6137, 6502, 6889, 7298, 7732, 8192};
static volatile int8_t vc_track = -1;           /* the track that sings, -1: none */
static volatile uint8_t vc_note;                /* a note started on it (the main loop sets it, the render takes it) */
static kit_vocoder_t vc_set = { 1, 0, 40, 40, 0, 0 };
static int vc_slot;
static const uint8_t *vc_data;                  /* the slice's slot bytes; 0: the factory AHHH (D-358) */
static int32_t vc_from, vc_len, vc_s0, vc_pos;  /* samples: the slice's start and length, START's place, where it reads */
static kit_ima_t vc_slice_st, vc_st0, vc_st;    /* the decoder at the slice's start, at START, now */
static uint8_t vc_run;                          /* the voice plays */
static int32_t vc_gate;                         /* blocks left before the voice stops: the carrier is silent */
#ifndef KIT_SFX_MEM                             /* built alone (the unit test): its own memory, no SCRATCH */
static struct { struct { int16_t in[256], re[256], im[256]; } voc; } sfx_mem;
#define kit__scr_yield() ((void)0)
#endif
#define vc_in sfx_mem.voc.in                    /* the work memory SCRATCH shares (synth.c sfx_mem, D-321) */
#define vc_re sfx_mem.voc.re
#define vc_im sfx_mem.voc.im
static int16_t vc_nin;                          /* voice samples in vc_in */
static int8_t vc_stage = -1;                    /* 0: wait, 1..6: FFT, 7: final stage and levels, -1: idle */
static int32_t vc_target[KIT_VOC_BANDS], vc_env[KIT_VOC_BANDS], vc_lo[KIT_VOC_BANDS], vc_bp[KIT_VOC_BANDS];
static int16_t vc_f[KIT_VOC_BANDS] = { 0 };     /* the carrier's bands, 2 sin(pi fc / 22050), Q14 */
static int32_t vc_pre, vc_ylp;
static int16_t vc_fast;                         /* blocks the level may still rise fast (a new voice) */
static int32_t vc_tot, vc_cl, vc_yl, vc_lev = VC_GAIN;   /* the synth's and the bands' recent level (a block's sum); the gain, Q8 */
#ifndef VC_ORDER4
#define VC_ORDER4 1                             /* two filters a carrier band: sharper bands, as the lab (+9 M a second) */
#endif
#if VC_ORDER4
static int32_t vc_lo2[KIT_VOC_BANDS], vc_bp2[KIT_VOC_BANDS];
#endif
static int32_t vc_rel = 1, vc_lp, vc_hold;      /* RELEASE's step (Q16); AIR's low pass; the last output */
static int32_t vc_peak = VC_FLOOR;              /* the voice's recent loudest (the bands' sum), falling 0.74 s an e-fold */
static int16_t vc_g[KIT_VOC_BANDS];             /* each band's gain, Q12: its share of the voice's recent loudest */
static uint8_t vc_air = 40, vc_dry, vc_loop = 1, vc_tuned;

static int vc_sin(uint32_t ph)                  /* sin of ph (65536 a turn), Q15, from the cosine table */
{
    uint32_t p = (ph - 16384u) & 65535u;
    int i = (int)(p >> 8), fr = (int)(p & 255u);
    int a = VC_COS[i], b = VC_COS[(i + 1) & 255];
    return a + (((b - a) * fr) >> 8);
}

static void vc_tune(void)                       /* the main loop: FORMANT and RELEASE into coefficients */
{
    int b, sh = vc_set.formant < -12 ? -12 : vc_set.formant > 12 ? 12 : vc_set.formant, r = vc_set.release;
    int16_t f[KIT_VOC_BANDS];
    uint32_t k;
    for (b = 0; b < KIT_VOC_BANDS; b++) {
        int32_t hz = (int32_t)VC_HZ[b] * VC_SEMI[sh + 12] >> 12;
        if (hz > 6000) hz = 6000;
        if (hz < 60) hz = 60;
        f[b] = (int16_t)vc_sin((uint32_t)hz * 65536u / 44100u);   /* 2 sin(pi hz / 22050) in Q14 is sin(...) in Q15 */
    }
    if (r < 5) r = 5;
    if (r > 200) r = 200;
    k = kit__lock();
    for (b = 0; b < KIT_VOC_BANDS; b++) vc_f[b] = f[b];
    vc_rel = 65536 / (r * 1378 / 1000 + 1);     /* the share a block (1378 blocks a second) */
    vc_air = vc_set.air > 100 ? 100 : vc_set.air;
    vc_dry = vc_set.dry > 100 ? 100 : vc_set.dry;
    vc_loop = vc_set.loop;
    vc_tuned = 1;
    kit__unlock(k);
}

static void vc_place(void)                      /* the main loop: START's place and the decoder's state there */
{
    int32_t s0 = 0;
    kit_ima_t st = vc_slice_st;
    uint32_t k;
    if (vc_len > 0) {
        s0 = (int32_t)((uint32_t)vc_len * 9u / 10u * vc_set.start / 100u);
        if (s0 && vc_data) kit_smp_advance(vc_slot, (int)vc_from, (int)(vc_from + s0), &st);   /* (AHHH: no decoder) */
    }
    k = kit__lock();
    vc_s0 = s0;
    vc_st0 = st;
    vc_run = 0;
    kit__unlock(k);
}

void kit_vocoder_track(int track)
{
    uint32_t k;
    if (!vc_tuned) vc_tune();
    k = kit__lock();
    if (track >= 0 && track < KIT_NTRACKS) { kit__scr_yield(); vc_nin = 0; vc_stage = -1; }   /* one of the two (D-321) */
    vc_track = (int8_t)(track >= 0 && track < KIT_NTRACKS ? track : -1);
    vc_run = 0;
    vc_gate = 0;
    kit__unlock(k);
}
int kit_vocoder_track_of(void) { return vc_track; }
void kit__voc_yield(void) { vc_track = -1; vc_run = 0; vc_gate = 0; }   /* SCRATCH takes the memory (D-321) */

int kit_vocoder_voice(int slot, int start, int len, const kit_ima_t *st)
{
    uint32_t k;
    if (slot == KIT_SCRATCH_AHHH) {             /* the factory voice (D-358): made as it plays, no slot */
        k = kit__lock();
        vc_run = 0;
        vc_slot = slot;
        vc_data = 0;
        vc_from = 0;
        vc_len = KIT_AHHH_LEN;
        kit__unlock(k);
        vc_place();
        return 1;
    }
    if (slot < 0 || slot >= KIT_SMP_SLOTS || len <= 0 || start < 0 || !st || !kit_smp_data(slot)) {
        k = kit__lock();
        vc_len = 0;
        vc_run = 0;
        kit__unlock(k);
        return 0;
    }
    k = kit__lock();
    vc_run = 0;
    vc_slot = slot;
    vc_data = kit_smp_data(slot);
    vc_from = start;
    vc_len = len;
    vc_slice_st = *st;
    kit__unlock(k);
    vc_place();
    return 1;
}

void kit_vocoder_set(const kit_vocoder_t *v)
{
    int moved;
    if (!v) return;
    moved = v->start != vc_set.start;
    vc_set = *v;
    vc_tune();
    if (moved) vc_place();
}

void kit_ahhh_peaks(uint8_t *peaks, int cols)    /* (the main loop: 18432 samples read once, for the picture) */
{
    int c;
    int32_t i;
    if (!peaks || cols <= 0) return;
    for (c = 0; c < cols; c++) {
        int32_t a = KIT_AHHH_LEN * c / cols, b = KIT_AHHH_LEN * (c + 1) / cols, top = 0;
        for (i = a; i < b; i++) { int32_t v = kit__ahhh(i); if (v < 0) v = -v; if (v > top) top = v; }
        peaks[c] = (uint8_t)(top >= 32640 ? 255 : top / 128);
    }
}
int kit_vocoder_meter(uint8_t *bands, int n)
{
    int b;
    for (b = 0; b < n && b < KIT_VOC_BANDS; b++) {
        int32_t e = vc_g[b] >> 1;               /* full at an eighth of the voice's loudest (a band's usual share is a sixteenth) */
        bands[b] = (uint8_t)(e > 255 ? 255 : e < 0 ? 0 : e);
    }
    if (!vc_run || vc_len <= 0) return -1;
    return (int)((uint32_t)vc_pos * 1000u / (uint32_t)vc_len);
}

void kit__voc_note(int t) { if (t == vc_track) vc_note = 1; }
int kit__voc_track(void) { return vc_track; }
/* #347: +28.5 M ISR instructions a second (D-319's measure on fm1-emu strict), in the guard's tenths of % (10.6 M: 77);
 * D-360: 300, as the VOCODER sounds sing the factory AHHH on VA's eight held keys (207 let Robot Choir reach 116 M
 * against the 110.8 M budget; 300: 94 to 98 M) */
#define VC_COST 300
int kit__voc_cost(void) { return vc_track >= 0 ? VC_COST : 0; }

/* Reverse one nibble at a time for the 256-point analysis window. */
static const uint8_t vc_rev4[16] = {0,8,4,12,2,10,6,14,1,9,5,13,3,11,7,15};

static KIT_HOT void vc_fft_stage(int s)         /* one radix-2 stage, halved so nothing overflows */
{
    int half = 1 << s, span = half << 1, step = 128 >> s, kk, g;
    /* The window produced real pairs. The next two twiddles are
     * (32767, 0) and (0, -32767). Retain the signed Q15 shifts:
     * even a nominal unity factor can change a sample by one. */
    if (s == 1) {
        for (g = 0; g < 256; g += 4) {
            int32_t a = vc_re[g], b = vc_re[g + 1];
            int32_t tr = (32767 * vc_re[g + 2]) >> 15;
            int32_t ti = (-32767 * vc_re[g + 3]) >> 15;
            vc_re[g] = (int16_t)((a + tr) >> 1);
            vc_re[g + 2] = (int16_t)((a - tr) >> 1);
            vc_re[g + 1] = vc_re[g + 3] = (int16_t)(b >> 1);
            vc_im[g] = vc_im[g + 2] = 0;
            vc_im[g + 1] = (int16_t)(ti >> 1);
            vc_im[g + 3] = (int16_t)((-ti) >> 1);
        }
        return;
    }
    /* Angles stay in the first half turn. The cosine a quarter turn
     * ahead is the negative sine, including the table's rounding. */
    for (kk = 0; kk < half; kk++) {
        int32_t wr = VC_COS[kk * step], wi = VC_COS[kk * step + 64];
        for (g = kk; g < 256; g += span) {
            int l = g + half;
            int32_t tr = ((wr * vc_re[l]) >> 15) - ((wi * vc_im[l]) >> 15);
            int32_t ti = ((wr * vc_im[l]) >> 15) + ((wi * vc_re[l]) >> 15);
            int32_t ar = vc_re[g], ai = vc_im[g];
            vc_re[l] = (int16_t)((ar - tr) >> 1);
            vc_im[l] = (int16_t)((ai - ti) >> 1);
            vc_re[g] = (int16_t)((ar + tr) >> 1);
            vc_im[g] = (int16_t)((ai + ti) >> 1);
        }
    }
}

static KIT_HOT void vc_levels(void)             /* each band's level: the mean of its bins' |re| + |im| */
{
    int b, i;
    for (b = 0; b < KIT_VOC_BANDS; b++) {
        int32_t s = 0, n = VC_EDGE[b + 1] - VC_EDGE[b];
        for (i = VC_EDGE[b]; i < VC_EDGE[b + 1]; i++) {
            /* Last stage: only the lower output feeds these bands (bins
             * 2..83). Keep each product's shift before the add/subtract. */
            int32_t wr = VC_COS[i], wi = VC_COS[i + 64];
            int32_t re = vc_re[i + 128], im = vc_im[i + 128];
            int32_t tr = ((wr * re) >> 15) - ((wi * im) >> 15);
            int32_t ti = ((wr * im) >> 15) + ((wi * re) >> 15);
            int32_t r = (int16_t)((vc_re[i] + tr) >> 1);
            int32_t m = (int16_t)((vc_im[i] + ti) >> 1);
            s += (r < 0 ? -r : r) + (m < 0 ? -m : m);
        }
        vc_target[b] = (s << 2) / n;
    }
}

/* Keep one band's state in registers while advancing four sample pairs. */
typedef struct {
    int32_t lo, bp;
#if VC_ORDER4
    int32_t lo2, bp2, damp2;
#endif
} vc_band_t;

static inline __attribute__((always_inline)) void vc_pair(vc_band_t *v, int32_t *pair, int32_t f, int32_t gain)
{
    int32_t h, y;
    v->lo += (f * v->bp) >> 14;
    h = pair[0] - v->lo - ((v->bp * VC_DAMP) >> 14);
    v->bp = kit__sat16(v->bp + ((f * h) >> 14));
#if VC_ORDER4
    v->lo2 += (f * v->bp2) >> 14;
    h = v->bp - v->lo2 - v->damp2;
    v->bp2 = kit__sat16(v->bp2 + ((f * h) >> 14));
    v->damp2 = (v->bp2 * VC_DAMP) >> 14;
    y = v->damp2;
#else
    y = v->bp;
#endif
    pair[1] += (y * gain) >> 12;
}

KIT_HOT void kit__voc_block(int t, int32_t *x)
{
    int j, b, loud = 0;
    int32_t ca = 0, ya = 0;
    if (t != vc_track) return;
    for (j = 0; j < KIT_BLOCK; j++) if (x[j] > 64 || x[j] < -64) { loud = 1; break; }
    if (loud) vc_gate = VC_GATE;
    else if (vc_gate > 0) vc_gate--;
    if (vc_note) {
        vc_note = 0;
        if ((!vc_loop || !vc_run) && vc_len > 0) { vc_pos = vc_s0; vc_st = vc_st0; vc_run = 1; vc_gate = VC_GATE; vc_fast = 138; }
    }
    if (!vc_gate) vc_run = 0;
    if (vc_stage >= 0) {                        /* keep the original eight-block cadence */
        if (vc_stage == 7) vc_levels();
        else if (vc_stage) vc_fft_stage(vc_stage);   /* stage zero was folded into the window */
        vc_stage = (int8_t)(vc_stage == 7 ? -1 : vc_stage + 1);
    }
    {
        int32_t tot = 0, inv;
        for (b = 0; b < KIT_VOC_BANDS; b++) {   /* each band follows its level: fast up, RELEASE down */
            int32_t e = vc_env[b], g = vc_target[b];
            if (g > e) e += (g - e) >> 1;
            else e -= (int32_t)(((e - g) * vc_rel) >> 16) + (e > g ? 1 : 0);
            vc_env[b] = e;
            tot += e;
        }
        /* the voice's own loudness sets the scale: a quiet take and a loud one sing as loud (its shape is what counts) */
        if (tot > vc_peak) vc_peak = tot;
        else vc_peak -= vc_peak >> 10;
        if (vc_peak < VC_FLOOR) vc_peak = VC_FLOOR;
        vc_tot = tot;
        inv = (int32_t)((1u << 24) / (uint32_t)vc_peak);
        for (b = 0; b < KIT_VOC_BANDS; b++) {
            int32_t e = vc_env[b] > vc_peak ? vc_peak : vc_env[b];
            vc_g[b] = (int16_t)((e * inv) >> 12);   /* at most 4096 (1.0) */
        }
    }
    /* The carrier and gains are fixed for the block. Store a carrier / sum pair
     * in place of each input pair until synthesis consumes it. Each filter now
     * loads and saves its integrators once. Band summation order is unchanged. */
    for (j = 0; j < KIT_BLOCK; j += 2) {
        x[j] = (x[j] + x[j + 1]) >> 3;
        x[j + 1] = 0;
    }
    for (b = 0; b < KIT_VOC_BANDS; b++) {
        int32_t f = vc_f[b], gain = vc_g[b];
        vc_band_t v;
        v.lo = vc_lo[b]; v.bp = vc_bp[b];
#if VC_ORDER4
        v.lo2 = vc_lo2[b]; v.bp2 = vc_bp2[b];
        /* The second filter's output is the damping term on the next step. */
        v.damp2 = (v.bp2 * VC_DAMP) >> 14;
#endif
        for (int32_t *pair = x; pair < x + KIT_BLOCK; pair += 8) {
            vc_pair(&v, pair, f, gain);
            vc_pair(&v, pair + 2, f, gain);
            vc_pair(&v, pair + 4, f, gain);
            vc_pair(&v, pair + 6, f, gain);
        }
        vc_lo[b] = v.lo;
        vc_bp[b] = v.bp;
#if VC_ORDER4
        vc_lo2[b] = v.lo2;
        vc_bp2[b] = v.bp2;
#endif
    }
    for (j = 0; j < KIT_BLOCK; j += 2) {
        int32_t m = 0, c = x[j], y = x[j + 1], hp, o;
        if (vc_run) {
            int32_t a = vc_from + vc_pos;
            m = vc_data ? kit__ima_decode(&vc_st, (vc_data[a >> 1] >> ((a & 1) * 4)) & 15) : kit__ahhh(a);
            if (++vc_pos >= vc_len) {
                if (vc_loop) { vc_pos = vc_s0; vc_st = vc_st0; }
                else vc_run = 0;
            }
        }
        {
            int32_t e = m - ((vc_pre * VC_PRE) >> 15);   /* the voice made brighter for the analysis: clearer words */
            vc_pre = m;
            vc_in[vc_nin++] = (int16_t)(e > 32767 ? 32767 : e < -32767 ? -32767 : e);
        }
        if (vc_nin == 256) {                    /* a frame: windowed (Hann) into the FFT, in bit-reversed order */
            int i;
            if (vc_stage < 0) {
                /* i and i+128 differ only in the lowest reversed bit.
                 * Their cosines are exact opposites in VC_COS. */
                for (i = 0; i < 128; i++) {
                    int r = (vc_rev4[i & 15] << 4) + vc_rev4[i >> 4];
                    /* Stage zero has real inputs. Fold its butterfly into
                     * the window but retain both Q15 shifts, even at unity. */
                    int32_t ar = (vc_in[i] * ((32767 - VC_COS[i]) >> 1)) >> 15;
                    int32_t br = (vc_in[i+128] * ((32767 + VC_COS[i]) >> 1)) >> 15;
                    int32_t tr = (32767 * br) >> 15;
                    vc_re[r] = (int16_t)((ar + tr) >> 1);
                    vc_re[r+1] = (int16_t)((ar - tr) >> 1);
                }
                vc_stage = 0;
            }
            for (i = VC_HOP; i < 256; i++) vc_in[i - VC_HOP] = vc_in[i];
            vc_nin = (int16_t)(256 - VC_HOP);
        }
        vc_lp += ((m - vc_lp) * VC_AIR_K) >> 14;
        hp = m - vc_lp;
        ca += c < 0 ? -c : c;
        ya += y < 0 ? -y : y;
        if (y > 131071) y = 131071;             /* y * gain stays within 32 bits (gain at most 16384) */
        if (y < -131071) y = -131071;
        o = ((y * vc_lev) >> 8) + hp * vc_air / 100 + m * vc_dry / 100;
        if (VC_BRIGHT) { vc_ylp += ((o - vc_ylp) * 3932) >> 14; o += ((o - vc_ylp) * VC_BRIGHT) >> 8; }   /* a high shelf */
        if (o > 32767) o = 32767;
        if (o < -32767) o = -32767;
        x[j] = (vc_hold + o) >> 1;
        x[j + 1] = o;
        vc_hold = o;
    }
    /* the singing track about as loud as the synth alone, whatever its sound (a bright saw or a mellow piano): the
     * level follows the synth's over the bands' sum (0.19 s), while the voice is near its loudest (not on its fading tail), between 1 and 64 (VC_GAIN the start) */
    vc_cl += (ca - vc_cl) >> 6;
    vc_yl += (ya - vc_yl) >> 6;
    if (vc_yl > 16 && vc_cl > 256 && vc_tot > (vc_peak >> 2)) {
        int32_t want = (int32_t)(((uint32_t)vc_cl << 9) / (uint32_t)vc_yl);    /* 2 c / y, Q8: the bands are peakier than the synth */
        if (want > 16384) want = 16384;
        if (want < 256) want = 256;
        vc_lev += (want - vc_lev) >> (vc_fast ? 3 : 8);   /* slowly (0.19 s): the words keep their shape; a new voice's first 0.1 s: 6 ms */
    }
    if (vc_fast) vc_fast--;
}
#else
void kit_vocoder_track(int track) { (void)track; }
int kit_vocoder_track_of(void) { return -1; }
void kit__voc_yield(void) {}
int kit_vocoder_voice(int slot, int start, int len, const kit_ima_t *st) { (void)slot; (void)start; (void)len; (void)st; return 0; }
void kit_ahhh_peaks(uint8_t *peaks, int cols) { int c; for (c = 0; peaks && c < cols; c++) peaks[c] = 0; }
void kit_vocoder_set(const kit_vocoder_t *v) { (void)v; }
int kit_vocoder_meter(uint8_t *bands, int n) { (void)bands; (void)n; return -1; }
void kit__voc_note(int t) { (void)t; }
int kit__voc_track(void) { return -1; }
int kit__voc_cost(void) { return 0; }
void kit__voc_block(int t, int32_t *x) { (void)t; (void)x; }
#endif
