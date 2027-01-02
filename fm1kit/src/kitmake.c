/* SPDX-License-Identifier: GPL-3.0-only */
/* A drum from one sound (#475): a slice of SAMPLE read at a speed that falls, noised, filtered, shaped and made rough,
 * and written as ADPCM to a MY KIT slot. The recipe of docs/labs/sample-toys-lab.html (madeFrom), in 32-bit integers.
 * It runs in the main loop, a drum at a time; the same arguments give the same drum, bit for bit, so a seed is all
 * that "the one before" has to keep. */
#include "kit_internal.h"
#include "kit_tables.h"

enum { F_LP = 1, F_HP = 2 };
enum { D_KICK = 0, D_CLAP = 4, D_SHAKER = 5, D_ORIG = 7, D_STAB = 9, D_LONG = 10, D_BASS = 11 };   /* keys F3 to E4: the drum map, its toms and perc the sound itself and its notes */
typedef struct { uint8_t ms10, sp0a, sp0b, sp1, fall, noise, filt, hza, hzb, lvl; } recipe_t;
/* ms10: 10 ms; sp0a..sp0b: speed / 16 at first; sp1: where it falls to, % of it; noise %, the cutoffs / 50 Hz; level % */
static const recipe_t R[12] = {
    { 32, 19, 32, 24, 26, 0, F_LP, 3, 5, 95 },       /* kick: and a falling tone under it */
    { 6, 35, 64, 100, 0, 60, F_HP, 90, 150, 40 },    /* hat */
    { 20, 13, 24, 100, 0, 55, F_HP, 3, 3, 80 },      /* snare */
    { 30, 35, 64, 100, 0, 60, F_HP, 90, 150, 40 },   /* open hat */
    { 20, 16, 27, 100, 0, 50, F_HP, 14, 14, 65 },    /* clap: three bursts */
    { 10, 29, 48, 100, 0, 60, F_HP, 70, 70, 35 },    /* shaker */
    { 5, 29, 45, 100, 0, 0, F_HP, 10, 10, 65 },      /* rim */
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 90 },               /* the sound itself */
    { 9, 13, 24, 100, 0, 55, F_HP, 3, 3, 30 },       /* ghost */
    { 30, 0, 0, 0, 0, 0, F_LP, 50, 80, 60 },        /* a short note */
    { 80, 0, 0, 0, 0, 0, F_LP, 30, 60, 55 },        /* a long note */
    { 40, 0, 0, 0, 0, 0, F_LP, 14, 22, 85 },        /* bass */
};
static uint32_t rnd(uint32_t *s) { *s = *s * 1664525u + 1013904223u; return *s >> 16; }   /* 0..65535 */
static int fall(int32_t *e, int d) { *e -= ((*e >> 16) * d) >> 4; return *e >> 15; }      /* an exponential, Q30; d: its rate, Q20 */
extern const int16_t kit__tanh_q15[257];       /* engines.c */
static int shape(int v, int drive)              /* drive: Q9 */
{
    int a = (v < 0 ? -v : v) * (drive >> 3) >> 6, y;
    y = a >= 65536 ? 31588 : kit__tanh_q15[a >> 8] + ((kit__tanh_q15[(a >> 8) + 1] - kit__tanh_q15[a >> 8]) * (a & 255) >> 8);
    return v < 0 ? -y : y;
}

