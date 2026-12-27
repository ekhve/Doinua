/* SPDX-License-Identifier: GPL-3.0-only */
#define VB_IN __attribute__((always_inline))   /* D-422: the app builds without -finline-functions; the frame's own helpers stay inlined, as Vibe's frame rate (R-609) needs */
/* Vibe (ST-107, D-191): the Kursaal from the María Cristina bridge, lit by the music, as the Kursaal Lab v13
 * (docs/labs/kursaal-lab.html) draws it (D-084). SCL held on a track page or MIX opens it; the keys, knobs and the rest
 * play as on that page. The owner's sketch is decoded row by row every frame into the screen itself (the screen is
 * the LZ window: a row is relit 18 rows behind the decoder, when no copy can reach it any more), and only the
 * Kursaal, the windows, the lamps, the water, the bus and the sky's marks change. Integer maths (Q12: 4096 is 1.0),
 * no 64-bit multiplies (rule 8). Included by app.c after mixer.c. */
#include "kursaal_data.h"

#define VB_HOLD_MS 500                          /* SCL held this long: Vibe (R-511) */
#define Q 4096
#define VW 240
#define VFX0 80
#define VFX1 207
#define VSX1 240
#define VWY 158
#define VGU 32                                  /* the cube's grid (the lab's 64 x 40, at half: 4 KB less RAM) */
#define VGV 20
enum { VM_AUTO = 0, VM_BLOOM, VM_WAVE, VM_RIBBON, VM_RISE, VM_SOFT, VM_SCOPE };
static const uint8_t VB_LAMP[5][2] = { { 57, 120 }, { 100, 122 }, { 148, 122 }, { 191, 124 }, { 226, 122 } };
/* the patterns of each feeling, in turn: MIX door, then Track door (D-191) */
static const uint8_t VB_MF[6][3] = { { VM_BLOOM, VM_SOFT, VM_RIBBON }, { VM_RIBBON, VM_SOFT, VM_BLOOM },
    { VM_RIBBON, VM_BLOOM, VM_WAVE }, { VM_WAVE, VM_BLOOM, VM_SOFT }, { VM_RISE, VM_RIBBON, VM_WAVE }, { VM_RISE, VM_WAVE, VM_RIBBON } };
static const uint8_t VB_MFT[6][3] = { { VM_SCOPE, VM_BLOOM, VM_SOFT }, { VM_SCOPE, VM_RIBBON, VM_SOFT },
    { VM_SCOPE, VM_RIBBON, VM_BLOOM }, { VM_SCOPE, VM_WAVE, VM_BLOOM }, { VM_SCOPE, VM_RISE, VM_RIBBON }, { VM_SCOPE, VM_RISE, VM_WAVE } };
static const uint8_t VB_WARM[3][3] = { { 255, 200, 80 }, { 255, 124, 40 }, { 170, 90, 230 } };
static const uint8_t VB_COOL[3][3] = { { 70, 220, 255 }, { 50, 110, 255 }, { 150, 85, 255 } };
static const char *const VB_PC[12] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };

/* ---- maths: sin and e^-x by table ---- */
static const int16_t VB_SIN[65] = { 0, 101, 201, 301, 401, 501, 601, 700, 799, 897, 995, 1092, 1189, 1285, 1380, 1474, 1567,
    1660, 1751, 1842, 1931, 2019, 2106, 2191, 2276, 2359, 2440, 2520, 2598, 2675, 2751, 2824, 2896, 2967, 3035, 3102, 3166,
    3229, 3290, 3349, 3406, 3461, 3513, 3564, 3612, 3659, 3703, 3745, 3784, 3822, 3857, 3889, 3920, 3948, 3973, 3996, 4017,
    4036, 4052, 4065, 4076, 4085, 4091, 4095, 4096 };   /* sin, Q12, a quarter turn in 64 steps */
/* the scene's own code, small (D-199): drawn once a frame or on an event; the per-pixel work stays -Os, not inlined */
#ifdef __clang__
#define VB_SMALL __attribute__((minsize))
#else
#define VB_SMALL                                /* the host's gcc: -O2 */
#endif
#define VB_HOT __attribute__((noinline))
static int32_t vsin(int32_t x)                  /* x radians Q12 (any size): sin Q12 */
{
    int32_t a, i, f, s;
    x %= 25736;                                 /* 2 pi, Q12 */
    if (x < 0) x += 25736;
    a = x * 163 >> 10;                          /* 1/256 of a turn, Q4: 163 / 2^10 = 256 x 16 / (2 pi x 4096) */
    i = a >> 4 & 255;
    f = a & 15;
    s = i >> 6;
    i &= 63;
    {
        int32_t v = (s & 1) ? VB_SIN[64 - i] + (VB_SIN[63 - i < 0 ? 0 : 63 - i] - VB_SIN[64 - i]) * f / 16
                            : VB_SIN[i] + (VB_SIN[i + 1] - VB_SIN[i]) * f / 16;
        return s & 2 ? -v : v;
    }
}
static int32_t vcos(int32_t x) { return vsin(x + 6434); }
static const uint16_t VB_EXP[33] = { 4096, 3190, 2484, 1935, 1507, 1174, 914, 712, 554, 432, 336, 262, 204, 159, 124, 96, 75,
    58, 45, 35, 28, 21, 17, 13, 10, 8, 6, 5, 4, 3, 2, 2, 1 };   /* e^-x, Q12, x = 0..8 by 1/4 */
static int32_t vexp(int32_t x)                  /* e^-x for x >= 0 (Q12): Q12 */
{
    int32_t i, f;
    if (x <= 0) return Q;
    if (x >= 8 * Q) return 0;
    i = x >> 10;
    f = x & 1023;
    return VB_EXP[i] + (((int32_t)VB_EXP[i + 1] - VB_EXP[i]) * f >> 10);
}
static int32_t vmul(int32_t a, int32_t b) { return (a >> 12) * b + (((a & 4095) * b) >> 12); }   /* Q12 x Q12, a large */
static int32_t vcl(int32_t v, int32_t a, int32_t b) { return v < a ? a : v > b ? b : v; }
static int32_t vlerp(int32_t a, int32_t b, int32_t t) { return a + (((b - a) * t) >> 12); }   /* t Q12 */
static uint32_t vb_seed = 11;
static int32_t vrnd(void) { vb_seed = vb_seed * 1103515245u + 12345u; return (int32_t)(vb_seed >> 16 & 4095); }   /* 0..1 Q12 */
static int32_t vhash(int32_t x, int32_t y)       /* the lab's hash, 0..1 Q12 */
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (int32_t)((h ^ (h >> 16)) >> 20);
}
static int32_t vdecay(int32_t v, int32_t k, int32_t dt) { return vmul(v, vexp(k * dt / 1000)); }   /* v x e^(-k dt): k = -ln(base), Q12 */
#define K03 14365                               /* -ln 0.03, Q12 */
#define K10 9431
#define K12 8685
#define K25 5678
#define K15 7771
#define K20 6592
#define K50 2839
#define K02 16024

/* ---- the state ---- */
static uint8_t vb_on, vb_door, vb_pend, vb_eat_up, vb_leave_up, vb_home_up;   /* door 0 MIX, 1 a track */
static uint32_t vb_scl_at, vb_last_ms, vb_open_ms;
static int32_t vbE = Q / 2, vbV = Q * 3 / 10, vb_tf, vb_rib, vb_ribv, vb_chordv, vb_sweep_c = 2 * Q, vb_sweep_s;
static int32_t vb_kick, vb_snare, vb_bass, vb_live, vb_lamp[5], vb_bars[10], vb_lit[12], vb_fade = Q;
static uint8_t vb_ma = VM_SOFT, vb_mb = VM_SOFT, vb_rot, vb_lastmood = 255;
static uint8_t vb_w5[32], vb_w6[64], vb_d5[32], vb_d6[64];   /* by RGB565 channel: the still water (x .9, then KS_SW) and above the bridge (x 210 / 256) */
static int16_t vb_pal[3][3];                    /* the colours now (0..255) */
static int32_t vb_palq[3][3];                   /* and in 1/256ths: a frame's step is not lost to rounding, at any frame rate */
#if KIT_NTRACKS == 6
#define VB_MEM                                  /* six tracks: these in RAM, the pool holds the tracks (#166, D-302) */
#else
#define VB_MEM KIT_BIG
#endif
static uint32_t vb_hist[24] VB_MEM;                    /* the last notes' times (energy: notes a second) */
static uint8_t vb_nhist;
static int vb_tick = -1, vb_bar = -1, vb_loops, vb_beats;
static uint32_t vb_nbar;                        /* bars played while Vibe shows (the lab's bar count) */
static uint32_t vb_bus_at, vb_lastmel;
static uint8_t vb_bus_on;
static int8_t vb_wv[64] VB_MEM;                        /* SCOPE: the sound's wave */
static struct { int32_t f, e, d; } vb_voice[8] VB_MEM;
static struct { uint8_t on, tv; int16_t lv, e; } vb_ws[KS_NWIN] KIT_BIG;
static struct { int16_t x, y; uint8_t z, ph; int16_t e; } vb_dot[95] VB_MEM;
static struct { uint8_t x, y, p; } vb_star[16];
static struct { int16_t x, y, l; uint8_t live; } vb_spark[12] VB_MEM;
static struct { int16_t x, y, l; } vb_streak[3] VB_MEM, vb_glint[16] VB_MEM;
static struct { int16_t x, y, l; uint8_t c[3]; } vb_trail[8] VB_MEM;
static struct { uint8_t px[4][2]; int16_t l; } vb_cons;
static char vb_kname[16], vb_kval[16];
static int32_t vb_kl;                           /* the knob in the water: 1 when turned, fading */
static uint8_t vb_chord_pc[12], vb_nchord;      /* the chord sounding: its pitch classes */
static char vb_chord_name[16];
static kit_color_t vb_cells[VGU * VGV] KIT_BIG;         /* the cube's light, a cell each */
static kit_color_t vb_side[VGV] KIT_BIG;
static uint8_t vb_avg[VW][3] KIT_BIG;           /* the cube's colour above each column, for the water */
static kit_color_t vb_rowbuf[VW] KIT_BIG;       /* a row of the sketch as it is, for the water's wobble */
static uint8_t vb_xl[131] VB_MEM;                      /* the cube's left edge by row */

