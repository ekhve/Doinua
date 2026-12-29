/* SPDX-License-Identifier: GPL-3.0-only */
/* GRAIN (#142, D-300): a cloud of short grains read from a sample. Included by engines.c after the Felucca engines (it
 * is one of them to the host: eight controls on two pages, the host's A.ENV, VOICE and LFO).
 *
 * The source is the track's (synth.c kit__grain_src): the factory sample (grain_src.h, D-424: SOFT CHORDS in EFB1 blocks,
 * 256 samples each with the decoder's state before it, so any block decodes on its own) or a slice of a MY KIT slot
 * (one IMA ADPCM stream; the decoder's state every GRAIN_CP samples is kept in the REVERSE pool, rv_*, made in the main
 * loop as REVERSE's are). A grain decodes forwards from where it starts, one nibble per sample it passes.
 *
 * GRAIN: POSITION (where, % of the sample), SIZE (2 ms a step), DENSITY (grains a second), SHAPE (the envelope: a Hann
 * window at 0; the peak moves to 5 % of the grain at 100). MOTION: SCAN (% of the sample a second while the note is
 * held), SCATTER (each start up to that % off), DETUNE (each grain up to that many cents off), SHIMMER (that share of
 * the grains an octave up). At most GRAIN_PER_VOICE grains a note; their gain falls with how many overlap. C4 plays the
 * sample at its own pitch. Mono (the host's parts are). Integer only, no 64-bit multiplies (felucca-bsp docs/CPU.md).
 *
 * State: s[0] samples until the next grain, s[1] samples the note has been held (SCAN), s[2] the random generator. The
 * grains are a pool for every part (grain_pool), each owned by a voice (part, voice, its age at note-on). */
#include "grain_src.h"
#ifndef FM1_ENGINE_OFF_MASK
#define FM1_ENGINE_OFF_MASK 0u                      /* (engines.c: a variant's engines off, D-251) */
#endif
#define GRAIN_OFF_PP (FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_GRAIN))
#define GRAIN_OFF ((FM1_ENGINE_OFF_MASK >> KIT_ENGINE_GRAIN) & 1u)   /* Learn: no Grain, no samples in its image */

#if !GRAIN_OFF_PP
#define GRAIN_PER_VOICE 4
#define GRAIN_POLY 6                                /* voices a part (the pool holds 4 each) */
#define GRAIN_POOL (GRAIN_PER_VOICE * GRAIN_POLY)
#define GRAIN_TOP_NOTE16 (96 * 16)                  /* C7: past it a grain would skip more than ~8 samples a sample */

typedef struct {
    uint32_t at;                                    /* the next sample to decode (in the source) */
    uint32_t frac, step;                            /* Q16: between s0 and s1; source samples an output sample */
    uint32_t wph, winc;                             /* the envelope's half-cosine phase and its step */
    uint32_t age;                                   /* the owner voice's age at its note-on */
    uint16_t n, len, rise;                          /* output samples done, of len; the rise's length */
    int16_t s0, s1, gain;
    kit_ima_t st;
    uint8_t part, voice, live, up, gen, env;        /* env: the envelope now, 0..255 (the page's animation) */
} grain_t;
static grain_t grain_pool[GRAIN_POOL] KIT_BIG;
static kit_grain_src_t gr_src[KIT_NTRACKS];     /* a track's sample: a factory one or its MY KIT slice */
static int8_t gr_own[KIT_NTRACKS];              /* the factory sample of the track's Grain sound: back when a slice goes (API 85) */

