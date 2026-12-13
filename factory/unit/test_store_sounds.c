/* SPDX-License-Identifier: GPL-3.0-only */
/* store.c's second record, the sounds (API 71, D-261), next to the store's:
 *   - both records come back, each its own; a 2048-byte sounds record round-trips
 *   - each keeps to two sectors; neither ever erases or writes the other's sectors, through many saves and a power cut at every step of a
 *     sounds save; after a cut the sounds are the old record or the new one and the settings are untouched
 *   - with the free sectors taken by another firmware, a sounds save fails with KIT_STORE_ERR_FULL, changing nothing
 *   - bytes 0xF00..0xF07 of every sector stay erased (felucca-bsp's loader looks there for update records)
 *   - pacing: one erase a main-loop pass; the sounds are not copied (the buffer's contents when due are written) */
#include <stdio.h>
#include <string.h>
#include "kit_internal.h"

#define NS KIT_STORE_SECTORS
static uint8_t fl[NS][4096];
static int ops, cut_at = -1, erases;
static uint32_t now;

static int cut(void) { return cut_at >= 0 && ops++ >= cut_at; }
int kit__flash_read(int s, int off, uint8_t *d, int n) { memcpy(d, &fl[s][off], (size_t)n); return 0; }
int kit__flash_erase(int s)
{
    erases++;
    if (cut()) { memset(fl[s] + 1000, 0xFF, 1000); return -1; }
    memset(fl[s], 0xFF, 4096);
    return 0;
}
int kit__flash_write(int s, int off, const uint8_t *src, int n)
{
    int i, m = n;
    if (cut()) m = n / 2;
    for (i = 0; i < m; i++) fl[s][off + i] &= src[i];
    return m == n ? 0 : -1;
}

uint32_t kit_ms(void) { return now; }
int kit__core_busy(void) { return 0; }
int kit__synth_active(void) { return 0; }
int kit_playing(void) { return 0; }
int kit_seq_playing(void) { return 0; }

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static int loader_bytes_blank(void)
{
    int s, i;
    for (s = 0; s < NS; s++)
        for (i = 0xF00; i < 0xF08; i++)
            if (fl[s][i] != 0xFF) return 0;
    return 1;
}