static VB_IN int vb_heard(int t) { return mix_heard(t); }
static int vb_scene_only(void) { return (set.explain >> 1) & 1; }   /* VIBE: SCENE ONLY (R-607): bit 1 of EXPLAIN's byte (D-199) */
static VB_IN int vb_playing(void) { return kit_seq_playing(); }
static int vb_drums_on(void) { return vb_playing() && song.count[KIT_TRACK_DRUMS] > 0 && vb_heard(KIT_TRACK_DRUMS); }
static VB_IN int vb_mood(void)                        /* 0 Calm, 1 Dreamy, 2 Happy, 3 Melancholic, 4 Joyful, 5 Intense */
{
    int b = vbV >= 0 ? 0 : 1;
    return vbE > Q * 6 / 10 ? 4 + b : vbE > Q * 35 / 100 ? 2 + b : b;
}
static VB_SMALL void vb_note_hist(uint32_t now) { vb_hist[vb_nhist++ % 24] = now ? now : 1; }
static VB_IN int vb_density(uint32_t now)
{
    int i, n = 0;
    for (i = 0; i < 24; i++) if (vb_hist[i] && now - vb_hist[i] < 3000) n++;
    return n;
}

/* ---- events (the lab's onKick, onSnare, onHat, onChord, onPhrase, onNote) ---- */
static VB_SMALL void vb_glint_new(void)
{
    int k, i;
    for (k = 0; k < 8; k++) {
        int x = vrnd() * VW >> 12, y = VWY + (vrnd() * (VW - VWY) >> 12);
        kit_color_t *r = kit_row(y);
        int c = r ? r[x] : 0, l = (((c >> 11) << 3) * 77 + (((c >> 5) & 63) << 2) * 141 + ((c & 31) << 3) * 38) >> 8;
        if (l > 107) {                          /* bright water: the sketch's reflections (the lab: > .42) */
            for (i = 0; i < 16; i++) if (vb_glint[i].l <= 0) { vb_glint[i].x = (int16_t)x; vb_glint[i].y = (int16_t)y; vb_glint[i].l = Q; return; }
            return;
        }
    }
}
static VB_IN VB_SMALL void vb_on_kick(uint32_t now)
{
    int i;
    vb_kick = Q;
    vb_note_hist(now);
    vb_beats++;
    vb_lamp[0] = vb_lamp[2] = vb_lamp[4] = Q;
    for (i = 0; i < 10; i++) { int32_t h = Q * 35 / 100 + (vhash(i, vb_tick) * 6 / 10); if (h > vb_bars[i]) vb_bars[i] = h; }
    if (vbE > Q * 6 / 10) vb_ws[vb_beats % KS_NWIN].e = Q;
    for (i = 0; i < 5; i++) vb_glint_new();
}
static VB_IN VB_SMALL void vb_on_snare(uint32_t now)
{
    vb_snare = Q;
    vb_note_hist(now);
    vb_lamp[1] = vb_lamp[3] = Q;
    if (vb_bars[5] < Q * 8 / 10) vb_bars[4] = vb_bars[5] = Q * 8 / 10;
}
static VB_IN VB_SMALL void vb_on_hat(void) { int j; for (j = 0; j < 5; j++) if (vb_lamp[j] < Q / 5) vb_lamp[j] = Q / 5; }
static VB_SMALL void vb_voice_add(int note, int32_t e, int32_t d)
{
    int i, k = 0;
    for (i = 1; i < 8; i++) if (vb_voice[i].e < vb_voice[k].e) k = i;
    vb_voice[k].f = note;                       /* the note: the wave's speed and size come from it */
    vb_voice[k].e = e;
    vb_voice[k].d = d;
}
static VB_SMALL void vb_on_note(int n, int live, uint32_t now)
{
    int i, x, k;
    vb_lastmel = now;
    vb_lit[n % 12] = Q;
    vb_voice_add(n, Q, Q / 4);
    if (!vb_drums_on() && vb_lamp[n % 5] < Q * 9 / 10) vb_lamp[n % 5] = Q * 9 / 10;
    vb_ribv += Q * 55 / 100;
    vb_bars[n % 10] = Q;
    for (k = 0; k < 12; k++) if (vb_spark[k].l <= 0) {
        vb_spark[k].x = (int16_t)(8 + (n * 37) % 60 + (n % 2 ? 130 : 0));
        vb_spark[k].y = (int16_t)((6 + (n * 13) % 26) << 4);
        vb_spark[k].l = Q;
        vb_spark[k].live = (uint8_t)live;
        break;
    }
    vb_ws[(n * 7) % KS_NWIN].e = Q;
    x = 10 + (n * 29) % 220;
    for (k = 0; k < 8; k++) if (vb_trail[k].l <= 0) {
        vb_trail[k].x = (int16_t)x;
        vb_trail[k].y = (int16_t)((VW - 2) << 4);
        vb_trail[k].l = Q;
        for (i = 0; i < 3; i++) vb_trail[k].c[i] = live ? (uint8_t)(i == 0 ? 140 : i == 1 ? 235 : 255) : (uint8_t)vb_pal[n % 3][i];
        break;
    }
    for (i = 0; i < 95; i++) if (vb_dot[i].x / 16 - x < 14 && x - vb_dot[i].x / 16 < 14) vb_dot[i].e = Q;
    if (live) {
        vb_live = Q;
        vb_note_hist(now);
        vb_sweep_c = -Q * 35 / 100;
        vb_sweep_s = Q * 125 / 100;
    }
}
static VB_IN VB_SMALL void vb_on_chord(const uint8_t *notes, int n)
{
    int i, root = 0, minor = 0;
    uint8_t pcs[12] = { 0 };
    for (i = 0; i < n; i++) pcs[notes[i] % 12] = 1;
    if (kit_identify_chord(notes, n, 0, 0, vb_chord_name, sizeof vb_chord_name, &root))
        minor = pcs[(root + 3) % 12] && !pcs[(root + 4) % 12];
    else {
        root = notes[0] % 12;
        minor = pcs[(root + 3) % 12] && !pcs[(root + 4) % 12];
        vb_chord_name[0] = 0;
    }
    vb_chordv = vb_chordv / 2 + (minor ? -Q / 2 : Q / 2);
    for (i = 0; i < KS_NWIN; i++) {
        vb_ws[i].on = vhash(i, (int32_t)vb_nbar) < (vbV >= 0 ? Q * 78 / 100 : Q * 42 / 100);
        vb_ws[i].tv = vbV < 0 && vhash(i, (int32_t)vb_nbar + 9) < Q * 3 / 10;
    }
    if (!vb_drums_on()) for (i = 0; i < 5; i++) if (vb_lamp[i] < Q / 2) vb_lamp[i] = Q / 2;
    for (i = 0; i < n && i < 5; i++) vb_voice_add(notes[i], Q * 6 / 10, Q / 2);
    for (i = 0; i < 3; i++) if (vb_streak[i].l <= 0) {
        vb_streak[i].x = (int16_t)((20 + (vhash((int32_t)vb_nbar, 1) * 120 >> 12)) << 4);
        vb_streak[i].y = (int16_t)((6 + (vhash((int32_t)vb_nbar, 2) * 24 >> 12)) << 4);
        vb_streak[i].l = Q;
        break;
    }
}
static VB_IN VB_SMALL void vb_on_phrase(void)
{
    int i, x0 = 12 + (vhash((int32_t)vb_nbar, 5) * 50 >> 12), y0 = 8 + (vhash((int32_t)vb_nbar, 6) * 18 >> 12);
    vb_sweep_c = -Q * 35 / 100;
    vb_sweep_s = Q * 85 / 100;
    for (i = 0; i < 4; i++) {
        vb_cons.px[i][0] = (uint8_t)(x0 + i * 9 + (vhash(i, (int32_t)vb_nbar) * 6 >> 12));
        vb_cons.px[i][1] = (uint8_t)(y0 + (vhash((int32_t)vb_nbar, i) * 12 >> 12));
    }
    vb_cons.l = Q;
}

