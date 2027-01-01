/* SPDX-License-Identifier: GPL-3.0-only */
/* The song kept over power-off, whole (#465, R-1078..R-1081), with the real app and the host's flash (test_song_full.sh):
 *   - 16 full sequences (7,680 notes) come back after a power-off, note for note: on the grid, and all played by hand
 *   - a power cut at any step of a save leaves each sequence as it was or as it is now
 *   - a song kept by the firmware before (API 111; song_api111.bin) loads, is moved, and loads again
 * Each power-on is a process of its own; the flash is a file between them. */
static int cut_at = -1, ops;                    /* the power goes at the flash's Nth erase or write, part-way through */
#define kit__bank_erase host_bank_erase
#define kit__bank_write_at host_bank_write
#define main host_main
#define app_cores host_app_cores                /* (its own, for an app without one) */
#include "../../fm1kit/src/host.c"
#undef app_cores
#undef main
#undef kit__bank_erase
#undef kit__bank_write_at
int kit__bank_erase(int s) { if (cut_at >= 0 && ops >= cut_at) { ops++; return -1; } ops++; return host_bank_erase(s); }
int kit__bank_write_at(int s, int off, const uint8_t *src, int n)
{
    if (cut_at >= 0 && ops >= cut_at) { if (ops++ == cut_at) host_bank_write(s, off, src, n / 2); return -1; }
    ops++;
    return host_bank_write(s, off, src, n);
}
#include "../../apps/companion/app.c"
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *file, *notes;
static int fails, rs = 5;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)
static int rn(int lo, int hi) { rs = (int)((uint32_t)rs * 1103515245u + 12345u); return lo + (int)(((uint32_t)rs >> 8) % (uint32_t)(hi - lo + 1)); }
static void flash_io(int w) { FILE *f = fopen(file, w ? "wb" : "rb"); if (!f || (w ? fwrite(flash, sizeof flash, 1, f) : fread(flash, sizeof flash, 1, f)) != 1) exit(3); fclose(f); }
static void notes_io(const char *p, int w, kit_song_t *s) { FILE *f = fopen(p, w ? "wb" : "rb"); if (!f || (w ? fwrite(s, sizeof seqs, 1, f) : fread(s, sizeof seqs, 1, f)) != 1) exit(3); fclose(f); }
static void on(void) { logf = midif = fopen("/dev/null", "w"); kit__synth_init(); app_init(); }
static int same(const kit_song_t *a, const kit_song_t *b)
{
    int t;
    if (a->bpm != b->bpm || a->bars != b->bars) return 0;
    for (t = 0; t < KIT_NTRACKS; t++) {
        if (a->count[t] != b->count[t] || memcmp(kit_song_notes((kit_song_t *)a, t), kit_song_notes((kit_song_t *)b, t), a->count[t] * sizeof(kit_song_note_t))) return 0;
    }
    return 1;
}
/* a sequence of 480 notes, 80 a track: 0 on the grid; 1 played by hand, as test_notepack.c's (any start, 28 pitches, up to
 * 2.5 beats); 2 noise, more than anyone plays: 49 pitches, up to three bars */
static void fill(kit_song_t *s, int hand)
{
    static const int N[6] = { 80, 80, 80, 80, 80, 80 };
    int t, i, k;
    s->bars = 8;
    for (t = 0; t < KIT_NTRACKS; t++) kit_song_clear(s, t);
    for (t = 0; t < KIT_NTRACKS; t++) {
        kit_song_note_t *v;
        if (kit_song_resize(s, t, N[t])) exit(4);
        v = kit_song_notes(s, t);
        for (i = 0; i < N[t]; i++) {
            int step = 8 * KIT_TICKS_PER_BAR / N[t];
            v[i].start = (uint16_t)(i * step + (hand ? rn(0, step - 1) : 0));
            v[i].len = (uint16_t)(hand > 1 ? rn(5, 300) : hand ? rn(4, 60) : KIT_TICKS_PER_BEAT / 4);
            v[i].note = (uint8_t)(hand > 1 ? rn(36, 84) : hand ? rn(48, 76) : 48 + t * 5 + i % 4 * 3);
            v[i].vel = (uint8_t)(hand > 1 ? rn(40, 127) : hand ? rn(50, 120) : 100);
        }
        for (k = 1; k < N[t]; k++) if (v[k].start < v[k - 1].start) exit(5);
    }
}
static void keep(void) { int i; for (i = 0; i < 4000; i++) { now_ms_ += 10; song_keep(now_ms_); } }   /* 40 s stopped */

