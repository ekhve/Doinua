/* SPDX-License-Identifier: GPL-3.0-only */
/* GLITCH (API 89, D-313): glitch moves locked to the song, on the tracks in a mask. Included by synth.c (an engine source: it gets the variant's FM1_FEAT_GLITCH, variants.py).
 *
 * Two halves. The note moves (SHUFFLE, REPEAT x2..x4, OCTAVE; PLAY's 1/4 1/8 1/8T and OCT) are a map from where the
 * song is to where its notes are read, which seq.c's start_notes follows for those tracks (kit__gl_map): no memory, and
 * exact on any sound. The sound moves work on those tracks' sum (the glitch bus, synth.c): CUT, the tones (CRUSH, DOWN,
 * LOW-PASS, GATE, BAND, the sweeps) as it goes, and the ones that read back (REPEAT x8, GRAIN, REVERSE, TAPE STOP, MP3,
 * PLAY's 1/16 1/32 RISE REV SCRATCH STOP ROBOT) from a buffer the app lends (kit_glitch_buffer): a byte a sample at
 * 22.05 kHz, mu-law (G.711) so the 12 KB hold 0.56 s, two sixteenths at 100 BPM, read by absolute time. PLAY's moves
 * that keep a slice stop the writing (freeze) once they hold it; what was before then is forgotten when it ends.
 * 32-bit only (rule 8). */
#include "kit_internal.h"
#ifndef FM1_FEAT_GLITCH
#define FM1_FEAT_GLITCH 0
#endif
#if FM1_FEAT_GLITCH

#define GL_STEP_FINE 96                         /* a sixteenth in seq.c's fine places (6 ticks x 16) */
static kit_glitch_step_t gl_pat[KIT_GLITCH_STEPS];
static volatile uint8_t gl_on, gl_where, gl_sound;   /* gl_sound: a step works on the sound (the bus is needed) */
static volatile unsigned gl_mask;
static volatile uint8_t gl_move, gl_tones, gl_depth = 60, gl_mix = 100;   /* PLAY's punch-in */
static uint8_t *gl_buf;
static int gl_n;
static uint32_t gl_new;                         /* the newest sample written, in pairs of the bus's (22.05 kHz) */
static int gl_valid;                            /* how many samples back from it are the bus as it was */
static int gl_wi;                               /* where the next goes */

static int gl_note_move(int m) { return m == KIT_GL_SHUFFLE || m == KIT_GL_X2 || m == KIT_GL_X3 || m == KIT_GL_X4 || m == KIT_GL_OCT_UP || m == KIT_GL_OCT_DOWN; }
void kit_glitch_pattern(const kit_glitch_step_t *steps, int where)
{
    int i, any = 0, snd = 0;
    uint32_t k = kit__lock();
    for (i = 0; i < KIT_GLITCH_STEPS; i++) {
        gl_pat[i] = steps ? steps[i] : (kit_glitch_step_t){ 0, 0 };
        if (gl_pat[i].move >= KIT_GL_NMOVES) gl_pat[i].move = KIT_GL_NONE;
        if (gl_pat[i].move == KIT_GL_SHUFFLE) gl_pat[i].arg &= 15;
        if (gl_pat[i].move == KIT_GL_BAND && gl_pat[i].arg > 2) gl_pat[i].arg = 2;
        any |= gl_pat[i].move != KIT_GL_NONE;
        snd |= gl_pat[i].move != KIT_GL_NONE && !gl_note_move(gl_pat[i].move);
    }
    gl_sound = (uint8_t)snd;
    gl_where = (uint8_t)(where >= 0 && where < KIT_GL_NWHERE ? where : KIT_GL_WHERE_BAR);
    gl_on = (uint8_t)any;
    kit__unlock(k);
}
void kit_glitch_tracks(unsigned mask) { gl_mask = mask & ((1u << KIT_NTRACKS) - 1u); }
unsigned kit_glitch_tracks_of(void) { return gl_mask; }
void kit_glitch_punch(int move, unsigned tones, int depth, int mix)
{
    gl_move = (uint8_t)(move > 0 && move < KIT_GP_N ? move : KIT_GP_NONE);
    gl_tones = (uint8_t)(tones & 31u);
    gl_depth = (uint8_t)(depth < 0 ? 0 : depth > 100 ? 100 : depth);   /* API 101 (D-374): 0..100, as 0..10 at x10 */
    gl_mix = (uint8_t)(mix < 0 ? 0 : mix > 100 ? 100 : mix);
}
void kit_glitch_buffer(uint8_t *buf, int n)
{
    uint32_t k = kit__lock();
    if (buf != gl_buf) { gl_valid = 0; gl_wi = 0; }   /* lent again: what it held is old */
    gl_buf = n > 0 ? buf : 0;
    gl_n = n > 0 ? n : 0;
    kit__unlock(k);
}