static VB_IN int vb_drum_group(int t, int note)        /* 0 a kick, 1 a snare (claps, rims), 2 the rest: the pad's sound (My kit) */
{
    if (note >= KIT_DRUM_LO && note < KIT_DRUM_LO + KIT_DRUM_PADS) {
        int p = note - KIT_DRUM_LO;
        return kit_drum_group(dr_src_kit(t, p), dr_pads[t][p].src);
    }
    return note == 35 || note == 36 ? 0 : note >= 37 && note <= 40 ? 1 : 2;   /* General MIDI's */
}
/* the song as it plays: the notes the playhead passed since the last frame */
static VB_IN VB_SMALL void vb_song_events(uint32_t now)
{
    int tick = kit_seq_tick(), len = kit_song_length(&song), t, i;
    if (!vb_playing() || tick < 0 || len <= 0) { vb_tick = -1; return; }
    if (vb_tick < 0) { vb_tick = tick; vb_bar = tick / KIT_TICKS_PER_BAR; return; }
    if (tick == vb_tick) return;
    {
        int from = vb_tick, wrap = tick < from;  /* (from, tick], round the loop's end */
        int bar = tick / KIT_TICKS_PER_BAR;
        if (wrap) vb_loops++;
        for (t = 0; t < KIT_NTRACKS; t++) {
            uint8_t ch[8];
            int nch = 0;
            if (!vb_heard(t)) continue;
            for (i = 0; i < song.count[t]; i++) {
                const kit_song_note_t *nt = &kit_song_notes(&song, t)[i];
                int s = nt->start;
                if (!(wrap ? (s > from || s <= tick) : (s > from && s <= tick))) continue;
                if (t == KIT_TRACK_DRUMS) {
                    int g = vb_drum_group(t, nt->note);
                    if (g == 0) vb_on_kick(now);
                    else if (g == 1) vb_on_snare(now);
                    else vb_on_hat();
                } else if (t == KIT_TRACK_BASS) {
                    vb_bass = Q;
                    vb_note_hist(now);
                    if (vb_bars[2] < Q * 7 / 10) vb_bars[0] = vb_bars[1] = vb_bars[2] = Q * 7 / 10;
                    vb_voice_add(nt->note, Q / 2, Q / 2);
                } else if (t == KIT_TRACK_MELODY) {
                    vb_note_hist(now);
                    vb_on_note(nt->note, 0, now);
                } else if (nch < 8) ch[nch++] = nt->note;
            }
            if (nch) vb_on_chord(ch, nch);
        }
        if (bar != vb_bar || wrap) {             /* a new bar: the bus, the phrase, the next pattern */
            vb_nbar++;
            if (vb_nbar % 8 == 4) { vb_bus_at = now; vb_bus_on = 1; }
            if (vb_nbar % (vbE > Q * 6 / 10 ? 2 : 4) == 0) vb_on_phrase();
            if (vb_nbar % 8 == 0) vb_rot++;
            vb_bar = bar;
        }
    }
    vb_tick = tick;
    {                                           /* the chord sounding now, for the stars */
        int i2, n = 0;
        uint8_t notes[8];
        for (i = 0; i < 12; i++) vb_chord_pc[i] = 0;
        vb_nchord = 0;
        if (vb_heard(KIT_TRACK_CHORDS))
            for (i2 = 0; i2 < song.count[KIT_TRACK_CHORDS] && n < 8; i2++) {
                const kit_song_note_t *nt = &kit_song_notes(&song, KIT_TRACK_CHORDS)[i2];
                if (nt->start <= tick && tick < nt->start + nt->len) { notes[n++] = nt->note; vb_chord_pc[nt->note % 12] = 1; }
            }
        for (i = 0; i < 12; i++) vb_nchord += vb_chord_pc[i];
        if (n && !kit_identify_chord(notes, n, 0, 0, vb_chord_name, sizeof vb_chord_name, &i2)) {
            vb_chord_name[0] = 0;
            for (i = 0; i < 12; i++) if (vb_chord_pc[i]) { int k; for (k = 0; VB_PC[i][k] && k < 3; k++) vb_chord_name[k] = VB_PC[i][k]; vb_chord_name[k] = 0; break; }
        }
    }
}

/* ---- the cube's patterns (the lab's fac): intensity Q12 and a colour 0..Q, or below 0 for the cyan sweep ---- */
static int32_t vb_rx[26] KIT_BIG, vb_ry[26] KIT_BIG;            /* RIBBON's points this frame */
static int32_t vb_bx[3], vb_by[3];              /* BLOOM's centres this frame */
static VB_IN VB_SMALL void vb_fac(int m, int32_t u, int32_t v, int32_t tf, int gu, int32_t *I, int32_t *c)
{
    if (m == VM_BLOOM) {
        int32_t s = 0, mm = 0, i;
        for (i = 0; i < 3; i++) {
            int32_t dx = vmul(u - vb_bx[i], Q * 3 / 2), dy = v - vb_by[i];
            int32_t f = vexp(((dx * dx >> 12) + (dy * dy >> 12)) * 4096 / 369);   /* / .09 */
            s += f;
            mm += f * i / 2;
        }
        *I = Q / 5 + vmul(Q * 85 / 100, s > Q * 12 / 10 ? Q * 12 / 10 : s);
        *c = s ? (int32_t)((mm << 6) / (s >> 6 ? s >> 6 : 1)) : Q / 2;
        return;
    }
    if (m == VM_WAVE) {
        int32_t cc = (vmul(tf, Q * 22 / 100) % (Q * 16 / 10)) - Q * 3 / 10;
        int32_t d = u + (vmul(Q * 22 / 100, vsin(vmul(v, Q * 32 / 10) + vmul(tf, Q * 8 / 10)))) - cc;
        int32_t b = vexp((d * d >> 12) * 4096 / 49);   /* / .012 */
        *I = Q * 16 / 100 + vmul(b, Q * 11 / 10) + vmul(Q * 8 / 100, vsin(u * 9 + tf));
        *c = -Q - b;
        return;
    }
    if (m == VM_RIBBON) {
        int32_t best = 0, bi = 0, i;
        for (i = 0; i < 26; i++) {
            int32_t dx = (u - vb_rx[i]) * 2, dy = v - vb_ry[i];
            int32_t e = (dx * dx >> 12) + (dy * dy >> 12);
            if (e < 8 * 49) {
                e = vexp(e * 4096 / 49) * (26 - i) / 26;   /* / .012 */
                if (e > best) { best = e; bi = i; }
            }
        }
        *I = Q * 14 / 100 + vmul(best, Q * 115 / 100);
        *c = bi * Q / 26;
        return;
    }
    if (m == VM_RISE) {
        int32_t i = u * 10 >> 12, fr, h, y;
        if (i > 9) i = 9;
        fr = u * 10 - i * Q;
        h = vb_bars[i];
        *c = i * Q / 9;
        if (fr < Q / 10 || fr > Q * 9 / 10) { *I = Q * 7 / 100; return; }
        y = Q - v;
        *I = y < h ? Q / 2 + (Q * 7 / 10) * y / (h ? h : 1) : Q * 8 / 100;
        return;
    }
    if (m == VM_SCOPE) {
        int i = gu * 64 / VGU;
        int32_t yv = Q / 2 - (Q * 36 / 100) * vb_wv[i] / 127, dd = v - yv;
        *I = Q / 10 + vmul(Q * 135 / 100, vexp((dd * dd >> 12) * 4096 / 14)) + (v - Q / 2 < 49 && Q / 2 - v < 49 ? Q * 12 / 100 : 0);
        *c = Q / 4 + u / 2;
        return;
    }
    *I = Q * 22 / 100 + vmul(Q * 12 / 100, vsin(u * 3 + vmul(tf, Q * 35 / 100))) + vmul(Q / 10, vsin(v * 4 - vmul(tf, Q / 4) + u * 2));
    *c = Q / 2 + vsin(u * 2 + vmul(tf, Q / 10)) / 2;
}
static VB_IN VB_SMALL void vb_palc(int32_t m, int32_t *r, int32_t *g, int32_t *b)
{
    int k;
    int32_t o[3];
    if (m < 0) {                                /* the sweep: cyan */
        int32_t bb = -Q - m;
        if (bb > Q) bb = Q;
        if (bb < 0) bb = 0;
        for (k = 0; k < 3; k++) {
            int32_t a = vlerp(vb_pal[1][k], VB_COOL[0][k], Q * 6 / 10);
            o[k] = vlerp(a, k == 0 ? 150 : k == 1 ? 240 : 255, bb);
        }
    } else if (m < Q / 2) for (k = 0; k < 3; k++) o[k] = vlerp(vb_pal[0][k], vb_pal[1][k], m * 2);
    else for (k = 0; k < 3; k++) o[k] = vlerp(vb_pal[1][k], vb_pal[2][k], (m - Q / 2) * 2);
    *r = o[0]; *g = o[1]; *b = o[2];
}
static VB_IN VB_SMALL void vb_cells_draw(int32_t t)
{
    int gu, gv, k;
    for (gu = 0; gu < VGU; gu++) {
        int32_t u = (gu * 2 + 1) * Q / (VGU * 2);
        for (gv = 0; gv < VGV; gv++) {
            int32_t v = (gv * 2 + 1) * Q / (VGV * 2), I, m, I2, m2, r, g, b, kk, sw, dd;
            vb_fac(vb_mb, u, v, vb_tf, gu, &I, &m);
            if (vb_fade < Q) {
                vb_fac(vb_ma, u, v, vb_tf, gu, &I2, &m2);
                I = vlerp(I2, I, vb_fade);
                if (m >= 0 && m2 >= 0) m = vlerp(m2, m, vb_fade);
            }
            I += vmul(vmul(vb_kick, Q * 35 / 100), vmul(v, v));
            I = vmul(I, Q + vmul(vb_bass, Q / 4));
            I = Q * 28 / 100 + vmul(I, Q * 95 / 100);
            if ((v > Q * 31 / 100 && v < Q * 35 / 100) || (v > Q * 64 / 100 && v < Q * 68 / 100)) I = vmul(I, Q * 85 / 100);
            vb_palc(m, &r, &g, &b);
            kk = vmul(I, Q * 13 / 10);
            dd = u + vmul(Q / 5, vsin(vmul(v, Q * 32 / 10) + t)) - vb_sweep_c;
            sw = vmul(vb_sweep_s, vexp((dd * dd >> 12) * 100));   /* / .01 */
            r = vcl((r * kk >> 12) + (sw * 90 >> 12), 0, 255);
            g = vcl((g * kk >> 12) + (sw * 210 >> 12), 0, 255);
            b = vcl((b * kk >> 12) + (sw * 255 >> 12), 0, 255);
            vb_cells[gu * VGV + gv] = KIT_RGB(r, g, b);
        }
    }
    for (gv = 0; gv < VGV; gv++) {              /* the side: the front's right edge at about half (R-611) */
        int32_t r = 0, g = 0, b = 0;
        for (gu = VGU - 3; gu < VGU; gu++) {
            kit_color_t c = vb_cells[gu * VGV + gv];
            r += (c >> 11) << 3; g += ((c >> 5) & 63) << 2; b += (c & 31) << 3;
        }
        vb_side[gv] = KIT_RGB(r * 55 / 300, g * 55 / 300, b * 55 / 300);
    }
    for (k = 0; k < VW; k++) {                   /* the cube's colour above each column, for the water */
        int g2 = k < VFX0 ? -1 : (k - VFX0) * VGU / (VFX1 - VFX0);
        int32_t r = 0, g = 0, b = 0;
        if (g2 < 0) { vb_avg[k][0] = vb_avg[k][1] = vb_avg[k][2] = 0; continue; }
        if (g2 >= VGU) g2 = VGU - 1;
        for (gv = 0; gv < VGV; gv++) {
            kit_color_t c = vb_cells[g2 * VGV + gv];
            r += (c >> 11) << 3; g += ((c >> 5) & 63) << 2; b += (c & 31) << 3;
        }
        vb_avg[k][0] = (uint8_t)(r / VGV); vb_avg[k][1] = (uint8_t)(g / VGV); vb_avg[k][2] = (uint8_t)(b / VGV);
    }
}

