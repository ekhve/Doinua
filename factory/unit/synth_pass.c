/* SPDX-License-Identifier: GPL-3.0-only */
/* D-478: the render's pass (KIT_RBLOCK) changes where the code runs, not the samples. factory/unit/test_synth_pass.sh
 * builds this twice, a pass of one control block (32 samples, the host's) and of two (64, the FM-1's), and the two
 * must print the same hash: Basic and drum voices with the kit's effects, an engine part (the model below, its pitch
 * through the track's vibrato), sends to the chorus, delay and reverb, pan, a fader glide and the limiter, in stereo. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "kit_internal.h"
void kit__seq_poll(uint32_t now) { (void)now; }   /* (seq.c's: the song player in the render, D-246) */
int kit__seq_fine(int *bpm, int *L) { *bpm = 120; *L = 0; return -1; }
/* the song LFO clock (D-475), modelled: a step a block, kept for each block of the pass as engines.c keeps it */
static uint32_t lc_n, lc_k[KIT_RBLOCK / KIT_BLOCK];
uint8_t kit__lfo_k[KIT_NTRACKS];
void kit__lfo_clock(int f, int bpm, int L, int k) { (void)f; (void)bpm; (void)L; lc_k[k] = ++lc_n * 2654435761u; }

/* the backend */
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t k) { (void)k; }
int kit__tracks_test(void) { return 0; }   /* D-362: one core here */
int kit__core2_on(void) { return 0; }
int kit__core2_run(kit_job_fn fn, uint32_t arg) { (void)fn; (void)arg; return 0; }
int kit__core2_wait(void) { return 0; }
void kit__core_sync(void) {}
int kit__pot(void) { return 1023; }

/* a model of engines.c: 8 slots a part, note numbers, gates and ages */
static struct { int note, gate, age, on; } ev[KIT_NTRACKS][8];
static int engsel[KIT_NTRACKS] = { -1, -1, -1, -1, -1, -1 }, eage;
int kit__eng_count(void) { return 6; }
const char *kit__eng_name(int i) { (void)i; return "E"; }
int kit__eng_npresets(int i) { (void)i; return 4; }
const char *kit__eng_preset_name(int i, int p) { (void)i; (void)p; return "P"; }
void kit__eng_select(int pt, int i, int p) { (void)p; engsel[pt] = i; memset(ev[pt], 0, sizeof ev[pt]); }
void kit__eng_note_on(int pt, int note, int vel)
{
    int i, f = -1;
    (void)vel;
    for (i = 0; i < 8; i++) if (ev[pt][i].on && ev[pt][i].note == note) f = i;
    for (i = 0; i < 8 && f < 0; i++) if (!ev[pt][i].on) f = i;
    if (f < 0) { printf("FAIL: the model's part %d overflowed\n", pt); return; }
    ev[pt][f].on = 1; ev[pt][f].gate = 1; ev[pt][f].note = note; ev[pt][f].age = ++eage;
}
int kit__eng_note_glide(int pt, int note, int vel, int from16, int glide_ms, int mono, int legato)   /* API 27: the model plays it plainly */
{ (void)from16; (void)glide_ms; (void)mono; (void)legato; kit__eng_note_on(pt, note, vel); return 1; }
int kit__eng_retarget(int pt, int from_note, int note, int glide_ms) { (void)pt; (void)from_note; (void)note; (void)glide_ms; return 0; }
void kit__eng_note_off(int pt, int note) { int i; for (i = 0; i < 8; i++) if (ev[pt][i].on && ev[pt][i].note == note) ev[pt][i].gate = 0; }
void kit__eng_all_off(int pt) { int i; for (i = 0; i < 8; i++) ev[pt][i].gate = 0; }
void kit__eng_render(int32_t *mix, int n) { (void)mix; (void)n; }
int kit__eng_nactive(int pt) { int i, n = 0; if (engsel[pt] < 0) return 0; for (i = 0; i < 8; i++) n += ev[pt][i].on; return n; }
int kit__eng_active(void) { int p; for (p = 0; p < 4; p++) if (kit__eng_nactive(p)) return 1; return 0; }
int kit_track_obv_voice_of(int t, kit_obv_voice_t *v) { (void)t; (void)v; return 0; }   /* D-297: no OberVave here */
int kit__eng_has(int pt, int note) { int i; for (i = 0; i < 8; i++) if (ev[pt][i].on && ev[pt][i].gate && ev[pt][i].note == note) return 1; return 0; }
int kit__eng_nreleasing(int pt) { int i, n = 0; for (i = 0; i < 8; i++) n += ev[pt][i].on && !ev[pt][i].gate; return n; }
int kit__eng_preset_mono(int e, int p) { (void)e; (void)p; return 0; }   /* (API 32: only FMINI's presets bring a voice mode) */
static int engine_has_shared_fx;
int kit__eng_fx(int p, uint8_t s[4], uint8_t b[12])
{
    (void)p;
    s[0] = s[1] = s[2] = s[3] = 0;
    if (!engine_has_shared_fx) return 0;
    s[0] = 21; s[1] = 32; s[2] = 43; s[3] = 54;
    memset(b, 0, 12);
    b[1] = 45;
    b[4] = 52;
    b[7] = 11;
    return 1;
}
/* the model part sounds: a saw a note, at the track's pitch (bend and vibrato) at the block it renders */
static uint32_t eph[KIT_NTRACKS][8];
void kit__eng_render_part(int p, int32_t *b, int n)
{
    int i, j;
    int pb = kit__track_pitch(p);
    for (i = 0; i < 8; i++) {
        uint32_t inc;
        if (p < 0 || p >= KIT_NTRACKS || !ev[p][i].on) continue;
        inc = (uint32_t)(ev[p][i].note * 2000 + pb * 7) << 12;
        inc += (lc_k[kit__lfo_k[p]] >> 20) << 8;   /* the clock the part reads: its own block's */
        for (j = 0; j < n; j++) { eph[p][i] += inc; b[j] += ((int32_t)(eph[p][i] >> 16) - 32768) >> 2; }
    }
}
int kit__eng_steal(int pt)
{
    int i, b = -1;
    for (i = 0; i < 8; i++)
        if (ev[pt][i].on && (b < 0 || (!ev[pt][i].gate && ev[pt][b].gate) || (ev[pt][i].gate == ev[pt][b].gate && ev[pt][i].age < ev[pt][b].age)))
            b = i;
    if (b < 0) return 0;
    ev[pt][b].on = 0;
    return 1;
}

