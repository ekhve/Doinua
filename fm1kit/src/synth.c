/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit sound: four tracks (D-029), each with its own sound: the kit's Basic tones (up to four sine partials a
 * voice), a Felucca-Engines part (engines.c) or the kit's drum kit. One allocator keeps all tracks within
 * KIT_NVOICES voices: a new note takes a chord voice first (a releasing one, then the oldest), else one of its own
 * track; a chord never takes the bass's, the melody's or the drums'. Master volume with a hard ceiling. Integer
 * only; portable. The backend calls kit__synth_render from its audio interrupt; the note functions run in the main
 * loop and take the backend's lock around voice changes. factory/unit/test_synth_tracks.c checks the allocator. */
#include "kit_internal.h"
#define KIT_SINE_HERE                /* the one KIT_SINE in the image (D-202) */
#include "kit_tables.h"         /* generated: KIT_SINE, KIT_NOTE_INC */

#define ONE (1 << 30)           /* envelope full scale */
#define BLOCKS_PER_S (KIT_FS / KIT_BLOCK)

typedef struct {
    const char *name;
    int16_t partial[4];         /* amplitude of harmonics 1, 2, 3, 4 (Q15, sum <= 32767) */
    uint16_t attack_ms;
    uint16_t decay_mul;         /* per block, Q16: towards sustain */
    int32_t sustain;            /* Q30 */
    uint16_t release_mul;       /* per block, Q16 */
} inst_t;

/* decay_mul = 65536 * exp(-1 / (T * 1378)) for a time constant T seconds */
static const inst_t INSTS[KIT_NINSTS] = {
    { "Sine",      { 30000, 0, 0, 0 },          5, 65535, ONE,     64944 },   /* release T 80 ms */
    { "Piano",     { 20000, 7000, 3000, 1500 }, 2, 65496, 0,       64357 },   /* decay 1.2 s, release 40 ms */
    { "Organ",     { 16000, 9000, 0, 5000 },    8, 65535, ONE,     64357 },
    { "Music box", { 22000, 0, 0, 8000 },       1, 65400, 0,       64944 },   /* decay 0.35 s */
};

typedef struct {
    uint8_t note, active, gate, stage;    /* stage 1 attack, 2 decay/sustain, 3 release */
    uint8_t vel, track, inst, drum;       /* drum: 0 a tone, 1 kick, 2 snare, 3 hat */
    uint32_t inc, ph;
    int32_t env;
    uint32_t age, noise;
    int32_t prev;
    int32_t curq, gstep;                  /* API 27: the pitch now (1/4096 semitones) while it glides to note << 12, a step a block */
} voice_t;

static voice_t vs[KIT_NVOICES];         /* the Basic and drum voices of every track */
static volatile int volume = 80, vol_limit = 100;
static uint32_t ages;
static int32_t attack_step[KIT_NINSTS];
static volatile int tr_engine[KIT_NTRACKS] = { [0 ... KIT_TRACK_MELODY] = KIT_ENGINE_BASIC, [KIT_TRACK_DRUMS] = KIT_ENGINE_DRUMS, [KIT_TRACK_5 ... KIT_NTRACKS - 1] = KIT_ENGINE_BASIC };
static volatile int tr_preset[KIT_NTRACKS] = { [0 ... KIT_TRACK_MELODY] = KIT_INST_PIANO, [KIT_TRACK_5 ... KIT_NTRACKS - 1] = KIT_INST_PIANO };
static uint8_t tr_inst[KIT_NTRACKS] = { [0 ... KIT_TRACK_MELODY] = KIT_INST_PIANO, [KIT_TRACK_5 ... KIT_NTRACKS - 1] = KIT_INST_PIANO };

/* the drum kits: drums.c (API 23, D-053); each drums track's pads: which kit's sound, tuned, its decay (x/64) */
static struct { int8_t kit, src, tune, fine; uint8_t decay; } tr_pad[KIT_NTRACKS][KIT_DRUM_PADS];   /* fine: API 56 */
static struct { uint8_t vel, group, reverb, ps, cs, ds; uint16_t gain, att, hold, dec; } tr_shape[KIT_NTRACKS][KIT_DRUM_PADS];   /* API 45, 47 */
/* the kit's effects (API 47, D-129): each drums track's PUNCH and COLOR, their inputs, their state */
static kit_drum_fx_t dfx[KIT_NTRACKS];
static struct { const uint8_t *data; uint32_t start, len; kit_ima_t st; uint16_t gain, roff, rn; uint8_t rev; } tr_smp[KIT_NTRACKS][KIT_DRUM_PADS];   /* API 49; gain, rev: API 51 */
static int32_t dfx_pin[KIT_NTRACKS][KIT_BLOCK], dfx_cin[KIT_NTRACKS][KIT_BLOCK];
static struct { int32_t env, gain, tlp, llp; } dfs[KIT_NTRACKS];

/* a track's FX (API 23, D-055): its Basic and drum voices go through it (the drum lab's Punch, MPC, Lofi, Tape) */
static volatile uint8_t tr_fx[KIT_NTRACKS];
static uint8_t tr_env_pad[KIT_NTRACKS];        /* API 52: each drums track's ENV pad, and the note it sounds (cents) */
static int16_t tr_env_root[KIT_NTRACKS] = { [0 ... KIT_NTRACKS - 1] = 6000 };
static int32_t fxbuf[KIT_NTRACKS][KIT_BLOCK] KIT_LOWRAM;   /* D-478: in the SRAM below RAM (cleared before each use) */
static struct { int32_t env, gain, lp, hp; uint32_t crackle; uint16_t tail; } fxs[KIT_NTRACKS];
static int16_t SOFT[257];                       /* tanh-like soft clip over -2..2 (Q15 in, Q15 out), made at init */
void kit_track_fx(int t, int fx) { if (t >= 0 && t < KIT_NTRACKS) tr_fx[t] = (uint8_t)(fx < 0 || fx >= KIT_NFX ? 0 : fx); }
int kit_track_fx_of(int t) { return t >= 0 && t < KIT_NTRACKS ? tr_fx[t] : 0; }
static volatile uint8_t tr_level[KIT_NTRACKS] = { [0 ... KIT_NTRACKS - 1] = 10 };   /* API 26: each track's fader, 0..10 */
void kit_track_level(int t, int level)
{
    if (t < 0 || t >= KIT_NTRACKS) return;
    tr_level[t] = (uint8_t)(level < 0 ? 0 : level > 10 ? 10 : level);
    if (!tr_level[t]) kit_track_notes_off(t);
}
int kit_track_level_of(int t) { return t >= 0 && t < KIT_NTRACKS ? tr_level[t] : 0; }
static int tr_pads_init;


void kit__synth_init(void)
{
    int i;
    for (i = 0; i <= 256; i++) {                /* x in -2..2 (Q10 here): x (27 + x^2) / (27 + 9 x^2), tanh near enough */
        int32_t x = (i - 128) * 16, x2 = x * x >> 10;
        int32_t y = x * (27648 + x2) / (27648 + 9 * x2);   /* (within 32 bits: |x| <= 2048) */
        SOFT[i] = (int16_t)(y * 32 > 32767 ? 32767 : y * 32 < -32767 ? -32767 : y * 32);
    }
    for (i = 0; i < KIT_NINSTS; i++) {
        int32_t blocks = (int32_t)INSTS[i].attack_ms * BLOCKS_PER_S / 1000;
        attack_step[i] = ONE / (blocks > 0 ? blocks : 1);
    }
}

static int okt(int t) { return t >= 0 && t < KIT_NTRACKS; }
static inline __attribute__((always_inline)) int32_t sine(uint32_t ph);
#include "drums.c"

static void pads_init(void)
{
    int t, p;
    for (t = 0; t < KIT_NTRACKS; t++)
        for (p = 0; p < KIT_DRUM_PADS; p++) {
            tr_pad[t][p].kit = -1; tr_pad[t][p].src = (int8_t)p; tr_pad[t][p].tune = 0; tr_pad[t][p].fine = 0; tr_pad[t][p].decay = 64;
            tr_shape[t][p].gain = 16384; tr_shape[t][p].vel = 100; tr_shape[t][p].att = 0; tr_shape[t][p].hold = KIT_DRUM_HOLD_FULL;
            tr_shape[t][p].dec = 80; tr_shape[t][p].group = (uint8_t)(drum_is_hat(p) ? 1 : 0); tr_shape[t][p].reverb = 0;
            tr_shape[t][p].ps = 100; tr_shape[t][p].cs = 100; tr_shape[t][p].ds = 0;
        }
    tr_pads_init = 1;
}
void kit_drum_pad_shape(int t, int pad, int level, int vel, int attack_ms, int hold_ms, int decay_ms, int group, int reverb)
{
    if (!okt(t) || pad < 0 || pad >= KIT_DRUM_PADS) return;
    if (!tr_pads_init) pads_init();
    tr_shape[t][pad].gain = (uint16_t)((level < 0 ? 0 : level > 100 ? 100 : level) * 1024 / 5);   /* API 76, D-267: 0..100, 80 is 16384 (unity) as level 8 was */
    tr_shape[t][pad].vel = (uint8_t)(vel < 0 ? 0 : vel > 100 ? 100 : vel);   /* API 101 (D-374): 0..100 */
    tr_shape[t][pad].att = (uint16_t)(attack_ms < 0 ? 0 : attack_ms > 2000 ? 2000 : attack_ms);
    tr_shape[t][pad].hold = (uint16_t)(hold_ms == KIT_DRUM_HOLD_FULL || hold_ms == KIT_DRUM_HOLD_KEY || hold_ms == KIT_DRUM_HOLD_END ? hold_ms : hold_ms < 0 ? 0 : hold_ms > 5000 ? 5000 : hold_ms);
    tr_shape[t][pad].dec = (uint16_t)(decay_ms < 1 ? 1 : decay_ms > 5000 ? 5000 : decay_ms);
    tr_shape[t][pad].group = (uint8_t)(group < 0 ? 0 : group > 4 ? 4 : group);
    tr_shape[t][pad].reverb = (uint8_t)(reverb < 0 ? 0 : reverb > 127 ? 127 : reverb);
}
void kit_drum_pad_sends(int t, int pad, int punch, int color, int delay)
{
    if (!okt(t) || pad < 0 || pad >= KIT_DRUM_PADS) return;
    if (!tr_pads_init) pads_init();
    tr_shape[t][pad].ps = (uint8_t)(punch < 0 ? 0 : punch > 100 ? 100 : punch);   /* API 101 (D-374): 0..100 */
    tr_shape[t][pad].cs = (uint8_t)(color < 0 ? 0 : color > 100 ? 100 : color);
    tr_shape[t][pad].ds = (uint8_t)(delay < 0 ? 0 : delay > 100 ? 100 : delay);
}
static uint8_t c10(int v) { return (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v); }   /* API 101 (D-374): amounts 0..100 */
void kit_drum_fx(int t, const kit_drum_fx_t *f)
{
    if (!okt(t) || !f) return;
    dfx[t].comp = c10(f->comp); dfx[t].speed = (uint8_t)(f->speed > 2 ? 2 : f->speed); dfx[t].clip = c10(f->clip);
    dfx[t].shape = (uint8_t)(f->shape ? 1 : 0);
    dfx[t].tape = c10(f->tape); dfx[t].lofi = c10(f->lofi); dfx[t].drive = c10(f->drive); dfx[t].crush = c10(f->crush);
}
void kit_drum_fx_of(int t, kit_drum_fx_t *f) { if (okt(t) && f) *f = dfx[t]; }
static void rv_rebuild(void);
static uint8_t rv_want;                         /* API 113: a slice that may play either way changed: its table is due */
#ifndef FM1_ENGINE_OFF_MASK
#define FM1_ENGINE_OFF_MASK 0u
#endif
#if !(FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_GRAIN))   /* Learn leaves Grain out (D-251, D-300) */
#define KIT_GRAIN_ON 1
static struct { const uint8_t *data; uint32_t start, len; kit_ima_t st; uint8_t on; } gr_slice[KIT_NTRACKS];   /* a track's Grain slice (D-300) */
#endif
#ifndef FM1_FEAT_SCRATCH
#define FM1_FEAT_SCRATCH 0
#endif
#ifndef FM1_FEAT_VOCODER
#define FM1_FEAT_VOCODER 0
#endif
#if FM1_FEAT_SCRATCH
static struct { const uint8_t *data; uint32_t start, len; kit_ima_t st; } sc_slice;   /* SCRATCH's MY KIT slice (D-321) */
static void sc__slice_ready(uint16_t roff);
#endif
#if FM1_FEAT_VOCODER || FM1_FEAT_SCRATCH
#define KIT_SFX_MEM 1
static union { struct { int16_t in[256], re[256], im[256]; } voc; int16_t scr[2][256]; } sfx_mem;   /* VOCODER's or SCRATCH's */
#endif
/* Plans are prepared outside the audio lock. A slot owns its checkpoints
 * until its pad changes. Retire only that pad's readers before reuse. */
enum { LP_PLANS = 8, LP_SEEK = 80 };
#ifdef KIT_GRAIN_ON
static kit_ima_t lp_seek[LP_SEEK];
#else
static kit_ima_t lp_seek[LP_SEEK] KIT_BIG;
#endif
static struct {
    kit__loop_plan_t plan;
    kit_sample_loop_t cfg;
    int key;
} lp_pad[LP_PLANS];
static uint8_t lp_owner[LP_PAIRS];

static int lp_index(int t, int p)
{
    for (int i = 0; i < LP_PLANS; i++)
        if (lp_pad[i].key == 1 + t * KIT_DRUM_PADS + p) return i;
    return -1;
}
static void lp_clear(int k)
{
    if (k < 0) return;
    uint32_t lock = kit__lock();
    lp_pad[k].key = 0;
    for (int i = 0; i < KIT_NVOICES; i++)
        if (lp_pair[i] && lp_owner[lp_pair[i]-1] == k) {
            if (vs[i].drum) vs[i].active = 0;
            dv[i].adp = 0;
            lp_pair[i] = 0;
        }
    kit__unlock(lock);
}
static void lp_start(int i, int t, int p)
{
    lp_pair[i] = 0;
    if (!dv[i].okey || dv[i].pinc > (8u << 16) || !tr_smp[t][p].len || tr_smp[t][p].rev & 1 || dv[i].rvi >= 0) return;
    int k = lp_index(t,p);
    if (k < 0) return;
    unsigned busy = 0;
    for (int j = 0; j < KIT_NVOICES; j++)
        if (vs[j].active && vs[j].drum) busy |= 1u << lp_pair[j];
    for (int b = 0; b < LP_PAIRS; b++) {
        if (busy & (2u << b)) continue;
        if (!kit__loop_start(&lp_voice[b][0], &lp_pad[k].plan)) return;
        kit__loop_start(&lp_voice[b][1], &lp_pad[k].plan);
        lp_owner[b] = k;
        lp_pair[i] = b+1;
        break;
    }
}

int kit_drum_pad_loop_mode(int t, int p)
{
    if (!okt(t) || p < 0 || p >= KIT_DRUM_PADS) return 0;
    int k = lp_index(t,p);
    return k < 0 ? KIT_LOOP_OFF : 1 + lp_pad[k].plan.loop.mode;
}

int kit_drum_pad_loop(int t, int p, int slot, kit_sample_loop_t *cfg)
{
    if (!okt(t) || p < 0 || p >= KIT_DRUM_PADS || !cfg) return 0;
    int k = lp_index(t,p);
    int base = tr_smp[t][p].start, len = tr_smp[t][p].len;
    if (len && tr_smp[t][p].data != kit_smp_data(slot)) return 0;
    if (k >= 0 && cfg->mode == lp_pad[k].cfg.mode &&
        (cfg->mode == KIT_LOOP_AUTO || (cfg->start == lp_pad[k].cfg.start &&
         cfg->end == lp_pad[k].cfg.end && cfg->fade == lp_pad[k].cfg.fade))) {
        *cfg = lp_pad[k].cfg;
        return 1 + lp_pad[k].plan.loop.mode;
    }
    lp_clear(k);
    if (!cfg->mode || cfg->mode > KIT_LOOP_PING || len < 100) return 0;
    for (k = 0; k < LP_PLANS && lp_pad[k].key; k++) {}
    if (k == LP_PLANS) return 0;
    kit_ima_t *st = &tr_smp[t][p].st;
    kit__loop_t loop;
    if (cfg->mode == KIT_LOOP_AUTO) {
        if (!kit__smp_loop_find(slot, base, base+len, st, &loop)) return 0;
        cfg->start = (loop.first-base)*100/len;
        cfg->end = ((loop.end-base)*100+len-1)/len;
        cfg->fade = loop.fade * 1000 / KIT_SMP_RATE;
    } else {
        if (cfg->start >= cfg->end || cfg->end > 100) return 0;
        loop = (kit__loop_t){base + len*cfg->start/100, base + len*cfg->end/100,
                             cfg->fade * KIT_SMP_RATE / 1000, cfg->mode-1};
        if (loop.mode == KIT__LOOP_PING_PONG) loop.fade = 0;
        if (loop.fade > (loop.end-loop.first)/2) {
            loop.fade = (loop.end-loop.first)/2;
            cfg->fade = loop.fade * 1000 / KIT_SMP_RATE;
        }
    }
    int at = 0;
    if (loop.mode == KIT__LOOP_PING_PONG) {
        int n = (loop.end-loop.first+KIT__PING_BLOCK-1)/KIT__PING_BLOCK;
        for (int j = 0; j < LP_PLANS; j++) {
            const kit__loop_plan_t *a = &lp_pad[j].plan;
            if (!lp_pad[j].key || !a->count) continue;
            int pos = a->seek - lp_seek;
            if (at < pos+a->count && at+n > pos) { at = pos+a->count; j = -1; }
        }
        if (at+n > LP_SEEK) {
            if (cfg->mode != KIT_LOOP_AUTO) return 0;
            loop.mode = KIT__LOOP_FORWARD;
            loop.fade = (loop.end-loop.first)/4;
            if (loop.fade > 882) loop.fade = 882;
            cfg->fade = loop.fade * 1000 / KIT_SMP_RATE;
        }
    }
    if (!kit__loop_prepare(&lp_pad[k].plan, slot, base, base+len, st, &loop, lp_seek+at, LP_SEEK-at)) return 0;
    lp_pad[k].cfg = *cfg;
    uint32_t lock = kit__lock();
    lp_pad[k].key = 1 + t * KIT_DRUM_PADS + p;
    kit__unlock(lock);
    return 1 + loop.mode;
}

