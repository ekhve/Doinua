/* SPDX-License-Identifier: GPL-3.0-only */
/* SCRATCH (API 92, D-321, #314, the scratch lab v5): one track is a turntable. Its record is a sound (the factory AHHH,
 * scratch_voice.h, or a MY KIT slice); its notes move the hand on it: a white key holds a pattern (BABY 1/4, 1/8, 1/16,
 * PHRASE, GROOVE, CALL, CHIRP; in time, SWING and HUMAN as the lab), a black key pushes the record by hand (a critically
 * damped hand: held pushes, let go pulls back; the further up the octave the longer, the velocity the faster) and the
 * PLATTER (kit_scratch_platter) turns it a detent at a time, a held pattern giving its fader. The needle reads the record
 * where the hand has it: a record standing still is silent (DC removal), a slow one dark (VINYL). Included by synth.c (an
 * engine source: it gets FM1_FEAT_SCRATCH, variants.py); Studio only. It shares the vocoder's work memory (sfx_mem), so
 * one of the two runs at a time. 32-bit integer arithmetic only (felucca-bsp docs/CPU.md). */
#if FM1_FEAT_SCRATCH
#include "scratch_voice.h"
#define SC_BEAT 4800                            /* pattern times: 1/4800 beat (48ths of a beat x 100 for SWING) */
#define SC_IDLE 300                             /* blocks of stillness before it rests (0.22 s) */
enum { SC_C, SC_O, SC_H };                      /* a stroke's curve: eased both ends; eased out; held still */
/* a stroke: times a + w x SWING % (48ths of a beat), the hand from p0 to p1 (hundredths of a second at STROKE 3), the curve
 * and how much of the stroke the fader stays open (eighths, 0: all of it) */
typedef struct { uint8_t a0, w0, a1, w1, p0, p1, cv; } sc_stroke_t;
#define OPEN(n) ((n) << 2)
static const sc_stroke_t SC_STROKES[] = {
    /* BABY 1/4 */ {0, 0, 48, 0, 0, 60, 0}, {48, 0, 96, 0, 60, 0, 0}, {96, 0, 144, 0, 0, 60, 0}, {144, 0, 192, 0, 60, 0, 0},
    /* BABY 1/8 */ {0, 0, 0, 48, 0, 30, 0}, {0, 48, 48, 0, 30, 0, 0},
    /* BABY 1/16 */ {0, 0, 0, 24, 0, 10, 0}, {0, 24, 24, 0, 10, 0, 0}, {24, 0, 24, 24, 0, 10, 0}, {24, 24, 48, 0, 10, 0, 0},
    /* PHRASE */ {0, 0, 0, 24, 0, 10, 0}, {0, 24, 24, 0, 10, 0, 0}, {24, 0, 48, 0, 0, 30, 0}, {48, 0, 96, 0, 30, 0, SC_O},
    {120, 0, 120, 24, 0, 10, 0}, {120, 24, 144, 0, 10, 0, 0}, {144, 0, 144, 48, 0, 35, 0}, {144, 48, 192, 0, 35, 0, 0},
    /* GROOVE */ {0, 0, 0, 24, 0, 12, 0}, {0, 24, 24, 0, 12, 0, 0}, {24, 0, 30, 0, 0, 30, 0}, {30, 0, 48, 0, 30, 0, 0},
    {48, 0, 72, 0, 0, 45, 0}, {72, 0, 96, 0, 45, 0, 0}, {96, 0, 96, 24, 0, 12, 0}, {96, 24, 120, 0, 12, 0, 0},
    {120, 0, 120, 24, 0, 18, 0}, {120, 24, 144, 0, 18, 0, 0}, {144, 0, 144, 24, 0, 16, 0}, {144, 24, 168, 0, 16, 0, 0},
    {168, 0, 168, 24, 0, 16, 0}, {168, 24, 192, 0, 16, 0, 0},
    /* CALL */ {0, 0, 14, 0, 0, 14, 0}, {14, 0, 0, 48, 14, 0, 0}, {0, 48, 41, 0, 0, 14, 0}, {41, 0, 60, 0, 14, 0, SC_O},
    {60, 0, 68, 0, 0, 0, SC_H}, {68, 0, 96, 0, 0, 45, 0}, {96, 0, 151, 0, 45, 0, 0}, {151, 0, 172, 0, 0, 0, SC_H},
    {172, 0, 182, 0, 0, 10, 0}, {182, 0, 192, 0, 10, 0, 0},
    /* CHIRP */ {0, 0, 24, 0, 0, 30, OPEN(6)}, {24, 0, 48, 0, 30, 0, OPEN(6)},
};
static const struct { const char *name; uint8_t beats, first, n; } SC_PATS[KIT_SCRATCH_PATTERNS] = {
    { "BABY 1/4", 4, 0, 4 }, { "BABY 1/8", 1, 4, 2 }, { "BABY 1/16", 1, 6, 4 }, { "PHRASE", 4, 10, 8 },
    { "GROOVE", 4, 18, 14 }, { "CALL", 4, 32, 10 }, { "CHIRP", 1, 42, 2 },
};
static const int8_t SC_WHITE[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };   /* a pitch class's pattern, or -1 */
static const int8_t SC_BLACK[12] = { -1, 1, -1, 2, -1, -1, 3, -1, 4, -1, 6, -1 };  /* a black key's push, half-strokes */