/* is the pattern playing in this step (where: the bar's step i of bar b)? */
static int gl_live(int bar, int i)
{
    switch (gl_where) {
    case KIT_GL_WHERE_END: return i >= 12;
    case KIT_GL_WHERE_2ND: return bar & 1;
    case KIT_GL_WHERE_TURN: return (bar & 3) == 3 && i >= 8;
    default: return 1;
    }
}
static int gl_note_punch(int m) { return m == KIT_GP_R4 || m == KIT_GP_R8 || m == KIT_GP_R8T || m == KIT_GP_OCT; }
static int gl_press_fine = -1;                  /* where the song was when the punch-in began (fine places) */
static uint8_t gl_pressed;                      /* the punch-in move that press_fine is for */

/* seq.c: for track t at play place f (fine, 0..L-1 in a loop of L), where its notes are read from: play + *off, moved by
 * *tr semitones, each at most *cap fine places long (0: as written); returns the last play place with the same map, or
 * -1 when the track plays as written (then nothing is set) */
int kit__gl_map(int t, int f, int L, int *off, int *tr, int *cap)
{
    int m = gl_move, step, i, s0;
    if (!(gl_mask >> t & 1u) || f < 0 || L <= 0) return -1;
    *off = 0; *tr = 0; *cap = 0;
    if (gl_note_punch(m) && gl_press_fine >= 0 && gl_pressed == m) {
        int len = m == KIT_GP_R4 ? 4 * GL_STEP_FINE : m == KIT_GP_R8 ? 2 * GL_STEP_FINE : m == KIT_GP_R8T ? 4 * GL_STEP_FINE / 3 : 0;
        if (!len) { *tr = -12; return L - 1; }
        {
            int d = f - gl_press_fine, start = gl_press_fine / len * len, r;
            if (d < 0) d += L;
            r = d % len;
            *off = start + r - f;
            *cap = len;
            return f + (len - 1 - r);
        }
    }
    if (!gl_on) return -1;
    step = f / GL_STEP_FINE;
    i = step & 15;
    s0 = step * GL_STEP_FINE;
    if (!gl_live(step >> 4, i) || !gl_note_move(gl_pat[i].move)) return s0 + GL_STEP_FINE - 1;
    switch (gl_pat[i].move) {
    case KIT_GL_SHUFFLE: *off = ((int)gl_pat[i].arg - i) * GL_STEP_FINE; break;
    case KIT_GL_OCT_UP: *tr = 12; break;
    case KIT_GL_OCT_DOWN: *tr = -12; break;
    default: {
        int n = gl_pat[i].move == KIT_GL_X2 ? 2 : gl_pat[i].move == KIT_GL_X3 ? 3 : 4, len = GL_STEP_FINE / n, r = (f - s0) / len;
        *off = -r * len;
        *cap = len;
        return s0 + (r + 1) * len - 1;
    }
    }
    return s0 + GL_STEP_FINE - 1;
}

