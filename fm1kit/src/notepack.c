/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit note packer (API 112, #465): a track's notes for the flash, about 1.5 to 3 bytes a note instead of 6.
 * Portable, integer only.
 *
 *   count (1) | bits, high first: a column at a time: every start, every length, every note, every velocity
 *   a column: k (4 bits), then a value each, coded as the change from the note before (start: up only; the others: zigzag,
 *   0 -1 1 -2 2 ...): Rice codes: value >> k ones and a zero, then k bits; NP_ESC ones: the value itself in 17 bits follows
 *
 * k is the one that makes the column shortest. A sequence's notes are sorted by start (kit_song_t), so the starts only
 * grow; if they ever do not, the difference wraps in 16 bits and still comes back exactly. */
#include "kit_internal.h"

#define NP_ESC 14
#define NP_KS 12

static uint8_t *np_out;                         /* 0: only counted */
static int np_bit, np_max;                      /* bits so far; the room, in bits */

static void np_put(uint32_t v, int n)
{
    while (n--) {
        if (np_out && np_bit < np_max) {
            uint8_t *b = &np_out[np_bit >> 3], m = (uint8_t)(0x80 >> (np_bit & 7));
            *b = (uint8_t)(v >> n & 1 ? *b | m : *b & ~m);
        }
        np_bit++;
    }
}

static int np_field(const kit_song_note_t *v, int c) { return c == 0 ? v->start : c == 1 ? v->len : c == 2 ? v->note : v->vel; }
static uint32_t np_code(const kit_song_note_t *v, int i, int c)   /* note i's change in column c, as a number from 0 up */
{
    int d = np_field(&v[i], c) - (i ? np_field(&v[i - 1], c) : 0);
    return c == 0 ? (uint32_t)d & 0xFFFF : d < 0 ? (uint32_t)(-2 * d - 1) : (uint32_t)(2 * d);
}

int kit_notes_pack(const kit_song_note_t *v, int n, uint8_t *out, int max)
{
    int c, i, k;
    if (n < 0 || n > KIT_SONG_MAX_NOTES)
        return 0;
    np_out = out; np_max = max * 8; np_bit = 0;
    np_put((uint32_t)n, 8);
    for (c = 0; c < 4 && n; c++) {
        int best = 0, bits = 0x7FFFFFFF;
        for (k = 0; k < NP_KS; k++) {
            int s = 0;
            for (i = 0; i < n; i++) {
                int q = (int)(np_code(v, i, c) >> k);
                s += q < NP_ESC ? q + 1 + k : NP_ESC + 17;
            }
            if (s < bits) { bits = s; best = k; }
        }
        np_put((uint32_t)best, 4);
        for (i = 0; i < n; i++) {
            uint32_t x = np_code(v, i, c), q = x >> best;
            if (q >= NP_ESC) { np_put((1u << NP_ESC) - 1, NP_ESC); np_put(x, 17); }
            else { np_put((2u << q) - 2, (int)q + 1); np_put(x & ((1u << best) - 1), best); }
        }
    }
    while (np_bit & 7) np_put(0, 1);
    return out && np_bit > np_max ? 0 : np_bit >> 3;
}

static const uint8_t *np_in;
static uint32_t np_get(int n)                   /* past the end: zeros, np_bit goes on (the caller looks at the end) */
{
    uint32_t v = 0;
    while (n--) {
        v = v << 1 | (np_bit < np_max ? np_in[np_bit >> 3] >> (7 - (np_bit & 7)) & 1u : 0u);
        np_bit++;
    }
    return v;
}

int kit_notes_unpack(const uint8_t *in, int len, kit_song_note_t *v)
{
    int c, i, n = len > 0 ? in[0] : -1;
    if (n < 0 || n > KIT_SONG_MAX_NOTES)
        return -1;
    np_in = in; np_max = len * 8; np_bit = 8;
    for (c = 0; c < 4 && n; c++) {
        int k = (int)np_get(4), at = 0;
        for (i = 0; i < n; i++) {
            int q = 0;
            uint32_t x;
            while (q < NP_ESC && np_get(1)) q++;
            x = q < NP_ESC ? (uint32_t)q << k | np_get(k) : np_get(17);
            at += c == 0 ? (int)x : x & 1 ? -(int)((x + 1) >> 1) : (int)(x >> 1);
            if (c == 0) v[i].start = (uint16_t)at;
            else if (c == 1) v[i].len = (uint16_t)at;
            else if (c == 2) v[i].note = (uint8_t)at;
            else v[i].vel = (uint8_t)at;
        }
    }
    return np_bit > np_max ? -1 : n;
}