static volatile int8_t sc_track = -1;
static kit_scratch_t sc_set = { 0, 3, 58, 100, 28, 40, 90 };
static const uint8_t *sc_data;                  /* the slice's slot bytes; 0: the factory AHHH */
static int32_t sc_from, sc_len, sc_cue;         /* samples: the slice in its slot, its length, START's place in it */
static uint16_t sc_roff;                        /* the slice's checkpoints in the REVERSE pool (synth.c rv_rebuild) */
static volatile uint8_t sc_on;                  /* a record is on (its checkpoints ready) */
static int16_t sc_tag[2] = { -1, -1 };          /* the chunks (256 samples) in sfx_mem.scr, -1: none */
static uint8_t sc_lru;
static volatile int8_t sc_pat = -1, sc_pat_note = -1, sc_hand_note = -1;
static volatile uint8_t sc_restart;             /* a pattern pressed: from its top (stopped) */
static volatile int32_t sc_hand_t, sc_hand_w;   /* the hand's target (Q4 samples) and speed (rad/s) */
static volatile int32_t sc_base_t;              /* the platter's place (Q4 samples) */
static volatile int16_t sc_live;                /* blocks the platter still counts as turned */
static int32_t sc_base, sc_x, sc_v, sc_n;       /* the platter where the hand has it; the hand and its speed; the needle */
static uint32_t sc_ph;                          /* the beat, 1/4800 beat Q8 */
static int32_t sc_gate, sc_lp, sc_dc, sc_pop;   /* the fader (Q15); VINYL's low pass; the DC; a crackle */
static uint32_t sc_rnd = 1;
static int16_t sc_idle = SC_IDLE;
static uint8_t sc_mode;                         /* what moves the hand: 0 rest, 1 pattern, 2 hand, 3 platter */

static void sc_drop(void) { sc_tag[0] = sc_tag[1] = -1; }

static int32_t sc_hash(int32_t a, int32_t b)    /* -1024..1024 */
{
    uint32_t h = (uint32_t)a * 2654435761u ^ (uint32_t)(b + 1) * 2246822519u;
    h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
    return (int32_t)(h & 2047u) - 1024;
}