/* ---- the glitch bus ---- */
static uint32_t gl_at;                          /* samples since power-on (absolute time, 44.1 kHz) */
static int32_t gl_half;                         /* the first of a pair */
static uint8_t gl_frozen;
static int32_t gl_gt = -1;                      /* samples since the loop's start, kept by counting */
static int gl_last_fine = -1;
static int gl_step_now = -1;
static uint32_t gl_press_at;                    /* PLAY: when the move began (absolute) */
static uint8_t gl_move_was, gl_tones_was;
static uint32_t gl_tone_at;                     /* when a tone key was last added (the sweeps start there) */
static int32_t gl_slice0;                       /* PLAY: the slice's first sample (absolute) */
static int32_t gl_v, gl_hold, gl_hold_n, gl_lp1, gl_lp2, gl_hpz, gl_hpo, gl_svl, gl_svb;
static int gl_step_was = -1;
int kit_glitch_step(void) { return gl_step_now; }

static const uint8_t GL_EXP[256] = {          /* mu-law's exponent by the top bits (x >> 7): the highest bit set */
#define GL_E2(n) n, n
#define GL_E4(n) GL_E2(n), GL_E2(n)
#define GL_E8(n) GL_E4(n), GL_E4(n)
#define GL_E16(n) GL_E8(n), GL_E8(n)
#define GL_E32(n) GL_E16(n), GL_E16(n)
#define GL_E64(n) GL_E32(n), GL_E32(n)
    0, 0, GL_E2(1), GL_E4(2), GL_E8(3), GL_E16(4), GL_E32(5), GL_E64(6), GL_E64(7), GL_E64(7)
};
static uint8_t gl_mu(int32_t x)                 /* G.711 mu-law */
{
    int sign = 0, e;
    if (x < 0) { sign = 0x80; x = -x; }
    if (x > 32635) x = 32635;
    x += 0x84;
    e = GL_EXP[(x >> 7) & 0xFF];
    return (uint8_t)~(sign | e << 4 | ((x >> (e + 3)) & 15));
}
static int32_t gl_unmu(int b)
{
    int32_t x;
    b = ~b & 0xFF;
    x = ((((b & 15) << 3) + 0x84) << ((b >> 4) & 7)) - 0x84;
    return b & 0x80 ? -x : x;
}
static int32_t gl_read(uint32_t at)             /* the bus at absolute time at, from the buffer; 0 outside it */
{
    uint32_t k = at >> 1, back;
    int i;
    if (!gl_buf || k > gl_new) return 0;
    back = gl_new - k;
    if ((int)back >= gl_valid) return 0;
    i = gl_wi - 1 - (int)back;
    if (i < 0) i += gl_n;
    return gl_unmu(gl_buf[i]);
}
static void gl_freeze(int on)
{
    if (gl_frozen && !on) gl_valid = 0;         /* the time it held still is not in it: start again */
    gl_frozen = (uint8_t)on;
}
static void gl_write(int32_t x)
{
    if (gl_at & 1u) {
        if (!gl_buf || gl_frozen) return;
        gl_buf[gl_wi] = gl_mu((gl_half + x) >> 1);
        if (++gl_wi == gl_n) gl_wi = 0;
        gl_new = gl_at >> 1;
        if (gl_valid < gl_n - 1) gl_valid++;
    } else gl_half = x;
}
/* one-pole coefficients (Q15), 1 - exp(-2 pi f / 44100): a low-pass from 12 kHz down to 200 Hz in 16 steps (LOW SWEEP),
 * a high-pass from 20 Hz up to 3 kHz (HIGH SWEEP) */
static const uint16_t GL_LP[16] = { 26604, 24154, 21289, 18208, 15153, 12318, 9839, 7759, 6064, 4708, 3638, 2803, 2155, 1655, 1270, 974 };
static const uint16_t GL_HP[16] = { 93, 129, 180, 251, 350, 488, 680, 946, 1315, 1825, 2526, 3482, 4775, 6497, 8737, 11523 };
static const uint16_t GL_BAND_F[3] = { 840, 5129, 23766 };   /* 2 sin(pi f / 44100), Q15: 180 Hz, 1.1 kHz, 5.2 kHz */

