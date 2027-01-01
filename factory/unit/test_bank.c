/* SPDX-License-Identifier: GPL-3.0-only */
/* bank.c (API 112, #465), the song's pieces in a log:
 *   - pieces come back as last put, over power-offs, through thousands of saves, with the bank as full as it may be
 *   - a power cut at every step of a save leaves each batch whole: as it was, or as it is now; and the bank goes on
 *   - the old record (before API 112) is read until every piece is in; a cut at any step of that move keeps one or the
 *     other, whole; an old record as big as they came still moves
 *   - other firmwares' data is written over (the owner, 2026-12-31), and never read as ours
 *   - sizes and ids out of range are refused
 * The flash model clears bits on a write (NOR) and loses power at the Nth operation, part-way through; after it nothing
 * is written until the next power-on. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kit_internal.h"

#define NS KIT_BANK_SECTORS
static uint8_t fl[NS][4096], keepfl[NS][4096];
static int ops, cut_at = -1, dead, erases[NS];
static int rnd_s = 7;
static int rnd(int lo, int hi) { rnd_s = (int)((uint32_t)rnd_s * 1103515245u + 12345u); return lo + (int)(((uint32_t)rnd_s >> 8) % (uint32_t)(hi - lo + 1)); }

static int cut(void) { if (dead) return 2; if (cut_at >= 0 && ops++ == cut_at) { dead = 1; return 1; } return 0; }
int kit__bank_read(int s, int off, uint8_t *d, int n) { if (off < 0 || off + n > 4096) abort(); memcpy(d, &fl[s][off], (size_t)n); return 0; }
int kit__bank_erase(int s)
{
    int c = cut();
    if (c == 1) memset(fl[s] + rnd(0, 2000), 0xFF, 2000);
    if (c) return -1;
    erases[s]++;
    memset(fl[s], 0xFF, 4096);
    return 0;
}
int kit__bank_write_at(int s, int off, const uint8_t *src, int n)
{
    int i, c = cut(), m = c == 2 ? 0 : c ? rnd(0, n) : n;
    if (off < 0 || off + n > 4096) abort();
    for (i = 0; i < m; i++) fl[s][off + i] &= src[i];
    return c ? -1 : 0;
}
int kit__core_busy(void) { return 0; }
int kit__synth_active(void) { return 0; }
int kit_playing(void) { return 0; }
int kit_seq_playing(void) { return 0; }
static void power_on(void) { cut_at = -1; dead = 0; kit__bank_restart(); }

static int fails;
#define CHECK(c, ...) do { if (!(c)) { if (fails++ < 20) { printf("FAIL: " __VA_ARGS__); printf("\n"); } } } while (0)

/* what the bank should hold: pieces 0..95, in batches of six (a sequence's tracks), and 96..107, one batch (the rest) */
#define NB 17
#ifndef REST
#define REST KIT_BANK_PIECE                     /* a piece of the rest, full */
#endif
#define NP 108
typedef struct { int len[NP]; uint8_t tag[NP]; } model_t;
static model_t is;
static uint8_t d[KIT_BANK_PIECE + 8], got[KIT_BANK_PIECE + 8];
static void fillp(int id, int tag, int len) { int i; for (i = 0; i < len; i++) d[i] = (uint8_t)(id * 31 + tag * 7 + i * (tag | 1)); }
static int holds(int id, const model_t *m)
{
    int n = kit_bank_get(id, got, sizeof got);
    fillp(id, m->tag[id], m->len[id]);
    return n == m->len[id] && !memcmp(got, d, (size_t)n);
}
static int total(const model_t *m)              /* as KIT_BANK_ROOM counts: every piece, and the biggest batch once more */
{
    int i, n = 0, batch = 0, most = 0;
    for (i = 0; i < NP; i++) {
        if (i % 6 == 0 && i <= 96) batch = 0;
        batch += m->len[i] + KIT_BANK_HEAD;
        n += m->len[i] + KIT_BANK_HEAD;
        if (batch > most) most = batch;
    }
    return n + most;
}
static int first_of(int b) { return b * 6; }
static int count_of(int b) { return b < 16 ? 6 : NP - 96; }
static int put_batch(int b, const model_t *m)
{
    int i, rc = 0;
    for (i = 0; i < count_of(b) && !rc; i++) {
        int id = first_of(b) + i;
        fillp(id, m->tag[id], m->len[id]);
        rc = kit_bank_put(id, d, m->len[id], i == count_of(b) - 1);
    }
    return rc;
}
static int swell;                               /* saves so far: a few hundred that grow the song, a few hundred that shrink it */
static void change(int b, model_t *m, int most)     /* batch b as edited, all of the pieces at most `most` bytes */
{
    int i, sum = 0, big = swell++ / 300 % 3 != 2, want = rnd(0, 9) ? rnd(2300, 5000) : rnd(5000, 9000);
    for (i = 0; i < count_of(b); i++) {
        int id = first_of(b) + i, was = m->len[id];
        m->tag[id] = (uint8_t)rnd(1, 255);
        m->len[id] = b >= 16 ? sum < want - REST ? REST : want > sum ? want - sum : 0 : big ? rnd(120, 480) : rnd(0, 5) ? rnd(1, 200) : 0;
        if (b < 16 && sum + m->len[id] > 1900) m->len[id] = 1900 - sum;   /* (480 notes in a sequence) */
        if (total(m) > most) m->len[id] = was;
        if (total(m) > most || (b < 16 && sum + m->len[id] > 1900)) m->len[id] = 0;
        sum += m->len[id];
    }
}
static int whole(int b, const model_t *m) { int i; for (i = 0; i < count_of(b); i++) if (!holds(first_of(b) + i, m)) return 0; return 1; }
static int all_whole(const model_t *m) { int b; for (b = 0; b < NB; b++) if (!whole(b, m)) return 0; return 1; }
static void blank(void) { memset(fl, 0xFF, sizeof fl); memset(&is, 0, sizeof is); power_on(); }