/* the pattern p at u (1/4800 beat Q8 into it) in bar `bar`: the hand (hundredths of a second Q12), *open the fader */
static int32_t sc_pattern(int p, uint32_t u, int32_t bar, int human, int bpm, int *open)
{
    int i, sw = sc_set.swing;
    int32_t ub = (int32_t)(u >> 8), end = SC_PATS[p].beats * SC_BEAT;
    *open = 1;
    for (i = 0; i < SC_PATS[p].n; i++) {
        const sc_stroke_t *s = &SC_STROKES[SC_PATS[p].first + i];
        int32_t t0 = s->a0 * 100 + s->w0 * sw, t1 = s->a1 * 100 + s->w1 * sw, a = t0, e = t1, q0, q1, f, c, o;
        if (t0 > 0) a += human * sc_hash(t0, bar) * bpm * 64 / 10240000;   /* a turn a little off (8 ms at most) */
        if (t1 < end) e += human * sc_hash(t1, bar) * bpm * 64 / 10240000;
        if (ub < a || ub >= e || e <= a) continue;
        q0 = (int32_t)s->p0 << 12; q1 = (int32_t)s->p1 << 12;   /* a peak a little long or short (4 %) */
        if (s->p0) q0 += q0 / 100 * human / 100 * sc_hash(t0 + 50, bar) / 256;
        if (s->p1) q1 += q1 / 100 * human / 100 * sc_hash(t1 + 50, bar) / 256;
        f = (int32_t)((((u - ((uint32_t)a << 8)) >> 4) << 12) / (uint32_t)(((e - a) << 4)));   /* Q12 into the stroke */
        if (f > 4096) f = 4096;
        c = (s->cv & 3) == SC_H ? 0 : (s->cv & 3) == SC_O ? 4096 - (((4096 - f) * (4096 - f)) >> 12)
          : (f * f >> 12) * (12288 - 2 * f) >> 12;
        o = s->cv >> 2;
        if (o && f >= o * 512) *open = 0;
        return q0 + (((q1 - q0) >> 4) * c >> 8);
    }
    return 0;                                   /* between strokes: the record at the cue */
}

static int32_t sc_chunk(int c, int k)           /* sample k of chunk c of the slice, decoded from its checkpoint */
{
    int b;
    if (sc_tag[0] == c) b = 0;
    else if (sc_tag[1] == c) b = 1;
    else {
        kit_ima_t st = { rv_pred[sc_roff + c], rv_idx[sc_roff + c] };
        int16_t *d;
        int32_t i, n = sc_len - (c << 8);
        b = sc_lru; sc_lru ^= 1;
        d = sfx_mem.scr[b];
        if (n > 256) n = 256;
        for (i = 0; i < n; i++) {
            uint32_t a = (uint32_t)(sc_from + (c << 8) + i);
            d[i] = (int16_t)kit__ima_decode(&st, (sc_data[a >> 1] >> ((a & 1u) * 4u)) & 15);
        }
        sc_tag[b] = (int16_t)c;
    }
    return sfx_mem.scr[b][k];
}

static int32_t sc_read1(int32_t i)              /* the record's sample i (0 off it) */
{
    if (i < 0 || i >= sc_len) return 0;
    if (sc_data) return sc_chunk((int)(i >> 8), (int)(i & 255));
    {   /* the factory AHHH: the period at the shout's phase there, at its level, a little breath */
        int k = (int)(i / SC_VOICE_KNOT);
        int32_t off = i - k * SC_VOICE_KNOT, dp = (int32_t)(SC_VOICE_PHASE[k + 1] - SC_VOICE_PHASE[k]);
        uint32_t ph = SC_VOICE_PHASE[k] + (uint32_t)(dp * off / SC_VOICE_KNOT);
        int wi = (int)(ph >> 8) & 255, wf = (int)(ph & 255);
        int32_t w = SC_VOICE_WAVE[wi] + (((SC_VOICE_WAVE[(wi + 1) & 255] - SC_VOICE_WAVE[wi]) * wf) >> 8);
        int32_t lv = SC_VOICE_LEVEL[k] + (((int32_t)(SC_VOICE_LEVEL[k + 1] - SC_VOICE_LEVEL[k]) * off) >> 9);
        return w * lv + ((sc_hash(i, 7) * lv) >> 6);
    }
}

void kit_scratch_track(int track)
{
    uint32_t k = kit__lock();
    if (track >= 0 && track < KIT_NTRACKS) { kit__voc_yield(); sc_drop(); }   /* one of VOCODER and SCRATCH: the memory */
    sc_track = (int8_t)(track >= 0 && track < KIT_NTRACKS ? track : -1);
    sc_pat = -1; sc_hand_note = -1; sc_hand_t = 0;
    kit__unlock(k);
}
int kit_scratch_track_of(void) { return sc_track; }
static void sc_place(void) { sc_cue = (int32_t)((uint32_t)sc_len * 9u / 10u * sc_set.start / 100u); }