/* the tracks' sum x (KIT_BLOCK samples), glitched, into mix */
KIT_HOT void kit__gl_block(const int32_t *x, int32_t *mix)
{
    int bpm = 0, L = 0, f = kit__seq_fine(&bpm, &L), j;
    int32_t s16, ls, step, u, i16, bar, move = KIT_GL_NONE, arg = 0, pm = gl_move;
    if (f < 0 || bpm <= 0) {                    /* stopped: as it is */
        for (j = 0; j < KIT_BLOCK; j++) { gl_write(x[j]); gl_at++; mix[j] += x[j]; }
        gl_gt = -1; gl_step_now = -1; gl_freeze(0); gl_press_fine = -1; gl_move_was = 0;
        return;
    }
    s16 = 661500 / bpm;                         /* a sixteenth, samples */
    ls = (int32_t)((uint32_t)L * 55125u / (uint32_t)(bpm * 8));   /* the loop, samples (fine x 44100 x 60 / (bpm x 384)) */
    {
        int32_t ef = (int32_t)((uint32_t)f * 55125u / (uint32_t)(bpm * 8)), d = gl_gt - ef;
        if (gl_gt < 0 || f < gl_last_fine || d > 441 || d < -441) gl_gt = ef;   /* (re)locked to the song */
        gl_last_fine = f;
    }
    if (gl_gt >= ls) gl_gt -= ls;
    step = gl_gt / s16;
    u = gl_gt - step * s16;
    i16 = step & 15;
    bar = step >> 4;
    gl_step_now = (int)i16;
    if (pm != gl_move_was) {                    /* a punch-in begins (or ends) */
        gl_move_was = (uint8_t)pm;
        gl_press_at = gl_at;
        gl_press_fine = pm ? f : -1;
        gl_pressed = (uint8_t)pm;
        gl_freeze(0);
        gl_v = 0;
        if (pm == KIT_GP_R16 || pm == KIT_GP_R32 || pm == KIT_GP_RISE || pm == KIT_GP_ROBOT) {
            int32_t len = pm == KIT_GP_R32 ? s16 >> 1 : pm == KIT_GP_ROBOT ? 400 : s16;
            gl_v = u % len;
            gl_slice0 = (int32_t)gl_at - gl_v;  /* on the grid, as the lab */
        }
        if (pm == KIT_GP_REV || pm == KIT_GP_SCRATCH) gl_freeze(1);   /* keep the sixteenth before the press */
    }
    if (gl_tones != gl_tones_was) {
        if (gl_tones & ~gl_tones_was) gl_tone_at = gl_at;
        gl_tones_was = gl_tones;
    }
    if (!pm && gl_on && gl_live((int)bar, (int)i16)) { move = gl_pat[i16].move; arg = gl_pat[i16].arg; }
    if (i16 != gl_step_was) { gl_step_was = (int)i16; if (!pm) gl_v = 0; }
    /* D-513: seq.c already applied a note move. Keep recording the bus for
     * later audio moves, just like NONE. A step boundary still needs the full loop. */
    if (!pm && !gl_tones && (move == KIT_GL_NONE || gl_note_move(move)) && u + KIT_BLOCK < s16) {
        for (j = 0; j < KIT_BLOCK; j += 2) {
            if (gl_buf && !gl_frozen) {
                gl_buf[gl_wi] = gl_mu((x[j] + x[j + 1]) >> 1);
                if (++gl_wi == gl_n) gl_wi = 0;
            }
            mix[j] += x[j];
            mix[j + 1] += x[j + 1];
        }
        if (gl_buf && !gl_frozen) {
            gl_new = (gl_at + KIT_BLOCK - 1) >> 1;
            gl_valid = gl_valid + KIT_BLOCK / 2 < gl_n - 1 ? gl_valid + KIT_BLOCK / 2 : gl_n - 1;
        }
        gl_at += KIT_BLOCK;
        gl_gt += KIT_BLOCK;
        return;
    }
    for (j = 0; j < KIT_BLOCK; j++) {
        int32_t in = x[j], y = in, g = 256;
        gl_write(in);
        if (pm) {
            int32_t since = (int32_t)(gl_at - gl_press_at);
            switch (pm) {
            case KIT_GP_R16: case KIT_GP_R32: case KIT_GP_RISE: case KIT_GP_ROBOT: {
                int32_t len = pm == KIT_GP_R32 ? s16 >> 1 : pm == KIT_GP_ROBOT ? 400 : s16;
                if (pm == KIT_GP_RISE) { int32_t b = since / (s16 * 4); len = s16 >> (b > 3 ? 3 : b); }
                if (gl_v >= len) gl_v = 0;
                if (!gl_frozen && (int32_t)gl_at - gl_slice0 >= len) gl_freeze(1);   /* the slice is kept: stop writing */
                y = gl_read((uint32_t)(gl_slice0 + gl_v));
                g = (len - gl_v) * 2; if (g > 256) g = 256;
                gl_v++;
                break;
            }
            case KIT_GP_REV: {
                int32_t v = since % s16;
                y = gl_read(gl_press_at - 1u - (uint32_t)v);
                break;
            }
            case KIT_GP_SCRATCH: {
                int32_t ph = since % (2 * s16), pos = ph < s16 ? ph : 2 * s16 - ph;
                y = gl_read(gl_press_at - (uint32_t)s16 + (uint32_t)pos);
                break;
            }
            case KIT_GP_STOP: {
                int32_t T = 4 * s16;               /* a beat, as the lab */
                if (since >= T) { y = 0; break; }
                y = gl_read(gl_at - (uint32_t)(since * since / (2 * T)));
                g = 256 - since * 128 / T;
                break;
            }
            default: break;                     /* 1/4, 1/8, 1/8T, OCT: the notes (seq.c) */
            }
        } else switch (move) {
        case KIT_GL_CUT: y = u < 64 ? in * (64 - u) >> 6 : 0; break;
        case KIT_GL_X8: {
            int32_t len = s16 >> 3, v = u % len;
            y = gl_read(gl_at - (uint32_t)(u - v));
            g = (len - v) * 2; if (g > 256) g = 256;
            break;
        }
        case KIT_GL_GRAIN: {
            int32_t len = (s16 >> 2) >> (u * 3 < s16 ? 0 : u * 3 < 2 * s16 ? 1 : 2), v, w;
            if (len < 40) len = 40;
            if (gl_v >= len) gl_v = 0;
            v = gl_v++;
            w = 2 * v; if (w >= len) w -= len;
            y = gl_read(gl_at - (uint32_t)(u + len - w));
            g = (len - v) * 8; if (g > 256) g = 256;
            break;
        }
        case KIT_GL_REVERSE: y = gl_read(gl_at - (uint32_t)(2 * u + 1)); break;
        case KIT_GL_STOP: y = gl_read(gl_at - (uint32_t)(u * u / (2 * s16))); g = 256 - u * 128 / s16; break;
        case KIT_GL_MP3:
            if ((u >> 10) % 3 == 2) y = gl_read(gl_at - 1024u);
            if (gl_hold_n-- <= 0) { gl_hold = y; gl_hold_n = 2; }
            y = gl_hold & ~1023;
            gl_lp1 += ((y - gl_lp1) >> 1) * 15500 >> 14;
            y = gl_lp1;
            break;
        case KIT_GL_CRUSH: y = in & ~2047; break;
        case KIT_GL_DOWN: if (gl_hold_n-- <= 0) { gl_hold = in; gl_hold_n = 5; } y = gl_hold; break;
        case KIT_GL_LOWPASS:
            gl_lp1 += ((in - gl_lp1) >> 1) * 1370 >> 14;
            gl_lp2 += ((gl_lp1 - gl_lp2) >> 1) * 1370 >> 14;
            y = gl_lp2;
            break;
        case KIT_GL_GATE: { int32_t q = s16 >> 2; y = (u % q) * 2 < q ? in : 0; break; }
        case KIT_GL_BAND: {
            int32_t fc = GL_BAND_F[arg > 2 ? 2 : arg], hp;
            gl_svl += (gl_svb >> 3) * fc >> 12;
            hp = in - gl_svl - ((gl_svb >> 3) * 39322 >> 12);
            gl_svb += (hp >> 3) * fc >> 12;
            y = (gl_svb >> 3) * 45875 >> 12;
            break;
        }
        default: break;                         /* NONE and the note moves: as it is */
        }
        if (g != 256) y = y * g >> 8;
        if (pm || gl_tones) {
            unsigned tn = gl_tones;
            int32_t since = (int32_t)(gl_at - gl_tone_at), beat = 4 * s16, k = since >= beat ? 15 : since * 16 / beat;
            if (tn & KIT_GT_GATE) y = u * 2 < s16 ? y : 0;
            if (tn & KIT_GT_CRUSH) y &= ~((1 << (8 + gl_depth / 20)) - 1);
            if (tn & KIT_GT_DOWN) { if (gl_hold_n-- <= 0) { gl_hold = y; gl_hold_n = 1 + gl_depth / 5; } y = gl_hold; }
            if (tn & KIT_GT_LPSWEEP) {
                int32_t a = GL_LP[k];
                gl_lp1 += ((y - gl_lp1) >> 1) * a >> 14;
                gl_lp2 += ((gl_lp1 - gl_lp2) >> 1) * a >> 14;
                y = gl_lp2;
            }
            if (tn & KIT_GT_HPSWEEP) {
                int32_t a = GL_HP[k];
                gl_hpo += ((y - gl_hpo) >> 1) * a >> 14;   /* the low part, taken away */
                y -= gl_hpo;
            }
            if (gl_mix < 100) { if (gl_mix % 10 == 0) y = (in * (10 - gl_mix / 10) + y * (gl_mix / 10)) * 6554 >> 16; else y = (in * (100 - gl_mix) + y * gl_mix) * 41 >> 12; }
        }
        mix[j] += y;
        gl_at++;
        if (++u >= s16) { u = 0; step++; if (step * s16 >= ls) step = 0; i16 = step & 15; bar = step >> 4;
            if (!pm) { move = gl_on && gl_live((int)bar, (int)i16) ? gl_pat[i16].move : KIT_GL_NONE; arg = gl_pat[i16].arg;
                gl_v = 0; gl_step_was = (int)i16; } }
    }
    gl_gt += KIT_BLOCK;
}
/* does the glitch need its bus (synth.c routes the tracks through it)? Not for the moves on notes alone */
int kit__gl_active(void) { return gl_mask && (gl_sound || gl_move || gl_tones || gl_buf); }
/* #347: up to +5.8 M (D-313: 23.5 to 29.3 M with four keys held), in the guard's tenths (10.6 M: 77) */
int kit__gl_cost(void) { return kit__gl_active() ? 42 : 0; }
#else   /* a variant without GLITCH (Learn): the API does nothing, the song plays as written */
void kit_glitch_pattern(const kit_glitch_step_t *steps, int where) { (void)steps; (void)where; }
void kit_glitch_tracks(unsigned mask) { (void)mask; }
unsigned kit_glitch_tracks_of(void) { return 0; }
void kit_glitch_punch(int move, unsigned tones, int depth, int mix) { (void)move; (void)tones; (void)depth; (void)mix; }
void kit_glitch_buffer(uint8_t *buf, int n) { (void)buf; (void)n; }
int kit_glitch_step(void) { return -1; }
int kit__gl_map(int t, int f, int L, int *off, int *tr, int *cap) { (void)t; (void)f; (void)L; (void)off; (void)tr; (void)cap; return -1; }
void kit__gl_block(const int32_t *x, int32_t *mix) { (void)x; (void)mix; }
int kit__gl_active(void) { return 0; }
int kit__gl_cost(void) { return 0; }
#endif