void kit_drum_pad_sample(int t, int pad, int slot, int start, int len, const kit_ima_t *st)
{
    const uint8_t *d = kit_smp_data(slot);
    if (!okt(t) || pad < 0 || pad >= KIT_DRUM_PADS) return;
    if (!d || len <= 1 || start < 0 || start + len > kit_smp_bytes(slot) * 2 || !st) { lp_clear(lp_index(t,pad)); tr_smp[t][pad].len = 0; return; }
    if (tr_smp[t][pad].data == d && tr_smp[t][pad].start == (uint32_t)start && tr_smp[t][pad].len == (uint32_t)len
        && tr_smp[t][pad].st.pred == st->pred && tr_smp[t][pad].st.idx == st->idx) return;   /* as it was: playing voices go on */
    lp_clear(lp_index(t,pad));
    tr_smp[t][pad].data = d;
    tr_smp[t][pad].start = (uint32_t)start;
    tr_smp[t][pad].len = (uint32_t)len;
    tr_smp[t][pad].st = *st;
    if (tr_smp[t][pad].rev & 1) rv_rebuild(); else if (tr_smp[t][pad].rev) rv_want = 1;
}
static uint32_t rv_pads(uint32_t at, int back)  /* REVERSE's tables (D-135): the decoder's state every RV_BLK samples */
{
    int t, p;
    uint32_t i, n;
    for (t = 0; t < KIT_NTRACKS; t++)
        for (p = 0; p < KIT_DRUM_PADS; p++) {
            kit_ima_t st;
            if ((tr_smp[t][p].rev & 1) != back) continue;
            tr_smp[t][p].rn = 0;
            if (!tr_smp[t][p].rev || !tr_smp[t][p].len) continue;
            n = (tr_smp[t][p].len + RV_BLK - 1u) / RV_BLK;
            if (at + n > RV_POOL) continue;     /* no room: it plays forwards */
            st = tr_smp[t][p].st;
            for (i = 0; i < tr_smp[t][p].len; i++) {
                uint32_t a = tr_smp[t][p].start + i;
                if (i % RV_BLK == 0) {
                    rv_pred[at + i / RV_BLK] = st.pred;
                    rv_idx[at + i / RV_BLK] = st.idx;
                }
                kit__ima_decode(&st, (tr_smp[t][p].data[a >> 1] >> ((a & 1u) * 4u)) & 15);
            }
            tr_smp[t][p].roff = (uint16_t)at;
            tr_smp[t][p].rn = (uint16_t)n;
            at += n;
        }
    return at;
}
static void rv_rebuild(void)
{
    int t;
    uint32_t at, i, n;
    rv_gen++; rv_want = 0;
    at = rv_pads(0, 1);
#ifdef KIT_GRAIN_ON
    for (t = 0; t < KIT_NTRACKS; t++) {         /* the Grain engine's slices (D-300): a state every GRAIN_CP samples */
        kit_ima_t st;
        if (!gr_slice[t].len) continue;
        n = (gr_slice[t].len + GRAIN_CP - 1u) / GRAIN_CP;
        gr_slice[t].on = 0;
        if (at + n > RV_POOL) { kit__grain_stream(t, 0); continue; }   /* no room: silent, as no sample */
        st = gr_slice[t].st;
        for (i = 0; i < gr_slice[t].len; i++) {
            uint32_t a = gr_slice[t].start + i;
            if (i % GRAIN_CP == 0) { rv_pred[at + i / GRAIN_CP] = st.pred; rv_idx[at + i / GRAIN_CP] = st.idx; }
            kit__ima_decode(&st, (gr_slice[t].data[a >> 1] >> ((a & 1u) * 4u)) & 15);
        }
        {
            kit_grain_src_t g = { gr_slice[t].data, gr_slice[t].start, gr_slice[t].len, gr_slice[t].st, KIT_SMP_RATE,
                                  (uint16_t)at, (uint16_t)n, KIT_GRAIN_STREAM, 0, -1 };
            gr_slice[t].on = (uint8_t)kit__grain_stream(t, &g);
        }
        at += n;
    }
#endif
#if FM1_FEAT_SCRATCH
    if (sc_slice.len) {                         /* SCRATCH's record (D-321): a state every GRAIN_CP samples */
        kit_ima_t st = sc_slice.st;
        n = (sc_slice.len + GRAIN_CP - 1u) / GRAIN_CP;
        if (at + n <= RV_POOL) {
            for (i = 0; i < sc_slice.len; i++) {
                uint32_t a = sc_slice.start + i;
                if (i % GRAIN_CP == 0) { rv_pred[at + i / GRAIN_CP] = st.pred; rv_idx[at + i / GRAIN_CP] = st.idx; }
                kit__ima_decode(&st, (sc_slice.data[a >> 1] >> ((a & 1u) * 4u)) & 15);
            }
            sc__slice_ready((uint16_t)at);
            at += n;
        }
    }
#endif
    rv_pads(at, 0);                             /* last, in the room left: those that may play backwards (API 113) */
    rv_gen++;                                   /* a voice started while the tables were made stops too */
}
/* ---- the Grain engine's MY KIT slice, a track's (API 84, D-300) */
#ifdef KIT_GRAIN_ON
kit_ima_t kit__grain_checkpoint(const kit_grain_src_t *s, uint32_t c)
{
    kit_ima_t st = { rv_pred[s->roff + c], rv_idx[s->roff + c] };
    return st;
}
void kit__grain_unslice(int t) { if (okt(t)) gr_slice[t].len = 0, gr_slice[t].on = 0; }
int kit_track_grain_slice(int t, int slot, int start, int len, const kit_ima_t *st)
{
    const uint8_t *d = kit_smp_data(slot);
    if (!okt(t)) return 0;
    if (len <= 0) {                             /* let it go: no sample */
        if (!gr_slice[t].len) return 1;
        gr_slice[t].len = 0; gr_slice[t].on = 0;
        kit__grain_stream(t, 0);
        rv_rebuild();
        return 1;
    }
    if (!d || len <= 1 || start < 0 || start + len > kit_smp_bytes(slot) * 2 || !st) return 0;
    if (gr_slice[t].on && gr_slice[t].data == d && gr_slice[t].start == (uint32_t)start && gr_slice[t].len == (uint32_t)len &&
        gr_slice[t].st.pred == st->pred && gr_slice[t].st.idx == st->idx) return 1;
    kit__grain_stream(t, 0);                    /* silent while its states are made */
    gr_slice[t].data = d; gr_slice[t].start = (uint32_t)start; gr_slice[t].len = (uint32_t)len; gr_slice[t].st = *st;
    rv_rebuild();
    return gr_slice[t].on;
}
#else                                           /* no Grain: no slice */
int kit_track_grain_slice(int t, int slot, int start, int len, const kit_ima_t *st) { (void)t; (void)slot; (void)start; (void)st; return len <= 0; }
#endif
__attribute__((weak)) int kit__grain_stream(int t, const kit_grain_src_t *g) { (void)t; (void)g; return 0; }   /* (engines.c's) */
void kit_drum_env(int t, int pad, int root_cents)
{
    if (!okt(t) || pad < 0 || pad >= KIT_DRUM_PADS) return;
    tr_env_pad[t] = (uint8_t)pad;
    tr_env_root[t] = (int16_t)(root_cents < 0 ? 0 : root_cents > 12700 ? 12700 : root_cents);
}
void kit_drum_pad_trim(int t, int pad, int rev, int gain)
{
    if (!okt(t) || pad < 0 || pad >= KIT_DRUM_PADS) return;
    tr_smp[t][pad].gain = (uint16_t)(gain < 1 ? 1 : gain > 65535 ? 65535 : gain);
    rev &= 3;
    if (rev != tr_smp[t][pad].rev) {
        int now = (rev ^ tr_smp[t][pad].rev) & 1;
        tr_smp[t][pad].rev = (uint8_t)rev;
        if (now) rv_rebuild(); else rv_want = 1;
    }
}
void kit_drum_slices_ready(void) { if (rv_want) rv_rebuild(); }   /* API 113 (D-498) */
void kit_drum_pad_set(int t, int pad, int kit, int src, int tune, int decay)
{
    if (!okt(t) || pad < 0 || pad >= KIT_DRUM_PADS) return;
    if (!tr_pads_init) pads_init();
    tr_pad[t][pad].kit = (int8_t)(kit < -1 || kit >= nkits() ? -1 : kit);
    tr_pad[t][pad].src = (int8_t)(src < 0 || src >= KIT_DRUM_PADS ? pad : src);
    tr_pad[t][pad].tune = (int8_t)(tune < -24 ? -24 : tune > 24 ? 24 : tune);   /* D-265: two octaves */
    tr_pad[t][pad].decay = (uint8_t)(decay < 16 ? 16 : decay > 255 ? 255 : decay);
}
void kit_drum_pad_fine(int t, int pad, int cents)   /* API 56 (D-149) */
{
    if (!okt(t) || pad < 0 || pad >= KIT_DRUM_PADS) return;
    if (!tr_pads_init) pads_init();
    tr_pad[t][pad].fine = (int8_t)(cents < -50 ? -50 : cents > 50 ? 50 : cents);
}
int kit_drum_pad_of(int note)                   /* F3..G5 the 27 pads; General MIDI's drums; else by pitch class */
{
    static const int8_t GM[18] = { 0, 0, 7, 4, 9, 5, 19, 12, 19, 14, 20, 15, 20, 21, 26, 21, 22, 26 };   /* 35..52 */
    static const int8_t PC[12] = { 0, 7, 4, 9, 5, 19, 12, 20, 14, 21, 15, 26 };
    if (note >= KIT_DRUM_BACK && note < KIT_DRUM_BACK + KIT_DRUM_PADS) note -= KIT_DRUM_BACK - KIT_DRUM_LO;   /* API 113 (D-498) */
    if (note >= KIT_DRUM_UP && note < KIT_DRUM_UP + KIT_DRUM_PADS) note += KIT_DRUM_LO - KIT_DRUM_UP;
    if (note >= KIT_DRUM_LO && note < KIT_DRUM_LO + KIT_DRUM_PADS) return note - KIT_DRUM_LO;
    if (note >= 35 && note <= 52) return kit_drum_key_of(GM[note - 35]);   /* GM and PC name sounds; the drum map puts them on keys */
    return kit_drum_key_of(note < 0 ? 0 : PC[note % 12]);
}
static uint8_t tr_vmode[KIT_NTRACKS], tr_slide[KIT_NTRACKS];   /* API 27: each track's voice mode and slide (kit_track_voice) */
static int is_part(int t) { return tr_engine[t] != KIT_ENGINE_BASIC && tr_engine[t] != KIT_ENGINE_DRUMS; }

int kit_engine_count(void) { return 2 + kit__eng_count(); }
/* the kit's engine e as the host's (engines.c): 1..6 its first six, 7 the drums (not the host's), 8.. its others
 * (API 32: FMini is 8), so the numbers songs and apps keep never move */
static int eng_of(int e) { return e >= 1 && e < KIT_ENGINE_DRUMS ? e - 1 : e > KIT_ENGINE_DRUMS ? e - 2 : -1; }
const char *kit_engine_name(int e)
{
    return e == KIT_ENGINE_BASIC ? "Basic" : e == KIT_ENGINE_DRUMS ? "Drums" : kit__eng_name(eng_of(e));
}
int kit_preset_count(int e)
{
    return e == KIT_ENGINE_BASIC ? KIT_NINSTS : e == KIT_ENGINE_DRUMS ? nkits() : kit__eng_npresets(eng_of(e));
}
int kit_init_preset(int e)
{
    return e >= 0 && e < kit_engine_count() && e != KIT_ENGINE_DRUMS ? KIT__INIT_PRESET : -1;
}
KIT_SMALL const char *kit_preset_name(int e, int p)
{
    if (e == KIT_ENGINE_BASIC && p == KIT__INIT_PRESET) return "Init Basic";
    return e == KIT_ENGINE_BASIC ? kit_instrument_name(p) : e == KIT_ENGINE_DRUMS ? kit_drum_kit_name(p)
         : kit__eng_preset_name(eng_of(e), p);
}

static int basic_n(int t)               /* Basic or drum voices sounding on track t (-1: every track) */
{
    int i, n = 0;
    for (i = 0; i < KIT_NVOICES; i++)
        n += vs[i].active && (t < 0 || vs[i].track == t);
    return n;
}
static int voices_count(int t) { return is_part(t) ? kit__eng_nactive(t) : basic_n(t); }
/* D-456: the voices' budget reads each track's count tens of times a note (fits, mix_est, fx_cost, steal_one); while
 * make_room decides (the lock held) it reads them from vc_n, counted once and again after each voice it takes */
static int8_t vc_n[KIT_NTRACKS];
static uint8_t vc_on;
static int voices_on(int t) { return vc_on ? vc_n[t] : voices_count(t); }

int kit__synth_active(void) { return basic_n(-1) || kit__eng_active(); }
int kit__track_voices(int t) { return okt(t) ? voices_on(t) : 0; }
int kit__track_sounding(int t, int note)        /* a Basic or drum voice of track t plays note (or releases it) */
{
    int i;
    for (i = 0; i < KIT_NVOICES; i++)
        if (vs[i].active && vs[i].track == t && vs[i].note == note)
            return 1;
    return 0;
}

int kit_track_engine(int t) { return okt(t) ? tr_engine[t] : -1; }
int kit_track_preset(int t) { return okt(t) ? tr_preset[t] : -1; }
int kit_sound_engine(void) { return tr_engine[0]; }
int kit_sound_preset(void) { return tr_preset[0]; }

/* the sound's effects (API 36, D-093): its preset's sends; an FMini patch sets the bus too (its twelve FX settings,
 * fmini-1's FA_XG: reverb TYPE DECAY TONE, delay TYPE TIME FEEDBACK, chorus TYPE DEPTH RATE, drive TYPE TONE OUTPUT), as
 * fmini-1 does when a patch is loaded. fmini-1's delay TYPEs P-PONG and MULTI play as DIGITAL here (mono), REVERSE and
 * A-SYNC as ANALOG; the reverb is the kit's room, its DECAY the TYPE's size */
static void sound_fx(int t, int shared_fx)
{
    static const uint8_t DLY_OF[8] = { 0, 1, 2, 1, 1, 3, 0, 0 };
    uint8_t sends[4], x[12];
    if (kit__eng_fx(t, sends, x) && shared_fx) {
        kit_fx_t f;
        kit_fx_bus_of(&f);
        f.cho_type = (uint8_t)(x[6] % 3u);
        f.cho_depth = x[7] > 127 ? 127 : x[7];
        f.cho_rate = x[8] > 127 ? 127 : x[8];
        f.dly_type = DLY_OF[x[3] & 7u];
        f.dly_time = x[4] > 127 ? 127 : x[4];
        f.dly_fb = x[5] > 120 ? 120 : x[5];
        kit_fx_bus(&f);
        kit__rv_room(x[1]);
    }
    kit_track_sends(t, sends[0], sends[1], sends[2], sends[3]);
}