int kit_scratch_sound(int slot, int start, int len, const kit_ima_t *st)
{
    uint32_t k;
    if (slot == KIT_SCRATCH_AHHH) {
        k = kit__lock();
        sc_on = 0; sc_data = 0; sc_len = SC_VOICE_KNOTS * SC_VOICE_KNOT; sc_place(); sc_on = 1;
        kit__unlock(k);
        sc_slice.len = 0;
        rv_rebuild();
        return 1;
    }
    k = kit__lock();
    sc_on = 0;
    kit__unlock(k);
    if (slot < 0 || slot >= KIT_SMP_SLOTS || len <= 1 || start < 0 || !st || !kit_smp_data(slot) ||
        start + len > kit_smp_bytes(slot) * 2) {
        sc_slice.len = 0;
        rv_rebuild();
        return 0;
    }
    sc_slice.data = kit_smp_data(slot); sc_slice.start = (uint32_t)start; sc_slice.len = (uint32_t)len; sc_slice.st = *st;
    rv_rebuild();                               /* the checkpoints, then the record on (sc__slice_ready) */
    return sc_on;
}
static void sc__slice_ready(uint16_t roff)      /* rv_rebuild: the slice's checkpoints are at roff */
{
    uint32_t k = kit__lock();
    sc_data = sc_slice.data; sc_from = (int32_t)sc_slice.start; sc_len = (int32_t)sc_slice.len; sc_roff = roff;
    sc_drop(); sc_place(); sc_on = 1;
    kit__unlock(k);
}

void kit_scratch_set(const kit_scratch_t *s)
{
    uint32_t k;
    if (!s) return;
    k = kit__lock();
    sc_set = *s;
    if (sc_set.stroke < 1) sc_set.stroke = 1;
    if (sc_set.stroke > 10) sc_set.stroke = 10;
    if (sc_set.swing < 50) sc_set.swing = 50;
    if (sc_set.swing > 75) sc_set.swing = 75;
    if (sc_set.human > 100) sc_set.human = 100;
    if (sc_set.vinyl > 100) sc_set.vinyl = 100;
    if (sc_set.hand < 5) sc_set.hand = 5;
    if (sc_set.hand > 60) sc_set.hand = 60;
    if (sc_set.start > 100) sc_set.start = 100;
    if (sc_set.bpm < KIT_TEMPO_MIN) sc_set.bpm = KIT_TEMPO_MIN;
    if (sc_set.bpm > KIT_TEMPO_MAX) sc_set.bpm = KIT_TEMPO_MAX;
    sc_place();
    kit__unlock(k);
}

void kit_scratch_platter(int detents)
{
    uint32_t k = kit__lock();
    int32_t b = sc_base_t + detents * 2822 * sc_set.stroke;   /* 8 ms of the record a detent at STROKE 1 */
    if (b < -70560) b = -70560;                 /* 0.2 s before the cue .. 3 s after it */
    if (b > 1058400) b = 1058400;
    sc_base_t = b;
    sc_live = 482;                              /* 0.35 s */
    sc_idle = 0;
    kit__unlock(k);
}

int kit_scratch_meter(kit_scratch_meter_t *m)
{
    if (m) {
        int p = sc_pat;
        m->at = (int16_t)(sc_len > 0 && sc_mode ? (int32_t)((uint32_t)((sc_cue + (sc_n >> 4)) < 0 ? 0 : sc_cue + (sc_n >> 4)) * 1000u / (uint32_t)sc_len) : -1);
        m->fader = (uint8_t)(sc_gate >> 7);
        m->mode = sc_mode;
        m->pattern = (int8_t)p;
        m->phase = (uint16_t)(p >= 0 ? (sc_ph >> 8) % (uint32_t)(SC_PATS[p].beats * SC_BEAT) * 1000u / (uint32_t)(SC_PATS[p].beats * SC_BEAT) : 0);
        m->hand = (int16_t)(sc_n / 3528);        /* hundredths of a second */
    }
    return sc_mode != 0;
}