const kit_grain_src_t *kit__grain_src(int t) { return t >= 0 && t < KIT_NTRACKS ? &gr_src[t] : 0; }
const uint8_t *kit__grain_factory(int i, uint32_t *frames, uint16_t *rate)
{
    if (i < 0 || i >= GRAIN_NFACTORY) return 0;
    *frames = GRAIN_FACTORY[i].frames;
    *rate = GRAIN_FACTORY[i].rate;
    return GRAIN_FACTORY[i].data;
}
static void gr_factory(int t, int i)            /* the caller holds the lock */
{
    uint32_t frames;
    uint16_t rate;
    const uint8_t *d = kit__grain_factory(i, &frames, &rate);
    kit_grain_src_t *g = &gr_src[t];
    if (!d) return;
    *g = (kit_grain_src_t){ d, 0, frames, {0, 0}, rate, 0, 0, KIT_GRAIN_EFB, (uint8_t)(g->gen + 1u), (int8_t)i };
}
void kit__grain_preset(int t, int factory)      /* a Grain sound chosen (kit__eng_select, the lock held): a slice stays */
{
    if (t < 0 || t >= KIT_NTRACKS) return;
    if (factory >= 0) gr_own[t] = (int8_t)factory;
    if (gr_src[t].kind == KIT_GRAIN_STREAM) return;
    if (factory >= 0) gr_factory(t, factory);
    else if (gr_src[t].kind == KIT_GRAIN_NONE) gr_factory(t, 0);
}
int kit__grain_stream(int t, const kit_grain_src_t *s)   /* synth.c: the track's slice is ready (s), or gone (0) */
{
    uint32_t lock;
    kit_grain_src_t *g;
    if (t < 0 || t >= KIT_NTRACKS) return 0;
    g = &gr_src[t];
    lock = kit__lock();
    if (s) { uint8_t gen = g->gen; *g = *s; g->kind = KIT_GRAIN_STREAM; g->gen = (uint8_t)(gen + 1u); g->factory = -1; }
    else if (g->kind == KIT_GRAIN_STREAM) { g->kind = KIT_GRAIN_NONE; g->gen++; gr_factory(t, gr_own[t]); }   /* its own sample again */
    kit__unlock(lock);
    return 1;
}
int kit_track_grain_factory(int t, int i)
{
    uint32_t frames, lock;
    uint16_t rate;
    if (t < 0 || t >= KIT_NTRACKS || !kit__grain_factory(i, &frames, &rate)) return 0;
    kit__grain_unslice(t);
    lock = kit__lock();
    gr_factory(t, i);
    kit__unlock(lock);
    return 1;
}
int kit_track_grain_source(int t)
{
    if (t < 0 || t >= KIT_NTRACKS) return -1;
    return gr_src[t].kind == KIT_GRAIN_STREAM ? KIT_GRAIN_SLICE : gr_src[t].kind == KIT_GRAIN_EFB ? gr_src[t].factory : -1;
}
__attribute__((weak)) kit_ima_t kit__grain_checkpoint(const kit_grain_src_t *s, uint32_t c)   /* (synth.c's) */
{
    kit_ima_t st = { 0, 0 };
    (void)s; (void)c;
    return st;
}
__attribute__((weak)) void kit__grain_unslice(int t) { (void)t; }   /* (synth.c's) */