/* ---- the sketch (D-199): KS_Z decoded into the screen, LZ77 over KS_PAL, Huffman coded ---- */
static VB_IN int vb_lum(kit_color_t c) { return (((c >> 11) << 3) * 77 + (((c >> 5) & 63) << 2) * 141 + ((c & 31) << 3) * 38) >> 8; }
#define VB_NEED(n) while (zn < (n)) { zb |= (uint32_t)*zp++ << zn; zn += 8; }
#define VB_SYM(cnt, sym, out) do { int code_ = 0, first_ = 0, index_ = 0, len_ = 1; VB_NEED(16); \
    for (;; len_++) { code_ |= (int)(zb & 1); zb >>= 1; zn--; \
        if (code_ - first_ < cnt[len_]) { out = sym[index_ + code_ - first_]; break; } \
        index_ += cnt[len_]; first_ = (first_ + cnt[len_]) << 1; code_ <<= 1; } } while (0)
static const uint8_t *vb_zp;                    /* the decoder between rows: the next byte of KS_Z, */
static uint32_t vb_zb;                          /* the bits read (LSB first) and how many, */
static int vb_zn, vb_zl, vb_zd, vb_dy;          /* a copy's pixels left and its distance; the rows decoded */
static VB_HOT void vb_decode_row(void)          /* the sketch's next row into the screen: Huffman codes MSB first */
{
    kit_color_t *row = kit_row(vb_dy), *p = row, *end = row + VW;
    const uint8_t *zp = vb_zp;
    uint32_t zb = vb_zb;
    int zn = vb_zn, l = vb_zl, d = vb_zd;
    for (;;) {
        int s;
        while (l && p < end) { *p = p[-d]; p++; l--; }
        if (p >= end) break;
        VB_SYM(KS_LCNT, KS_LSYM, s);
        if (s < KS_NCOL) { *p++ = KS_PAL[s]; continue; }
        s -= KS_NCOL;
        VB_NEED(8);
        l = KS_LBASE[s] + (int)(zb & ((1u << KS_LBITS[s]) - 1)); zb >>= KS_LBITS[s]; zn -= KS_LBITS[s];
        VB_SYM(KS_DCNT, KS_DSYM, s);
        VB_NEED(16);
        d = KS_DBASE[s] + (int)(zb & ((1u << KS_DBITS[s]) - 1)); zb >>= KS_DBITS[s]; zn -= KS_DBITS[s];
    }
    vb_zp = zp; vb_zb = zb; vb_zn = zn; vb_zl = l; vb_zd = d;
    vb_dy++;
}
static VB_IN int vb_house(int x, int y, int l) { return (x >= 220 && y >= 79) || (x >= 230 && y >= 64) || (x >= 200 && y >= 100 && l < 92); }
static VB_IN int vb_near_lamp(int x, int y, int r)
{
    int j;
    for (j = 0; j < 5; j++) {
        int dx = x - VB_LAMP[j][0], dy = y - VB_LAMP[j][1];
        if (dx * dx + dy * dy < r || (dx > -2 && dx < 2 && y > VB_LAMP[j][1])) return 1;
    }
    return 0;
}
static VB_IN kit_color_t vb_cell_at(int32_t su, int32_t sv)   /* the cube's light at (u, v), between the cells */
{
    int32_t fu = su * VGU - Q / 2, fv = sv * VGV - Q / 2;
    int gu, gv, k;
    int32_t au, av, o[3];
    kit_color_t c00, c10, c01, c11;
    if (fu < 0) fu = 0;
    if (fv < 0) fv = 0;
    gu = fu >> 12; gv = fv >> 12;
    if (gu >= VGU - 1) { gu = VGU - 2; fu = (VGU - 1) * Q; }
    if (gv >= VGV - 1) { gv = VGV - 2; fv = (VGV - 1) * Q; }
    au = (fu - gu * Q) >> 4; av = (fv - gv * Q) >> 4;   /* 0..256 */
    c00 = vb_cells[gu * VGV + gv]; c10 = vb_cells[(gu + 1) * VGV + gv];
    c01 = vb_cells[gu * VGV + gv + 1]; c11 = vb_cells[(gu + 1) * VGV + gv + 1];
    for (k = 0; k < 3; k++) {
        int sh = k == 0 ? 11 : k == 1 ? 5 : 0, mk = k == 1 ? 63 : 31;
        int32_t a = (c00 >> sh) & mk, b = (c10 >> sh) & mk, c = (c01 >> sh) & mk, d = (c11 >> sh) & mk;
        int32_t top = a * 256 + (b - a) * au, bot = c * 256 + (d - c) * au;
        o[k] = (top * 256 + (bot - top) * av) >> 16;
    }
    return (kit_color_t)(o[0] << 11 | o[1] << 5 | o[2]);
}
static int16_t vb_wst[VW], vb_lw[VW];           /* the water: a row pair's ripple; the lamps' light by column, Q12 */
static int32_t vb_wob, vb_wamp, vb_wthr, vb_winv, vb_wka;   /* the pair's wobble; this frame's size, threshold, light */
static VB_IN VB_SMALL void vb_water_frame(void)       /* what the water's rows share this frame */
{
    int x, j;
    vb_wamp = Q / 2 + vmul(vb_kick, Q * 12 / 10) + vmul(vb_bass, Q * 8 / 10);
    vb_wthr = Q * 45 / 100 - vmul(vb_bass, Q * 14 / 100) - vmul(vb_live, Q / 10);
    vb_winv = Q * Q / (Q - vb_wthr);
    vb_wka = vmul(Q * 6 / 10, Q / 2 + vb_bass + vb_kick / 2);
    for (x = 0; x < VW; x++) {
        int32_t w = 0;
        for (j = 0; j < 5; j++) {
            int dd = x - VB_LAMP[j][0];
            if (dd < 0) dd = -dd;
            if (dd < 6) w += vmul((6 - dd) * Q / 6, Q * 35 / 100 + vb_lamp[j]);
        }
        vb_lw[x] = (int16_t)w;
    }
}
static VB_HOT void vb_relight(int y, kit_color_t *row, int32_t t)
{
    int x;
    if (y >= VWY) {                              /* the water: the sketch's reflections, wobbling, in the Kursaal's colours */
        int32_t f = Q - (y - VWY) * Q * 4 / 10 / (VW - VWY);
        if (!(y & 1)) {                          /* a pair of rows: one wobble, one ripple (the lab: y & ~1) */
            int32_t ph1 = y * 7782 + vmul(vb_tf, Q * 14 / 10), ph2 = -y * 2867 + vmul(vb_tf, Q * 6 / 10);
            vb_wob = vmul(vsin(y * 1843 + vmul(vb_tf, 2 * Q)), vb_wamp) >> 12;   /* .45 */
            for (x = 0; x < VW; x++) {
                int32_t n = Q / 2 + ((vsin(x * 942 + ph1) * 6 / 10 + vsin(x * 205 + ph2) * 4 / 10) >> 1);
                vb_wst[x] = (int16_t)(n < vb_wthr ? 0 : (n - vb_wthr) * vb_winv >> 12);
            }
        }
        for (x = 0; x < VW; x++) vb_rowbuf[x] = row[x];
        for (x = 0; x < VW; x++) {
            int sx = x + vb_wob, l;
            int32_t st, stf, a, tn, lr, cr, cg, cb;
            kit_color_t c;
            if (sx < 0) sx = 0;
            if (sx > VW - 1) sx = VW - 1;
            c = vb_rowbuf[sx];
            st = vb_wst[sx];
            if (!st) { row[x] = (kit_color_t)(vb_w5[c >> 11] << 11 | vb_w6[(c >> 5) & 63] << 5 | vb_w5[c & 31]); continue; }   /* still */
            l = vb_lum(c);
            stf = st * f >> 12;
            a = Q * 9 / 10 + (st * vb_wka >> 12);
            tn = l > 71 ? (l - 71) * stf >> 7 : 0;
            lr = vb_lw[sx] ? (vb_lw[sx] * stf >> 12) * 170 >> 12 : 0;
            cr = (((c >> 11) << 3) * a >> 12) + (vb_avg[sx][0] * tn >> 12) + lr;
            cg = ((((c >> 5) & 63) << 2) * a >> 12) + (vb_avg[sx][1] * tn >> 12) + lr * 7 / 10;
            cb = (((c & 31) << 3) * a >> 12) + (vb_avg[sx][2] * tn >> 12) + lr * 3 / 10;
            row[x] = KIT_RGB(KS_SW[vcl(cr, 0, 255)], KS_SW[vcl(cg, 0, 255)], KS_SW[vcl(cb, 0, 255)]);
        }
        return;
    }
    if (y > 130) return;                         /* the bridge: the sketch as it is */
    for (x = 0; x < VW; x++) vb_rowbuf[x] = row[x];
    if (y < 130)                                 /* above the bridge, a little darker (the lab: x .82) */
        for (x = 0; x < VW; x++) {
            kit_color_t c = row[x];
            row[x] = (kit_color_t)(vb_d5[c >> 11] << 11 | vb_d6[(c >> 5) & 63] << 5 | vb_d5[c & 31]);
        }
    for (x = vb_xl[y]; x < VW; x++) {            /* the Kursaal: the front and the side */
        int side = x >= VFX1, l;
        int32_t top, bot, su, sv;
        kit_color_t c = vb_rowbuf[x], k;
        if (side) { top = (39 * Q + (10 * Q) * (x - VFX1) / (VSX1 - VFX1)) + Q; bot = 117 * Q; }
        else { top = (66 * Q - (27 * Q) * (x - VFX0) / (VFX1 - VFX0)) + Q; bot = 126 * Q - (9 * Q) * (x - VFX0) / (VFX1 - VFX0); }
        if (y * Q < top || y * Q >= bot) continue;
        l = vb_lum(c);
        if (vb_house(x, y, l) || (y >= 115 && vb_near_lamp(x, y, 20))) continue;
        sv = (y * Q - top) * 64 / ((bot - top) >> 6);
        if (side) k = vb_side[vcl(sv * VGV >> 12, 0, VGV - 1)];
        else {
            int32_t xl = vb_xl[y] * Q + Q / 2;
            su = vcl((x * Q - xl) * 64 / (((VFX1 * Q - xl) >> 6) ? (VFX1 * Q - xl) >> 6 : 1), 0, Q);
            k = vb_cell_at(su, sv);
        }
        {
            int32_t lm = Q * 4 / 10 + l * 24;   /* .4 + 1.5 L */
            int32_t cr = ((((c >> 11) << 3) * 15) / 100) + ((((k >> 11) << 3) * lm >> 12) * 85 / 100);
            int32_t cg = (((((c >> 5) & 63) << 2) * 15) / 100) + (((((k >> 5) & 63) << 2) * lm >> 12) * 85 / 100);
            int32_t cb = ((((c & 31) << 3) * 15) / 100) + ((((k & 31) << 3) * lm >> 12) * 85 / 100);
            row[x] = KIT_RGB(KS_SC[vcl(cr, 0, 255)], KS_SC[vcl(cg, 0, 255)], KS_SC[vcl(cb, 0, 255)]);
        }
    }
    for (x = 0; x < KS_NRUNS; x++) {             /* the houses' windows (R-612, R-613) */
        int k2, w = KS_RUNS[x][2] & 15;
        if (KS_RUNS[x][0] != y) continue;
        for (k2 = KS_RUNS[x][1]; k2 <= KS_RUNS[x][1] + (KS_RUNS[x][2] >> 4); k2++) {
            kit_color_t c = vb_rowbuf[k2];
            int32_t r = (c >> 11) << 3, g = ((c >> 5) & 63) << 2, b = (c & 31) << 3;
            if (vb_ws[w].tv) {
                int32_t fl = Q * 55 / 100 + vmul(Q * 45 / 100, vmul(vsin(t * 13 + w * 3 * Q), vsin(t * 7 + w * Q)));
                row[k2] = KIT_RGB(r / 4, vcl(g * 3 / 10 + (90 * fl >> 12), 0, 255), vcl(b * 3 / 10 + (190 * fl >> 12), 0, 255));
            } else {
                int32_t a = vb_ws[w].lv + vmul(vb_ws[w].e, Q * 9 / 10);
                row[k2] = KIT_RGB(vcl((r * a >> 12) + (vb_ws[w].e * 50 >> 12), 0, 255), vcl((g * a >> 12) + (vb_ws[w].e * 35 >> 12), 0, 255), vcl(b * a >> 12, 0, 255));
            }
        }
    }
}