void kit_scratch_shape(int pattern, uint8_t *pos, uint8_t *fader, int n)
{
    int i, open;
    if (pattern < 0 || pattern >= KIT_SCRATCH_PATTERNS || n <= 0) return;
    for (i = 0; i < n; i++) {
        uint32_t u = (uint32_t)(SC_PATS[pattern].beats * SC_BEAT) * (uint32_t)i / (uint32_t)n << 8;
        int32_t h = sc_pattern(pattern, u, 0, 0, 120, &open) * 255 / (60 << 12);   /* 0.6 s fills it */
        pos[i] = (uint8_t)(h > 255 ? 255 : h < 0 ? 0 : h);
        fader[i] = (uint8_t)open;
    }
}
const char *kit_scratch_name(int pattern) { return pattern >= 0 && pattern < KIT_SCRATCH_PATTERNS ? SC_PATS[pattern].name : ""; }

/* synth.c: a note on the turntable's track moves the hand (1: taken) */
int kit__scr_note(int t, int note, int vel)
{
    int pc;
    if (t != sc_track || note < 0) return 0;
    pc = note % 12;
    if (SC_WHITE[pc] >= 0) {
        sc_pat = SC_WHITE[pc]; sc_pat_note = (int8_t)note; sc_restart = 1;
        sc_base_t = 0; sc_base = 0;             /* the record back on the cue */
    } else {
        sc_hand_note = (int8_t)note;
        sc_hand_t = 14112 * sc_set.stroke * SC_BLACK[pc];   /* half-strokes of 0.08 s x STROKE (Q4 samples) */
        sc_hand_w = sc_set.hand * (64 + vel) / 128;
    }
    sc_idle = 0;
    return 1;
}
int kit__scr_off(int t, int note)               /* note -1: every key let go */
{
    uint32_t k;
    if (t != sc_track) return 0;
    k = kit__lock();
    if (note < 0 || note == sc_pat_note) { sc_pat = -1; sc_pat_note = -1; }
    if (note < 0 || note == sc_hand_note) { sc_hand_note = -1; sc_hand_t = 0; }
    kit__unlock(k);
    return 1;
}
int kit__scr_track(void) { return sc_on ? sc_track : -1; }
void kit__scr_yield(void) { sc_track = -1; sc_pat = -1; sc_hand_note = -1; sc_hand_t = 0; sc_drop(); }   /* VOCODER takes the memory */