static __attribute__((noinline)) void track_sound_(int t, int e, int p, int shared_fx)
{
    uint32_t k;
    int i;
    if (!okt(t) || e < 0 || e >= kit_engine_count() || p < 0 || (p >= kit_preset_count(e) && p != kit_init_preset(e)))
        return;
    k = kit__lock();
    for (i = 0; i < KIT_NVOICES; i++)               /* what the track sounds stops */
        if (vs[i].track == t)
            vs[i].active = 0;
    kit__eng_select(t, eng_of(e), p);
    if (e == KIT_ENGINE_FMINI)                      /* API 32: an FMini sound brings its own way of playing (MONO legato or POLY) */
        tr_vmode[t] = (uint8_t)(kit__eng_preset_mono(eng_of(e), p) ? KIT_VMODE_LEGATO : KIT_VMODE_POLY);
    if (e == KIT_ENGINE_CF_VA)
        tr_vmode[t] = (uint8_t)(kit__eng_preset_mono(eng_of(e), p) ? KIT_VMODE_MONO : KIT_VMODE_POLY);
    tr_engine[t] = e;
    tr_preset[t] = p;
    if (e == KIT_ENGINE_BASIC)
        tr_inst[t] = p == KIT__INIT_PRESET ? KIT_INST_SINE : (uint8_t)p;
    kit__unlock(k);
    if (e <= KIT_ENGINE_FMINI && e != KIT_ENGINE_DRUMS && p == KIT__INIT_PRESET) {
        kit_track_voice(t, KIT_VMODE_POLY, 0, KIT_SLIDE_ALWAYS);
        kit_track_bend_range(t, 2);
    }
    if (e == KIT_ENGINE_CF_VA) {
        kit_track_voice(t, tr_vmode[t], 0, KIT_SLIDE_ALWAYS);
        kit_track_bend_range(t, 2);
    }
    if (e == KIT_ENGINE_JUNO || e == KIT_ENGINE_TINE) kit_track_voice(t, KIT_VMODE_POLY, 0, KIT_SLIDE_ALWAYS);
    sound_fx(t, shared_fx);
}
static void track_sound(int t, int e, int p, int shared_fx)
{
    KIT_MAIN_IN();
    track_sound_(t, e, p, shared_fx);
    KIT_MAIN_OUT();
}
void kit_track_sound(int t, int e, int p) { track_sound(t, e, p, 1); }
void kit_track_sound_local(int t, int e, int p) { track_sound(t, e, p, 0); }
void kit_sound(int e, int p) { kit_track_sound(0, e, p); }
void kit_instrument(int inst) { kit_sound(KIT_ENGINE_BASIC, inst); }
const char *kit_instrument_name(int inst)
{
    return inst >= 0 && inst < KIT_NINSTS ? INSTS[inst].name : "?";
}
void kit_volume(int pct) { volume = pct < 0 ? 0 : pct > 100 ? 100 : pct; }
void kit_volume_limit(int pct) { vol_limit = pct < 0 ? 0 : pct > 100 ? 100 : pct; }

static __attribute__((noinline)) int basic_steal(int t)           /* silence one of track t's Basic or drum voices: releasing first, then oldest */
{
    voice_t *best = 0;
    int i;
    for (i = 0; i < KIT_NVOICES; i++) {
        voice_t *v = &vs[i];
        if (!v->active || v->track != t)
            continue;
        if (!best || (v->gate == 0 && best->gate != 0) || (v->gate == best->gate && v->age < best->age))
            best = v;
    }
    if (!best)
        return 0;
    best->active = 0;
    return 1;
}
static int steal(int t) { return is_part(t) ? kit__eng_steal(t) : basic_steal(t); }

static int has_note(int t, int note)
{
    int i;
    if (is_part(t))
        return kit__eng_has(t, note);
    for (i = 0; i < KIT_NVOICES; i++)
        if (vs[i].active && vs[i].gate && vs[i].track == t && vs[i].note == note)
            return 1;
    return 0;
}

/* ---- the voices' budget (API 20, D-047) ---- */
/* each engine's CPU per voice and per sounding track, tenths of % (13.85 M ISR instructions/s = 10 %): measured
 * again (D-297) on the cycle-modelled emulator with the budget off, the heaviest preset of each in factory/cpu.py's
 * sweep, one track holding one note and then four (a voice: the difference over three; the track: one note's rate less
 * the idle FM-1's and one voice), with D-254's and D-293's voices on both cores. Basic (Piano), Analog (RAVE), Phase
 * (WIRE), Lo-fi (WAVE LEAD), Trio (CHIP CHOIR), Organ wheel (FULL ORGAN), Noise (WIND), Drums (as D-053 measured them),
 * FMini (SPACE DRONE), the Juno (Synth Pad), BS2 (Grit Bass, one voice: all of it the voice), OberVave (NEON PAD,
 * 11.3 M a voice, set at 90 so the sweep's eight held notes stay under 90 %; a slot: a unison note takes its UNISON
 * count of them, a DUAL note two), VA (HAZE), Grain (D-300: PIANO CLOUDS, its sample read as IMA ADPCM: 15 M a voice,
 * 9 M the track) */
static const uint8_t VOICE_COST[] = { 31, 18, 40, 10, 22, 23, 18, 20, 36, 35, 211, 50, 31, 108, 80 };
static const uint8_t PART_COST[]  = {  6, 41, 12, 25, 48, 57, 41, 30, 91, 186, 0, 20, 71, 65, 50 };
#define BASE_COST 125                           /* the FM-1 idle: 17.3 M (D-382: quiet tracks skip their FX and adds; 20.1 M before) */
int kit__bg;
static uint8_t tr_live[KIT_NTRACKS];            /* the track's last note was played live (not by the song) */
static uint32_t stolen, lost;                    /* voices taken or notes dropped; notes really lost (API 105) */
static int vcost(int t) { int e = tr_engine[t]; return VOICE_COST[e >= 0 && e < (int)(sizeof VOICE_COST / sizeof VOICE_COST[0]) ? e : 0]; }
/* #351 (D-356): a Juno track whose BBD chorus is off, the heaviest such preset (Frontier Organ: 15.1 M a track, against
 * Synth Pad's 25 M with the chorus, which PART_COST holds); the chorus is the difference */
#define JUNO_PART_DRY 110
__attribute__((weak)) int kit__juno_chorus_on(int t) { (void)t; return 1; }   /* (juno.c's; without it: the cautious side) */
static int pcost(int t)
{
    int e = tr_engine[t];
    if (e == KIT_ENGINE_JUNO && !kit__juno_chorus_on(t)) return JUNO_PART_DRY;
    return PART_COST[e >= 0 && e < (int)(sizeof PART_COST / sizeof PART_COST[0]) ? e : 0];
}
/* #343: an OberVave UNISON note that does not fit with all its voices starts with those that do (at least one): the cap
 * make_room settles on, which the engine reads as the note starts (kit__obv_cap), 0 none */
__attribute__((weak)) uint8_t kit__obv_cap[KIT_NTRACKS];   /* (weak: obervave.c has it too, for builds without this file) */
static int uni_cap;
static int slots_of(int t)                      /* the voices one new note takes: an OberVave UNISON note, its count */
{
    kit_obv_voice_t v;
    if (tr_engine[t] != KIT_ENGINE_OBERVAVE || !kit_track_obv_voice_of(t, &v)) return 1;
    return v.mode == KIT_OBV_UNISON ? (v.unison < 1 ? 1 : v.unison) : v.mode == KIT_OBV_DUAL ? 2 : 1;
}
/* D-456: what the budget reads of each track while make_room decides, taken once: the costs, the sends and the unison
 * count do not change while it holds the lock (the counts do, as it takes voices: vc_count again) */
static uint32_t synth_now;                       /* (the samples rendered: below) */
/* R-1054 (D-458): when the FM-1 last played an audio half late (kit_audio_late counts them; the render looks each
 * time), in synth_now's samples; 0: never since the start */
static uint32_t late_seen, late_at;
static int16_t vc_pc[KIT_NTRACKS], vc_vc[KIT_NTRACKS];
static uint8_t vc_snd[KIT_NTRACKS], vc_sl[KIT_NTRACKS];
static void vc_count(void) { int u; for (u = 0; u < KIT_NTRACKS; u++) vc_n[u] = (int8_t)voices_count(u); }
static void vc_fill(void)
{
    int u, w;
    vc_count();
    for (u = 0; u < KIT_NTRACKS; u++) {
        vc_pc[u] = (int16_t)pcost(u);
        vc_vc[u] = (int16_t)vcost(u);
        vc_sl[u] = (uint8_t)slots_of(u);
        vc_snd[u] = (uint8_t)(kit_track_send_of(u, KIT_SEND_DRIVE) ? 8 : 0);
        for (w = 0; w < 3; w++) if (kit_track_send_of(u, KIT_SEND_CHORUS + w)) vc_snd[u] |= (uint8_t)(1 << w);
    }
    vc_on = 1;
}
static int slots(int t)
{
    int n = vc_on ? vc_sl[t] : slots_of(t);
    return uni_cap && n > uni_cap ? uni_cap : n;
}
static int basic_rel(int t)
{
    int i, n = 0;
    for (i = 0; i < KIT_NVOICES; i++) n += vs[i].active && !vs[i].gate && vs[i].track == t;
    return n;
}
static int releasing(int t) { return is_part(t) ? kit__eng_nreleasing(t) : basic_rel(t); }
/* D-271: reserve the extra work only on edited keys. One F4 with
 * both tone stages and the double measured 43.6 M ISR instructions/s
 * against 18.6 M idle. Round up in D-047's tenths of a percent. */
static int sample_extra(const kit_sample_edit_t *a)
{
    int tone = (a->type ? 30 : 0) + ((a->low || a->mid || a->high) ? 40 : 0);
    return a->width && a->mix ? 40 + 2*tone : tone;
}
static int tracks_cost(int te, int ne, int test, unsigned *maskp);
/* tenths of %, as the voices sound now and with ne more on track te (-1: none): with the second core on, the tracks as
 * the render shares them out between the cores (D-362, tracks_cost) */
static __attribute__((noinline)) int load_with(int te, int ne)
{
    int u, l = BASE_COST;
    if (kit__core2_on()) {
        unsigned mask;
        l += tracks_cost(te, ne, 0, &mask);
    } else
        for (u = 0; u < KIT_NTRACKS; u++) { int n = voices_on(u) + (u == te ? ne : 0); if (n) l += pcost(u) + n * vcost(u); }
    for (u = 0; u < KIT_NVOICES; u++)
        if (vs[u].active && vs[u].drum) l += sample_extra(&se_voice[u].edit);
    return l;
}
static int load_now(void) { return load_with(-1, 0); }   /* tenths of %, as the voices sound now */
static int total_now(void) { int u, n = 0; for (u = 0; u < KIT_NTRACKS; u++) n += voices_on(u); return n; }
/* D-297: the effects the sounding tracks send to, in the same tenths, measured as the voices were (one Basic Piano
 * note): DRIVE 1.8 M a track, the CHORUS bus 5.8 M, the DELAY 6.5 M, the REVERB 10.6 M; all four together cost less
 * than their sum (22.9 M), so the sum is the estimate */
#define FX_DRIVE_COST 13
/* #347: the Studio effects that work on a whole track (VOCODER, SCRATCH, GLITCH) in the same tenths, each its own file's
 * measure while it is on: the guard leaves them room as it does the buses (they were not counted, so a VOCODER on HAZE
 * with drums and a bass ran the FM-1 over its time and the sound broke up) */
static int sfx_cost(void) { return kit__voc_cost() + kit__scr_cost() + kit__gl_cost(); }
static const uint8_t FX_BUS_COST[3] = { 42, 47, 77 };   /* CHORUS, DELAY, REVERB */
static __attribute__((noinline)) int fx_cost(int t)                       /* with track t sounding too */
{
    int u, w, l = 0, bus = 0;
    for (u = 0; u < KIT_NTRACKS; u++) {
        if (u != t && !voices_on(u)) continue;
        if (vc_on) { if (vc_snd[u] & 8) l += FX_DRIVE_COST; bus |= vc_snd[u] & 7; continue; }
        if (kit_track_send_of(u, KIT_SEND_DRIVE)) l += FX_DRIVE_COST;
        for (w = 0; w < 3; w++) if (kit_track_send_of(u, KIT_SEND_CHORUS + w)) bus |= 1 << w;
    }
    if (!kit_reverb_of()) bus &= 3;             /* off, the reverb costs nothing */
    for (w = 0; w < 3; w++) if (bus >> w & 1) l += FX_BUS_COST[w];
    return l + sfx_cost();
}
/* D-432: does a note on track t fit? Two checks, both in the budget's tenths:
 * - the track as if alone (BASE_COST, its voices with the new note, the whole-track effects, the sample's edits): the
 *   per-engine table is right for one engine played alone (one OberVave holding chords), so that check is as before;
 * - the whole mix, calibrated on the stress scenes (factory/cpu_scenes.py, emulator, Studio): the measured load is the
 *   FM-1's time with the song running (MIX_BASE), the heaviest engine (all its tracks: they share a core), and a part of the others and of the effects, as the
 *   two cores share the tracks and the tracks share the cache (the sum of the alone costs overcounted a dense song by up
 *   to two times, and the budget let one to six of its eleven voices sound) */
#define MIX_BASE 325
#define MIX_REST 15                             /* % of the other tracks' costs */
#define MIX_FX 5                                /* % of the effects' */
static int tcost(int u, int te, int ne)
{
    int n = voices_on(u) + (u == te ? ne : 0);
    return !n ? 0 : vc_on ? vc_pc[u] + n * vc_vc[u] : pcost(u) + n * vcost(u);
}
static int samples_now(void)                    /* the sounding samples' edits (pitch, reverse, ...) */
{
    int u, smp = 0;
    for (u = 0; u < KIT_NVOICES; u++)
        if (vs[u].active && vs[u].drum) smp += sample_extra(&se_voice[u].edit);
    return smp;
}
static int mix_est(int t, int smp)              /* the mix as the FM-1 measures it, with a note more on track t (t < 0: as it is) */
{
    int u, c, hi = 0, sum = 0, ne = t >= 0 ? slots(t) : 0;
    for (u = 0; u < KIT_NTRACKS; u++) {         /* the heaviest engine: its tracks share a core and its code */
        int k;
        sum += tcost(u, t, ne);
        for (k = 0; k < u; k++) if (tr_engine[k] == tr_engine[u]) break;
        if (k < u) continue;
        for (c = 0, k = u; k < KIT_NTRACKS; k++) if (tr_engine[k] == tr_engine[u]) c += tcost(k, t, ne);
        if (c > hi) hi = c;
    }
    return MIX_BASE + hi + (sum - hi) * MIX_REST / 100 + fx_cost(t) * MIX_FX / 100 + smp;
}
static int fits(int t, int sample)
{
    int smp;
    if (total_now() >= KIT_NVOICES) return 0;
    smp = samples_now() + sample;
    if (BASE_COST + tcost(t, t, slots(t)) + sfx_cost() + smp > KIT_CPU_LIMIT * 10) return 0;
    return mix_est(t, smp) <= KIT_CPU_LIMIT * 10;
}
/* R-1052: which track's voice goes first: a song track's before a live one's, any before the drums', then the heaviest
 * voice (the voices' budget's own table), so the dropped voice frees the most time and the beat holds */
static int steal_rank(int u)
{
    return (!tr_live[u] ? 4096 : 0) + (tr_engine[u] != KIT_ENGINE_DRUMS ? 2048 : 0) + vcost(u);
}
static int steal_one(int t)                     /* take one voice for a note on track t; 0: none may be taken */
{
    int u, best = -1;
    for (u = 0; u < KIT_NTRACKS; u++)           /* (1) a releasing voice: the track with most of them */
        if (releasing(u) && (best < 0 || releasing(u) > releasing(best))) best = u;
    if (best < 0)
        for (u = 0; u < KIT_NTRACKS; u++) {     /* (2) another track with two or more: the song's before the live ones, */
            int nu = voices_on(u);              /* the drums last, then the heaviest voice (R-1052: the owner's song ladder) */
            if (u == t || nu < 2) continue;
            if (best < 0 || steal_rank(u) > steal_rank(best) || (steal_rank(u) == steal_rank(best) && nu > voices_on(best))) best = u;
        }
    if (best < 0 && voices_on(t)) best = t;     /* (3) its own oldest */
    if (best < 0) return 0;                     /* a track never loses its last note */
    stolen++;
    return steal(best);
}
/* room for one more voice on track t: 1, or 0 when the note must be dropped (the caller holds the lock) */
static int make_room(int t, int sample)
{
    int guard = 2 * KIT_NVOICES, ok;
    uni_cap = 0;
    vc_fill();                                  /* D-456: the tracks read once */
    if (late_at && synth_now - late_at < KIT_FS && steal_one(t))   /* R-1054 (D-458): a block came late in the last
                                                 * second: the FM-1 is full whatever the estimate says, so the note takes
                                                 * a voice first */
        vc_count();
    while (!fits(t, sample) && guard--) {
        if (!steal_one(t)) {
            if (slots(t) > 1) { uni_cap = slots(t) - 1; continue; }   /* #343: fewer unison voices, not none */
            stolen++;
            lost++;
            vc_on = 0;
            return 0;
        }
        vc_count();                             /* a voice taken: the counts again */
    }
    ok = fits(t, sample);
    vc_on = 0;
    return ok;
}
int kit_voices_used(void) { uint32_t k = kit__lock(); int n = total_now(); kit__unlock(k); return n; }
int kit_voices_load(void) { uint32_t k = kit__lock(); int l = load_now(); kit__unlock(k); return (l + 5) / 10; }
uint32_t kit_voices_stolen(void) { return stolen; }
uint32_t kit_notes_lost(void) { return lost; }   /* API 105 (#407) */
int kit_budget_mix(void) { uint32_t k = kit__lock(); int l = mix_est(-1, samples_now()); kit__unlock(k); return l; }

/* ---- a MIDI keyboard's controls (API 17, D-044): bend, vibrato, sustain ---- */
static int16_t bend16[KIT_NTRACKS], bend_raw[KIT_NTRACKS];
static uint8_t bend_range[KIT_NTRACKS];         /* zero until set: the original two semitones */
static uint8_t mod_depth[KIT_NTRACKS];
static uint16_t lfo_ph[KIT_NTRACKS];
static uint8_t sus_on[KIT_NTRACKS];
static uint32_t sus_held[KIT_NTRACKS][4];       /* notes let go while the pedal is down, a bit each */
static int tune16;                              /* TUNE, 1/16 semitones (-8..8) */
static int32_t click_amp;                       /* the click: its level now (Q15), its phase and step */
static uint32_t click_ph, click_inc;
#define CLICK_DECAY 59840u                      /* a block's decay (Q16): a time constant of 8 ms */
#define CLICK_INC_1K 97391263u                  /* 1 kHz: 2^32 * 1000 / 44100 */