static int run(int stage)
{
    static kit_song_t was[KIT_NSEQS];
    int i, n = 0;
    memset(flash, 0xFF, sizeof flash);
    if (stage == 0 || stage == 1) {
        on();
        for (i = 0; i < KIT_NSEQS; i++) fill(&seqs[i], stage);
        keep();
        CHECK(song_kept_state() == 0, "%s: 7,680 notes: kept (state %d, %d%% full)", stage ? "by hand" : "on the grid", song_kept_state(), song_full_pct());
        printf("song: 7,680 notes %s: %d%% of the room\n", stage ? "by hand" : "on the grid", song_full_pct());
        flash_io(1); notes_io(notes, 1, seqs);
    } else if (stage == 2) {
        flash_io(0); on(); notes_io(notes, 0, was);
        for (i = 0; i < KIT_NSEQS; i++) { CHECK(same(&seqs[i], &was[i]), "sequence %d is back, note for note", i + 1); n += seqs[i].count[0]; }
        CHECK(n == 16 * 80, "and they are full");
        keep();
        CHECK(song_kept_state() == 0, "nothing new to keep");
    } else if (stage == 6) {                    /* noise does not fit: said, and the song kept before stays */
        flash_io(0); on(); notes_io(notes, 0, was);
        for (i = 0; i < KIT_NSEQS; i++) fill(&seqs[i], 2);
        keep();
        CHECK(song_kept_state() == 2, "noise: too big, and said (%d%%)", song_full_pct());
        for (i = 0; i < KIT_NSEQS; i++) sg_notes_of(i);
        for (i = 0; i < KIT_NSEQS; i++) CHECK(same(&seqs[i], &was[i]), "the song kept before stays, sequence %d", i + 1);
    } else if (stage == 7) {                    /* factory/songs/nearly_full.bin: 15 full sequences by hand, some noise */
        FILE *f = fopen(file, "wb");
        on();
        for (i = 0; i < 15; i++) fill(&seqs[i], i % 4 ? 1 : 2);
        keep();
        printf("nearly full: %d%%, state %d\n", song_full_pct(), song_kept_state());
        fwrite(flash[KIT_STORE_SECTORS], 4096, KIT_BANK_SECTORS, f); fclose(f);
    } else if (stage == 5) {                    /* five sequences and the tempo edited, the save cut at every step */
        static uint8_t base[sizeof flash];
        static kit_song_t now[KIT_NSEQS];
        int step, st, done = 0, *shared = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        uint8_t *fl = mmap(0, sizeof flash, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        kit_song_t *sh = mmap(0, sizeof seqs, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        flash_io(0); memcpy(base, flash, sizeof base); notes_io(notes, 0, was);
        for (step = 0; !done && step < 2000; step++) {
            if (!fork()) {                      /* power-on, the edits, the cut */
                memcpy(flash, base, sizeof flash); on(); rs = 99;
                for (i = 0; i < KIT_NSEQS; i += 3) fill(&seqs[i], 1);
                seqs[0].bpm = 133;
                memcpy(sh, seqs, sizeof seqs);
                cut_at = step; ops = 0;
                for (i = 0; i < 700 && ops <= cut_at; i++) { now_ms_ += 10; song_keep(now_ms_); }
                *shared = ops <= cut_at;
                memcpy(fl, flash, sizeof flash);
                _exit(0);
            }
            wait(&st); CHECK(!st, "cut %d: the save ended (%d)", step, st);
            done = *shared; memcpy(now, sh, sizeof now);
            if (!fork()) {                      /* the next power-on; and it goes on keeping */
                memcpy(flash, fl, sizeof flash); on(); fails = 0;
                CHECK(sg_loaded, "cut %d: a song is there", step);
                for (i = 0; i < KIT_NSEQS; i++) {
                    kit_song_t a = was[i], b = now[i];
                    a.bpm = b.bpm = seqs[i].bpm;
                    CHECK(same(&seqs[i], &a) || same(&seqs[i], &b), "cut %d: sequence %d is as it was or as it is now", step, i + 1);
                }
                CHECK(seqs[0].bpm == was[0].bpm || seqs[0].bpm == 133, "cut %d: the tempo", step);
                seqs[2].bpm = 77; keep();
                CHECK(song_kept_state() == 0, "cut %d: the next save works", step);
                fflush(stdout); _exit(fails != 0);
            }
            wait(&st); if (st) fails++;
        }
        CHECK(done, "every step was cut");
        printf("song: the power cut at %d steps of a save\n", step);
    } else {                                    /* 3: the older firmware's song; 4: again, after it was moved */
        static const int CNT[3] = { 1, 1, 1 };
        flash_io(0); on();
        for (i = 0; i < 3; i++) for (n = 0; n < KIT_NTRACKS; n++)
            CHECK(seqs[i].count[n] == (n == 0 ? CNT[i] : 0), "the older song's sequence %d, track %d: %d notes", i + 1, n + 1, seqs[i].count[n]);
        CHECK(sq_nb == 3 && sq_blocks[1].seq == 2, "and its order (%d blocks)", sq_nb);
        CHECK((stage == 3) == (kit_bank_old(0, sg_buf, 5) == 5), "read from the %s record", stage == 3 ? "older" : "new");
        if (stage == 3) { seqs[5].bpm = 111; keep(); CHECK(song_kept_state() == 0, "moved"); }
        else CHECK(seqs[5].bpm == 111, "with what was changed since");
        flash_io(1);
    }
    return fails;
}
int main(int argc, char **argv)
{
    if (argc != 4) return 2;
    file = argv[2]; notes = argv[3];
    return run(atoi(argv[1])) != 0;
}