static const int16_t GRAIN_IMA_STEP[89] = {     /* IMA ADPCM's steps (smp.c's; here for the engines' own unit tests) */
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
    1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
    7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
static const uint8_t GRAIN_IMA_IDX[8] = { 255, 255, 255, 255, 2, 4, 6, 8 };   /* -1 as 255 */
static int16_t grain_dec(kit_ima_t *s, int nib)    /* kit__ima_decode, inline: the grains' inner loop */
{
    int step = GRAIN_IMA_STEP[s->idx], d = step >> 3, p = s->pred, ix;
    if (nib & 4) d += step;
    if (nib & 2) d += step >> 1;
    if (nib & 1) d += step >> 2;
    p += (nib & 8) ? -d : d;
    p = p > 32767 ? 32767 : p < -32768 ? -32768 : p;
    ix = s->idx + (int8_t)GRAIN_IMA_IDX[nib & 7];
    s->idx = (uint8_t)(ix < 0 ? 0 : ix > 88 ? 88 : ix);
    s->pred = (int16_t)p;
    return (int16_t)p;
}

/* the next sample of the source from (g->at, g->st); past the end the last sample again */
static int16_t grain_next(grain_t *g, const kit_grain_src_t *src)
{
    uint32_t i = g->at;
    if (i >= src->len) return g->s1;
    g->at = i + 1u;
    if (src->kind == KIT_GRAIN_EFB) {
        const uint8_t *b = src->data + (i >> 8) * 132u;
        if (!(i & 255u)) { g->st.pred = (int16_t)(b[0] | b[1] << 8); g->st.idx = (uint8_t)(b[2] > 88 ? 88 : b[2]); }
        return grain_dec(&g->st, (b[4 + ((i & 255u) >> 1)] >> ((i & 1u) * 4u)) & 15);
    }
    i += src->start;
    return grain_dec(&g->st, (src->data[i >> 1] >> ((i & 1u) * 4u)) & 15);
}

/* the decoder at sample `pos` of the source: from the block's (EFB) or the checkpoint's state, forwards */
static void grain_seek(grain_t *g, const kit_grain_src_t *src, uint32_t pos)
{
    uint32_t from;
    if (src->kind == KIT_GRAIN_EFB) {
        from = pos & ~255u;
        g->at = from;                               /* grain_next takes the block's state at its first sample */
    } else {
        uint32_t c = pos / GRAIN_CP;
        from = c * GRAIN_CP;
        g->st = kit__grain_checkpoint(src, c);
        g->at = from;
    }
    while (g->at < pos) grain_next(g, src);
    g->s0 = grain_next(g, src);
    g->s1 = grain_next(g, src);
    g->frac = 0;
}

static uint32_t grain_rand(voice_t *v)
{
    uint32_t r = (uint32_t)v->s[2] * 1664525u + 1013904223u;
    v->s[2] = (int32_t)r;
    return r >> 8;                                  /* 24 bits */
}

/* source samples an output sample at the voice's pitch: (rate / FS) x inc / inc(C4), in Q16; a factory sound moved by its
 * tune, so its strongest pitch class lands on the key (D-300) */
static uint32_t grain_step(const kit_grain_src_t *src, const vmod_t *m)
{
    int tune = src->kind == KIT_GRAIN_EFB && src->factory >= 0 ? GRAIN_FACTORY[src->factory].tune * 16 : 0;   /* its key to C */
    uint32_t inc = pitch_inc((uint32_t)clamp(m->pitch16 + tune, 0, GRAIN_TOP_NOTE16)) >> 12, c4 = pitch_inc(60 * 16) >> 12;
    uint32_t k = ((uint32_t)src->rate << 16) / FS;  /* <= 65536 */
    return inc * k / c4;                            /* inc <= 49.8k (C7), k <= 32768 at 22.05 kHz: inside 32 bits */
}

static void grain_spawn(track_t *t, voice_t *v, const kit_grain_src_t *src, const vmod_t *m, uint32_t len)
{
    int pt = (int)(t - trk), vi = (int)(v - t->v), i, mine = 0, freei = -1;
    grain_t *g;
    int32_t pct, span, scat = t->p[P_E5], det = t->p[P_E6];
    uint32_t step, r;
    for (i = 0; i < GRAIN_POOL; i++) {
        g = &grain_pool[i];
        if (g->live && g->part == pt && g->voice == vi && g->age == v->age) mine++;
        else if (!g->live && freei < 0) freei = i;
    }
    if (mine >= GRAIN_PER_VOICE || freei < 0) return;
    g = &grain_pool[freei];
    step = grain_step(src, m);
    r = grain_rand(v);
    if (det) step = (uint32_t)((int32_t)step + (int32_t)step * ((int32_t)(r % (2u * (uint32_t)det + 1u)) - det) / 1731);   /* a cent: 1/1731 */
    r = grain_rand(v);
    g->up = (uint8_t)((r % 100u) < (uint32_t)t->p[P_E7]);
    if (g->up) step <<= 1;
    /* POSITION + SCAN x the time held + SCATTER, in tenths of a percent, then the span the grain fits in */
    pct = t->p[P_E0] * 10 + t->p[P_E4] * (v->s[1] / (int32_t)(FS / 10u));   /* SCAN: % a second x tenths of a second */
    r = grain_rand(v);
    if (scat) pct += (int32_t)(r % (uint32_t)(20 * scat + 1)) - 10 * scat;
    pct = clamp(pct, 0, 1000);
    span = (int32_t)src->len - 2 - (int32_t)((len >> 4) * (step >> 4) >> 8);
    if (span < 0) span = 0;
    g->part = (uint8_t)pt; g->voice = (uint8_t)vi; g->age = v->age; g->gen = src->gen;
    g->len = (uint16_t)len; g->n = 0;
    g->rise = (uint16_t)(len * (uint32_t)(500 - 450 * t->p[P_E3] / 100) / 1000u);
    if (g->rise < 1) g->rise = 1;
    g->wph = 0; g->winc = 0x80000000u / g->rise;
    g->step = step;
    g->gain = (int16_t)(g->up ? 20000 : 26000);
    grain_seek(g, src, (uint32_t)span * (uint32_t)pct / 1000u);
    g->live = 1;
}

static void grain_note_on(track_t *t, voice_t *v)
{
    (void)t;
    v->s[0] = 0;                                    /* the first grain at once */
    v->s[1] = 0;
    v->s[2] = (int32_t)(v->age * 2654435761u + v->note);
}

static void grain_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const kit_grain_src_t *src = kit__grain_src((int)(t - trk));
    int pt = (int)(t - trk), vi = (int)(v - t->v), live = 0;
    uint32_t active = 0, j, k;
    int32_t acc[CTL];
    if (!src || !src->kind) return;                 /* no source: silent (R-826) */
    if ((v->s[0] -= (int32_t)n) <= 0) {             /* a grain at the block's start */
        uint32_t len = (uint32_t)t->p[P_E1] * 2u * (FS / 100u) / 10u;   /* SIZE: 2 ms a step */
        uint32_t hop = FS / (uint32_t)clamp(t->p[P_E2], 2, 50);
        if (hop < len / GRAIN_PER_VOICE) hop = len / GRAIN_PER_VOICE;
        grain_spawn(t, v, src, m, len);
        v->s[0] += (int32_t)hop;
    }
    if (v->s[1] < (int32_t)(FS * 600u)) v->s[1] += (int32_t)n;   /* SCAN's clock (held 10 min: it stops counting) */
    /* Keep the pool order and count stale sources for overlap gain as before. */
    _Static_assert(GRAIN_POOL <= 32, "grain slot mask");
    for (k = 0; k < GRAIN_POOL; k++) {
        grain_t *g = &grain_pool[k];
        if (g->live && g->part == pt && g->voice == vi && g->age == v->age) {
            active |= 1u << k;
            live++;
        }
    }
    if (!active) return;
    for (j = 0; j < n; j++) acc[j] = 0;
    /* overlap gain: 1, 0.71, 0.58, 0.5 (1 / sqrt of how many sound) */
    {
        static const int16_t OVL[GRAIN_PER_VOICE + 1] = { 32767, 32767, 23170, 18919, 16384 };
        int32_t og = OVL[live > GRAIN_PER_VOICE ? GRAIN_PER_VOICE : live];
        while (active) {
            grain_t *g = &grain_pool[__builtin_ctz(active)];
            int32_t gg;
            active &= active - 1u;
            if (g->gen != src->gen) { g->live = 0; continue; }   /* its source changed: it stops */
            gg = (g->gain * og) >> 15;
            /* grain_next updates the decoder and reads s1 at EOF, but never uses
             * the window or fractional phase. Keep those counters local across calls. */
            uint32_t pos = g->n, rise = g->rise, len = g->len;
            uint32_t phase = g->wph, delta = g->winc, frac = g->frac, step = g->step;
            for (j = 0; j < n; j++) {
                int32_t y, w;
                if (pos >= len) { g->live = 0; break; }
                if (pos == rise) { phase = 0; delta = 0x80000000u / (len > rise ? len - rise : 1u); }
                w = osc_sine(phase + 0x40000000u);
                w = (32768 + (pos < rise ? -w : w)) >> 1;
                phase += delta;
                y = g->s0 + (((g->s1 - g->s0) * (int32_t)(frac >> 1)) >> 15);
                acc[j] += (((y * w) >> 15) * gg) >> 15;
                frac += step;
                while (frac >= 65536u) { frac -= 65536u; g->s0 = g->s1; g->s1 = grain_next(g, src); }
                pos++;
                if (j == 0) g->env = (uint8_t)(w >> 7);
            }
            g->n = (uint16_t)pos;
            g->wph = phase;
            g->winc = delta;
            g->frac = frac;
        }
    }
    /* +4 dB (x 203/128): the grains at the level of the other pads (Felt Clouds' RMS against Dark Pad's, D-300) */
    for (j = 0; j < n; j++) out[j] += voice_amp((acc[j] * 203) >> 7, m, j);
}