void kit_tune(int cents)
{
    if (cents < -50) cents = -50;
    if (cents > 50) cents = 50;
    tune16 = cents >= 0 ? (cents * 16 + 50) / 100 : -((-cents * 16 + 50) / 100);
}

/* ---- the reverb (API 24, D-060): a small Freeverb (four damped combs, two allpasses; Jezar's public-domain design)
 * on the whole mix, worked at half the rate (22 050 Hz: half the work and memory, and the tail darker), its output
 * eased back up between the pairs. 3.3 KB of delay lines. Off (level 0) it costs nothing. ---- */
static uint8_t rv_type = KIT_REVERB_ROOM;       /* API 82 (D-289): the type SPACE shows; the shape sets the sound */
#define SL_EMPTY_BLOCKS 200u                    /* 145 ms: past the tank's longest path (diffusers and lines, about 100 ms) */
#define SL_OUT_SH 8                             /* the tank's return at the old CLASSIC's level for the same send (RMS);
                                                 * 2 more than D-289's 6: the tank works 12 dB higher (#345) */
static volatile uint8_t rv_level;               /* the wet share 0..100 */
static uint8_t rv_sent;                         /* the sends fed it last block (D-093) */
static uint32_t rv_tail;                        /* samples of its tail still to run after the sends stop */
static uint16_t rv_tail_ms = 500;
static kit_reverb_shape_t rv_shape = {77, 70, 0};
/* the pre-delay at the full rate (#345): 120 ms is 5,292 samples, the pool's 4,096 then the rest in the tank's SRAM
 * (kit__sloop_pre, proved with it) */
#define RV_PRE_POOL 4096u
#define RV_PRE_LEN (RV_PRE_POOL + KIT_SLOOP_PRE)
static int16_t rv_pre[RV_PRE_POOL] KIT_BIG;
static inline __attribute__((always_inline)) int16_t *rv_pre_at(uint32_t i) { return i < RV_PRE_POOL ? &rv_pre[i] : kit__sloop_pre() + (i - RV_PRE_POOL); }
static uint16_t rv_pre_write, rv_pre_count;
static uint32_t sl_empty = SL_EMPTY_BLOCKS + 1u;   /* blocks the tank had nothing in and gave nothing out: past its
                                                 * longest path it is empty, and it waits (its sweep too) for the
                                                 * pre-delayed input, so PRE-DELAY moves the whole tail and nothing else */
static int32_t rv_hold;                         /* the last sample's input (an input still coming: not idle) */
static void rv_clear(void);

static inline __attribute__((always_inline)) int16_t sat16(int32_t x) { return (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x); }
/* D-287, D-289: the tank's SRAM is proved (kit__sloop_init, once) the first time the reverb is set or sent to, not
 * at boot; until it proves good the tank stays silent. Its interrupt only runs it once proved. */
#define rv_prove() ((void)kit__sloop_init())

void kit_reverb(int level)
{
    uint32_t k;
    level = level < 0 ? 0 : level > 100 ? 100 : level;
    rv_prove();
    k = kit__lock();
    if (!rv_level && level && !rv_sent) rv_clear();   /* switched on: from silence, not an old tail */
    rv_level = (uint8_t)level;
    kit__unlock(k);
}
int kit_reverb_of(void) { return rv_level; }

void kit__rv_room(int size)                     /* the bus's DECAY (D-093): the tank's SIZE */
{
    rv_shape.size = (uint8_t)(size < 0 ? 0 : size > 127 ? 127 : size);
    rv_tail_ms = 500;
}

void kit_reverb_shape(const kit_reverb_shape_t *shape)
{
    uint32_t k;
    int size, pre;
    if (!shape) return;
    rv_prove();
    k = kit__lock();
    size = shape->size > 127 ? 127 : shape->size;
    if (size != rv_shape.size) {
        kit__rv_room(size);
        rv_tail_ms = (uint16_t)(400 + size * 4000 / 127);
    }
    rv_shape.damp = shape->damp > 100 ? 100 : shape->damp;
    pre = shape->pre_ms > 120 ? 120 : shape->pre_ms;
    if (!pre || !rv_shape.pre_ms) rv_pre_count = 0;
    rv_shape.pre_ms = (uint8_t)pre;
    kit__unlock(k);
}

void kit_reverb_type(int type)                  /* D-289: one tank; the type is SPACE's name for its shape */
{
    rv_prove();
    rv_type = (uint8_t)(type < KIT_REVERB_ROOM || type > KIT_REVERB_SPRING ? KIT_REVERB_ROOM : type);
}
int kit_reverb_type_of(void) { return rv_type; }

void kit_reverb_shape_of(kit_reverb_shape_t *shape) { if (shape) *shape = rv_shape; }
int kit_reverb_tail_ms_of(void) { return rv_tail_ms; }

static void rv_clear(void)
{
    if (kit__sloop_ok()) kit__sloop_clear();
    rv_pre_write = rv_pre_count = 0;
    rv_hold = 0;
    sl_empty = SL_EMPTY_BLOCKS + 1u;            /* wiped: empty */
}
/* KIT_BLOCK samples of the mix: the reverb added. send: the tracks' sends (fxbus.c, D-093), or 0: the whole mix at
 * kit_reverb's level, as before */
static void rv_block(int32_t *mix, const int32_t *send)
{
    /* D-287, D-289: the tank after SLOOP's, every sample, at 44.1 kHz; the only reverb (CLASSIC retired). #345: its
     * input and pre-delay at the full rate too (D-289 had them at half the rate, a pair's mean in and the halfway
     * sample eased: the synths' highs folded back in as grain), and the tank 12 dB higher in its 16 bits, so a tail
     * keeps four times the steps as it fades */
    int32_t wet = send ? 768 : (int32_t)rv_level * 3 * 256 / 100;   /* wet: Q8, up to x 3 */
    uint32_t pre = (uint32_t)rv_shape.pre_ms * 441u / 10u;          /* in samples */
    int whole_mix_level = rv_level;
    int j;
    int32_t g = 17000 + rv_shape.size * 104, lpk = 32767 - rv_shape.damp * 254, held = rv_hold;
    static uint32_t sl_quiet;                   /* blocks with no input in and nothing heard out (SLOOP: an idle part
                                                 * costs nothing): past the pre-delay the tank is left alone, the rest of
                                                 * its tail below one step of the output */
    int32_t t[KIT_BLOCK];
    int silent = 1, heard = 0;
    if (!kit__sloop_ok()) return;
    if (pre > RV_PRE_LEN - 1u) pre = RV_PRE_LEN - 1u;
    if (lpk < 1638) lpk = 1638;
    for (j = 0; j < KIT_BLOCK && silent; j++)
        silent = (!send || !send[j]) && (send && !whole_mix_level ? 1 : !mix[j]);
    if (silent && !held && sl_quiet > 1u + pre / KIT_BLOCK)
        return;
    for (j = 0; j < KIT_BLOCK; j++) {
        int32_t in;
        if (!send) in = mix[j];
        else if (whole_mix_level) in = mix[j] / 100 * whole_mix_level + send[j];
        else in = send[j];
        in >>= 1;                               /* the tank's scale: 12 dB over D-289's (a pair's sum >> 4) */
        if (pre) {
            uint32_t w = rv_pre_write, r = w >= pre ? w - pre : w + RV_PRE_LEN - pre;
            int32_t y = pre <= rv_pre_count ? *rv_pre_at(r) : 0;
            *rv_pre_at(w) = sat16(in);
            rv_pre_write = (uint16_t)(w + 1u >= RV_PRE_LEN ? 0u : w + 1u);
            if (rv_pre_count < RV_PRE_LEN) rv_pre_count++;
            in = y;
        }
        t[j] = in * 13 / 32;
        held = in;
    }
    rv_hold = held;
    {
        int fed = 0;
        for (j = 0; j < KIT_BLOCK && !fed; j++) fed = t[j] != 0;
        if (!fed && sl_empty > SL_EMPTY_BLOCKS) {
            sl_quiet = silent ? sl_quiet + 1u : 0u;
            return;
        }
        kit__sloop_block(t, KIT_BLOCK, g, lpk);
        for (j = 0; j < KIT_BLOCK; j++) {
            int32_t o = (t[j] * wet) >> SL_OUT_SH;
            heard |= o;
            mix[j] += o;
        }
        sl_empty = !fed && !heard ? sl_empty + 1u : 0u;
    }
    sl_quiet = silent && !heard ? sl_quiet + 1u : 0u;
}

static int32_t rv_out[KIT_BLOCK];               /* D-384: the second core's reverb, the tracks' sends alone */
static void rv_c1(uint32_t arg)
{
    int j;
    for (j = 0; j < KIT_BLOCK; j++) rv_out[j] = 0;
    rv_block(rv_out, kit__fx_rev_in() + arg);   /* arg: the block's place in the pass (D-478) */
}

/* ---- sound effects (API 24, D-060, D-062): one voice of its own, never on a track, as the click. PFFT: a low buzz
 * falling from 95 to 55 Hz, fluttering, with a breath of noise (half a second); PLOP: a drop, a sine rising from
 * 250 to 700 Hz as it dies away (a tenth of a second); NEIGH: a whinny, a nasal buzz up from 520 to 900 Hz and down
 * to 420, trembling 13 times a second (a second). ---- */
static volatile uint8_t sfx_id = 0xFF;
static uint32_t sfx_n, sfx_len, sfx_ph, sfx_ph2, sfx_ph3, sfx_fl, sfx_noise = 22222u;
static int32_t sfx_amp, sfx_lp, sfx_lp2;
#define HZ_INC 97391u                           /* 1 Hz: 2^32 / 44100 */

static void kit_sfx_(int id, int level)
{
    uint32_t k;
    if (id < 0 || id >= KIT_NSFX || level < 1) return;
    if (level > 10) level = 10;
    k = kit__lock();
    sfx_id = (uint8_t)id; sfx_n = 0; sfx_ph = sfx_ph2 = sfx_ph3 = 0; sfx_fl = 0; sfx_lp = sfx_lp2 = 0;
    sfx_len = id == KIT_SFX_PFFT ? KIT_FS * 11 / 20 : id == KIT_SFX_NEIGH ? KIT_FS : id == KIT_SFX_GULL ? KIT_FS * 11 / 20
            : id == KIT_SFX_BAA ? KIT_FS * 13 / 20 : id == KIT_SFX_CHIRP ? KIT_FS * 3 / 10
            : id == KIT_SFX_WHISTLE ? KIT_FS : id == KIT_SFX_COUGH ? KIT_FS * 9 / 20 : id == KIT_SFX_SNEEZE ? KIT_FS * 13 / 10
            : id == KIT_SFX_WOOF ? KIT_FS * 9 / 40 : id == KIT_SFX_MOO ? KIT_FS : id == KIT_SFX_HOOT ? KIT_FS * 3 / 4
            : id == KIT_SFX_HOWL ? KIT_FS * 7 / 5 : KIT_FS / 8;
    sfx_amp = level * 2600;                     /* level 10: about 0.8 of full scale */
    kit__unlock(k);
}
void kit_sfx(int id, int level)
{
    KIT_MAIN_IN();
    kit_sfx_(id, level);
    KIT_MAIN_OUT();
}