/* ---- overlays ---- */
static VB_IN VB_HOT void vb_blend(int x, int y, int r, int g, int b, int32_t a)   /* a Q12 */
{
    kit_color_t *row, c;
    int32_t cr, cg, cb;
    if ((unsigned)x >= VW || (unsigned)y >= VW || a <= 0) return;
    if (a > Q) a = Q;
    row = kit_row(y);
    c = row[x];
    cr = (c >> 11) << 3; cg = ((c >> 5) & 63) << 2; cb = (c & 31) << 3;
    row[x] = KIT_RGB(cr + ((r - cr) * a >> 12), cg + ((g - cg) * a >> 12), cb + ((b - cb) * a >> 12));
}
static VB_IN VB_HOT void vb_add(int x, int y, int r, int g, int b, int32_t a)    /* additive ('lighter') */
{
    kit_color_t *row, c;
    if ((unsigned)x >= VW || (unsigned)y >= VW || a <= 0) return;
    row = kit_row(y);
    c = row[x];
    row[x] = KIT_RGB(vcl(((c >> 11) << 3) + (r * a >> 12), 0, 255), vcl((((c >> 5) & 63) << 2) + (g * a >> 12), 0, 255), vcl(((c & 31) << 3) + (b * a >> 12), 0, 255));
}
static VB_HOT void vb_fill(int x, int y, int w, int h, int r, int g, int b, int32_t a)
{
    int i, j;
    for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) vb_blend(i, j, r, g, b, a);
}
static VB_HOT void vb_line(int x0, int y0, int x1, int y1, int r, int g, int b, int32_t a)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y1 - y0 : y0 - y1, n = dx > dy ? dx : dy, i;
    if (!n) n = 1;
    for (i = 0; i <= n; i++) vb_blend(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, r, g, b, a);
}
static VB_SMALL void vb_posts(kit_color_t *saved, int back)   /* the lamp posts' dark pixels: kept, or put back over the bus */
{
    int j, y, k, n = 0, m = 0;
    for (j = 0; j < 5; j++)
        for (y = VB_LAMP[j][1] + 3; y < 146; y++, m++)
            for (k = 0; k < 5; k++) if (KS_PMASK[m] >> k & 1) {
                kit_color_t *p = kit_row(y) + VB_LAMP[j][0] - 2 + k;
                if (back) *p = saved[n++]; else saved[n++] = *p;
            }
}
static VB_IN VB_SMALL void vb_bus(int32_t q)                    /* the night bus, behind the lamp posts (R-603) */
{
    int x = -40 + (q * (VW + 80) >> 12), y = 127 - (vb_kick > Q * 6 / 10 ? 1 : 0), k, i;
    kit_color_t saved[KS_NPOST];
    vb_posts(saved, 0);
    vb_fill(x, y, 36, 13, 0x0f, 0x21, 0x48, Q);
    vb_fill(x, y, 36, 2, 0x3a, 0x45, 0x60, Q);
    vb_fill(x, y + 10, 36, 3, 0x09, 0x15, 0x30, Q);
    for (k = 0; k < 7; k++) vb_fill(x + 2 + k * 4, y + 3, 3, 4, 200, 150 + (k * 13) % 30, 90, Q * 75 / 100);
    vb_fill(x + 31, y + 3, 5, 6, 0x3d, 0x58, 0x78, Q);
    vb_fill(x + 5, y + 13, 5, 2, 0x0b, 0x0d, 0x14, Q);
    vb_fill(x + 25, y + 13, 5, 2, 0x0b, 0x0d, 0x14, Q);
    for (k = 0; k < 28; k++) for (i = 0; i < 5; i++) vb_add(x + 36 + k, y + 7 + i, 255, 240, 180, Q * 45 / 100 * (28 - k) / 28);
    vb_fill(x, y + 7, 1, 3, 255, 90, 60, Q * 95 / 100);
    vb_posts(saved, 1);
}
static VB_IN int32_t vb_sqrt(int32_t v)               /* sqrt of a Q12 value 0..Q: Q12 */
{
    int32_t r = 0, b = 1 << 24, x = v << 12;    /* isqrt(v x 4096) */
    while (b > x) b >>= 2;
    while (b) { if (x >= r + b) { x -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return r;
}
static VB_IN VB_SMALL void vb_moon(int32_t q, int loop)         /* once a loop across the sky; four loops from crescent to full and back (R-604) */
{
    int32_t x = -10 * Q + q * 260, y = 11 * Q - vmul(vsin(vmul(12868, q)), 5 * Q), f = ((loop % 4) * Q + q) / 4;
    int32_t ph = vmul(12868, Q * 35 / 100 + vmul(Q * 13 / 10, f)), lit = (Q - vcos(ph)) / 2, cph = vcos(ph), cph2 = vcos(ph - 12868);
    int xi = x >> 12, yi = y >> 12, dx, dy;
    if (lit > Q / 50)                            /* the glow: .7 at the middle, .22 at 35 %, nothing at 22 px */
        for (dy = -22; dy <= 22; dy++) for (dx = -22; dx <= 22; dx++) {
            int32_t d = vb_sqrt(vcl((dx * dx + dy * dy) * Q / 484, 0, Q)), a;
            if (d >= Q) continue;
            a = d < Q * 35 / 100 ? vlerp(Q * 7 / 10, Q * 22 / 100, d * 100 / 35) : vlerp(Q * 22 / 100, 0, (d - Q * 35 / 100) * 100 / 65);
            vb_blend(xi + dx, yi + dy, 255, 248, 215, vmul(a, lit));
        }
    for (dy = -6; dy <= 6; dy++) {
        int32_t ny = dy * Q / 6, w = vb_sqrt(vcl(Q - vmul(ny, ny), 0, Q));
        for (dx = -6; dx <= 6; dx++) {
            int32_t nx = dx * Q / 6;
            int on;
            if (vmul(nx, nx) + vmul(ny, ny) > Q) continue;
            on = ph < 12868 ? nx > vmul(w, cph) : nx < vmul(w, cph2);
            if (on) {
                if ((dx == -2 && dy == -2) || (dx == 2 && dy == 1)) vb_blend(xi + dx, yi + dy, 0xcd, 0xc8, 0xaf, Q);
                else vb_blend(xi + dx, yi + dy, 0xff, 0xfb, 0xe8, Q);
            } else vb_blend(xi + dx, yi + dy, 150, 160, 200, Q * 13 / 100);
        }
    }
    if (vrnd() < 8 * vmul(lit, Q) / 60) {        /* the moon's glints on the water */
        int i;
        for (i = 0; i < 16; i++) if (vb_glint[i].l <= 0) {
            vb_glint[i].x = (int16_t)(xi + (vrnd() * 7 >> 12) - 3); vb_glint[i].y = (int16_t)(VWY + 8 + (vrnd() * 60 >> 12)); vb_glint[i].l = Q; break;
        }
    }
}
static VB_IN VB_SMALL void vb_text_outlined(int x, int y, const char *s, int font, int align)
{
    int dx, dy;
    for (dy = -1; dy <= 1; dy++) for (dx = -1; dx <= 1; dx++) if (dx || dy) kit_text(x + dx, y + dy, s, font, align, KIT_RGB(5, 8, 25));
    kit_text(x, y, s, font, align, KIT_WHITE);
}
static VB_IN VB_SMALL void vb_chord_stars(void)                 /* the chord in a ring of 12 stars (R-605) */
{
    static const int8_t RX[12] = { 0, 16, 28, 32, 28, 16, 0, -16, -28, -32, -28, -16 }, RY[12] = { -32, -28, -16, 0, 16, 28, 32, 28, 16, 0, -16, -28 };
    int cx = 40, cy = 42, i, lit = 0, first = -1, prev = -1;
    for (i = 0; i < 12; i++) if (vb_lit[i] > Q * 3 / 10) lit = 1;
    if (!vb_nchord && !lit) return;
    if (vb_nchord) {
        for (i = 0; i < 12; i++) if (vb_chord_pc[i]) {
            if (prev >= 0) vb_line(cx + RX[prev], cy + RY[prev], cx + RX[i], cy + RY[i], vb_pal[0][0], vb_pal[0][1], vb_pal[0][2], Q * 38 / 100);
            else first = i;
            prev = i;
        }
        if (first >= 0 && prev != first) vb_line(cx + RX[prev], cy + RY[prev], cx + RX[first], cy + RY[first], vb_pal[0][0], vb_pal[0][1], vb_pal[0][2], Q * 38 / 100);
    }
    for (i = 0; i < 12; i++) {
        int32_t a = vcl(Q * 22 / 100 + vb_lit[i] + (vb_chord_pc[i] ? Q * 35 / 100 : 0), 0, Q);
        int x = cx + RX[i], y = cy + RY[i];
        vb_fill(x - 1, y - 1, 2, 2, 255, 255, 255, a);
        if (a > Q * 6 / 10) {
            int r = vb_lit[i] > Q * 3 / 10 ? 140 : vb_pal[0][0], g = vb_lit[i] > Q * 3 / 10 ? 235 : vb_pal[0][1], b = vb_lit[i] > Q * 3 / 10 ? 255 : vb_pal[0][2];
            vb_fill(x - 2, y - 1, 4, 2, r, g, b, a * 7 / 10);
            vb_fill(x - 1, y - 2, 2, 4, r, g, b, a * 7 / 10);
        }
    }
    if (vb_nchord && vb_chord_name[0]) {
        int len = 0;
        while (vb_chord_name[len]) len++;
        vb_text_outlined(cx, cy - (len > 4 ? 6 : 8), vb_chord_name, len > 4 ? KIT_FONT_XSMALL : KIT_FONT_SMALL, KIT_ALIGN_CENTER);
    }
}
static int32_t vb_kfrac_now(void);
static VB_IN VB_SMALL void vb_knob_band(void)                   /* a knob's name and value in the water (R-606) */
{
    int32_t a = vcl(vb_kl * 5 / 2, 0, Q), f = vb_kfrac_now();
    int y = 212, bx = 92, bw = VW - 140;
    if (vb_kl <= 0) return;
    vb_fill(0, y, VW, 24, 4, 8, 28, vmul(a, Q * 72 / 100));
    if (a > Q / 2) {
        kit_text(10, y + 5, vb_kname, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, KIT_WHITE);
        kit_text(VW - 10, y + 5, vb_kval, KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, KIT_WHITE);
    }
    if (f >= 0) {
        vb_fill(bx, y + 10, bw, 4, 255, 255, 255, vmul(a, Q * 22 / 100));
        vb_fill(bx, y + 10, (int)(bw * f >> 12), 4, vb_pal[0][0], vb_pal[0][1], vb_pal[0][2], a);
    }
}
static VB_IN VB_SMALL void vb_lamps(void)                       /* always clear, blooming on the kick (1, 3, 5) and the snare (2, 4) (R-600, R-601) */
{
    int j, dx, dy;
    for (j = 0; j < 5; j++) {
        int x = VB_LAMP[j][0], y = VB_LAMP[j][1];
        int32_t e = vb_lamp[j] > Q * 13 / 10 ? Q * 13 / 10 : vb_lamp[j], r = 6 * Q + e * 12, a0 = vcl(Q * 3 / 10 + vmul(Q * 7 / 10, e), 0, Q);
        int ri = r >> 12;
        for (dy = -ri; dy <= ri; dy++) for (dx = -ri; dx <= ri; dx++) {
            int32_t d = (dx * dx + dy * dy) * Q / (ri * ri), fall;
            if (d >= Q) continue;
            fall = Q - d;                        /* the gradient: 255,180,80 at the middle to 255,140,40 at the edge */
            vb_add(x + dx, y + dy, 255, 140 + (40 * fall >> 12), 40 + (40 * fall >> 12), vmul(a0, vmul(fall, fall)) * 3 / 4);
        }
        vb_fill(x - 1, y - 1, 3, 3, 255, 248, 220, vcl(Q * 55 / 100 + vmul(Q * 45 / 100, e), 0, Q));
    }
}

/* ---- a frame ---- */
static VB_IN VB_SMALL void vb_feel(uint32_t now, int32_t dt)    /* the music's feeling: energy and brightness (R-517) */
{
    int tonic = 0, minor = 0, i;
    int32_t dens = vcl(vb_density(now) * Q / 24, 0, Q), eT, vT, w;
    kit_song_key(&song, &tonic, &minor);
    if (song.count[KIT_TRACK_CHORDS] == 0 || !vb_playing()) vb_chordv = vdecay(vb_chordv, K50, dt);
    eT = vb_playing() ? vcl(((int32_t)song.bpm - 60) * Q / 80 * 4 / 10 + dens * 45 / 100 + (vb_drums_on() ? Q * 15 / 100 : 0) + vb_live / 5, 0, Q)
                      : vcl(dens * 9 / 10 + vb_live / 5, 0, Q);
    vT = vcl(vmul(vb_chordv, Q * 4 / 10) + (minor ? -Q * 55 / 100 : Q * 45 / 100), -Q, Q);
    vbE += (eT - vbE) * (dt > 1500 ? 1500 : dt) / 1500;
    vbV += (vT - vbV) * (dt > 2000 ? 2000 : dt) / 2000;
    vb_tf += dt * (Q * 35 / 100 + vmul(Q * 13 / 10, vbE)) / 1000;
    vb_tf %= 25736 * 1000;                       /* 2 pi x 1000 s: the patterns' every multiplier repeats */
    vb_kick = vdecay(vb_kick, K03, dt); vb_snare = vdecay(vb_snare, K03, dt); vb_bass = vdecay(vb_bass, K03, dt); vb_live = vdecay(vb_live, K10, dt);
    for (i = 0; i < 5; i++) vb_lamp[i] = vdecay(vb_lamp[i], K12, dt);
    for (i = 0; i < 12; i++) vb_lit[i] = vdecay(vb_lit[i], K25, dt);
    for (i = 0; i < 8; i++) vb_voice[i].e = vdecay(vb_voice[i].e, vmul(K02, vb_voice[i].d * 4), dt);
    {                                           /* SCOPE: the voices' wave */
        int32_t sum = 0;
        int k;
        for (k = 0; k < 8; k++) if (vb_voice[k].e > Q / 50) sum += vb_voice[k].e;
        for (i = 0; i < 64; i++) {
            int32_t u = i * Q / 64, yv = 0;
            if (sum) {
                for (k = 0; k < 8; k++) {
                    int32_t oct, sp;
                    if (vb_voice[k].e <= Q / 50) continue;
                    oct = (vb_voice[k].f - 33) * Q / 12;          /* log2(f / 55) */
                    sp = Q + vmul(oct, Q * 9 / 10);
                    yv += vmul(vb_voice[k].e, vsin(vmul(25736, vmul(sp, u)) - vmul(vb_tf, 3 * Q + (vb_voice[k].f - 33) * 3 * Q / 36)));
                }
                yv = yv * Q / (sum > Q ? sum : Q);
            } else yv = vsin(u * 20 + vb_tf * 4) * 4 / 100;
            vb_wv[i] = (int8_t)vcl(yv * 127 / Q, -127, 127);
        }
    }
    vb_rib += dt * (Q * 4 / 10 + vmul(Q * 9 / 10, vbE) + vb_ribv) / 1000;
    vb_rib %= 25736 * 100;
    vb_ribv = vdecay(vb_ribv, K10, dt);
    for (i = 0; i < 10; i++) {
        int32_t fl = Q * 8 / 100 + vmul(Q * 3 / 100, vsin((int32_t)(now % 100000) * 8192 / 1000 + i * Q));
        vb_bars[i] -= dt * Q * 9 / 10 / 1000;
        if (vb_bars[i] < fl) vb_bars[i] = fl;
    }
    w = (vbV + Q) / 2;
    for (i = 0; i < 3; i++) {
        int k;
        for (k = 0; k < 3; k++) {
            int32_t target = vlerp(VB_COOL[i][k], VB_WARM[i][k], w);
            vb_palq[i][k] += (target * 256 - vb_palq[i][k]) / 100 * (dt > 833 ? 833 : dt) * 12 / 100;
            vb_pal[i][k] = (int16_t)((vb_palq[i][k] + 128) >> 8);
        }
    }
    vb_sweep_c += dt * Q * 11 / 10 / 1000;
    for (i = 0; i < KS_NWIN; i++) {
        vb_ws[i].e = (int16_t)vdecay(vb_ws[i].e, K15, dt);
        vb_ws[i].lv = (int16_t)(vb_ws[i].lv + ((vb_ws[i].on ? Q : Q * 12 / 100) - vb_ws[i].lv) * (dt > 500 ? 500 : dt) * 2 / 1000);
    }
    if (vrnd() < dt * (3 * Q + 25 * vbE) / 1000) vb_glint_new();
    {                                           /* the pattern: of the feeling, every 8 bars the next, a 2 s fade (R-518, R-519) */
        int want, md = vb_mood();
        if (!vb_playing() && now - vb_lastmel > 3000) want = VM_SOFT;
        else {
            if (md != vb_lastmood) { vb_lastmood = (uint8_t)md; vb_rot = 0; }
            want = vb_door ? VB_MFT[md][vb_rot % 3] : VB_MF[md][vb_rot % 3];
        }
        if (want != vb_mb) { vb_ma = vb_mb; vb_mb = (uint8_t)want; vb_fade = 0; }
        vb_fade += dt * Q / 2000;
        if (vb_fade > Q) vb_fade = Q;
    }
    for (i = 0; i < 3; i++) {                    /* BLOOM's centres, RIBBON's points */
        vb_bx[i] = Q / 2 + vmul(Q * 45 / 100, vsin(vmul(vb_tf, Q * 13 / 100 * (i + 1)) + i * 8602));
        vb_by[i] = Q / 2 + vmul(Q * 4 / 10, vsin(vmul(vb_tf, (Q * 17 / 100) * (10 * i + 13) / 10) + i * Q));
    }
    for (i = 0; i < 26; i++) {
        int32_t s = vb_rib - i * 287, sn = vsin(s), d = Q + vmul(sn, sn);
        vb_rx[i] = Q / 2 + vmul(Q * 42 / 100, vcos(s)) * Q / d;
        vb_ry[i] = Q / 2 + vmul(vmul(Q * 8 / 10, sn), vcos(s)) * Q / d;
    }
}
static VB_IN VB_SMALL void vb_overlays(uint32_t now, int32_t dt, int32_t t)
{
    int i;
    for (i = 0; i < 16; i++) {                   /* the sky: stars */
        int32_t a = Q * 3 / 10 + vmul(Q * 4 / 10, vsin(vmul(t, Q * 17 / 10) + vb_star[i].p * 410));
        vb_blend(vb_star[i].x, vb_star[i].y, 255, 255, 255, a);
    }
    if (vb_cons.l > 0) {                         /* a constellation at a phrase */
        vb_cons.l -= dt * Q / 3000;
        for (i = 0; i < 3 && vb_cons.l > 0; i++)
            vb_line(vb_cons.px[i][0], vb_cons.px[i][1], vb_cons.px[i + 1][0], vb_cons.px[i + 1][1], 190, 210, 255, vb_cons.l * 6 / 10);
        for (i = 0; i < 4 && vb_cons.l > 0; i++) vb_blend(vb_cons.px[i][0], vb_cons.px[i][1], 255, 255, 255, vb_cons.l);
    }
    for (i = 0; i < 12; i++) {                   /* sparks on melody notes */
        int r, g, b, x, y;
        if (vb_spark[i].l <= 0) continue;
        vb_spark[i].l -= dt * Q / 1600;
        vb_spark[i].y -= dt * 3 * 16 / 1000;
        if (vb_spark[i].l <= 0) continue;
        r = vb_spark[i].live ? 120 : 255; g = vb_spark[i].live ? 230 : 230; b = vb_spark[i].live ? 255 : 170;
        x = vb_spark[i].x; y = vb_spark[i].y >> 4;
        vb_blend(x, y, r, g, b, vb_spark[i].l);
        vb_fill(x - 1, y, 3, 1, r, g, b, vb_spark[i].l * 4 / 10);
        vb_fill(x, y - 1, 1, 3, r, g, b, vb_spark[i].l * 4 / 10);
    }
    for (i = 0; i < 3; i++) {                    /* a shooting star on a chord change */
        if (vb_streak[i].l <= 0) continue;
        vb_streak[i].l -= dt * Q / 800;
        vb_streak[i].x += dt * 60 * 16 / 1000;
        vb_streak[i].y += dt * 20 * 16 / 1000;
        if (vb_streak[i].l > 0)
            vb_line(vb_streak[i].x >> 4, vb_streak[i].y >> 4, (vb_streak[i].x >> 4) - 8, (vb_streak[i].y >> 4) - 3, 230, 235, 255, vb_streak[i].l * 8 / 10);
    }
    {                                           /* the loop: the moon (with info), the bus every 8 bars */
        int len = kit_song_length(&song), tick = kit_seq_tick();
        int32_t p = vb_playing() && len > 0 && tick >= 0 ? (int32_t)tick * Q / len : (vb_tf / 20) % Q;
        if (!vb_scene_only()) vb_moon(p, vb_playing() ? vb_loops : (int)(vb_tf / 20 / Q));
        if (vb_bus_on) {
            uint32_t dur = 8u * 60000u / (song.bpm ? song.bpm : 120);
            if (now - vb_bus_at >= dur) vb_bus_on = 0;
            else vb_bus((int32_t)((now - vb_bus_at) * (uint32_t)Q / dur));
        }
        if (!vb_scene_only()) vb_chord_stars();
    }
    {                                           /* the water: glowing dots drifting up under the reflections */
        int32_t sp = Q * 3 / 10 + vmul(Q * 15 / 10, vbE);
        for (i = 0; i < 95; i++) {
            int32_t z = vb_dot[i].z * 16, ph = vb_dot[i].ph * 100, a;
            int x, y, s, c = (vb_dot[i].ph * 10 / 41) % 3;
            int32_t mvx = vmul(vsin(vb_dot[i].y * 61 / 16 + vmul(vb_tf, Q * 7 / 10) + ph), 6 * Q) + 4 * z + vmul(vmul(vb_bass, vcos(vb_tf * 3 + ph)), 14 * Q);
            vb_dot[i].x += (int16_t)(vmul(mvx, sp) * dt * 16 / 1000 >> 12);
            vb_dot[i].y -= (int16_t)(vmul(Q * 15 / 10 + 5 * z, sp) * dt * 8 / 1000 >> 12);
            vb_dot[i].e = (int16_t)vdecay(vb_dot[i].e, K20, dt);
            if (vb_dot[i].y < (VWY + 6) * 16) { vb_dot[i].y = (VW - 1) * 16; vb_dot[i].x = (int16_t)(vrnd() * VW >> 8); }
            if (vb_dot[i].x < 0) vb_dot[i].x += VW * 16;
            if (vb_dot[i].x >= VW * 16) vb_dot[i].x -= VW * 16;
            a = vcl(Q / 2 + z / 2 + vb_kick / 2 + vb_dot[i].e, 0, Q);
            x = vb_dot[i].x >> 4; y = vb_dot[i].y >> 4; s = z > Q * 35 / 100 ? 2 : 1;
            vb_fill(x, y, s, s, vb_pal[c][0], vb_pal[c][1], vb_pal[c][2], a);
            if (vb_dot[i].e > Q * 3 / 10 || z > Q * 85 / 100)
                vb_fill(x - 1, y - 1, s + 2, s + 2, vb_pal[c][0], vb_pal[c][1], vb_pal[c][2], Q / 4 + vmul(vb_dot[i].e, Q * 35 / 100));
        }
        for (i = 0; i < 8; i++) {                /* a note's light rising */
            int x, y;
            if (vb_trail[i].l <= 0) continue;
            vb_trail[i].l -= dt * Q / 2200;
            vb_trail[i].y -= (int16_t)(dt * 45 * 16 / 1000 * sp >> 12);
            if (vb_trail[i].l <= 0 || (vb_trail[i].y >> 4) < VWY + 4) { vb_trail[i].l = 0; continue; }
            x = vb_trail[i].x; y = vb_trail[i].y >> 4;
            vb_fill(x - 1, y - 1, 4, 4, vb_trail[i].c[0], vb_trail[i].c[1], vb_trail[i].c[2], vb_trail[i].l);
            vb_fill(x, y, 2, 2, 255, 255, 255, vb_trail[i].l);
            vb_fill(x, y + 2, 2, 4, vb_trail[i].c[0], vb_trail[i].c[1], vb_trail[i].c[2], vb_trail[i].l * 35 / 100);
        }
    }
    if (!vb_scene_only() && vb_kl > 0) { vb_kl -= dt * Q / 1600; if (vb_kl < 0) vb_kl = 0; vb_knob_band(); }
    for (i = 0; i < 16; i++) {                   /* white glints on the reflections */
        int x, y;
        if (vb_glint[i].l <= 0) continue;
        vb_glint[i].l -= dt * Q / 400;
        if (vb_glint[i].l <= 0) continue;
        x = vb_glint[i].x; y = vb_glint[i].y;
        vb_blend(x, y, 255, 255, 255, vb_glint[i].l);
        if (vb_glint[i].l > Q * 4 / 10) { vb_fill(x - 1, y, 3, 1, 255, 255, 255, vb_glint[i].l * 6 / 10); vb_fill(x, y - 1, 1, 3, 255, 255, 255, vb_glint[i].l * 6 / 10); }
    }
    vb_lamps();
}

static volatile uint32_t vb_frames;              /* the scene's frames drawn: factory/vibe_fps.py reads it (R-609) */
static int vb_rly;                              /* the next frame's rows relit */
static int32_t vb_rt;                           /* and its time */
static void vb_rows(int sent)                   /* the next frame on the rows already on the panel, all that can be done (D-198) */
{
    for (;;) {
        if (vb_rly < VW && (vb_dy >= VW || vb_rly < vb_dy - KS_ZROWS)) { vb_relight(vb_rly, kit_row(vb_rly), vb_rt); vb_rly++; }
        else if (vb_dy < sent && vb_dy < VW) vb_decode_row();
        else return;
    }
}
static VB_SMALL void vb_prep(int32_t t)         /* the next frame: the cube's light, the water's, the decoder from the start */
{
    vb_cells_draw(t);
    vb_water_frame();
    vb_rt = t;
    vb_zp = KS_Z; vb_zb = 0; vb_zn = 0; vb_zl = 0; vb_dy = 0; vb_rly = 0;
    kit_on_sending(vb_rows);
}
static VB_IN VB_SMALL void vb_frame(uint32_t now)
{
    int32_t dt = vb_last_ms ? (int32_t)(now - vb_last_ms) : 16, t = (int32_t)((now - vb_open_ms) % 300000u) * 4096 / 1000 + 4096 * 11;
    if (dt > 50) dt = 50;                        /* as the lab: a long frame moves things at most 50 ms */
    vb_last_ms = now;
    vb_song_events(now);
    vb_feel(now, dt);
    while (vb_dy < VW) vb_decode_row();          /* what the last frame's sending did not: the sketch, each row relit */
    while (vb_rly < VW) { vb_relight(vb_rly, kit_row(vb_rly), vb_rt); vb_rly++; }
    vb_overlays(now, dt, t);
    kit_btn_light(KIT_BTN_SCL, KIT_LIGHT_ON);    /* R-515 */
    vb_frames++;
    vb_prep(t);                                  /* the cube and the water a frame behind the overlays */
}

static VB_IN VB_SMALL void vb_tables(void)            /* tools/gen_kursaal.py's W5, W6, D5, D6 (D-199: built here, not kept in flash) */
{
    int v;
    for (v = 0; v < 64; v++) {
        int w6 = (v << 2) * 3686 >> 12;
        vb_w6[v] = (uint8_t)(KS_SW[w6 > 255 ? 255 : w6] >> 2);
        vb_d6[v] = (uint8_t)(v * 210 >> 8);
        if (v < 32) {
            int w5 = (v << 3) * 3686 >> 12;
            vb_w5[v] = (uint8_t)(KS_SW[w5 > 255 ? 255 : w5] >> 3);
            vb_d5[v] = (uint8_t)(v * 210 >> 8);
        }
    }
}
static VB_IN VB_SMALL void vb_open(int door, uint32_t now)
{
    vb_tables();
    int i, y;
    vb_on = 1;
    vb_door = (uint8_t)door;
    vb_open_ms = now;
    vb_last_ms = 0;
    vb_tick = -1;
    vb_nbar = 0;
    vb_bus_on = 0;
    vb_lastmood = 255;
    vb_rot = 0;
    vb_ma = vb_mb = VM_SOFT;
    vb_fade = Q;
    for (i = 0; i < 3; i++) { int k; for (k = 0; k < 3; k++) vb_pal[i][k] = VB_WARM[i][k]; vb_palq[i][k] = VB_WARM[i][k] * 256; }
    for (i = 0; i < 10; i++) vb_bars[i] = Q / 10;
    for (i = 0; i < KS_NWIN; i++) { vb_ws[i].on = vhash(i, 1) < Q * 7 / 10; vb_ws[i].lv = Q * 8 / 10; vb_ws[i].e = 0; vb_ws[i].tv = 0; }
    vb_seed = 11;
    for (i = 0; i < 16; i++) { vb_star[i].x = (uint8_t)(vrnd() * VW >> 12); vb_star[i].y = (uint8_t)(vrnd() * 60 >> 12); vb_star[i].p = (uint8_t)(vrnd() * 60 >> 12); }
    for (i = 0; i < 95; i++) {
        vb_dot[i].x = (int16_t)(vrnd() * VW >> 8);
        vb_dot[i].y = (int16_t)((VWY + 8) * 16 + (vrnd() * (VW - VWY - 8) >> 8));
        vb_dot[i].z = (uint8_t)(vrnd() >> 4);
        vb_dot[i].ph = (uint8_t)(vrnd() * 60 >> 12);
        vb_dot[i].e = 0;
    }
    for (y = 0; y <= 130; y++) {                 /* the cube's left edge (the lab: from 79.5 at y 65 to 75 at y 126) */
        int32_t t = vcl((y - 65) * Q / 61, 0, Q);
        vb_xl[y] = (uint8_t)((795 * Q - 45 * t) / Q / 10);
    }
    kit_clear(KIT_BLACK);
    vb_prep(4096 * 11);
}
static VB_IN VB_SMALL void vb_close(void)
{
    vb_on = 0;
    kit_on_sending(0);
    kit_clear(KIT_BLACK);
}

/* ---- in and out (R-511..R-515) ---- */
static int vb_knob = -1;                        /* the knob turned last (0..3) */
static int32_t vb_kfrac = -1;                   /* its bar, Q12, or -1 for none */
static VB_SMALL int vb_page_ok(void)                     /* a track page or MIX, as it shows */
{
    if (mode != MODE_PRODUCER || picker || help || song_page || sq_view >= 0 || sb_open || asleep) return 0;
    if (sound_fx_open() || sound_edit_open()) return 0;
    if (mix_open) return 1;
    if (ar_page()) return 0;
    if (is_drums() && (dr_ed >= 0 || dr_fxp >= 0 || ev_page >= 0 || sm_page >= 0)) return 0;
    return 1;
}
static VB_IN VB_SMALL void vb_knob_text(int k)                 /* what K1..K4 show on the page Vibe came from */
{
    int i;
    vb_kfrac = -1;
    if (mix_open) {
        char s[16];
        int tt, p, v, lo, hi, n = 0;
        const char *name;
        if (mix_view == MXV_TRACK) { tt = track; p = MX_TRACKP[k]; }
        else if (mix_view == MXV_VOLUMES) { tt = k; p = MXP_VOL; }
        else { tt = mix_cust[k][0]; p = mix_cust[k][1]; }
        v = mix_get(tt, p);
        lo = p == MXP_VOL ? KIT_VOL_OFF : p == MXP_PAN ? KIT_PAN_MIN : 0;
        hi = p == MXP_VOL ? KIT_VOL_MAX : p == MXP_PAN ? KIT_PAN_MAX : 100;
        name = mix_view == MXV_VOLUMES ? track_name(tt) : MXP_NAME[p];
        for (i = 0; name[i] && i < 15; i++) vb_kname[i] = name[i];
        vb_kname[i] = 0;
        mix_fmt(s, p, v, 0);
        for (i = 0; s[i] && n < 11; i++) vb_kval[n++] = s[i];
        if (p != MXP_PAN && !(p == MXP_VOL && v <= KIT_VOL_OFF)) { const char *u = p == MXP_VOL ? " dB" : " %"; for (i = 0; u[i]; i++) vb_kval[n++] = u[i]; }
        vb_kval[n] = 0;
        if (hi > lo) vb_kfrac = (v - lo) * Q / (hi - lo);
        return;
    }
    for (i = 0; exp_lab[k][i] && i < 15; i++) vb_kname[i] = exp_lab[k][i];
    vb_kname[i] = 0;
    if (!vb_kname[0]) { vb_kname[0] = 'K'; vb_kname[1] = (char)('1' + k); vb_kname[2] = 0; }
    for (i = 0; exp_val[k][i] && i < 15; i++) vb_kval[i] = exp_val[k][i];
    vb_kval[i] = 0;
    {
        int v = 0, num = i > 0;
        for (i = 0; vb_kval[i]; i++) { if (vb_kval[i] >= '0' && vb_kval[i] <= '9') v = v * 10 + vb_kval[i] - '0'; else num = 0; }
        if (num) vb_kfrac = (v > 100 ? 100 : v) * Q / 100;
    }
}
static VB_SMALL void vb_leave(void) { vb_close(); dirty = 1; }

/* Vibe's part of an event: 1 when it takes the event, 0 to let the page have it (it plays as on the page, R-514) */
static uint8_t vb_replay;
static VB_SMALL int vibe_event(const kit_event_t *e)
{
    if (vb_replay) return 0;
    if (!vb_on) {
        if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_SCL && vb_page_ok()) {   /* a tap on release, a hold: Vibe */
            vb_pend = 1;
            vb_scl_at = kit_ms();
            return 1;
        }
        if (e->type == KIT_EV_BTN_UP && e->id == KIT_BTN_SCL) {
            if (vb_eat_up) { vb_eat_up = 0; return 1; }
            if (vb_pend) {                       /* a tap: SCL's own step, as before (R-469) */
                kit_event_t d = *e;
                vb_pend = 0;
                d.type = KIT_EV_BTN_DOWN;
                vb_replay = 1;
                app_event(&d);
                vb_replay = 0;
            }
        }
        if (e->type == KIT_EV_BTN_UP && e->id == KIT_BTN_HOME && vb_home_up) { vb_home_up = 0; return 1; }
        return 0;
    }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_SCL) { vb_leave_up = 1; return 1; }
    if (e->type == KIT_EV_BTN_UP && e->id == KIT_BTN_SCL) { if (vb_leave_up) { vb_leave_up = 0; vb_leave(); } return 1; }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_HOME) {   /* back to the page (R-512), not a held HOME's Mode */
        vb_home_up = 1; home_long = 1; vb_leave(); return 1;
    }
    if (e->type == KIT_EV_BTN_DOWN && (e->id == KIT_BTN_EDIT || e->id == KIT_BTN_FX || e->id == KIT_BTN_GLO || e->id == KIT_BTN_LFO)) {
        vb_leave();                              /* leave, and do what they do on the page (R-513) */
        return 0;
    }
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_PRESETS) { vb_leave(); return 0; }
    if (e->type == KIT_EV_KEY_DOWN && !(mix_open && !mix_play)) vb_on_note(53 + e->id, 1, kit_ms());   /* a live note: a stronger sweep */
    if (e->type == KIT_EV_ENC && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) { vb_knob = e->id - KIT_ENC_KNOB1; vb_kl = Q; }
    return 0;
}
static VB_SMALL void vibe_frame(uint32_t now)
{
    if (!vb_on && vb_pend) {
        if (!kit_btn_held(KIT_BTN_SCL)) vb_pend = 0;
        else if (now - vb_scl_at >= VB_HOLD_MS) { vb_pend = 0; vb_eat_up = 1; if (vb_page_ok()) vb_open(mix_open ? 0 : 1, now); }
    }
    if (!vb_on) return;
    if (!vb_page_ok()) { vb_leave(); return; }
    if (vb_knob >= 0 && vb_kl > 0) vb_knob_text(vb_knob);
    vb_frame(now);
}
static VB_IN int32_t vb_kfrac_now(void) { return vb_kfrac; }
