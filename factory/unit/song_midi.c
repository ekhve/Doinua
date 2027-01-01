/* SPDX-License-Identifier: GPL-3.0-only */
/* The song out as MIDI (API 114, D-496), seq.c as the SMK-37 builds it, on a simulated clock. What a listener must see:
 * every note it gets ends, on the channel it started on, whatever happens in between. */
#include <stdio.h>
#include <string.h>
volatile unsigned char kit__main_busy;
#include "kit_internal.h"
static uint32_t now;
uint32_t kit_ms(void) { return now; }
int kit_keys_for_notes(const kit_note_ev_t *e, int n, kit_key_cand_t *o, int l, int *a, uint16_t *h) { (void)e; (void)n; (void)o; (void)l; *a = 1; *h = 0; return 0; }
int kit_tempo_clamp(int b) { return b; }
void kit_track_note_on(int t, int n, int v) { (void)t; (void)n; (void)v; }
void kit_track_note_off(int t, int n) { (void)t; (void)n; }
void kit_click(int a, int l) { (void)a; (void)l; }
int kit__bg;
int kit__gl_map(int t, int f, int L, int *o, int *r, int *c) { (void)t; (void)f; (void)L; (void)o; (void)r; (void)c; return -1; }
void kit__take_bar(void) { }
void kit__midi_send_rt(uint8_t b) { (void)b; }
void app_event(const kit_event_t *e) { (void)e; }
static int level[KIT_NTRACKS];
int kit_track_level_of(int t) { return level[t]; }
int kit_track_engine(int t) { return t == KIT_TRACK_DRUMS ? KIT_ENGINE_DRUMS : KIT_ENGINE_BASIC; }
static int on[17][128], ons, offs_n, twice, strays, fails;
void kit_midi_note_on(int c, int n, int v) { (void)v; if (on[c][n]) twice++; on[c][n] = 1; ons++; }
void kit_midi_note_off(int c, int n) { if (!on[c][n]) strays++; on[c][n] = 0; offs_n++; }
static int left(void) { int c, n, k = 0; for (c = 0; c < 17; c++) for (n = 0; n < 128; n++) k += on[c][n]; return k; }
static void clear(void) { memset(on, 0, sizeof on); ons = offs_n = twice = strays = 0; }
static void run(uint32_t ms) { uint32_t end = now + ms; while (now < end) { now += 3; kit__seq_poll(now); } }
#define CHECK(c, what) do { int ok_ = (c); fails += !ok_; printf("  %s %s\n", ok_ ? "ok  " : "FAIL", what); } while (0)
#define SOUND() (!twice && !strays && !left() && ons == offs_n)
static kit_song_t song;

int main(void)
{
    int i, t;
    for (t = 0; t < KIT_NTRACKS; t++) { level[t] = 10; kit_seq_midi_out(t, t + 1); }
    now = 1000;
    kit_song_init(&song, 120, 1);               /* 2000 ms a loop, 96 ticks */
    for (t = 0; t < KIT_NTRACKS; t++) for (i = 0; i < 8; i++) kit_song_add(&song, t, i * 12, 12, t == KIT_TRACK_DRUMS ? KIT_DRUM_LO + i : 60 + i, 100);
    kit_seq_play(&song); run(1990); kit_seq_stop();
    CHECK(ons == 8 * KIT_NTRACKS && SOUND(), "each track's notes go out once and end");
    clear(); kit_seq_play(&song); run(20);
    CHECK(on[KIT_TRACK_DRUMS + 1][36] && on[1][60] && !on[KIT_TRACK_DRUMS + 1][KIT_DRUM_LO], "the kick is General MIDI's 36, a melodic note is itself");
    kit_seq_stop();
    CHECK(SOUND(), "STOP in the middle of them lets every one go");

    clear(); kit_seq_play(&song); run(100);
    for (t = 0; t < KIT_NTRACKS; t++) kit_seq_midi_out(t, 16 - t);
    run(1800);
    for (t = 0; t < KIT_NTRACKS; t++) kit_seq_midi_out(t, 0);
    run(300); kit_seq_stop();
    CHECK(ons > KIT_NTRACKS && SOUND(), "another channel, or none, while notes sound: they end where they began");

    clear(); kit_seq_midi_out(KIT_TRACK_CHORDS, 1); kit_seq_midi_out(KIT_TRACK_MELODY, 1);
    kit_song_init(&song, 120, 1);
    kit_song_add(&song, KIT_TRACK_CHORDS, 0, 48, 60, 100);
    kit_song_add(&song, KIT_TRACK_MELODY, 12, 12, 60, 100);
    kit_seq_play(&song); run(300);
    CHECK(ons == 2 && offs_n == 1 && on[1][60], "two tracks on one channel: the same note is struck again");
    run(350);
    CHECK(on[1][60], ".. and goes on while the longer one does");
    run(600); kit_seq_stop();
    CHECK(SOUND(), ".. and ends with it");

    clear(); level[KIT_TRACK_CHORDS] = 0;
    kit_seq_play(&song); run(1900); kit_seq_stop();
    CHECK(ons == 1 && SOUND(), "a track turned down to 0 sends nothing");
    level[KIT_TRACK_CHORDS] = 10;

    clear(); kit_song_init(&song, 120, 1);
    for (i = 0; i < 48; i++) kit_song_add(&song, KIT_TRACK_CHORDS, 0, 24, 36 + i, 100);
    kit_seq_play(&song); run(1000); kit_seq_stop();
    CHECK(ons <= 32 && SOUND(), "more notes at once than the player keeps: none is sent that would not end");

    clear(); kit_song_init(&song, 120, 1);
    kit_seq_midi_out(KIT_TRACK_DRUMS, 10);
    kit_song_add(&song, KIT_TRACK_DRUMS, 0, 24, 60, 100 | KIT_VEL_ENV);
    kit_seq_play(&song); run(20);
    CHECK(on[10][60], "a drum sound played across the keys keeps its notes");
    kit_seq_stop();
    printf("%s: the song out as MIDI, %d failed\n", fails ? "FAIL" : "PASS", fails);
    return fails != 0;
}