static void sfx_block(int32_t *mix)
{
    int32_t env, f, j;
    uint32_t inc, p = sfx_n * 1000 / sfx_len;   /* 0..1000 through it */
    if (sfx_id == KIT_SFX_PFFT) {
        env = p < 30 ? (int32_t)p * 32767 / 30 : p > 700 ? (int32_t)(1000 - p) * 32767 / 300 : 32767;
        f = 95 - (int32_t)p * 40 / 1000;
        inc = (uint32_t)f * HZ_INC;
        for (j = 0; j < KIT_BLOCK; j++) {
            int32_t saw = (int32_t)(sfx_ph >> 16) - 32768, fl, nz, s;
            sfx_noise = sfx_noise * 1664525u + 1013904223u;
            nz = (int32_t)(sfx_noise >> 17) - 16384;
            sfx_lp += ((saw + nz / 4 - sfx_lp) * 2600) >> 15;   /* softened (a low-pass near 560 Hz): a buzz, not a saw */
            fl = 20000 + (sine(sfx_fl) >> 2) + (nz >> 2);         /* the flutter, 23 Hz and a little ragged */
            s = (sfx_lp * fl) >> 15;
            mix[j] += (((s * env) >> 14) * sfx_amp) >> 15;   /* (twice: the low-pass took half the level) */
            sfx_ph += inc + (uint32_t)((nz >> 6) * 600);
            sfx_fl += 23u * HZ_INC;
        }
    } else if (sfx_id == KIT_SFX_GULL || sfx_id == KIT_SFX_BAA) {
        /* GULL: two squawks, each a bright buzz falling 1500 -> 900 Hz; BAA: a nasal buzz 330 -> 290 Hz, trembling 9 a second */
        int32_t trem, q, gate = 32767;
        if (sfx_id == KIT_SFX_GULL) {
            q = p < 500 ? (int32_t)p * 2 : ((int32_t)p - 500) * 2;   /* 0..1000 within a squawk */
            f = 1500 - q * 600 / 1000;
            env = q < 40 ? q * 32767 / 40 : (1000 - q) * 32767 / 960;
            if (q > 860) gate = 0;
            trem = 32767;
        } else {
            f = 330 - (int32_t)p * 40 / 1000;
            env = p < 60 ? (int32_t)p * 32767 / 60 : p > 700 ? (int32_t)(1000 - p) * 32767 / 300 : 32767;
            trem = 16384 + (sine(sfx_fl) >> 1);
        }
        inc = (uint32_t)f * HZ_INC;
        for (j = 0; j < KIT_BLOCK; j++) {
            int32_t saw = (int32_t)(sfx_ph >> 16) - 32768, s;
            sfx_lp += ((saw - sfx_lp) * (sfx_id == KIT_SFX_GULL ? 20000 : 9000)) >> 15;
            sfx_lp2 += ((sfx_lp - sfx_lp2) * 2500) >> 15;
            s = (((sfx_lp - sfx_lp2) * trem) >> 15) * gate >> 15;
            mix[j] += (((s * env) >> 15) * sfx_amp) >> 15;
            sfx_ph += inc;
        }
        sfx_fl += 9u * HZ_INC * KIT_BLOCK;
    } else if (sfx_id == KIT_SFX_CHIRP) {
        /* three quick high notes, each sliding down: a small bird far off */
        int32_t q = (int32_t)p * 3 % 1000;
        f = 3400 - q * 1200 / 1000;
        env = q < 60 ? q * 32767 / 60 : q > 350 ? 0 : (350 - q) * 32767 / 290;
        inc = (uint32_t)f * HZ_INC;
        for (j = 0; j < KIT_BLOCK; j++) { mix[j] += (((sine(sfx_ph) * env) >> 15) * sfx_amp) >> 16; sfx_ph += inc; }
    } else if (sfx_id == KIT_SFX_NEIGH) {
        int32_t trem, vib;
        env = p < 30 ? (int32_t)p * 32767 / 30 : p > 650 ? (int32_t)(1000 - p) * 32767 / 350 : 32767;
        f = p < 150 ? 520 + (int32_t)p * 380 / 150 : 900 - ((int32_t)p - 150) * 480 / 850;   /* up quickly, then down */
        vib = sine(sfx_fl) >> 4;                /* the tremble: the pitch about 6 % either way, 13 Hz */
        inc = (uint32_t)(f + f * vib / 32768) * HZ_INC;
        trem = 22000 + (sine(sfx_fl) >> 2);     /* and the level with it */
        for (j = 0; j < KIT_BLOCK; j++) {
            int32_t saw = (int32_t)(sfx_ph >> 16) - 32768, s;
            sfx_lp += ((saw - sfx_lp) * 12000) >> 15;              /* nasal: a saw, a little softened */
            sfx_lp2 += ((sfx_lp - sfx_lp2) * 3000) >> 15;          /* less of the low end: the throat */
            s = ((sfx_lp - sfx_lp2) * trem) >> 15;
            mix[j] += (((s * env) >> 15) * sfx_amp) >> 15;
            sfx_ph += inc;
        }
        sfx_fl += 13u * HZ_INC * KIT_BLOCK;
    } else if (sfx_id == KIT_SFX_WHISTLE) {
        /* two blasts (0..350, 420..1000): a chord of three soft triangles, 587 740 880 Hz, rising a little as each
         * starts, with a breath of noise */
        int32_t q = p < 350 ? (int32_t)p * 1000 / 350 : p < 420 ? -1 : ((int32_t)p - 420) * 1000 / 580, bend;
        env = q < 0 ? 0 : q < 60 ? q * 32767 / 60 : q > 880 ? (1000 - q) * 32767 / 120 : 30000;
        bend = q < 0 ? 970 : q < 120 ? 970 + q * 30 / 120 : 1000;
        for (j = 0; j < KIT_BLOCK; j++) {
            int32_t a = (int32_t)(sfx_ph >> 16) - 32768, b = (int32_t)(sfx_ph2 >> 16) - 32768, c = (int32_t)(sfx_ph3 >> 16) - 32768, s, nz;
            a = (a < 0 ? -a : a) * 2 - 32768; b = (b < 0 ? -b : b) * 2 - 32768; c = (c < 0 ? -c : c) * 2 - 32768;   /* triangles */
            sfx_noise = sfx_noise * 1664525u + 1013904223u; nz = (int32_t)(sfx_noise >> 17) - 16384;
            sfx_lp += ((nz - sfx_lp) * 9000) >> 15; sfx_lp2 += ((sfx_lp - sfx_lp2) * 3000) >> 15;
            s = (a + b + c) / 3 + (sfx_lp - sfx_lp2) / 3;
            mix[j] += (((s * env) >> 15) * sfx_amp) >> 15;
            sfx_ph += (uint32_t)(587 * bend / 1000) * HZ_INC; sfx_ph2 += (uint32_t)(740 * bend / 1000) * HZ_INC; sfx_ph3 += (uint32_t)(880 * bend / 1000) * HZ_INC;
        }
    } else if (sfx_id == KIT_SFX_COUGH || sfx_id == KIT_SFX_SNEEZE || sfx_id == KIT_SFX_WOOF) {
        /* COUGH: two rough bursts (0 and 0.2 s), low noise and a thump falling 110 -> 60 Hz. SNEEZE: "ah" (a softened saw
         * 170 -> 260 Hz), "ah" (220 -> 330), "aaah" (230 -> 420), then CHOO: a loud burst of noise and a thump 140 -> 45.
         * WOOF: a short nasal saw falling 420 -> 210 Hz with a little noise. */
        int32_t vo = 0, nzl = 0, th = 0, fv = 0, fth = 0, q;
        if (sfx_id == KIT_SFX_COUGH) {
            q = p < 500 ? (int32_t)p * 2 : ((int32_t)p - 500) * 2;   /* 0..1000 within a burst */
            nzl = q < 20 ? q * 32767 / 20 : q < 450 ? (450 - q) * 32767 / 430 : 0; th = nzl; fth = 110 - q * 50 / 450; if (fth < 50) fth = 50;
        } else if (sfx_id == KIT_SFX_SNEEZE) {
            if (p < 200) { q = (int32_t)p * 5; vo = q < 100 ? q * 20000 / 100 : (1000 - q) * 20000 / 900; fv = 170 + q * 90 / 1000; }
            else if (p < 250) vo = 0;
            else if (p < 460) { q = ((int32_t)p - 250) * 1000 / 210; vo = q < 100 ? q * 24000 / 100 : (1000 - q) * 24000 / 900; fv = 220 + q * 110 / 1000; }
            else if (p < 690) { q = ((int32_t)p - 460) * 1000 / 230; vo = q * 28000 / 1000; fv = 230 + q * 190 / 1000; }
            else { q = ((int32_t)p - 690) * 1000 / 310; nzl = q < 30 ? q * 32767 / 30 : (1000 - q) * 32767 / 970; th = q < 500 ? (500 - q) * 32767 / 500 : 0; fth = 140 - q * 95 / 1000; }
        } else {
            q = (int32_t)p;
            vo = q < 60 ? q * 30000 / 60 : (1000 - q) * 30000 / 940; nzl = vo / 4; fv = 420 - q * 210 / 1000;
        }
        for (j = 0; j < KIT_BLOCK; j++) {
            int32_t saw = (int32_t)(sfx_ph >> 16) - 32768, nz, s;
            sfx_noise = sfx_noise * 1664525u + 1013904223u; nz = (int32_t)(sfx_noise >> 17) - 16384;
            sfx_lp += (((vo ? saw : 0) + (nz * 2) * nzl / 32768 - sfx_lp) * (sfx_id == KIT_SFX_SNEEZE && !vo ? 16000 : 7000)) >> 15;
            s = ((sfx_lp * (vo ? vo : 32767)) >> 15) + ((sine(sfx_ph2) * th) >> 16);
            mix[j] += (s * sfx_amp) >> 15;
            sfx_ph += (uint32_t)(fv > 0 ? fv : 100) * HZ_INC; sfx_ph2 += (uint32_t)(fth > 0 ? fth : 60) * HZ_INC;
        }
    } else if (sfx_id == KIT_SFX_MOO) {
        /* a cow: a saw 150 -> 125 Hz through a low-pass that opens and closes (the mouth), slow in and out */
        int32_t cut = p < 300 ? 3000 + (int32_t)p * 5000 / 300 : 8000 - ((int32_t)p - 300) * 5500 / 700;
        env = p < 100 ? (int32_t)p * 32767 / 100 : p > 800 ? (int32_t)(1000 - p) * 32767 / 200 : 32767;
        inc = (uint32_t)(150 - (int32_t)p * 25 / 1000) * HZ_INC;
        for (j = 0; j < KIT_BLOCK; j++) {
            int32_t saw = (int32_t)(sfx_ph >> 16) - 32768;
            sfx_lp += ((saw - sfx_lp) * cut) >> 15; sfx_lp2 += ((sfx_lp - sfx_lp2) * cut) >> 15;
            mix[j] += (((sfx_lp2 * env) >> 14) * sfx_amp) >> 15;
            sfx_ph += inc;
        }
    } else if (sfx_id == KIT_SFX_HOOT || sfx_id == KIT_SFX_HOWL) {
        /* HOOT: two soft hoots, 420 -> 380 Hz (0..400) and 420 -> 370 (520..1000). HOWL: up 480 -> 820 Hz (0..300), then
         * down to 620, wavering 5 times a second */
        int32_t q, vib = 0;
        if (sfx_id == KIT_SFX_HOOT) {
            if (p < 400) { q = (int32_t)p * 1000 / 400; f = 420 - q * 40 / 1000; }
            else if (p < 520) { q = -1; f = 400; }
            else { q = ((int32_t)p - 520) * 1000 / 480; f = 420 - q * 50 / 1000; }
            env = q < 0 ? 0 : q < 150 ? q * 32767 / 150 : (1000 - q) * 32767 / 850;
        } else {
            f = p < 300 ? 480 + (int32_t)p * 340 / 300 : 820 - ((int32_t)p - 300) * 200 / 700;
            env = p < 80 ? (int32_t)p * 32767 / 80 : p > 750 ? (int32_t)(1000 - p) * 32767 / 250 : 32767;
            vib = sine(sfx_fl) >> 5;
            sfx_fl += 5u * HZ_INC * KIT_BLOCK;
        }
        inc = (uint32_t)(f + f * vib / 32768) * HZ_INC;
        for (j = 0; j < KIT_BLOCK; j++) { mix[j] += (((sine(sfx_ph) * env) >> 15) * sfx_amp) >> 15; sfx_ph += inc; }
    } else {
        env = p < 20 ? (int32_t)p * 32767 / 20 : (int32_t)(1000 - p) * (int32_t)(1000 - p) / 30;   /* up fast, dies away */
        f = 250 + (int32_t)p * (int32_t)p * 450 / 1000000;
        inc = (uint32_t)f * HZ_INC;
        for (j = 0; j < KIT_BLOCK; j++) {
            mix[j] += (((sine(sfx_ph) * env) >> 15) * sfx_amp) >> 15;
            sfx_ph += inc;
        }
    }
    sfx_n += KIT_BLOCK;
    if (sfx_n >= sfx_len) sfx_id = 0xFF;
}

static void kit_click_(int accent, int level)
{
    uint32_t k;
    if (level < 1) return;
    if (level > 10) level = 10;
    k = kit__lock();
    click_inc = accent ? 2u * CLICK_INC_1K : CLICK_INC_1K;
    click_ph = 0;
    click_amp = level * 1600;                   /* level 10: about half of full scale */
    kit__unlock(k);
}
void kit_click(int accent, int level)
{
    KIT_MAIN_IN();
    kit_click_(accent, level);
    KIT_MAIN_OUT();
}
#define LFO_INC 262u                            /* 5.5 Hz: 65536 * 5.5 * KIT_BLOCK / KIT_FS */
/* 2^(k / 192) in Q15 for k = -48..48 (1/16 semitones: the bend, the vibrato and the tune together) */
static const uint16_t PITCH_MUL[97] = {
    27554, 27654, 27754, 27855, 27955, 28056, 28158, 28260, 28362, 28464, 28567, 28671, 28774, 28879, 28983, 29088,
    29193, 29299, 29405, 29511, 29618, 29725, 29832, 29940, 30048, 30157, 30266, 30376, 30485, 30596, 30706, 30817,
    30929, 31041, 31153, 31266, 31379, 31492, 31606, 31720, 31835, 31950, 32066, 32182, 32298, 32415, 32532, 32650,
    32768, 32887, 33005, 33125, 33245, 33365, 33486, 33607, 33728, 33850, 33973, 34095, 34219, 34343, 34467, 34591,
    34716, 34842, 34968, 35095, 35221, 35349, 35477, 35605, 35734, 35863, 35993, 36123, 36254, 36385, 36516, 36648,
    36781, 36914, 37047, 37181, 37316, 37451, 37586, 37722, 37859, 37996, 38133, 38271, 38409, 38548, 38688, 38828,
    38968 };

void kit_track_bend(int t, int value)
{
    int steps;
    if (!okt(t)) return;
    if (value < -8192) value = -8192;
    if (value > 8191) value = 8191;
    bend_raw[t] = (int16_t)value;
    steps = kit_track_bend_range_of(t) * 16;
    bend16[t] = (int16_t)(value >= 0 ? (value * steps + 4096) / 8191 : -((-value * steps + 4096) / 8192));
}

int kit_track_bend_range_of(int t)
{
    return okt(t) && bend_range[t] ? bend_range[t] : 2;
}

void kit_track_bend_range(int t, int semitones)
{
    uint32_t lock;
    if (!okt(t)) return;
    lock = kit__lock();
    bend_range[t] = (uint8_t)(semitones < 1 ? 1 : semitones > 12 ? 12 : semitones);
    kit_track_bend(t, bend_raw[t]);
    kit__unlock(lock);
}

void kit_track_mod(int t, int depth)
{
    if (okt(t)) mod_depth[t] = (uint8_t)(depth < 0 ? 0 : depth > 127 ? 127 : depth);
}

int kit__track_pitch(int t)                     /* the bend, and the vibrato at its phase now */
{
    int tri, p;
    if (!okt(t)) return 0;
    tri = lfo_ph[t] < 32768u ? (int)lfo_ph[t] : 65535 - (int)lfo_ph[t];   /* 0..32767 */
    p = bend16[t] + tune16 + (tri - 16384) * mod_depth[t] * 8 / (16384 * 127);
    return p;
}

int kit__track_bend_raw(int t) { return okt(t) ? bend_raw[t] : 0; }   /* the wheel as it came, -8192..8191 */

static uint32_t pitch_scale_step(uint32_t inc, int p)
{
    uint32_t m = PITCH_MUL[p + 48];
    return (inc >> 15) * m + (((inc & 0x7FFFu) * m) >> 15);
}

static uint32_t pitch_scale(uint32_t inc, int p)
{
    /* Extended bends fold an octave first. The default range retains the original single multiply. */
    if (p > 96) { inc <<= 1; p -= 192; }
    if (p < -96) { inc >>= 1; p += 192; }
    if (p > 48) { inc = pitch_scale_step(inc, 48); p -= 48; }
    if (p < -48) { inc = pitch_scale_step(inc, -48); p += 48; }
    return pitch_scale_step(inc, p);
}
/* ---- glide and mono (API 27, ST-46, D-073) ---- */
/* (tr_vmode, tr_slide: declared above, with the tracks' sounds) */
static uint16_t tr_glide[KIT_NTRACKS];               /* ms, 0: none */
#define HELD_MAX 8
static uint8_t held[KIT_NTRACKS][HELD_MAX], nheld[KIT_NTRACKS];   /* the keys held, in order: mono goes back to them */
static uint8_t lastc[KIT_NTRACKS][HELD_MAX], nlastc[KIT_NTRACKS]; /* the chord before: a new chord glides from it */
static uint8_t curc[KIT_NTRACKS][HELD_MAX], ncurc[KIT_NTRACKS];   /* the chord being played */
static uint32_t synth_now, tr_last_on[KIT_NTRACKS];  /* samples rendered; the last note-on of each track */
#define CHORD_WINDOW (KIT_FS / 25)                   /* notes within 40 ms of each other are one chord */
static int new_chord(int t) { return !ncurc[t] || synth_now - tr_last_on[t] > CHORD_WINDOW; }

static void kit_track_voice_(int t, int mode, int glide_ms, int slide)
{
    if (!okt(t)) return;
    tr_vmode[t] = (uint8_t)(mode < 0 || mode > KIT_VMODE_LEGATO ? KIT_VMODE_POLY : mode);
    tr_glide[t] = (uint16_t)(glide_ms < 0 ? 0 : glide_ms > 2000 ? 2000 : glide_ms);
    tr_slide[t] = (uint8_t)(slide == KIT_SLIDE_LEGATO);
}
void kit_track_voice(int t, int mode, int glide_ms, int slide)
{
    KIT_MAIN_IN();
    kit_track_voice_(t, mode, glide_ms, slide);
    KIT_MAIN_OUT();
}
int kit_track_voice_mode(int t) { return okt(t) ? tr_vmode[t] : KIT_VMODE_POLY; }
int kit_track_glide_ms(int t) { return okt(t) ? tr_glide[t] : 0; }
int kit_track_slide(int t) { return okt(t) ? tr_slide[t] : KIT_SLIDE_ALWAYS; }

static void held_add(int t, int note)
{
    int i;
    if (new_chord(t)) {                              /* a new chord: the last one is what it glides from */
        for (i = 0; i < ncurc[t]; i++) lastc[t][i] = curc[t][i];
        nlastc[t] = ncurc[t];
        ncurc[t] = 0;
    }
    tr_last_on[t] = synth_now;
    for (i = 0; i < nheld[t]; i++) if (held[t][i] == note) return;
    if (nheld[t] == HELD_MAX) { for (i = 1; i < HELD_MAX; i++) held[t][i - 1] = held[t][i]; nheld[t]--; }
    held[t][nheld[t]++] = (uint8_t)note;
    if (ncurc[t] < HELD_MAX) curc[t][ncurc[t]++] = (uint8_t)note;
}
static void held_del(int t, int note)
{
    int i, j;
    for (i = 0; i < nheld[t]; i++)
        if (held[t][i] == note) {
            for (j = i + 1; j < nheld[t]; j++) held[t][j - 1] = held[t][j];
            nheld[t]--;
            return;
        }
}
/* where a new note glides from (a note, -1: no glide). MONO: the key held last, else (SLIDE ALWAYS) the note before.
 * POLY: each note of a chord from the nearest note of the chord before (SLIDE LEGATO: only while a key is held). */
static int glide_from(int t, int note)
{
    const uint8_t *c;
    int n, i, best = -1, bd = 999;
    if (!tr_glide[t] || tr_engine[t] == KIT_ENGINE_DRUMS) return -1;
    if (tr_slide[t] == KIT_SLIDE_LEGATO && !nheld[t]) return -1;
    if (tr_vmode[t] != KIT_VMODE_POLY) {
        best = nheld[t] ? held[t][nheld[t] - 1] : ncurc[t] ? curc[t][ncurc[t] - 1] : -1;
        return best == note ? -1 : best;
    }
    if (new_chord(t)) { c = curc[t]; n = ncurc[t]; }
    else { c = lastc[t]; n = nlastc[t]; }
    for (i = 0; i < n; i++) {
        int d = c[i] > note ? c[i] - note : note - c[i];
        if (c[i] != note && d < bd) { bd = d; best = c[i]; }
    }
    return best;
}
static int32_t gstep_of(int32_t diffq, int ms)    /* 1/4096 semitones a KIT_BLOCK so the slide takes ms (|diff| < 2^19) */
{
    int32_t d = diffq < 0 ? -diffq : diffq, per = (int32_t)ms * 44, s;
    if (ms <= 0 || !d) return 0;
    s = (d * KIT_BLOCK + per - 1) / per;
    return s < 1 ? 1 : s;
}
static voice_t *basic_mono(int t)                 /* the track's sounding Basic voice: gated first, then the newest */
{
    voice_t *v = 0;
    int i;
    for (i = 0; i < KIT_NVOICES; i++)
        if (vs[i].active && !vs[i].drum && vs[i].track == t && (!v || (vs[i].gate && !v->gate) || (vs[i].gate == v->gate && vs[i].age > v->age)))
            v = &vs[i];
    return v;
}