/* the part's block: grains of voices that ended (or of another engine's part) are let go */
static void grain_block(track_t *t)
{
    int pt = (int)(t - trk), k;
    for (k = 0; k < GRAIN_POOL; k++) {
        grain_t *g = &grain_pool[k];
        if (g->live && g->part == pt && (!t->v[g->voice].active || t->v[g->voice].age != g->age)) g->live = 0;
    }
}

/* {POSITION, SIZE (2 ms), DENSITY, SHAPE, SCAN, SCATTER, DETUNE, SHIMMER}; each sound's factory sample: GRAIN_PRESET_SRC */
#endif
static const preset_t GRAIN_PRESETS[] = {
    {"PIANO CLOUDS", {19, 62, 25, 0, 8, 8, 0, 0}, {40, 90, 110, 80}, 0, 0, FX(0, 0, 10, 40), PAT(0)},
    {"CHOIR HYMN", {47, 62, 28, 0, 3, 5, 0, 15}, {50, 90, 115, 85}, 0, 0, FX(0, 0, 10, 50), PAT(0)},
};
static const int8_t GRAIN_PRESET_SRC[] = { 0, 0 };   /* GRAIN_FACTORY index: both play SOFT CHORDS (D-424; Init Grain keeps the track's own) */
static const preset_t grain_init_preset = {"Init Grain", {25, 40, 13, 0, 0, 0, 0, 0}, {0, 64, 127, 40}, 0, 0, FX(0, 0, 0, 0)};