/* the old firmware's record, as its bank.c wrote it (API 31) */
static uint16_t crc(uint16_t c, const uint8_t *p, int n) { int b; while (n--) { c ^= (uint16_t)(*p++ << 8); for (b = 0; b < 8; b++) c = (uint16_t)(c & 0x8000 ? c << 1 ^ 0x1021 : c << 1); } return c; }
static uint8_t old[16320];
static void write_old(int slot, uint32_t seq, int len)
{
    int p, parts = (len + 4079) / 4080, k;
    for (p = 0; p < parts; p++) {
        uint8_t *h = fl[slot * 4 + p];
        uint16_t c;
        memset(h, 0xFF, 4096);
        k = len - p * 4080 > 4080 ? 4080 : len - p * 4080;
        memcpy(h, "FKSG", 4); h[4] = (uint8_t)seq; h[5] = h[6] = h[7] = 0; h[8] = (uint8_t)p; h[9] = (uint8_t)parts;
        h[10] = (uint8_t)len; h[11] = (uint8_t)(len >> 8);
        c = crc(0xFFFF, old + p * 4080, k); h[12] = (uint8_t)c; h[13] = (uint8_t)(c >> 8);
        c = crc(0xFFFF, h, 14); h[14] = (uint8_t)c; h[15] = (uint8_t)(c >> 8);
        memcpy(h + 16, old + p * 4080, (size_t)k);
    }
}
static int old_whole(int len) { static uint8_t o[16320]; int i; for (i = 0; i < len; i += 1000) if (kit_bank_old(i, o + i, 1000) != (len - i < 1000 ? len - i : 1000)) return 0; return !memcmp(o, old, (size_t)len) && kit_bank_old(len, o, 4) <= 0; }