KIT_SMALL static void kit_track_note_on_(int t, int note, int vel)
{
    int from = -1, mono = 0, legato = 0;
    voice_t *v = 0;
    uint32_t k;
    int i;
    int env = (vel & KIT_VEL_ENV) != 0;             /* API 52: an ENV note: the track's ENV pad at this pitch */
    vel &= 127;
    if (!okt(t) || note < 0 || note > 127)
        return;
    kit__duck_hit(t, note);                     /* DUCK (D-340): the tracks listening to this one dip */
    if (!tr_level[t]) return;                        /* API 26: the fader down, nothing starts */
    vel = vel * tr_level[t] / 10;
    if (vel < 1) vel = 1;
    if (vel > 127) vel = 127;
    sus_held[t][note >> 5] &= ~(1u << (note & 31));   /* played again: no longer waiting for the pedal */
    k = kit__lock();
    tr_live[t] = (uint8_t)!kit__bg;
    kit__voc_note(t);                               /* VOCODER (D-319): a note starts the voice */
    if (kit__scr_note(t, note, vel)) { kit__unlock(k); return; }   /* SCRATCH (D-321): the turntable's hand */
    if (tr_engine[t] != KIT_ENGINE_DRUMS) {           /* API 27: where it glides from, and mono */
        from = glide_from(t, note);
        mono = tr_vmode[t] != KIT_VMODE_POLY;
        legato = tr_vmode[t] == KIT_VMODE_LEGATO && nheld[t] > 0;
        held_add(t, note);
    }
    if (is_part(t)) {
        /* A second BS2 key retunes the existing mono voice, including during release. */
        int reuse = tr_engine[t] == KIT_ENGINE_BS2 && voices_on(t);
        uni_cap = 0;
        if (!reuse && !has_note(t, note) && !make_room(t, 0)) { kit__unlock(k); return; }
        kit__obv_cap[t] = (uint8_t)uni_cap;
        kit__eng_note_glide(t, note, vel, from >= 0 ? from * 16 : -1, tr_glide[t], mono, legato);
        kit__unlock(k);
        return;
    }
    if (mono && (v = basic_mono(t)) != 0) {           /* one voice: it takes the note; the others let go */
        for (i = 0; i < KIT_NVOICES; i++)
            if (&vs[i] != v && vs[i].active && !vs[i].drum && vs[i].track == t) { vs[i].gate = 0; vs[i].stage = 3; }
        v->note = (uint8_t)note;
        v->vel = (uint8_t)vel;
        v->gate = 1;
        v->age = ++ages;
        v->inc = KIT_NOTE_INC[note];
        if (!legato) v->stage = 1;                    /* MONO: a new attack from where the sound is */
        v->gstep = from >= 0 ? gstep_of((note << 12) - v->curq, tr_glide[t]) : 0;
        if (!v->gstep) v->curq = note << 12;
        kit__unlock(k);
        return;
    }
    v = 0;
    int extra = 0;
    if (tr_engine[t] == KIT_ENGINE_DRUMS) {
        int pad = env ? tr_env_pad[t] : kit_drum_pad_of(note);
        if (tr_smp[t][pad].len) extra = sample_extra(&se_pad[t][pad]);
    }
    if (!has_note(t, note) && !make_room(t, extra)) {
        kit__unlock(k);
        return;
    }
    for (i = 0; i < KIT_NVOICES && !v; i++)          /* the same note on this track: retrigger it */
        if (vs[i].active && vs[i].track == t && vs[i].note == note)
            v = &vs[i];
    for (i = 0; i < KIT_NVOICES && !v; i++)          /* a free voice (make_room made sure there is one) */
        if (!vs[i].active)
            v = &vs[i];
    if (!v) {
        kit__unlock(k);
        return;
    }
    if (!(v->active && v->note == note)) {
        v->ph = 0;
        v->env = 0;
        v->prev = 0;
    }
    v->note = (uint8_t)note;
    v->track = (uint8_t)t;
    v->vel = (uint8_t)vel;
    v->gate = 1;
    v->stage = 1;
    v->age = ++ages;
    v->noise = 0x9E3779B9u ^ ages;
    if (tr_engine[t] == KIT_ENGINE_DRUMS) {      /* the pad's sound: the track's kit, or the one put on it */
        int pad = env ? tr_env_pad[t] : kit_drum_pad_of(note), kit, vi = (int)(v - vs);
        if (!tr_pads_init) pads_init();
        dr_pitch = env ? cents_q16(note * 100 - tr_env_root[t]) : tr_pad[t][pad].fine ? cents_q16(tr_pad[t][pad].fine) : 65536u;
        kit = tr_pad[t][pad].kit < 0 ? tr_preset[t] : tr_pad[t][pad].kit;
        drum_start(vi, kit, tr_pad[t][pad].src, tr_pad[t][pad].tune, tr_pad[t][pad].decay);
        int back = !env && note >= KIT_DRUM_BACK && note < KIT_DRUM_BACK + KIT_DRUM_PADS;   /* API 113: the other way round */
        int tune = tr_pad[t][pad].tune + (!env && note < KIT_DRUM_UP + KIT_DRUM_PADS ? 12 : 0);   /* and an octave up */
        if (tr_smp[t][pad].len && (tr_smp[t][pad].rev & 1) != back && tr_smp[t][pad].rn)   /* a slice on this key, backwards (API 51) */
            drum_start_rev(vi, tr_smp[t][pad].data, tr_smp[t][pad].start, tr_smp[t][pad].len, tr_smp[t][pad].roff, tune, tr_pad[t][pad].decay, tr_smp[t][pad].gain ? tr_smp[t][pad].gain : 256);
        else if (tr_smp[t][pad].len)            /* a slice on this key (API 49) */
            drum_start_adpcm(vi, tr_smp[t][pad].data, tr_smp[t][pad].start, tr_smp[t][pad].len, &tr_smp[t][pad].st, tune, tr_pad[t][pad].decay, tr_smp[t][pad].gain ? tr_smp[t][pad].gain : 256);
        dr_pitch = 65536u;
        {   /* the pad's shape (API 45): its level and velocity, its envelope, its group, its reverb send */
            int g = env ? 0 : tr_shape[t][pad].group;   /* ENV: a chord's notes do not stop each other */
            drum_shape(vi, tr_shape[t][pad].gain, env ? 100 : tr_shape[t][pad].vel, vel, tr_shape[t][pad].att, tr_shape[t][pad].hold, tr_shape[t][pad].dec, g, tr_shape[t][pad].reverb,
                       tr_shape[t][pad].ps, tr_shape[t][pad].cs, tr_shape[t][pad].ds);
            lp_start(vi, t, pad);
            se_start(vi, t, pad, tr_smp[t][pad].len != 0);
            if (g)                                  /* a mute group: the others of it stop, in 5 ms */
                for (i = 0; i < KIT_NVOICES; i++)
                    if (i != vi && vs[i].active && vs[i].drum && vs[i].track == t && dv[i].group == g) drum_cut(i);
        }
        v->drum = 1;
        v->env = ONE;
        v->stage = 2;
    } else {
        v->drum = 0;
        v->inst = tr_inst[t];
        v->inc = KIT_NOTE_INC[note];
        v->curq = (from >= 0 ? from : note) << 12;     /* API 27: it glides from there */
        v->gstep = from >= 0 ? gstep_of((note << 12) - v->curq, tr_glide[t]) : 0;
        if (!v->gstep) v->curq = note << 12;
    }
    v->active = 1;
    kit__unlock(k);
}
void kit_track_note_on(int t, int note, int vel)
{
    KIT_MAIN_IN();
    kit_track_note_on_(t, note, vel);
    KIT_MAIN_OUT();
}

static void kit_track_note_off_(int t, int note)
{
    uint32_t k;
    int i;
    if (!okt(t) || kit__scr_off(t, note))       /* SCRATCH (D-321): the turntable's key let go */
        return;
    if (sus_on[t] && note >= 0 && note < 128) {     /* the pedal is down: it waits */
        sus_held[t][note >> 5] |= 1u << (note & 31);
        return;
    }
    k = kit__lock();
    if (note >= 0 && note < 128 && tr_engine[t] != KIT_ENGINE_DRUMS) {
        held_del(t, note);
        if (tr_vmode[t] != KIT_VMODE_POLY && nheld[t]) {   /* mono: back to the key still held, no new attack */
            int back = held[t][nheld[t] - 1];
            voice_t *v = is_part(t) ? 0 : basic_mono(t);
            if (is_part(t) ? kit__eng_retarget(t, note, back, tr_glide[t]) : (v && v->gate && v->note == note)) {
                if (v) {
                    v->note = (uint8_t)back;
                    v->inc = KIT_NOTE_INC[back];
                    v->gstep = gstep_of((back << 12) - v->curq, tr_glide[t]);
                    if (!v->gstep) v->curq = back << 12;
                }
                kit__unlock(k);
                return;
            }
        }
    }
    kit__eng_note_off(t, note);
    for (i = 0; i < KIT_NVOICES; i++)
        if (vs[i].active && vs[i].gate && vs[i].track == t && vs[i].note == note) {
            vs[i].gate = 0;
            if (!vs[i].drum)                        /* a drum rings out */
                vs[i].stage = 3;
        }
    kit__unlock(k);
}
void kit_track_note_off(int t, int note)
{
    KIT_MAIN_IN();
    kit_track_note_off_(t, note);
    KIT_MAIN_OUT();
}

static void kit_track_notes_off_(int t)
{
    uint32_t k;
    int i;
    if (!okt(t))
        return;
    for (i = 0; i < 4; i++)
        sus_held[t][i] = 0;
    nheld[t] = 0;                                    /* API 27: nothing held any more */
    kit__scr_off(t, -1);
    k = kit__lock();
    kit__eng_all_off(t);
    for (i = 0; i < KIT_NVOICES; i++)
        if (vs[i].active && vs[i].track == t) {
            vs[i].gate = 0;
            if (!vs[i].drum)
                vs[i].stage = 3;
        }
    kit__unlock(k);
}
void kit_track_notes_off(int t)
{
    KIT_MAIN_IN();
    kit_track_notes_off_(t);
    KIT_MAIN_OUT();
}

void kit_note_on(int note, int vel) { kit_track_note_on(0, note, vel); }
void kit_note_off(int note) { kit_track_note_off(0, note); }
static void kit_all_notes_off_(void)
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++)
        kit_track_notes_off(t);
}
void kit_all_notes_off(void)
{
    KIT_MAIN_IN();
    kit_all_notes_off_();
    KIT_MAIN_OUT();
}

static inline __attribute__((always_inline)) int32_t sine(uint32_t ph)
{
    uint32_t i = ph >> 22, f = (ph >> 6) & 0xFFFFu;
    int32_t a = KIT_SINE[i], b = KIT_SINE[i + 1];
    return a + (((b - a) * (int32_t)f) >> 16);
}

/* x (Q30, >= 0) * m (Q16) without a 64-bit multiply (felucca-bsp docs/CPU.md: keep those out) */
static inline uint32_t qmul(int32_t x, uint32_t m) { return (((uint32_t)x >> 14) * m) >> 2; }

static int32_t env_next(voice_t *v, const inst_t *in, int inst)
{
    int32_t e = v->env;
    if (v->stage == 1) {
        e += attack_step[inst];
        if (e >= ONE) { e = ONE; v->stage = 2; }
    } else if (v->stage == 2) {
        if (e > in->sustain)
            e = in->sustain + (int32_t)(qmul(e - in->sustain, in->decay_mul));
        if (in->sustain == 0 && e < (ONE >> 14)) { e = 0; v->active = 0; }
    } else {
        e = (int32_t)qmul(e, in->release_mul);
        if (e < (ONE >> 14)) { e = 0; v->active = 0; }
    }
    return e;
}

static void kit_track_sustain_(int t, int on)
{
    int n;
    if (!okt(t) || sus_on[t] == (on != 0))
        return;
    sus_on[t] = (uint8_t)(on != 0);
    if (on)
        return;
    for (n = 0; n < 128; n++)                   /* the pedal lifts: what was let go stops now */
        if (sus_held[t][n >> 5] >> (n & 31) & 1u) {
            sus_held[t][n >> 5] &= ~(1u << (n & 31));
            kit_track_note_off(t, n);
        }
}
void kit_track_sustain(int t, int on)
{
    KIT_MAIN_IN();
    kit_track_sustain_(t, on);
    KIT_MAIN_OUT();
}

/* ---- the FX (D-055): a compressor worked out once a block, a soft clip from a table, one-pole filters ---- */
static int32_t log2q8(uint32_t x)               /* log2(x), Q8 (x >= 1); the mantissa linear: within 0.09 */
{
    int n = 0;
    uint32_t y = x;
    while (y >= 2) { y >>= 1; n++; }
    return (n << 8) + (int32_t)(((x << (31 - n)) >> 23) & 0xFFu);
}
static int32_t exp2neg_q15(int32_t v)          /* 2^(-v / 256), Q15 (v >= 0); the fraction linear */
{
    int k = v >> 8, f = v & 0xFF;
    if (k > 14) return 0;
    return (int32_t)((32768u >> k) * (uint32_t)(512 - f) >> 9);
}
static int32_t soft(int32_t x, int drive_q8, int32_t norm_q15)   /* x Q15: tanh(drive x) / tanh(drive), by the table */
{
    int32_t u = x * drive_q8 >> 8, idx, fr, a, b;  /* u: Q15, -2..2 is -65536..65536 */
    if (u > 65535) u = 65535;
    if (u < -65535) u = -65535;
    idx = (u + 65536) >> 9;                     /* 0..255 */
    fr = (u + 65536) & 511;
    a = SOFT[idx]; b = SOFT[idx + 1];
    return ((a + ((b - a) * fr >> 9)) * norm_q15) >> 15;
}
typedef struct { int16_t thr; uint8_t ratio, att, rel; uint16_t makeup; uint16_t drive, norm; uint16_t lp, hp; uint8_t crush; } fx_t;
/* threshold (of 32767), ratio, attack and release (Q8 a block), makeup (Q8), soft clip drive (Q8; 0 none) and its
 * 1/tanh(drive) (Q15), low-pass and high-pass (Q15 one-pole; 0 none), bits kept (0 all) */
static const fx_t FXS[KIT_NFX] = {               /* makeup: the lab's, and the browser compressor's own (0.6 of its reduction at 0 dB) */
    { 0, 0, 0, 0, 256, 0, 0, 0, 0, 0 },
    { 1642, 4, 15, 2, 1771, 0, 0, 0, 0, 0 },                /* Punch: -26 dB, 4:1, 12 ms, 120 ms; x1.8 and +11.7 dB */
    { 2603, 6, 51, 2, 1987, 410, 35470, 0, 0, 0 },          /* MPC: -22 dB, 6:1, 3 ms, 90 ms; x2.2 and +11 dB; tanh(1.6) */
    { 4125, 3, 18, 1, 819, 0, 0, 15500, 524, 6 },           /* Lofi: 24 steps, 4.6 kHz, 110 Hz, -18 dB 3:1; x1.4 and +7.2 dB */
    { 3277, 2, 9, 1, 765, 563, 33520, 24400, 0, 0 },        /* Tape: tanh(2.2), 9.5 kHz, -20 dB 2.5:1; x1.3 and +7.2 dB */
};
/* the FX work in the lab's units (Q15: a full hit, a snare at velocity 127, near 1.0 = 25200 in the mix), so its
 * thresholds and drives mean what they meant there, then go back */
#define FX_IN 332                               /* x 1.30, Q8 */
static void fx_block(int t, int32_t *mix)
{
    const fx_t *f = &FXS[tr_fx[t]];
    int32_t *x = fxbuf[t], peak = 0, g0 = fxs[t].gain ? fxs[t].gain : 32768, g1, dg, g;
    int j, fx = tr_fx[t];
    for (j = 0; j < KIT_BLOCK; j++) {
        int32_t a;
        x[j] = x[j] * FX_IN >> 8;               /* into the lab's units */
        a = x[j] < 0 ? -x[j] : x[j];
        if (a > peak) peak = a;
    }
    if (peak > fxs[t].env) fxs[t].env += (peak - fxs[t].env) * f->att >> 8;   /* the envelope: fast up, slow down */
    else fxs[t].env += (peak - fxs[t].env) * f->rel >> 8;
    g1 = 32768;
    if (f->thr && fxs[t].env > f->thr) {        /* above the threshold: down by (1 - 1/ratio) of the excess, in dB */
        int32_t over = log2q8((uint32_t)fxs[t].env) - log2q8((uint32_t)f->thr);
        g1 = exp2neg_q15(over * (f->ratio - 1) / f->ratio);
    }
    fxs[t].gain = g1;
    dg = (g1 - g0) / KIT_BLOCK;
    g = g0;
    for (j = 0; j < KIT_BLOCK; j++) {           /* the lab's order: Punch comp; MPC comp, clip; Lofi crush, band, comp; Tape clip, low-pass, comp */
        int32_t u = x[j];
        if (u > 131071) u = 131071;
        if (u < -131071) u = -131071;
        if (fx == KIT_FX_LOFI) u = ((u * 48 + 32768) >> 16) * 1365;   /* 24 steps a side (Math.round(x * 24) / 24) */
        if (fx == KIT_FX_TAPE) u = soft(u, f->drive, f->norm);
        if (f->lp) { fxs[t].lp += ((u - fxs[t].lp) * (int32_t)f->lp) >> 15; u = fxs[t].lp; }
        if (f->hp) { fxs[t].hp += ((u - fxs[t].hp) * (int32_t)f->hp) >> 15; u -= fxs[t].hp; }
        u = (u >> 2) * (g >> 2) >> 11;          /* the compressor's gain (Q15), within 32 bits */
        u = u * f->makeup >> 8;
        if (fx == KIT_FX_MPC) u = soft(u, f->drive, f->norm);
        if (fx == KIT_FX_LOFI && peak) {        /* vinyl: sparse crackle under the drums */
            uint32_t r = fxs[t].crackle * 1664525u + 1013904223u;
            fxs[t].crackle = r;
            if ((r >> 20) < 2) u += (int32_t)(r & 0x3FFF) - 8192;
        }
        if (u > 59600) u = 59600;               /* the lab's ceiling: its output (x 0.55) clipped at 1.0 */
        if (u < -59600) u = -59600;
        mix[j] += u * 197 >> 8;                 /* back into the mix's units (256 / FX_IN, without a division) */
        g += dg;
    }
}