uint32_t kit_audio_late(void) { return 0; }

int main(void)
{
    static int16_t out[2 * 128];
    uint32_t h = 2166136261u;
    int k, i;
    kit_fx_t bus = { 1, 60, 40, 0, 50, 60, 90 };
    kit__synth_init();
    kit_track_sound(KIT_TRACK_CHORDS, KIT_ENGINE_BASIC, KIT_INST_ORGAN);
    kit_track_sound(KIT_TRACK_BASS, 1, 0);                           /* an engine part (the model) */
    kit_track_sound(KIT_TRACK_MELODY, KIT_ENGINE_BASIC, KIT_INST_SINE);
    kit_fx_bus(&bus);
    kit_reverb_type(KIT_REVERB_ROOM);
    kit_track_sends(KIT_TRACK_CHORDS, 0, 50, 0, 60);
    kit_track_sends(KIT_TRACK_BASS, 20, 0, 70, 40);
    kit_track_sends(KIT_TRACK_MELODY, 0, 0, 40, 0);
    kit_track_pan(KIT_TRACK_CHORDS, -30);
    kit_track_pan(KIT_TRACK_MELODY, 25);
    kit_track_fx(KIT_TRACK_DRUMS, KIT_FX_MPC);
    kit_track_mod(KIT_TRACK_BASS, 90);
    kit_track_mod(KIT_TRACK_MELODY, 60);
    for (k = 0; k < 700; k++) {                                     /* 2 s in the FM-1's halves of 128 frames */
        if (k == 10) { for (i = 0; i < 4; i++) kit_track_note_on(KIT_TRACK_CHORDS, 60 + i * 4, 100); }
        if (k == 12) kit_track_note_on(KIT_TRACK_BASS, 36, 110);
        if (k % 40 == 15) kit_track_note_on(KIT_TRACK_DRUMS, 36 + (k / 40) % 6, 120);
        if (k == 30) kit_track_note_on(KIT_TRACK_MELODY, 79, 127);
        if (k == 90) kit_track_volume(KIT_TRACK_CHORDS, -12);
        if (k == 120) kit_track_pan(KIT_TRACK_BASS, 40);
        if (k == 200) { kit_track_note_off(KIT_TRACK_MELODY, 79); kit_track_note_off(KIT_TRACK_BASS, 36); }
        if (k == 260) kit_all_notes_off();
        if (k == 320) { for (i = 0; i < 6; i++) kit_track_note_on(KIT_TRACK_CHORDS, 48 + i * 5, 127); kit_track_note_on(KIT_TRACK_MELODY, 84, 127); }
        if (k == 500) kit_all_notes_off();
        kit__synth_render_st(out, 128);
        for (i = 0; i < 2 * 128; i++) { h ^= (uint16_t)out[i]; h *= 16777619u; }
    }
    printf("%08x\n", (unsigned)h);
    return 0;
}