int main(void)
{
    int i, b, k, n, rc, worst = 0;
    model_t was;

    blank();
    CHECK(kit_bank_get(3, got, sizeof got) == 0 && kit_bank_old(0, got, 5) == 0, "an empty bank holds nothing");
    CHECK(kit_bank_put(-1, d, 1, 1) == KIT_BANK_ERR_SIZE && kit_bank_put(KIT_BANK_IDS, d, 1, 1) == KIT_BANK_ERR_SIZE &&
          kit_bank_put(1, d, KIT_BANK_PIECE + 1, 1) == KIT_BANK_ERR_SIZE, "ids and sizes out of range are refused");
    fillp(5, 9, KIT_BANK_PIECE);
    CHECK(kit_bank_put(5, d, KIT_BANK_PIECE, 1) == 0 && kit_bank_get(5, got, sizeof got) == KIT_BANK_PIECE && !memcmp(got, d, KIT_BANK_PIECE), "the biggest piece");
    CHECK(kit_bank_get(5, got, 100) == 0, "a short buffer gets nothing");

    /* thousands of saves, up to a full bank, a power-off now and then */
    for (k = 0; k < 6; k++) {
        blank();
        for (i = 0; i < 6000; i++) {
            b = rnd(0, NB - 1);
            change(b, &is, k < 2 ? 14000 : KIT_BANK_ROOM);
            rc = put_batch(b, &is);
            CHECK(rc == 0, "run %d, save %d (%d B in all): rc %d", k, i, total(&is), rc);
            if (rc) break;
            if (total(&is) > worst) worst = total(&is);
            if (i % 97 == 0) { power_on(); CHECK(all_whole(&is), "run %d, save %d: every piece, after a power-off", k, i); }
        }
    }
    CHECK(worst > KIT_BANK_ROOM - 300, "the bank was full in the test (%d B)", worst);
    for (i = 0, n = 0, k = 1 << 30; i < NS; i++) { if (erases[i] > n) n = erases[i]; if (erases[i] < k) k = erases[i]; }
    CHECK(n < k * 2, "the sectors wear alike: %d to %d erases", k, n);

    /* a power cut at every step of a save, nearly empty and full */
    for (k = 0; k < 160; k++) {
        int step, room = k % 4 == 0 ? 9000 : KIT_BANK_ROOM, done = 0;
        blank();
        for (i = 0; i < 40 + k; i++) { b = rnd(0, NB - 1); change(b, &is, room); CHECK(!put_batch(b, &is), "filling"); }
        memcpy(keepfl, fl, sizeof fl);
        was = is;
        b = rnd(0, NB - 1);
        change(b, &is, room);
        for (step = 0; !done && step < 400; step++) {
            int other;
            memcpy(fl, keepfl, sizeof fl);
            power_on(); (void)kit_bank_get(0, got, sizeof got);
            ops = 0; cut_at = step;
            put_batch(b, &is);
            done = !dead;
            if (step % 3 == 2) {                /* and one more cut, at the start that follows */
                cut_at = rnd(0, 3); ops = 0; dead = 0; kit__bank_restart();
                (void)kit_bank_get(0, got, sizeof got);
            }
            power_on();
            for (other = 0; other < NB; other++) if (other != b) CHECK(whole(other, &was), "cut %d.%d: batch %d untouched", k, step, other);
            CHECK(whole(b, &was) || whole(b, &is), "cut %d.%d: the batch as it was or as it is now", k, step);
            rc = put_batch(b, &is);
            CHECK(rc == 0 && whole(b, &is), "cut %d.%d: the next save works (rc %d)", k, step, rc);
            for (i = 0; i < 12; i++) CHECK(!put_batch(i % NB, i % NB == b ? &is : &was), "cut %d.%d: and those after", k, step);
            power_on();
            for (other = 0; other < NB; other++) CHECK(whole(other, other == b ? &is : &was), "cut %d.%d: all there later", k, step);
        }
        CHECK(done, "every step was cut");
    }

    /* the old record moves over, cut at every step; then it is let go */
    for (i = 0; i < (int)sizeof old; i++) old[i] = (uint8_t)(i * 13 + (i >> 8));
    for (k = 0; k < 6; k++) {
        int len = k < 2 ? 2300 : k < 4 ? 9000 : 16320, step, done = 0;
        memset(&is, 0, sizeof is);
        for (i = 0; i < 200; i++) change(rnd(0, NB - 1), &is, k < 4 ? 14000 : 17000);
        for (step = 0; !done && step < 700; step++) {
            memset(fl, 0xFF, sizeof fl);
            write_old(1 - (k & 1), 6, 5000 > len ? len : 5000);
            write_old(k & 1, 7, len);           /* the newest */
            power_on();
            CHECK(old_whole(len), "the old record is read (%d B)", len);
            cut_at = step; ops = 0;
            for (b = 0, rc = 0; b < NB && !rc; b++) rc = put_batch(b, &is);
            if (!rc) rc = kit_bank_moved();
            done = !dead;
            power_on();
            if (kit_bank_old(0, got, 1)) CHECK(old_whole(len), "move %d cut at %d: the old song is whole", k, step);
            else CHECK(all_whole(&is), "move %d cut at %d: the new song is whole", k, step);
            if (step % 9 == 0 || done) {
                for (b = 0, rc = 0; b < NB && !rc; b++) rc = put_batch(b, &is);
                CHECK(!rc && !kit_bank_moved() && !kit_bank_old(0, got, 1), "move %d cut at %d: the next try moves it (rc %d)", k, step, rc);
                for (i = 0; i < 60; i++) CHECK(!put_batch(i % NB, &is), "and saves after it");
                power_on();
                CHECK(all_whole(&is) && !kit_bank_old(0, got, 1), "move %d cut at %d: and it stays moved", k, step);
            }
        }
        CHECK(done, "every step of the move was cut");
    }

    /* another firmware's data in every sector: never read as ours, written over */
    memset(&is, 0, sizeof is);
    for (k = 0; k < NS; k++) for (i = 0; i < 4096; i++) fl[k][i] = (uint8_t)rnd(0, 255);
    power_on();
    CHECK(all_whole(&is), "other data: nothing of ours in it");
    for (i = 0; i < 300; i++) { b = rnd(0, NB - 1); change(b, &is, KIT_BANK_ROOM); CHECK(!put_batch(b, &is), "saves over it"); }
    power_on();
    CHECK(all_whole(&is), "and comes back");

    printf("bank: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
