/* SPDX-License-Identifier: GPL-3.0-only */
/* notepack.c (API 112, #465): every track comes back exactly, whatever its notes; the length told without writing is the
 * length written; a buffer too short is refused and never written past; a cut or random input never writes past the notes.
 * And the sizes of whole songs (16 sequences of 480 notes), printed and held under a limit. */
#include <stdio.h>
#include <string.h>
#include "kit_internal.h"

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)
static uint32_t seed = 5;
static int rnd(int lo, int hi) { seed = seed * 1664525u + 1013904223u; return lo + (int)((seed >> 8) % (uint32_t)(hi - lo + 1)); }
static kit_song_note_t v[KIT_SONG_MAX_NOTES], w[KIT_SONG_MAX_NOTES + 1];
static uint8_t buf[2000];
enum { ARP, DRUM, LIVE, CHORD, RANDOM, UNSORTED, KINDS };

static void make(int kind, int n)
{
    int i, j, root = 48;
    for (i = 0; i < n; i++) {
        kit_song_note_t a;
        if (kind == ARP) a = (kit_song_note_t){ (uint16_t)(i * 768 / n / 6 * 6), 5, (uint8_t)(48 + rnd(0, 5) * 4), 100 };
        else if (kind == DRUM) a = (kit_song_note_t){ (uint16_t)(rnd(0, 127) * 6), 3, (uint8_t)(53 + rnd(0, 4)), (uint8_t)(70 + 10 * rnd(0, 4)) };
        else if (kind == LIVE) a = (kit_song_note_t){ (uint16_t)rnd(0, 767), (uint16_t)rnd(4, 60), (uint8_t)rnd(48, 76), (uint8_t)rnd(50, 120) };
        else if (kind == CHORD) {
            if (i % 4 == 0) root = 48 + rnd(0, 7);
            a = (kit_song_note_t){ (uint16_t)(i / 4 * 4 * 768 / n + (i ? rnd(0, 2) : 0)), (uint16_t)rnd(30, 40), (uint8_t)(root + i % 4 * 4), (uint8_t)rnd(70, 100) };
        } else a = (kit_song_note_t){ (uint16_t)rnd(0, 65535), (uint16_t)rnd(0, 65535), (uint8_t)rnd(0, 255), (uint8_t)rnd(0, 255) };
        for (j = i; kind != UNSORTED && j > 0 && v[j - 1].start > a.start; j--) v[j] = v[j - 1];
        v[j] = a;
    }
}

static int song(const int *kinds)               /* 16 sequences of six tracks of 80 notes: the bytes */
{
    int s, t, sum = 0;
    for (s = 0; s < 16; s++) for (t = 0; t < 6; t++) { make(kinds[t], 80); sum += kit_notes_pack(v, 80, buf, sizeof buf); }
    return sum;
}

int main(void)
{
    static const struct { const char *name; int k[6], most; } S[] = {
        { "arps and drums on the grid", { ARP, DRUM, ARP, DRUM, ARP, DRUM }, 15000 },
        { "chords, live leads, drums", { CHORD, LIVE, DRUM, CHORD, LIVE, DRUM }, 21000 },
        { "all played by hand", { LIVE, LIVE, LIVE, LIVE, LIVE, LIVE }, 25500 },
    };
    int kind, i, k, len, dry;
    for (kind = 0; kind < KINDS; kind++)
        for (i = 0; i < 400; i++) {
            int n = i <= KIT_SONG_MAX_NOTES ? i : rnd(0, KIT_SONG_MAX_NOTES);
            make(kind, n);
            memset(buf, 0xA5, sizeof buf); memset(w, 0x5A, sizeof w);
            dry = kit_notes_pack(v, n, 0, 0);
            len = kit_notes_pack(v, n, buf, sizeof buf);
            CHECK(len > 0 && len == dry, "kind %d, %d notes: told %d, written %d", kind, n, dry, len);
            CHECK(buf[len] == 0xA5, "kind %d, %d notes: written past its length", kind, n);
            CHECK(kit_notes_unpack(buf, len, w) == n && !memcmp(v, w, (size_t)n * sizeof *v), "kind %d, %d notes: come back", kind, n);
            CHECK(((uint8_t *)&w[KIT_SONG_MAX_NOTES])[0] == 0x5A, "nothing past the last note");
            CHECK(!n || kit_notes_unpack(buf, len - 1, w) == -1, "kind %d, %d notes: a byte short is refused", kind, n);
            memset(buf, 0xA5, sizeof buf);
            CHECK(kit_notes_pack(v, n, buf, len - 1) == 0 && buf[len - 1] == 0xA5, "a short buffer is refused, not overrun");
        }
    CHECK(kit_notes_pack(v, KIT_SONG_MAX_NOTES + 1, buf, sizeof buf) == 0, "too many notes are refused");
    CHECK(kit_notes_unpack(buf, 0, w) == -1, "nothing is refused");
    for (i = 0; i < 20000; i++) {               /* any bytes: never past the notes, never a hang */
        len = rnd(1, 300);
        for (k = 0; k < len; k++) buf[k] = (uint8_t)rnd(0, 255);
        kit_notes_unpack(buf, len, w);
        CHECK(((uint8_t *)&w[KIT_SONG_MAX_NOTES])[0] == 0x5A, "random bytes: nothing past the last note");
    }
    for (i = 0; i < 3; i++) {
        len = song(S[i].k);
        printf("  %-28s 7,680 notes: %d B\n", S[i].name, len);
        CHECK(len <= S[i].most, "%s: %d B, at most %d", S[i].name, len, S[i].most);
    }
    printf("notepack: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