/* ---- the kit's effects (API 47, D-129): the lab's PUNCH and COLOR, in its units (1.0 = 32768), 32-bit only ---- */
static const uint16_t DFX_THR[11] = { 32767, 23198, 16423, 11627, 8231, 5827, 4125, 2920, 2067, 1464, 1036 };   /* -3 dB a step */
static const uint16_t DFX_MAKE[11] = { 256, 301, 354, 416, 489, 575, 676, 794, 933, 1097, 1289 };   /* +1.4 dB a step, Q8 */
static const uint8_t DFX_ATT[3] = { 131, 22, 6 }, DFX_REL[3] = { 3, 2, 1 };   /* a block (0.73 ms): 1, 8, 30 ms up; 60, 120, 250 ms down (Q8) */
static const uint16_t DFX_NORM[11] = { 32768, 36203, 33992, 33212, 32930, 32827, 32790, 32776, 32771, 32769, 32768 };   /* 1/tanh(1+c/2) */
static int32_t dfx_lerp(const uint16_t *tb, int a)   /* a table of the eleven steps 0..10 at an amount 0..100 (D-374): exact at x10 */
{
    int i = a / 10, f = a % 10;
    return i >= 10 ? tb[10] : tb[i] + ((int32_t)tb[i + 1] - tb[i]) * f / 10;
}
static int32_t dfx_lp(int f)                    /* a one-pole low-pass at f Hz, Q15: w / (1 + w) */
{
    int32_t w = f * 4669 / 1000;
    return w * 32768 / (32768 + w);
}
static int32_t dfx_step(int32_t u, int q)       /* round(x q) / q: q steps a side */
{
    int32_t st = 32768 / q;
    return (u >= 0 ? (u + st / 2) / st : -((-u + st / 2) / st)) * st;
}
static void dfx_punch(int t, int32_t *x, int32_t *dst)
{
    const kit_drum_fx_t *f = &dfx[t];
    int32_t peak = 0, g0 = dfs[t].gain ? dfs[t].gain : 32768, g1 = 32768, dg, g;
    int j;
    for (j = 0; j < KIT_BLOCK; j++) {
        int32_t a;
        x[j] = x[j] * FX_IN >> 8;
        a = x[j] < 0 ? -x[j] : x[j];
        if (a > peak) peak = a;
    }
    if (f->comp) {                              /* the compressor: -3 dB, 2 + 0.6 ratio and +1.4 dB makeup in 10 (D-374: 0..100) */
        int r100 = 200 + f->comp * 6;
        int32_t thr = dfx_lerp(DFX_THR, f->comp);
        dfs[t].env += (peak - dfs[t].env) * (peak > dfs[t].env ? DFX_ATT[f->speed] : DFX_REL[f->speed]) >> 8;
        if (dfs[t].env > thr) {
            int32_t over = log2q8((uint32_t)dfs[t].env) - log2q8((uint32_t)thr);
            g1 = exp2neg_q15(over * (r100 - 100) / r100);
        }
    }
    dfs[t].gain = g1;
    dg = (g1 - g0) / KIT_BLOCK;
    g = g0;
    for (j = 0; j < KIT_BLOCK; j++) {
        int32_t u = x[j];
        if (u > 131071) u = 131071;
        if (u < -131071) u = -131071;
        if (f->comp) { u = (u >> 2) * (g >> 2) >> 11; u = u * dfx_lerp(DFX_MAKE, f->comp) >> 8; }
        if (f->clip) {                          /* the clipper: soft tanh(k x) / tanh(k), or hard clamp(k x) x 0.9; k = 1 + c / 2 */
            int k8 = 256 + f->clip * 64 / 5;
            if (f->shape) { u = u * k8 >> 8; if (u > 32767) u = 32767; if (u < -32767) u = -32767; u = u * 29491 >> 15; }
            else u = soft(u, k8, dfx_lerp(DFX_NORM, f->clip));
        }
        if (u > 59600) u = 59600;
        if (u < -59600) u = -59600;
        dst[j] += u * 197 >> 8;
        g += dg;
    }
}
static void dfx_color(int t, int32_t *x, int32_t *dst)
{
    const kit_drum_fx_t *f = &dfx[t];
    int32_t tl = f->tape ? dfx_lp(12000 - f->tape * 60) : 0, ll = f->lofi ? dfx_lp(9000 - f->lofi * 60) : 0;   /* amounts 0..100 (D-374) */
    int32_t td = 256 + f->tape * 51 / 10, dd = 256 + f->drive * 154 / 10;   /* tape: tanh((1 + 2a) x); drive: tanh(k x), k = 1 + 0.6 d */
    int lq = 40 - f->lofi * 3 / 10, cq = 16 - f->crush * 13 / 100;
    int j;
    if (cq < 2) cq = 2;
    for (j = 0; j < KIT_BLOCK; j++) {
        int32_t u = x[j] * FX_IN >> 8;
        if (u > 65535) u = 65535;
        if (u < -65535) u = -65535;
        if (f->tape) { u = soft(u, td, 32768) * 27853 >> 15; dfs[t].tlp += ((u - dfs[t].tlp) >> 1) * tl >> 14; u = dfs[t].tlp; }   /* x 0.85 */
        if (f->lofi) { u = dfx_step(u, lq); dfs[t].llp += ((u - dfs[t].llp) >> 1) * ll >> 14; u = dfs[t].llp; }
        if (f->drive) u = soft(u, dd, 32768) * 29491 >> 15;   /* x 0.9 (tanh(k) about 1) */
        if (f->crush) u = dfx_step(u, cq);
        dst[j] += u * 197 >> 8;
    }
}
static int dfx_punch_on(int t) { return dfx[t].comp || dfx[t].clip; }
static int dfx_color_on(int t) { return dfx[t].tape || dfx[t].lofi || dfx[t].drive || dfx[t].crush; }

/* MASTER's bottom 3 % is silence (D-139): on an FM-1 the knob turned fully down does not read 0, and the sound went on */
#define KIT_POT_SILENT 31
static volatile int32_t master_gain = 1023;
int32_t kit__master_gain(void) { return master_gain; }   /* API 59: the monitored input follows MASTER too (#63) */
volatile uint8_t kit__main_busy;                 /* D-246: the main loop is changing the voices or the song */
/* D-362 (the owner, 2026-12-25: "Do the Loom improvements with the voices of all synths and use the cores"): whole
 * tracks on the second core, as LOOM-8 shares its voices out between the cores. A track's work (its synth, then its FX,
 * DRIVE and sends) touches its own state and adds into the mix, the GLITCH bus and the buses' inputs; the second core's
 * tracks add into their own (tk_mix1, tk_gbuf1, fxbus.c's second set), which the first adds in once both are done:
 * integer sums, so the same samples as one core in any split. Kept on the first core: the drums and Basic tracks (their
 * voices render in the first core's loop), SCRATCH's track (D-505: VOCODER's may go to either core with its own work
 * counted in its track: the two share sfx_mem but never run together), and the engines
 * whose tracks share a scratch go to one core together (the Juno's mix and chorus buffers, Phase's fold, Grain's pool).
 * While the second core has tracks, the voice splits inside a track stay on one core (kit__c2_tracks: the second core
 * takes one job at a time) */
volatile uint8_t kit__c2_tracks;
static uint8_t tk_routed[KIT_NTRACKS], tk_sends[KIT_NTRACKS];
static unsigned tk_gm, tk_mask1;
static int tk_vt, tk_sct;
static int32_t *tk_mix0, *tk_gbuf0, *tk_tb0;
static int32_t tk_mix1[KIT_RBLOCK] KIT_LOWRAM, tk_gbuf1[KIT_RBLOCK] KIT_LOWRAM, tk_tb1[KIT_BLOCK];   /* (the second core's sums: a pass) */
static int32_t tk_sd[2][KIT_BLOCK];             /* D-408: a stereo sound's L - R, a block, on each core */
static void track_work(int i, int32_t *mix, int32_t *gbuf, int32_t *tb, int core)   /* track i's block, in order */
{
    int j;
    int32_t *out = tk_gm >> i & 1u ? gbuf : mix;
    kit__lfo_k[i] = (uint8_t)(kit__fx_off[core & 1] / KIT_BLOCK);   /* D-478: its block of the pass's LFO clock */
    if (is_part(i)) {                           /* an engine's track's block begins (the voices' tracks: synth_render) */
        if (mod_depth[i]) lfo_ph[i] = (uint16_t)(lfo_ph[i] + LFO_INC);
        if (tk_routed[i]) for (j = 0; j < KIT_BLOCK; j++) fxbuf[i][j] = 0;
    }
    if (tk_routed[i]) {                         /* its FX, then into the mix (and the bus: D-093) */
        if (i == tk_sct) kit__scr_block(i, fxbuf[i]);   /* SCRATCH (D-321): the turntable */
        if (i == tk_vt && !tk_sends[i]) {       /* VOCODER (D-319): the engine too, then the synth sings the voice */
            kit__eng_render_part(i, fxbuf[i], KIT_BLOCK);
            kit__voc_block(i, fxbuf[i]);
        }
        if (!tk_sends[i]) {
            if (tr_fx[i]) fx_block(i, out);
            else for (j = 0; j < KIT_BLOCK; j++) out[j] += fxbuf[i][j];   /* routed for GLITCH alone */
        } else {
            int32_t *sd = tk_sd[core & 1];
            if (!tr_fx[i] && i != tk_vt) { for (j = 0; j < KIT_BLOCK; j++) sd[j] = 0; kit__side_dst[i] = sd; }
            kit__eng_render_part(i, fxbuf[i], KIT_BLOCK);
            kit__side_dst[i] = 0; if (kit__side_got[i]) { kit__side_got[i] = 0; kit__track_side(i, sd, core); }   /* D-408: set only while armed */
            if (i == tk_vt) kit__voc_block(i, fxbuf[i]);   /* VOCODER (D-319): the synth sings the voice */
            if (tr_fx[i]) {
                for (j = 0; j < KIT_BLOCK; j++) tb[j] = 0;
                fx_block(i, tb);
                kit__fx_track(i, tb, out, core);
            } else
                kit__fx_track(i, fxbuf[i], out, core);
        }
    }
    if (!tk_sends[i] && i != tk_vt) {           /* (the singing track: rendered above) */
        int32_t *sd = tk_sd[core & 1];
        if (!tk_routed[i]) { for (j = 0; j < KIT_BLOCK; j++) sd[j] = 0; kit__side_dst[i] = sd; }   /* D-420: stereo here too */
        kit__eng_render_part(i, out, KIT_BLOCK);
        kit__side_dst[i] = 0; if (kit__side_got[i]) { kit__side_got[i] = 0; kit__track_side(i, sd, core); }
    }
}
/* D-478: an engine's track, its blocks of the pass one after another (its code stays in the flash cache) */
static void track_pass(int i, int32_t *mix, int32_t *gbuf, int32_t *tb, int core)
{
    int s;
    for (s = 0; s < KIT_RBLOCK; s += KIT_BLOCK) {
        kit__fx_off[core & 1] = s;
        track_work(i, mix + s, gbuf + s, tb, core);
    }
}
static void tracks_c1(uint32_t mask)            /* the second core's job: its tracks into its own sums */
{
    int i, j;
    for (j = 0; j < KIT_RBLOCK; j++) tk_mix1[j] = tk_gbuf1[j] = 0;
    for (i = 0; i < KIT_NTRACKS; i++)
        if (mask >> i & 1u) track_pass(i, tk_mix1, tk_gbuf1, tk_tb1, 1);
}
/* the engines whose voices split inside a track (D-247, D-254, D-293): with the second core on tracks they cost twice */
#define TK_PHASE 2                              /* the native engines' numbers: 1 Analog .. 6 Noise */
static int tk_splits(int e)
{
    return (e >= 1 && e <= 6 && e != TK_PHASE)  /* the natives: Analog, Lo-fi, Trio, Organ, Noise (not Phase) */
        || e == KIT_ENGINE_FMINI || e == KIT_ENGINE_JUNO || e == KIT_ENGINE_CF_VA || e == KIT_ENGINE_OBERVAVE || e == KIT_ENGINE_TINE;
}
/* which tracks go to the second core, from the voices' budget (pcost, vcost): the groups that must stay together are
 * placed whole, heaviest first, on the lighter core; none when one core alone does better with the voice splits
 * (a single heavy track: its voices share out as before) */
/* the tracks' time on the FM-1 (the voices' budget's tenths), and in *mask the tracks the second core takes: te, ne a
 * note to come (ne more voices on track te; -1 none). One core with the voices split inside each track ("legacy"),
 * or whole tracks on two (a splitting engine's voice then at twice its split cost, as D-297 measured one note alone),
 * whichever is less; test (the host's FM1_TRACKS_SPLIT) 2: every track the second core may take */
static int tc_cost[KIT_NTRACKS], tc_grp[KIT_NTRACKS];   /* #418: the last plan's track costs and groups */
static int tracks_cost(int te, int ne, int test, unsigned *maskp)
{
    int load[2], g, t, legacy = 0, cost[KIT_NTRACKS], grp[KIT_NTRACKS], gcost[KIT_NTRACKS];
    unsigned gmask[KIT_NTRACKS], mask = 0;
    int vw = kit__voc_cost();                   /* VOCODER: any core (SCRATCH, which shares its memory, is then off) */
    load[0] = load[1] = 0;
    legacy = vw;
    for (t = 0; t < KIT_NTRACKS; t++) {
        int e = tr_engine[t], n = voices_on(t) + (t == te ? ne : 0);
        int c = n ? pcost(t) + n * vcost(t) * (tk_splits(e) && n >= 2 ? 2 : 1) : 0;
        if (t == tk_vt) c += vw;                /* the singing track carries the vocoder's own work with it */
        cost[t] = c;
        legacy += n ? pcost(t) + n * vcost(t) : 0;
        if (e == KIT_ENGINE_BASIC || e == KIT_ENGINE_DRUMS || t == tk_sct) { load[0] += c; grp[t] = -1; }
        else grp[t] = e == KIT_ENGINE_JUNO || e == TK_PHASE || e == KIT_ENGINE_GRAIN ? 100 + e : t;
    }
    for (g = 0; g < KIT_NTRACKS; g++) { gcost[g] = 0; gmask[g] = 0; }
    for (t = 0; t < KIT_NTRACKS; t++) {         /* the groups: a track alone, or all of an engine's that share */
        int k;
        if (grp[t] < 0 || !cost[t]) continue;
        for (k = 0; k < t; k++) if (grp[k] == grp[t] && cost[k]) break;
        gcost[k] += cost[t];
        gmask[k] |= 1u << t;
    }
    for (;;) {                                  /* heaviest group first, onto the lighter core */
        int best = -1;
        for (g = 0; g < KIT_NTRACKS; g++)
            if (gmask[g] && (best < 0 || gcost[g] > gcost[best])) best = g;
        if (best < 0) break;
        if (test == 2 || load[1] < load[0]) { load[1] += gcost[best]; mask |= gmask[best]; }
        else load[0] += gcost[best];
        gmask[best] = 0;
    }
    for (t = 0; t < KIT_NTRACKS; t++) { tc_cost[t] = cost[t]; tc_grp[t] = grp[t]; }
    g = load[0] > load[1] ? load[0] : load[1];
    if (mask && (test == 2 || g < legacy)) { *maskp = mask; return g - vw; }   /* (the budget counts the vocoder apart) */
    *maskp = 0;
    return legacy - vw;
}
/* #418 (LOOM-8's prior art, app/engine.c ws_take0/ws_take1): the second core's tracks are not fixed ahead. The movable
 * groups (as tracks_cost makes them) wait in a list, heaviest first; the second core takes from the top, the first from
 * the bottom once its own tracks are done, until they meet. No atomics: each writes its own count, syncs, then reads the
 * other's (one of two that took the same group sees it and gives it back; a group both gave back the first core does
 * after the wait). Used when no group carries more than half the work (else the voices split inside it, as before). */