int main(void)
{
    static uint8_t set[600], snd[KIT_SOUNDS_MAX], snd2[KIT_SOUNDS_MAX], got[KIT_SOUNDS_MAX], keep[NS][4096];
    int i, s, n, cutp, oldok, newok;
    for (i = 0; i < 600; i++) set[i] = (uint8_t)(i * 3);
    for (i = 0; i < KIT_SOUNDS_MAX; i++) { snd[i] = (uint8_t)(i * 5 + 1); snd2[i] = (uint8_t)(i * 11 + 7); }

    /* both records, each its own */
    memset(fl, 0xFF, sizeof fl);
    CHECK(kit_sounds_load(got, sizeof got) == 0, "no sounds yet");
    CHECK(kit__store_write(set, 600) == 0, "save the settings");
    CHECK(kit__sounds_write(snd, KIT_SOUNDS_MAX) == 0, "save 2048 B of sounds");
    CHECK(kit__store_write(set, 500) == 0 && kit__store_write(set, 600) == 0, "the settings twice more");
    CHECK(kit__sounds_write(snd2, 300) == 0 && kit__sounds_write(snd, KIT_SOUNDS_MAX) == 0, "the sounds twice more");
    n = kit_store_load(got, sizeof got);
    CHECK(n == 600 && !memcmp(got, set, 600), "the settings come back");
    n = kit_sounds_load(got, sizeof got);
    CHECK(n == KIT_SOUNDS_MAX && !memcmp(got, snd, KIT_SOUNDS_MAX), "the sounds come back");
    CHECK(kit_sounds_load(got, 10) == 10 && !memcmp(got, snd, 10), "a short buffer gets the start");
    CHECK(kit__sounds_write(snd, KIT_SOUNDS_MAX + 1) == KIT_STORE_ERR_SIZE, "too big is refused");
    CHECK(kit_sounds_save(snd, KIT_SOUNDS_MAX + 1) == KIT_STORE_ERR_SIZE && !kit_sounds_pending(), "too big is not queued");
    CHECK(loader_bytes_blank(), "0xF00..0xF07 stay erased");

    /* a power cut at every step of a sounds save: the settings' sectors never change, the sounds are old or new */
    for (cutp = 0; cutp < 12; cutp++) {
        memset(fl, 0xFF, sizeof fl);
        cut_at = -1;
        kit__store_write(set, 600);
        kit__store_write(set, 599);                    /* the store holds two sectors */
        kit__sounds_write(snd, KIT_SOUNDS_MAX);
        for (s = 0; s < NS; s++) memcpy(keep[s], fl[s], 4096);
        ops = 0; cut_at = cutp;
        kit__sounds_write(snd2, 1500);
        cut_at = -1;
        for (s = 0; s < 2; s++) CHECK(!memcmp(keep[s], fl[s], 4096), "cut %d: settings sector %d changed", cutp, s);
        n = kit_sounds_load(got, sizeof got);
        oldok = n == KIT_SOUNDS_MAX && !memcmp(got, snd, KIT_SOUNDS_MAX);
        newok = n == 1500 && !memcmp(got, snd2, 1500);
        CHECK(oldok || newok, "cut %d: the sounds are neither the old record nor the new one", cutp);
        CHECK(kit_store_load(got, sizeof got) == 599, "cut %d: the settings are lost", cutp);
        CHECK(kit__sounds_write(snd2, 1500) == 0 && kit_sounds_load(got, sizeof got) == 1500, "cut %d: saves after", cutp);
        for (s = 0; s < 2; s++) CHECK(!memcmp(keep[s], fl[s], 4096), "cut %d: settings sector %d changed after", cutp, s);
    }

    /* the store never takes the sounds' sectors, and many saves of both keep to their own */
    memset(fl, 0xFF, sizeof fl);
    for (i = 0; i < 20; i++) {
        CHECK(kit__store_write(set, 100 + i) == 0, "settings save %d", i);
        CHECK(kit__sounds_write(snd, 200 + i) == 0, "sounds save %d", i);
    }
    {
        int nst = 0, nsn = 0;
        for (s = 0; s < NS; s++) {
            uint32_t m = fl[s][0] | (uint32_t)fl[s][1] << 8 | (uint32_t)fl[s][2] << 16 | (uint32_t)fl[s][3] << 24;
            nst += m == 0x54534B46u;
            nsn += m == 0x4E534B46u;
        }
        CHECK(nst == 2 && nsn == 2, "two sectors each (store %d, sounds %d)", nst, nsn);
    }

    /* another firmware's data in the free sectors: the sounds fail, nothing changes */
    memset(fl, 0xFF, sizeof fl);
    kit__store_write(set, 600);
    kit__store_write(set, 600);
    for (s = 2; s < NS; s++) for (i = 0; i < 4096; i++) fl[s][i] = (uint8_t)(i * 7 + s);
    for (s = 0; s < NS; s++) memcpy(keep[s], fl[s], 4096);
    CHECK(kit__sounds_write(snd, 100) == KIT_STORE_ERR_FULL, "full: the sounds save fails");
    CHECK(!memcmp(keep, fl, sizeof fl), "full: nothing changed");
    CHECK(kit_sounds_load(got, sizeof got) == 0, "full: no sounds");

    /* pacing: both due in one pass, one erase; the next pass writes the other; the buffer is read when due */
    memset(fl, 0xFF, sizeof fl);
    now = 1000;
    memcpy(got, snd, 400);
    kit_store_save(set, 600);
    kit_sounds_save(got, 400);
    memcpy(got, snd2, 400);                            /* changed after the save, before it is due */
    erases = 0;
    now += KIT_STORE_SETTLE_MS;
    kit__store_poll(now);
    CHECK(erases == 1 && !kit_store_pending() && kit_sounds_pending(), "one erase a pass, the settings first");
    kit__store_poll(++now);
    CHECK(erases == 2 && !kit_sounds_pending() && kit_sounds_status() == 0, "the sounds the pass after");
    CHECK(kit_sounds_load(snd, sizeof snd) == 400 && !memcmp(snd, snd2, 400), "the buffer's contents when due");
    kit_sounds_save(got, 400);
    now += KIT_STORE_GAP_MS;
    kit__store_poll(now);
    CHECK(erases == 2 && !kit_sounds_pending(), "the same sounds are not written again");

    printf("%s: store sounds, %d failed\n", fails ? "FAIL" : "PASS", fails);
    return fails != 0;
}