KIT_HOT void kit__scr_block(int t, int32_t *x)
{
    int j, bpm = 0, L = 0, f = kit__seq_fine(&bpm, &L), p = sc_pat, open = 1, want, hand = sc_hand_note >= 0;
    int32_t x0 = sc_n, x1, dx, ad, kv, v = sc_set.vinyl, sp;
    if (t != sc_track || !sc_on) return;
    if (f < 0 || bpm <= 0) bpm = sc_set.bpm;
    {   /* the beat: free from the press when the song is stopped, locked to the song's when it plays */
        uint32_t inc = (uint32_t)bpm * 1902u / 128u;   /* 1/4800 beat Q8 a block (32 samples at 44.1 kHz) */
        if (sc_restart) { sc_restart = 0; if (f < 0) sc_ph = 0; }
        sc_ph += inc;
        if (f >= 0) {
            uint32_t want_ph = (uint32_t)f * 3200u;
            int32_t d = (int32_t)(sc_ph - want_ph);
            if (d > 76800 || d < -76800) sc_ph = want_ph;
        }
    }
    if (sc_live > 0) sc_live--;
    sc_base += (sc_base_t - sc_base) * 31 / 256;
    if (sc_base - sc_base_t < 16 && sc_base_t - sc_base < 16) sc_base = sc_base_t;
    {   /* the hand: a pattern, a black key's push, the platter, or at rest */
        int32_t pat = 0;
        if (p >= 0) {
            uint32_t len = (uint32_t)(SC_PATS[p].beats * SC_BEAT) << 8;
            pat = sc_pattern(p, sc_ph % len, (int32_t)(sc_ph / len), sc_set.human, bpm, &open) * sc_set.stroke * 147 / 512;
        }
        if (hand || (sc_mode == 2 && !sc_live)) {   /* a critically damped hand (the platter takes over from it) */
            int32_t w = sc_hand_w > 0 ? sc_hand_w : sc_set.hand, k1 = w * w * 141 / 256, k2 = w * 95;
            int32_t tg = hand ? sc_hand_t : 0;
            if (sc_mode != 2) { sc_v = sc_mode == 1 ? pat - sc_x : 0; sc_x = sc_mode == 1 ? pat : 0; }   /* from where it was */
            sc_v += ((tg - sc_x) / 4 * k1 / 262144) - (sc_v * k2 / 65536);   /* (/: no drift from rounding down) */
            sc_x += sc_v;
            sc_mode = 2;
            if (!hand && sc_x < 160 && sc_x > -160 && sc_v < 24 && sc_v > -24) { sc_x = 0; sc_v = 0; sc_mode = 0; }   /* home */
        } else if (sc_live) {
            sc_x = 0; sc_v = 0;
            sc_mode = 3;
        } else if (p >= 0) {
            sc_x = pat;
            sc_mode = 1;
        } else {
            sc_x = 0; sc_v = 0;
            sc_mode = sc_base_t != sc_base ? 3 : 0;
        }
        if (sc_mode == 3 && p < 0) open = 1;
    }
    x1 = sc_base + sc_x;
    sc_n = x1;
    dx = x1 - x0;
    if (dx || sc_mode) sc_idle = 0;
    else if (sc_idle < SC_IDLE) sc_idle++;
    if (sc_idle >= SC_IDLE) return;             /* at rest: nothing to read */
    ad = dx < 0 ? -dx : dx;
    kv = 1311 + ad * 58;                        /* a slow record is dark: 0.04 + 0.45 x speed (256: the record's own speed), Q15 */
    if (kv > 32768) kv = 32768;
    kv = 32768 - v * (32768 - kv) / 100;
    sp = ad > 512 ? 512 : ad;                   /* the speed, up to a sample a sample (Q9) */
    want = open ? 32768 : 0;
#ifdef SC_DEBUG
    { static int c; if (++c % 69 == 0) fprintf(stderr, "scr mode %d x %d base %d n %d dx %d kv %d gate %d lp %d\n", sc_mode, (int)sc_x, (int)sc_base, (int)sc_n, (int)dx, (int)kv, (int)sc_gate, (int)sc_lp); }
#endif
    for (j = 0; j < KIT_BLOCK; j++) {
        int32_t pq = (sc_cue << 8) + (x0 << 4) + (dx * j >> 1), i = pq >> 8, fr = pq & 255, a, b, s;
        a = sc_read1(i); b = sc_read1(i + 1);
        s = a + (((b - a) * fr) >> 8);
        sc_lp += (((s - sc_lp) >> 2) * kv) >> 13;   /* (a quarter first: a full swing times kv stays in 32 bits) */
        s = sc_lp;
        sc_rnd = sc_rnd * 1664525u + 1013904223u;
        if ((sc_rnd >> 16) < (uint32_t)(v * sp / 2560)) sc_pop = (int32_t)((sc_rnd >> 4) & 8191) - 4096;   /* crackle */
        s += sc_pop + ((((int32_t)(sc_rnd >> 20) - 2048) * v * sp) >> 18);
        sc_pop = sc_pop * 13 >> 4;
        sc_dc += ((s - sc_dc) * 49) >> 15;      /* a record standing still is silent */
        s -= sc_dc;
        sc_gate += ((want - sc_gate) * 2621) >> 15;
        x[j] += (s * (sc_gate >> 3) >> 12) * 23 >> 5;   /* 0.7: about a synth voice's level */
    }
}
#else
void kit_scratch_track(int track) { (void)track; }
int kit_scratch_track_of(void) { return -1; }
int kit_scratch_sound(int slot, int start, int len, const kit_ima_t *st) { (void)slot; (void)start; (void)len; (void)st; return 0; }
void kit_scratch_set(const kit_scratch_t *s) { (void)s; }
void kit_scratch_platter(int detents) { (void)detents; }
int kit_scratch_meter(kit_scratch_meter_t *m) { (void)m; return 0; }
void kit_scratch_shape(int pattern, uint8_t *pos, uint8_t *fader, int n) { (void)pattern; (void)pos; (void)fader; (void)n; }
const char *kit_scratch_name(int pattern) { (void)pattern; return ""; }
int kit__scr_note(int t, int note, int vel) { (void)t; (void)note; (void)vel; return 0; }
int kit__scr_off(int t, int note) { (void)t; (void)note; return 0; }
int kit__scr_track(void) { return -1; }
void kit__scr_yield(void) {}
void kit__scr_block(int t, int32_t *x) { (void)t; (void)x; }
#endif