KIT_SMALL int kit_smp_drum(const kit_smp_drum_t *m, int role, uint32_t seed, int slot, int off)
{
    const recipe_t *r = &R[role];
    const uint8_t *d = kit_smp_data(m->slot);
    uint32_t s0 = seed * 7919u + (uint32_t)role * 31u + 5u, s;
    uint8_t pk[64], page[256];
    int16_t wave[128];                           /* a note: a short bit of the sound, its end blended into its start */
    uint32_t inc = 0;
    kit_ima_t at = m->st, enc = { 0, 0 };
    int i, n, a = 0, best = -1, want, top, w, lo, hi, sp0, sp1, cut, pass, peak = 1, clap = role == D_CLAP, atk, dec, drive, out = 0;
    if (!d || m->len < 256) return 0;
    rnd(&s0); rnd(&s0);
    w = seed ? 30 + 70 * m->wild / 100 : 0;      /* how far each choice may stray, % of its range */
#define VARY(x, y) (lo = (x), hi = (y), lo + (hi - lo) * (50 * 656 + ((int)(rnd(&s0) >> 1) - 16384) * w / 50) / 65600)
    top = kit_smp_scan(m->slot, m->start, m->start + m->len, &m->st, pk, 64);
    for (i = 0, top = 1; i < 64; i++) if (pk[i] > top) top = pk[i];
    want = seed ? (int)(rnd(&s0) % 4u) : 0;      /* the loudest start, or one of the first four */
    for (; want >= 0; want--) {
        int b = -1;
        for (i = 0; i < 64; i++) if (pk[i] * 4 > top && (!i || pk[i] * 2 > pk[i - 1] * 3 || (seed && m->wild > 50)) && (b < 0 || pk[i] > pk[b])) b = i;
        if (b < 0) break;
        best = b; pk[b] = 0;
    }
    a = best > 0 && role != D_ORIG ? m->len / 64 * best : 0;
    if (a) kit_smp_advance(m->slot, m->start, m->start + a, &at);
    while (a < m->len - 256) {                   /* to where it really starts */
        kit_ima_t t = at;
        int p = m->start + a, v = kit__ima_decode(&t, (d[p >> 1] >> ((p & 1) * 4)) & 15);
        if ((v < 0 ? -v : v) > top * 16) break;
        at = t; a++;
    }
    if (role == D_ORIG) {                        /* as it was recorded, from where it sounds: at most 1.5 s of it */
        n = m->len - a > 33074 ? 33074 : m->len - a;
        if (n > 1 && seed % 3u == 2u) { n /= 2; }
    } else n = (int)r->ms10 * (60 + m->size * 12 / 10) / 100 * 2205 / 10;
    if (clap) n += 660;
    if (slot < 0) return n & ~1;
    sp0 = VARY(r->sp0a * 256, r->sp0b * 256); sp1 = sp0 * VARY(r->sp1 * 9 / 10, r->sp1 * 11 / 10) / 100;
    if (r->sp1 == 100) sp1 = sp0;
    cut = VARY(r->hza * 50, r->hzb * 50);
    cut = (cut * 1195) >> 10; cut = cut * 16384 / (4096 + cut / 2 + ((cut * cut) >> 12) / 12);   /* 1 - exp(-w), Q14 */
    atk = role == D_SHAKER ? 485 : role == D_LONG ? 1800 : 22;
    dec = (4 << 20) / (n - (clap ? 660 : 0));
    drive = 512 + m->dirt * 26;
    if (role >= D_STAB) {
        static const uint8_t STEP[4] = { 0, 0, 7, 12 };
        kit_ima_t st = at;
        int k = m->tonic + (role == D_BASS ? 0 : STEP[seed ? rnd(&s0) & 3u : 0]), sum = 0, big = 1, v, q, h;
        for (inc = role == D_BASS ? 12740178u : 50960712u; k > 0; k--) inc += (inc >> 10) * 61u;   /* C2 or C4, up semitones */
        if (m->tonic > 6) inc >>= 1;
        q = m->start + a + 220 + (int)(rnd(&s0) >> 4) * (seed ? w : 0) / 100;
        if (q > m->start + m->len - 520) q = m->start + m->len > 520 + m->start ? m->start + m->len - 520 : m->start;
        if (q > m->start + a) kit_smp_advance(m->slot, m->start + a, q, &st); else { st = m->st; q = m->start; }
        for (i = 0; i < 512; i++, q++) {         /* two lengths of 256, every second sample, the second fading into the first */
            v = q < m->start + m->len ? kit__ima_decode(&st, (d[q >> 1] >> ((q & 1) * 4)) & 15) : 0;
            if (i & 1) continue;
            h = i >> 1;
            if (h < 128) wave[h] = (int16_t)(v * h >> 7); else wave[h - 128] = (int16_t)(wave[h - 128] + (v * (255 - h) >> 7));
        }
        for (k = 0; k < 2; k++) for (v = wave[127], i = 0; i < 128; i++) { h = wave[i]; wave[i] = (int16_t)((v + 2 * h + wave[(i + 1) & 127]) >> 2); v = h; }   /* rounder */
        for (i = 0; i < 128; i++) sum += wave[i];
        for (i = 0; i < 128; i++) { v = wave[i] - (sum >> 7); if ((v < 0 ? -v : v) > big) big = v < 0 ? -v : v; }
        for (i = 0; i < 128; i++) wave[i] = (int16_t)((wave[i] - (sum >> 7)) * (30000 * 64 / big >> 2) >> 4);
    }
    s = s0;
    for (pass = 0; pass < 2; pass++) {           /* once for its peak, once to write it */
        kit_ima_t st = at;
        int x = 0, p = a, cur = 0, nxt = 0, z1 = 0, z2 = 0, gain = 29490 * 256 / peak, nz = r->noise * 256 / 100;
        int32_t e = 1 << 30, fe = 1 << 30, te = 1 << 30;
        uint32_t ph = 0;
        int f0 = 42 + (int)(s0 & 15u), f1 = 90 + (int)((s0 >> 8) & 63u);
        s = s0;
        for (i = 0; i < n; i++) {
            int v, g, sp;
            if (role >= D_STAB) {
                int k = (int)(ph >> 25), f = (int)(ph >> 17) & 255;
                cur = wave[k] + ((wave[(k + 1) & 127] - wave[k]) * f >> 8);
                if (role == D_BASS) cur = (cur >> 1) + (KIT_SINE[ph >> 22] >> 1);
                if (role == D_LONG) { k = (int)(te >> 23) & 127; cur = (cur >> 1) + (wave[k] >> 1); te = (int32_t)(((uint32_t)te + ((inc + (inc >> 8)) >> 2)) & 0x3fffffffu); }
                ph += inc; nxt = cur; x = -4096;
            } else while (x >= 0) {                     /* the source, at its speed, round again from the start */
                int q = m->start + p;
                cur = nxt; nxt = kit__ima_decode(&st, (d[q >> 1] >> ((q & 1) * 4)) & 15); x -= 4096;
                if (++p >= m->len) { p = a; st = at; }
            }
            v = cur + (((nxt - cur) >> 1) * (x + 4096) >> 11);
            sp = sp1 + ((sp0 - sp1) * (r->fall ? fall(&fe, r->fall * 48) >> 3 : 0) >> 12);
            if (role < D_STAB) x += role == D_ORIG ? 4096 : sp;
            g = v;
            if (nz) { int k = (int)(rnd(&s)) - 32768; v = (v * (256 - nz) >> 8) + ((v * (k >> 3) >> 12) * nz >> 7); }
            if (r->filt) {
                z1 += (v - z1) * cut >> 14;
                if (r->filt == F_HP) v -= z1; else v = z1;
                z2 += (v - z2) * cut >> 14;
                if (r->filt == F_HP) v -= z2; else v = z2;
            }
            if (!pass && !role) { if (v > peak) peak = v; if (-v > peak) peak = -v; continue; }   /* the kick's own part, before the tone */
            if (!role) {
                int t = fall(&te, 34 * 48);
                ph += (uint32_t)(f0 + (f1 * t >> 15)) * 194783u;   /* 2^32 / 22050 */
                v = ((v >> 3) * gain >> 5) * 9 / 20 + KIT_SINE[ph >> 22] * 11 / 20;
                if (i < 441) v += g / 5 * (441 - i) / 441;
            }
            if (clap && (i == 242 || i == 484)) e = 1 << 30;
            if (role != D_ORIG) v = (v >> 1) * (fall(&e, clap && i < 484 ? 7600 : dec) >> 1) >> 13;
            if (i < atk) v = v * i / atk;
            if (n - i < 60) v = v * (n - i) / 60;
            if (!pass) { if (v > peak) peak = v; if (-v > peak) peak = -v; continue; }
            if (role) v = (v >> 3) * gain >> 5;
            v = ((role == D_ORIG ? v : shape(v, drive)) >> 2) * r->lvl * 41 >> 10;
            if (v > 32767) v = 32767;
            if (v < -32768) v = -32768;
            g = kit__ima_encode(&enc, v);
            if (i & 1) page[out & 255] |= (uint8_t)(g << 4); else page[out & 255] = (uint8_t)g;
            if (i & 1) { out++; if (!(out & 255)) kit_smp_write(slot, off + out - 256, page, 256); }
        }
    }
    if (out & 255) kit_smp_write(slot, off + (out & ~255), page, out & 255);
    return out * 2;
}