#if !GRAIN_OFF_PP
static const engine_t ENG_GRAIN = {
    .name = "GRAIN",
    .page_title = {"GRAIN", "MOTION"},
    .edit = {
        {"POSITION", F_INT, 0, 100, 25, 0, "%"},
        {"SIZE", F_INT, 8, 90, 40, 0, "*2 ms"},
        {"DENSITY", F_INT, 2, 50, 13, 0, "/s"},
        {"SHAPE", F_INT, 0, 100, 0, 0, "%"},
        {"SCAN", F_INT, -35, 35, 0, 0, "%/s"},
        {"SCATTER", F_INT, 0, 35, 0, 0, "%"},
        {"DETUNE", F_INT, 0, 20, 0, 0, "ct"},
        {"SHIMMER", F_INT, 0, 100, 0, 0, "%"},
    },
    .presets = GRAIN_PRESETS,
    .npresets = NELEM(GRAIN_PRESETS),
    .note_on = grain_note_on,
    .render = grain_render,
    .knob = {P_E0, P_E1, P_E2, P_REL},
    .poly = GRAIN_POLY,
    .sampled = 1,
    .block = grain_block,
};

/* the grains of track pt sounding now, for the GRAIN and MOTION pages: where each reads (per mille of the source), how
 * loud its envelope is (0..255), and whether it is an octave up */
int kit_track_grain_heads(int pt, kit_grain_head_t *h, int max)
{
    const kit_grain_src_t *src;
    int k, c = 0;
    if (!okp(pt) || !h || part[pt].cur != &ENG_GRAIN || !(src = kit__grain_src(pt)) || !src->kind || !src->len) return 0;
    for (k = 0; k < GRAIN_POOL && c < max; k++) {
        const grain_t *g = &grain_pool[k];
        if (!g->live || g->part != pt) continue;
        h[c].pos = (uint16_t)((g->at > src->len ? src->len : g->at) / (src->len / 1000u + 1u));
        h[c].env = g->env;
        h[c].up = g->up;
        c++;
    }
    return c;
}

/* the factory samples (grain_src.h) */
int kit_grain_factory_count(void) { return GRAIN_NFACTORY; }
const char *kit_grain_factory_name(int i) { return i >= 0 && i < GRAIN_NFACTORY ? GRAIN_FACTORY[i].name : 0; }

/* the sample's outline: the loudest of each of cols columns, 0..255 (the main loop: it decodes the whole sample) */
int kit_track_grain_peaks(int pt, uint8_t *peaks, int cols)
{
    const kit_grain_src_t *src = kit__grain_src(pt);
    grain_t g;
    uint32_t i, c = 0, end, top = 0;
    if (!src || !src->kind || !src->len || !peaks || cols <= 0) return 0;
    grain_seek(&g, src, 0);
    end = src->len / (uint32_t)cols;
    peaks[0] = 0;
    for (i = 0; i < src->len; i++) {
        int32_t y = i < 2 ? (i ? g.s1 : g.s0) : grain_next(&g, src);
        uint32_t a = (uint32_t)(y < 0 ? -y : y);
        if (i >= end && c + 1u < (uint32_t)cols) { peaks[c] = (uint8_t)(top > 32767u ? 255u : top >> 7); top = 0; c++; end = src->len * (c + 1u) / (uint32_t)cols; }
        if (a > top) top = a;
    }
    peaks[c] = (uint8_t)(top > 32767u ? 255u : top >> 7);
    while (++c < (uint32_t)cols) peaks[c] = 0;
    return (int)(src->len * 10u / (src->rate / 100u)) > 0 ? (int)(src->len * 10u / (src->rate / 100u)) : 1;   /* ms */
}
#else                                           /* no Grain (Learn): no engine, no samples in the image */
int kit_track_grain_heads(int pt, kit_grain_head_t *h, int max) { (void)pt; (void)h; (void)max; return 0; }
int kit_grain_factory_count(void) { return 0; }
const char *kit_grain_factory_name(int i) { (void)i; return 0; }
int kit_track_grain_peaks(int pt, uint8_t *peaks, int cols) { (void)pt; (void)peaks; (void)cols; return 0; }
int kit_track_grain_factory(int t, int i) { (void)t; (void)i; return 0; }
int kit_track_grain_source(int t) { (void)t; return -1; }
void kit__grain_preset(int t, int factory) { (void)t; (void)factory; }
#endif