static uint8_t tq_m[KIT_NTRACKS];
static int32_t tq_n;
static volatile int32_t tq_a, tq_b;
static int tq_take1(void)
{
    int32_t a = tq_a + 1;
    tq_a = a;
    kit__core_sync();
    if (a + tq_b > tq_n || a > KIT_NTRACKS) { tq_a = a - 1; kit__core_sync(); return -1; }
    return (int)a - 1;
}
static int tq_take0(void)
{
    int32_t b = tq_b + 1;
    tq_b = b;
    kit__core_sync();
    if (tq_a + b > tq_n) { tq_b = b - 1; kit__core_sync(); return -1; }
    return (int)(tq_n - b);
}
static void tracks_q1(uint32_t arg)             /* the second core's job: groups from the top, into its own sums */
{
    int g, i, j;
    (void)arg;
    for (j = 0; j < KIT_RBLOCK; j++) tk_mix1[j] = tk_gbuf1[j] = 0;
    while ((g = tq_take1()) >= 0)
        for (i = 0; i < KIT_NTRACKS; i++)
            if (tq_m[g] >> i & 1u) track_pass(i, tk_mix1, tk_gbuf1, tk_tb1, 1);
}
static unsigned tracks_plan(void)
{
    unsigned mask, all = 0;
    int test = kit__tracks_test();              /* (the host: plan as if the second core ran; 2: all it may take) */
    int g, t, k, gc[KIT_NTRACKS], total = 0, heavy = 0, pinned = 0;
    tq_n = 0;
    if (!test && !kit__core2_on()) return 0;
    if (test) { tracks_cost(-1, 0, test, &mask); return mask; }
    tracks_cost(-1, 0, 0, &mask);            /* (fills tc_cost, tc_grp: the tracks' costs and groups) */
    for (t = 0; t < KIT_NTRACKS; t++) total += tc_cost[t];
    for (t = 0; t < KIT_NTRACKS; t++) {         /* the groups, each once, by its first track */
        unsigned m = 0;
        int c = 0;
        if (tc_grp[t] < 0 || !tc_cost[t]) continue;
        for (k = 0; k < t; k++) if (tc_grp[k] == tc_grp[t] && tc_cost[k]) break;
        if (k < t) continue;
        for (k = t; k < KIT_NTRACKS; k++) if (tc_grp[k] == tc_grp[t] && tc_cost[k]) { m |= 1u << k; c += tc_cost[k]; }
        for (g = tq_n; g > 0 && gc[g - 1] < c; g--) { gc[g] = gc[g - 1]; tq_m[g] = tq_m[g - 1]; }
        gc[g] = c; tq_m[g] = (uint8_t)m; tq_n++;
        all |= m;
        if (c > heavy) heavy = c;
    }
    for (t = 0; t < KIT_NTRACKS; t++) if (tc_grp[t] < 0) pinned += tc_cost[t];   /* what the first core must keep */
    if (tq_n < 2 || 2 * heavy > total || 2 * pinned > total || tk_vt >= 0) {   /* one part carries most (the vocoder's own
                                                 * work is not in the table): as before */
        tq_n = 0;
        return mask;
    }
    return all;
}
static uint8_t lim_on = 1;                       /* LIMIT (API 99, D-398): on at every start */
static int32_t lim_g = 16384;                    /* the limiter's gain now, Q14 (16384: none) */
static volatile int32_t out_pk;                  /* the loudest output after MASTER since kit_out_meter, before the limiter */
static volatile uint8_t out_over;                /* turned down (LIMIT on) or clipped (off) since kit_out_meter */
#define LIM_CEIL 29204                           /* -1 dB of full scale */
void kit_out_limit(int on) { lim_on = (uint8_t)(on != 0); }
int kit_out_meter(int *over)
{
    int32_t p = out_pk;
    out_pk = 0;
    if (over) *over = out_over;
    out_over = 0;
    return p > 32767 ? 32767 : (int)p;
}
static uint32_t render_ms;                       /* the time of the render that follows (kit__render_at) */
void kit__render_at(uint32_t ms) { render_ms = ms; }
KIT_HOT static void synth_render(int16_t *out, int n, int st)
{
    static int32_t mixp[KIT_RBLOCK] KIT_LOWRAM, tb[KIT_BLOCK], gbufp[KIT_RBLOCK] KIT_LOWRAM;   /* gbuf: the glitched tracks' sum (D-313); a pass (D-478) */
    uint8_t punch[KIT_NTRACKS], color[KIT_NTRACKS], *routed = tk_routed, *sends = tk_sends;
    int handed = 0;
    int32_t *rev_p = kit__fx_rev_in(), *dly_p = kit__fx_dly_in();   /* (the pass's: a block's from s on) */
    int pot = kit__pot();
    int vol = volume < vol_limit ? volume : vol_limit;
    int32_t gain;
    /* Above the mute region, 1023 / (1023 - 31) is exactly 33 / 32. */
    if (pot >= 0) pot = pot <= KIT_POT_SILENT ? 0 : (pot - KIT_POT_SILENT) * 33 >> 5;
    gain = (int32_t)vol * (pot < 0 ? 1023 : pot) / 100;   /* 0..1023 */
    master_gain = gain;
    int b, i, j, s;
    unsigned gm = tk_gm = kit__gl_active() ? kit_glitch_tracks_of() : 0u;   /* GLITCH: these tracks go through its bus */
    int vt = tk_vt = kit__voc_track();           /* VOCODER: the track that sings (D-319), -1: none */
    int sct = tk_sct = kit__scr_track();         /* SCRATCH: the turntable's track (D-321), -1: none */
    /* Track controls are set outside the audio render. Reuse their routing for every block and voice. */
    for (i = 0; i < KIT_NTRACKS; i++) {
        sends[i] = (uint8_t)kit__fx_sends(i);
        routed[i] = (uint8_t)(tr_fx[i] || sends[i]);
        routed[i] = (uint8_t)(routed[i] || (gm >> i & 1u) || i == vt || i == sct);   /* VOCODER, SCRATCH: through it */
        punch[i] = (uint8_t)(dfx_punch_on(i) && !is_part(i));   /* (the kit's effects: the voices' tracks, below) */
        color[i] = (uint8_t)(dfx_color_on(i) && !is_part(i));
    }
    tk_mask1 = tracks_plan();                    /* D-362: which tracks the second core renders this time */
    {   uint32_t l = kit_audio_late();           /* R-1054: a half came late: the budget treats the FM-1 as full */
        if (l != late_seen) { late_seen = l; late_at = synth_now ? synth_now : 1u; } }
    for (b = 0; b < n; b += KIT_RBLOCK) {
        kit__duck_block();                      /* DUCK (D-340): before the tracks, so the faders follow */
        if (!kit__main_busy)                     /* the song player (D-246): its notes start in this pass */
            kit__seq_poll(render_ms + (uint32_t)b * 1000u / KIT_FS);
        for (j = 0; j < KIT_RBLOCK / KIT_BLOCK; j++) {   /* D-475: the song LFO clock, a step for each block of the pass */
            int bpm = 0, len = 0, fine = kit__seq_fine(&bpm, &len); kit__lfo_clock(fine, bpm, len, j); }
        for (j = 0; j < KIT_RBLOCK; j++)
            mixp[j] = 0;
        kit__fx_begin();
        if (gm) for (j = 0; j < KIT_RBLOCK; j++) gbufp[j] = 0;
        tk_mix0 = mixp; tk_gbuf0 = gbufp; tk_tb0 = tb;
        if (tk_mask1) {                             /* D-362: the second core's tracks, beside the first's */
            kit__c2_tracks = 1;
            tq_a = tq_b = 0;
            kit__core_sync();
            handed = kit__core2_run(tq_n ? tracks_q1 : tracks_c1, tk_mask1);
        }
        for (s = 0; s < KIT_RBLOCK; s += KIT_BLOCK) {   /* the voices' tracks (Basic, drums), a block at a time */
            int32_t *mix = mixp + s, *gbuf = gbufp + s, *rev_in = rev_p + s, *dly_in = dly_p + s;
            synth_now += KIT_BLOCK;
            kit__fx_off[0] = s;
            for (i = 0; i < KIT_NTRACKS; i++) {
                if (is_part(i)) continue;           /* (an engine's track: track_work, block by block) */
                if (mod_depth[i]) lfo_ph[i] = (uint16_t)(lfo_ph[i] + LFO_INC);
                if (routed[i])
                    for (j = 0; j < KIT_BLOCK; j++) fxbuf[i][j] = 0;
                if (punch[i]) for (j = 0; j < KIT_BLOCK; j++) dfx_pin[i][j] = 0;   /* the kit's effects' inputs (API 47) */
                if (color[i]) for (j = 0; j < KIT_BLOCK; j++) dfx_cin[i][j] = 0;
            }
            for (i = 0; i < KIT_NVOICES; i++) {
                voice_t *v = &vs[i];
                int32_t e0, e1, de, e, amp;
                uint32_t ph, inc;
                if (!v->active)
                    continue;
                e0 = v->env;
                amp = v->vel * 258;                            /* vel 127 -> ~32767 */
                ph = v->ph;
                inc = v->inc;
                if (v->drum) {                                 /* the drum kits (drums.c) */
                    int t = v->track;
                    if (!drum_play(i, routed[t] ? fxbuf[t] : mix, rev_in, punch[t] ? dfx_pin[t] : 0,
                                   color[t] ? dfx_cin[t] : 0, dly_in)) v->active = 0;
                    continue;
                }
                {
                    const inst_t *in = &INSTS[v->inst];
                    int32_t *dst = routed[v->track] ? fxbuf[v->track] : mix;
                    int pb = kit__track_pitch(v->track);
                    if (v->curq != v->note << 12) {      /* gliding (API 27): a step a block towards the note */
                        int32_t d = (v->note << 12) - v->curq, s = v->gstep ? v->gstep : 128 << 12;
                        v->curq = d > s ? v->curq + s : d < -s ? v->curq - s : v->note << 12;
                        inc = pitch_scale(KIT_NOTE_INC[v->curq >> 12], (v->curq >> 8) & 15);
                    }
                    if (pb) inc = pitch_scale(inc, pb);
                    e1 = env_next(v, in, v->inst);
                    v->env = e1;
                    de = ((e1 >> 15) - (e0 >> 15)) / KIT_BLOCK;   /* Q15 ramp per sample */
                    e = e0 >> 15;
                    for (j = 0; j < KIT_BLOCK; j++) {
                        int32_t s = (in->partial[0] * sine(ph)) >> 15;
                        if (in->partial[1]) s += (in->partial[1] * sine(ph * 2u)) >> 15;
                        if (in->partial[2]) s += (in->partial[2] * sine(ph * 3u)) >> 15;
                        if (in->partial[3]) s += (in->partial[3] * sine(ph * 4u)) >> 15;
                        s = (s * e) >> 15;
                        dst[j] += (s * amp) >> 15;
                        ph += inc;
                        e += de;
                    }
                }
                v->ph = ph;
            }
            for (i = 0; i < KIT_NTRACKS; i++) {          /* the kit's effects, once each, beside the keys' dry sound (API 47) */
                if (punch[i]) dfx_punch(i, dfx_pin[i], routed[i] ? fxbuf[i] : mix);
                if (color[i]) dfx_color(i, dfx_cin[i], routed[i] ? fxbuf[i] : mix);
            }
            for (i = 0; i < KIT_NTRACKS; i++)
                if (!is_part(i) && !(tk_mask1 >> i & 1u)) track_work(i, mix, gbuf, tb, 0);
        }
        for (i = 0; i < KIT_NTRACKS; i++)            /* then the engines' tracks, each its blocks in a row (D-478) */
            if (is_part(i) && !(tk_mask1 >> i & 1u)) track_pass(i, mixp, gbufp, tb, 0);
        if (tq_n && handed) {                       /* #418: then groups from the bottom, until the cores meet */
            int g;
            while ((g = tq_take0()) >= 0)
                for (i = 0; i < KIT_NTRACKS; i++)
                    if (tq_m[g] >> i & 1u) track_pass(i, mixp, gbufp, tb, 0);
        }
        if (tk_mask1) {
            if (!handed || kit__core2_wait() != 0) {
                if (tq_n) {                         /* not handed over, or dropped: what the first did not take, here */
                    int g;
                    for (j = 0; j < KIT_RBLOCK; j++) tk_mix1[j] = tk_gbuf1[j] = 0;
                    for (g = 0; g < tq_n - tq_b; g++)
                        for (i = 0; i < KIT_NTRACKS; i++)
                            if (tq_m[g] >> i & 1u) track_pass(i, mixp, gbufp, tb, 0);
                } else tracks_c1(tk_mask1);         /* not handed over, or dropped (one core from now on): here */
            } else if (tq_n) {                      /* a group both gave back: here */
                int g;
                kit__core_sync();
                for (g = tq_a; g < tq_n - tq_b; g++)
                    for (i = 0; i < KIT_NTRACKS; i++)
                        if (tq_m[g] >> i & 1u) track_pass(i, mixp, gbufp, tb, 0);
            }
            kit__c2_tracks = 0;
            for (j = 0; j < KIT_RBLOCK; j++) mixp[j] += tk_mix1[j];
            if (gm) for (j = 0; j < KIT_RBLOCK; j++) gbufp[j] += tk_gbuf1[j];
            kit__fx_merge();
        }
        for (s = 0; s < KIT_RBLOCK; s += KIT_BLOCK) {   /* the buses, the reverb and the output, a block at a time */
        int32_t *mix = mixp + s, *gbuf = gbufp + s, *rev_in = rev_p + s;
        kit__fx_off[0] = s;
        {
            const int32_t *rs = rev_in;
            int sent = 0, par, rv_handed = 0;
            /* Check groups of four in the 32-sample block to keep the empty-send scan cheap. */
            for (j = 0; j < KIT_BLOCK; j += 4) {
                if (rs[j] | rs[j + 1] | rs[j + 2] | rs[j + 3]) {
                    sent = 1;
                    break;
                }
            }
            if (sent && !rv_sent && !rv_level) rv_clear();     /* from silence, not an old tail */
            /* D-384: the tracks' reverb reads only their sends, never the mix (no whole-mix level): the second core runs
             * it into rv_out while this one does GLITCH, the chorus, the delay and the sound effects; added after them,
             * where it was added before: integers, the same samples */
            par = (sent || (rv_sent && rv_tail)) && !rv_level;
            if (par) rv_handed = kit__core2_run(rv_c1, (uint32_t)s);
            if (gm) kit__gl_block(gbuf, mix);       /* GLITCH: before the shared reverb and delay */
            kit__fx_buses(mix);
            if (sfx_id != 0xFF) sfx_block(mix); /* the sound effects: through the reverb, as before */
            if (par) {
                if (!rv_handed || kit__core2_wait() != 0)
                    rv_c1((uint32_t)s);             /* not handed over, or dropped (one core from now on): here */
                for (j = 0; j < KIT_BLOCK; j++) mix[j] += rv_out[j];
            } else if (sent || (rv_sent && rv_tail))
                rv_block(mix, rs);
            else if (rv_level) rv_block(mix, 0);
            if (sent || (rv_sent && rv_tail))
                rv_tail = sent ? (uint32_t)(rv_tail_ms + rv_shape.pre_ms) * 441u / 10u
                               : rv_tail > KIT_BLOCK ? rv_tail - KIT_BLOCK : 0;
            rv_sent = (uint8_t)(sent || rv_tail);
        }
        kit__take_mix(mix, KIT_BLOCK);              /* RESAMPLE (#329): the take hears the mix, not the click */
        if (click_amp) {                            /* the click, on its own: never on a track, never in a take */
            for (j = 0; j < KIT_BLOCK; j++) {
                mix[j] += (sine(click_ph) * click_amp) >> 15;
                click_ph += click_inc;
            }
            click_amp = (int32_t)(((uint32_t)click_amp * CLICK_DECAY) >> 16);
            if (click_amp < 40) click_amp = 0;
        }
        {
            const int32_t *sd = st ? kit__fx_side() : 0;    /* the panned tracks' (L - R) / 2 (API 58, D-190) */
            int16_t *dst = out + (st ? 2 * (b + s) : b + s);
            if (sd) sd += s;
            int32_t pk = 0, g0 = lim_g, g1, gs, y;
            /* LIMIT (API 99, D-398): the block's loudest sample after MASTER sets the gain before a sample goes out,
             * so a peak is turned down at once (no overshoot); the gain comes back up over about 90 ms. Off, the
             * output clips flat as before. Q14 gains; a sample is held to 3x full scale first (rule 8: 32 bits). */
            for (j = 0; j < KIT_BLOCK; j++) {
                int32_t m = (mix[j] >> 1) * gain >> 10, a;
                if (sd) { int32_t d = (sd[j] >> 1) * gain >> 10; a = m + d; if (a < 0) a = -a; if (a > pk) pk = a; a = m - d; if (a < 0) a = -a; if (a > pk) pk = a; }
                else { a = m < 0 ? -m : m; if (a > pk) pk = a; }
            }
            if (pk > out_pk) out_pk = pk > 98303 ? 98303 : pk;
            g1 = g0 + ((16384 - g0) >> 7);        /* the release, towards unity */
            if (lim_on && pk > LIM_CEIL) { int32_t t = (int32_t)((uint32_t)LIM_CEIL * 16384u / (uint32_t)(pk > 98303 ? 98303 : pk)); if (t < g1) g1 = t; }
            if (!lim_on) g1 = 16384;
            if ((lim_on && g1 < 16000) || (!lim_on && pk > 32767)) out_over = 1;
            lim_g = g1;
            gs = g1 < g0 ? g1 : g0;                /* down at once, up as a ramp across the block */
#define LIM_Y(v) (y = (v), y = y > 98303 ? 98303 : y < -98303 ? -98303 : y, sat16(y * (gs + (((g1 - gs) * j) >> 5)) >> 14))
            if (!st) {
                for (j = 0; j < KIT_BLOCK; j++)
                    *dst++ = LIM_Y((mix[j] >> 1) * gain >> 10);  /* headroom for two full voices */
            } else if (sd) {
                for (j = 0; j < KIT_BLOCK; j++) {
                    *dst++ = LIM_Y(((mix[j] + sd[j]) >> 1) * gain >> 10);
                    *dst++ = LIM_Y(((mix[j] - sd[j]) >> 1) * gain >> 10);
                }
            } else {
                for (j = 0; j < KIT_BLOCK; j++) {
                    int16_t sample = LIM_Y((mix[j] >> 1) * gain >> 10);
                    *dst++ = sample;
                    *dst++ = sample;
                }
            }
#undef LIM_Y
        }
        }
    }
}
void kit__synth_render(int16_t *out, int n) { synth_render(out, n, 0); }
void kit__synth_render_st(int16_t *out, int n) { synth_render(out, n, 1); }

#include "glitch.c"                             /* GLITCH (D-313): Studio only, FM1_FEAT_GLITCH (variants.py) */
#include "vocoder.c"                            /* VOCODER (D-319): Studio only, FM1_FEAT_VOCODER (variants.py) */
#include "scratch.c"                            /* SCRATCH (D-321): Studio only, FM1_FEAT_SCRATCH (variants.py) */
