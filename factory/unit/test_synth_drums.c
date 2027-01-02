/* SPDX-License-Identifier: GPL-3.0-only */
/* The drum kits (drums.c in synth.c, API 23, D-053): four kits of 27 sounds named as sound files, each distinct in a
 * kit; F3..G5 are the pads, General MIDI drums map onto them; the groups; a pitched sound names its note (the owner's
 * example: the 808's kick4 tuned up to A1); every sound of every kit plays, within the output, and falls silent by
 * itself; a pad can take any kit's sound (My kit); the closed hat chokes the open one. The drum map v2 (D-121, D-122, ST-95):
 * the 12 sounds AUTO and IDEAS play on F3..E4 (kick, hat, snare, open hat, clap, shaker, rim, tom 1, ghost, tom 2, perc, tom 3). */
#include <stdio.h>
#include <string.h>
#include "kit_internal.h"
uint32_t kit_audio_late(void) { return 0; }   /* (device.c's count of late halves, API 105: none here) */
void kit__seq_poll(uint32_t now) { (void)now; }   /* (seq.c's: the song player in the render, D-246) */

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
static struct { int note, gate, age, on; } ev[4][8];
static int engsel[4] = { -1, -1, -1, -1 }, eage;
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
int kit__seq_fine(int *bpm, int *L) { (void)bpm; (void)L; return -1; }
void kit__lfo_clock(int f, int bpm, int L, int k) { (void)f; (void)bpm; (void)L; (void)k; }
uint8_t kit__lfo_k[KIT_NTRACKS];
void kit__eng_render(int32_t *mix, int n) { (void)mix; (void)n; }
int kit__eng_nactive(int pt) { int i, n = 0; if (engsel[pt] < 0) return 0; for (i = 0; i < 8; i++) n += ev[pt][i].on; return n; }
int kit__eng_active(void) { int p; for (p = 0; p < 4; p++) if (kit__eng_nactive(p)) return 1; return 0; }
int kit_track_obv_voice_of(int t, kit_obv_voice_t *v) { (void)t; (void)v; return 0; }   /* D-297: no OberVave here */
int kit__eng_has(int pt, int note) { int i; for (i = 0; i < 8; i++) if (ev[pt][i].on && ev[pt][i].gate && ev[pt][i].note == note) return 1; return 0; }
int kit__eng_nreleasing(int pt) { int i, n = 0; for (i = 0; i < 8; i++) n += ev[pt][i].on && !ev[pt][i].gate; return n; }
int kit__eng_preset_mono(int e, int p) { (void)e; (void)p; return 0; }   /* (API 32: only FMINI's presets bring a voice mode) */
int kit__eng_fx(int p, uint8_t s[4], uint8_t b[12]) { (void)p; (void)b; s[0] = s[1] = s[2] = s[3] = 0; return 0; }
void kit__eng_render_part(int p, int32_t *b, int n) { (void)p; (void)b; (void)n; }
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

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)
static int16_t buf[KIT_BLOCK * 64];
static long run(int blocks, int *peak)          /* render; the summed |sample| */
{
    long e = 0;
    int b, j;
    for (b = 0; b < blocks; b++) {
        kit__synth_render(buf, KIT_BLOCK);
        for (j = 0; j < KIT_BLOCK; j++) { int a = buf[j] < 0 ? -buf[j] : buf[j]; e += a; if (peak && a > *peak) *peak = a; }
    }
    return e;
}

/* A short IMA triangle on slot 0. Exercise the real decoder, envelope,
 * stereo bus and output instead of inspecting the knob values. */
static uint8_t sample[2048];
const uint8_t *kit__smp_base(void) { return sample; }

static void sample_edit_test(int t)
{
    kit_ima_t st = {0, 0};
    kit_sample_edit_t flat = KIT_SAMPLE_DEFAULT, edit;
    static int16_t dry[4096], out[4096];
    int i, pass, dry_load = 0;
    for (i = 0; i < 2048; i++) sample[i] = i % 36 < 18 ? 0x33 : 0xbb;
    kit_drum_pad_set(t, 0, -1, 0, 0, 64);
    kit_drum_pad_shape(t, 0, 80, 0, 0, KIT_DRUM_HOLD_FULL, 80, 0, 0);
    kit_drum_pad_sample(t, 0, 0, 0, 4096, &st);
    for (pass = 0; pass <= 10; pass++) {
        long diff = 0, mono = 0, energy = 0;
        edit = flat;
        if (pass == 1) { edit.mix = 100; edit.detune = 15; }
        if (pass >= 2 && pass <= 4) { edit.type = pass-1; edit.cutoff = 12; }
        if (pass == 5) edit.low = 12;
        if (pass == 6) edit.mid = -12;
        if (pass == 7) edit.high = 12;
        if (pass >= 8) { edit.width = 100; edit.mix = pass == 8 ? 0 : 75; edit.detune = 9; }
        if (pass == 10) kit_drum_pad_trim(t, 0, 1, 256);
        kit_drum_pad_edit(t, 0, &edit);
        kit_track_note_on(t, KIT_DRUM_LO, 127);
        kit__synth_render_st(out, 2048);
        CHECK(kit__track_voices(t) == 1, "sample edit %d uses one note slot", pass);
        if (!pass) { memcpy(dry, out, sizeof dry); dry_load = kit_voices_load(); }
        if (pass == 1 || pass == 8) CHECK(kit_voices_load() == dry_load, "bypass %d charged extra load", pass);
        if (pass >= 9) CHECK(kit_voices_load() > dry_load, "double %d missing from voice budget", pass);
        for (i = 0; i < 4096; i += 2) {
            int side = out[i] - out[i+1], delta = out[i] + out[i+1] - 2*dry[i];
            diff += side < 0 ? -side : side;
            mono += delta < 0 ? -delta : delta;
            energy += out[i] < 0 ? -out[i] : out[i];
        }
        CHECK(energy > 0, "sample edit %d silent", pass);
        CHECK((pass >= 9) == (diff > 0), "sample edit %d channel difference %ld", pass, diff);
        if (pass == 1 || pass == 8) CHECK(!memcmp(out, dry, sizeof dry), "bypass %d changed audio", pass);
        if (pass >= 2 && pass != 8) CHECK(mono > 0, "sample edit %d did not change mono", pass);
        if (pass == 9) printf("sample double: sum |L-R| %ld, sum |L+R-2*dry| %ld over 2048 frames\n", diff, mono);
        run(400, 0);
    }
}

/* The same short triangle as sample_edit_test, now held past its end.
 * Verify motion rather than energy alone (a frozen last sample is DC). */
static void sustain_test(int t)
{
    kit_sample_edit_t edit = KIT_SAMPLE_DEFAULT;
    edit.width = edit.mix = 100;
    edit.detune = 9;
    kit_drum_pad_edit(t, 0, &edit);
    kit_drum_pad_trim(t, 0, 0, 256);
    kit_drum_pad_shape(t, 0, 80, 0, 0, KIT_DRUM_HOLD_KEY, 80, 0, 0);
    kit_drum_env(t, 0, 6000);
    for (int mode = KIT_LOOP_FORWARD; mode <= KIT_LOOP_PING; mode++) {
        kit_sample_loop_t cfg = {mode, 32, 87, 12};
        CHECK(kit_drum_pad_loop(t, 0, 0, &cfg) == mode, "prepare loop %d", mode);
        kit_track_note_on(t, 60, KIT_VEL_ENV | 100);
        kit_track_note_on(t, 67, KIT_VEL_ENV | 100);
        run(5500, NULL);
        kit__synth_render_st(buf, 1024);
        long left = 0, right = 0, wide = 0;
        for (int i = 2; i < 2048; i += 2) {
            left += buf[i] != buf[i-2];
            right += buf[i+1] != buf[i-1];
            wide += buf[i] != buf[i+1];
        }
        CHECK(left > 500 && right > 500 && wide > 500, "loop %d lost stereo motion %ld %ld %ld", mode,left,right,wide);
        kit_track_note_off(t, 60);
        kit_track_note_off(t, 67);
        run(300, NULL);
        CHECK(!kit__track_voices(t), "loop %d still held after release", mode);
    }
    kit_track_note_on(t, KIT_DRUM_LO, 100);
    run(400, NULL);
    kit_ima_t st = {0, 0};
    kit_drum_pad_sample(t, 0, 0, 0, 4094, &st);
    CHECK(!kit_drum_pad_loop_mode(t, 0) && !kit__track_voices(t), "trim must retire the old loop");
    kit_drum_pad_sample(t, 0, 0, 0, 4096, &st);
}

/* API 113 (D-498, R-1115): a note of KIT_DRUM_BACK + pad plays the slice the other way round, KIT_DRUM_UP + pad an
 * octave up (in half the time); a pad set to REVERSE plays forwards for the first. */
static int slice_play(int t, int rev, int note, int16_t *out)   /* its blocks until silent; the first 2048 frames in out */
{
    int n = 2048 / KIT_BLOCK;
    kit_drum_pad_trim(t, 0, rev, 256);
    kit_drum_slices_ready();
    kit_track_note_on(t, note, 100);
    kit__synth_render_st(out, 2048);
    while (kit__track_voices(t) && n < 1000) { run(1, NULL); n++; }
    run(400, NULL);
    return n;
}
static void slice_notes_test(int t)
{
    static int16_t fwd[4096], rev[4096], out[4096];
    kit_sample_edit_t flat = KIT_SAMPLE_DEFAULT;
    kit_ima_t st = {0, 0};
    int i, n, up;
    for (i = 0; i < 2048; i++) sample[i] = i < 1024 ? (i % 36 < 18 ? 0x33 : 0xbb) : (i % 12 < 6 ? 0x22 : 0xaa);   /* its ends differ */
    kit_drum_pad_edit(t, 0, &flat);
    kit_drum_pad_shape(t, 0, 80, 0, 0, KIT_DRUM_HOLD_FULL, 80, 0, 0);
    kit_drum_pad_sample(t, 0, 0, 0, 4096, &st);
    n = slice_play(t, 2, KIT_DRUM_LO, fwd);
    slice_play(t, 1, KIT_DRUM_LO, rev);
    CHECK(memcmp(fwd, rev, sizeof fwd), "the slice sounds the same both ways: the test proves nothing");
    slice_play(t, 2, KIT_DRUM_BACK, out);
    CHECK(!memcmp(out, rev, sizeof out), "KIT_DRUM_BACK is not the slice backwards");
    slice_play(t, 3, KIT_DRUM_BACK, out);
    CHECK(!memcmp(out, fwd, sizeof out), "KIT_DRUM_BACK on a REVERSE pad is not forwards");
    up = slice_play(t, 2, KIT_DRUM_UP, out);
    CHECK(up * 2 >= n - 4 && up * 2 <= n + 4, "KIT_DRUM_UP takes half the time (%d of %d blocks)", up, n);
    CHECK(kit_drum_pad_of(KIT_DRUM_BACK + 26) == 26 && kit_drum_pad_of(KIT_DRUM_UP + 26) == 26, "the last pad's two notes are its own");
    kit_drum_pad_trim(t, 0, 0, 256);
}

static int bus_has_audio(const int32_t *bus)
{
    for (int i = 0; i < KIT_BLOCK; ++i)
        if (bus[i]) return 1;
    return 0;
}

static void sample_mixer_mute_test(int t)
{
    const int m = KIT_TRACK_MELODY;
    const kit_sample_edit_t flat = KIT_SAMPLE_DEFAULT;
    kit_track_sound(m, KIT_ENGINE_BASIC, 0);
    kit_drum_pad_edit(t, 0, &flat);
    kit_drum_pad_trim(t, 0, 0, 256);
    kit_drum_pad_shape(t, 0, 80, 0, 0, KIT_DRUM_HOLD_FULL, 80, 0, 127);
    kit_drum_pad_sends(t, 0, 0, 0, 10);
    kit_track_volume(t, 0);
    kit_track_note_on(t, KIT_DRUM_LO, 127);
    run(12, NULL);
    CHECK(bus_has_audio(kit__fx_rev_in()) && bus_has_audio(kit__fx_dly_in()),
          "the unmuted sample feeds both pad sends");

    kit_track_volume(t, KIT_VOL_OFF);
    kit_track_note_on(m, 72, 127);
    CHECK(run(12, NULL) > 0, "melody keeps playing while muting the drum track");
    CHECK(kit__track_voices(t) == 1, "the one-shot sample is still active after the fader glide");
    CHECK(!bus_has_audio(kit__fx_rev_in()), "the muted sample still feeds per-pad reverb");
    CHECK(!bus_has_audio(kit__fx_dly_in()), "the muted sample still feeds per-pad delay");

    run(400, NULL);
    kit_track_note_on(t, KIT_DRUM_LO, 127);
    run(12, NULL);
    CHECK(!bus_has_audio(kit__fx_rev_in()) && !bus_has_audio(kit__fx_dly_in()),
          "a new hit bypasses mixer mute through a pad send");

    kit_track_volume(t, 0);
    run(12, NULL);
    CHECK(bus_has_audio(kit__fx_rev_in()) && bus_has_audio(kit__fx_dly_in()),
          "unmute restores both pad sends");
}

int main(void)
{
    int k, p, q, t = KIT_TRACK_DRUMS;
    kit__synth_init();
    kit_volume(100);
    for (k = 0; k < KIT_DRUM_KITS; k++)
        for (p = 0; p < KIT_DRUM_PADS; p++)
            for (q = p + 1; q < KIT_DRUM_PADS; q++)
                CHECK(strcmp(kit_drum_name(k, p), kit_drum_name(k, q)), "%s: %s twice", kit_drum_kit_name(k), kit_drum_name(k, p));
    CHECK(!strcmp(kit_drum_kit_name(0), "Dusty") && !strcmp(kit_drum_kit_name(1), "808") && kit_preset_count(KIT_ENGINE_DRUMS) == 4, "the four kits");
    CHECK(!strcmp(kit_drum_name(0, 0), "kick1") && !strcmp(kit_drum_name(3, 10), "conga1") && !strcmp(kit_drum_name(1, 26), "crash1"), "names as files");
    {   /* the drum map: F3..E4 the 12 sounds AUTO and IDEAS play, in order (Dusty's perc is tamb1) */
        static const char *const MAP[12] = { "kick1", "hat1", "snare1", "open1", "clap1", "shaker1", "rim1", "tom1", "ghost1", "tom2", "tamb1", "tom3" };
        for (p = 0; p < 12; p++) CHECK(!strcmp(kit_drum_name(0, p), MAP[p]), "drum map: key %d is %s (%s)", p, MAP[p], kit_drum_name(0, p));
        CHECK(kit_drum_key_of(0) == 0 && kit_drum_key_of(4) == 2 && kit_drum_key_of(12) == 1 && kit_drum_key_of(26) == 26, "kit_drum_key_of: kick1 F3, snare1 G3, hat1 F#3, crash1 G5");
        for (p = 0; p < KIT_DRUM_PADS; p++) for (q = 0; q < KIT_DRUM_PADS; q++) if (p != q) CHECK(kit_drum_key_of(p) != kit_drum_key_of(q), "two sounds on one key (%d %d)", p, q);
    }
    CHECK(kit_drum_pad_of(53) == 0 && kit_drum_pad_of(79) == 26 && kit_drum_pad_of(36) == 0 && kit_drum_pad_of(38) == 2 && kit_drum_pad_of(42) == 1,
          "F3..G5 the pads; GM 36 kick, 38 snare, 42 hat");
    CHECK(kit_drum_group(0, 0) == 0 && kit_drum_group(0, 2) == 1 && kit_drum_group(0, 1) == 2 && kit_drum_group(0, 7) == 3, "groups");
    CHECK(kit_drum_note(1, 23, 0) == 28 && kit_drum_note(1, 23, 5) == 33, "808 kick4: E1 (28), tuned up five A1 (33) (%d %d)", kit_drum_note(1, 23, 0), kit_drum_note(1, 23, 5));
    CHECK(kit_drum_note(0, 1, 0) < 0, "a hat has no note");
    for (k = 0; k < KIT_DRUM_KITS; k++) {
        kit_track_sound(t, KIT_ENGINE_DRUMS, k);
        for (p = 0; p < KIT_DRUM_PADS; p++) {
            int peak = 0;
            long e;
            kit_track_note_on(t, KIT_DRUM_LO + p, 127);
            e = run(20, &peak);
            kit_track_note_off(t, KIT_DRUM_LO + p);
            CHECK(e > 20000, "%s %s sounds (%ld)", kit_drum_kit_name(k), kit_drum_name(k, p), e);
            CHECK(peak < 30000, "%s %s within the output (%d)", kit_drum_kit_name(k), kit_drum_name(k, p), peak);
            run(KIT_FS / KIT_BLOCK * 3, 0);     /* three seconds: it must have stopped */
            CHECK(kit__track_voices(t) == 0, "%s %s falls silent by itself", kit_drum_kit_name(k), kit_drum_name(k, p));
        }
    }
    {   /* TRAP (D-328, API 93): kit 5, after USER, there when USER is; the log drum on the toms, G1 A#1 D2 */
        static const uint8_t adp[64] = { 0x77, 0x77 };
        static const kit_sample_t one = { 0, "mine", adp, 128 };
        CHECK(!strcmp(kit_drum_kit_name(KIT_DRUM_TRAP), "?"), "no USER kit: no TRAP");
        kit_drum_user_kit(&one, 1);
        CHECK(kit_preset_count(KIT_ENGINE_DRUMS) == 6 && !strcmp(kit_drum_kit_name(KIT_DRUM_USER), "Doinua")
              && !strcmp(kit_drum_kit_name(KIT_DRUM_TRAP), "TRAP"), "USER then TRAP");
        CHECK(!strcmp(kit_drum_name(KIT_DRUM_TRAP, 7), "log1") && !strcmp(kit_drum_name(KIT_DRUM_TRAP, 9), "log2")
              && !strcmp(kit_drum_name(KIT_DRUM_TRAP, 11), "log3"), "the log drums on the tom keys");
        CHECK(kit_drum_note(KIT_DRUM_TRAP, 7, 0) == 31 && kit_drum_note(KIT_DRUM_TRAP, 9, 0) == 34 && kit_drum_note(KIT_DRUM_TRAP, 11, 0) == 38,
              "log1 G1, log2 A#1, log3 D2 (%d %d %d)", kit_drum_note(KIT_DRUM_TRAP, 7, 0), kit_drum_note(KIT_DRUM_TRAP, 9, 0), kit_drum_note(KIT_DRUM_TRAP, 11, 0));
        for (p = 0; p < KIT_DRUM_PADS; p++)
            for (q = p + 1; q < KIT_DRUM_PADS; q++)
                CHECK(strcmp(kit_drum_name(KIT_DRUM_TRAP, p), kit_drum_name(KIT_DRUM_TRAP, q)), "TRAP: %s twice", kit_drum_name(KIT_DRUM_TRAP, p));
        kit_track_sound(t, KIT_ENGINE_DRUMS, KIT_DRUM_TRAP);
        for (p = 0; p < KIT_DRUM_PADS; p++) {
            int peak = 0;
            long e;
            kit_track_note_on(t, KIT_DRUM_LO + p, 127);
            e = run(20, &peak);
            kit_track_note_off(t, KIT_DRUM_LO + p);
            CHECK(e > 20000, "TRAP %s sounds (%ld)", kit_drum_name(KIT_DRUM_TRAP, p), e);
            CHECK(peak < 30000, "TRAP %s within the output (%d)", kit_drum_name(KIT_DRUM_TRAP, p), peak);
            run(KIT_FS / KIT_BLOCK * 3, 0);
            CHECK(kit__track_voices(t) == 0, "TRAP %s falls silent by itself", kit_drum_name(KIT_DRUM_TRAP, p));
        }
        kit_drum_user_kit(0, 0);
    }
    /* My kit: pad 0 plays the Latin kit's conga1 */
    kit_track_sound(t, KIT_ENGINE_DRUMS, 0);
    kit_drum_pad_set(t, 0, 3, 10, 0, 64);
    {
        long a, b;
        kit_track_note_on(t, KIT_DRUM_LO, 127); a = run(40, 0); run(KIT_FS / KIT_BLOCK * 3, 0);
        kit_drum_pad_set(t, 0, -1, 0, 0, 64);
        kit_track_note_on(t, KIT_DRUM_LO, 127); b = run(40, 0); run(KIT_FS / KIT_BLOCK * 3, 0);
        CHECK(a != b, "a pad plays another kit's sound, and back (%ld %ld)", a, b);
    }
    /* the closed hat chokes the open one */
    kit_track_note_on(t, KIT_DRUM_LO + 3, 127);    /* open1 (G#3) */
    run(4, 0);
    kit_track_note_on(t, KIT_DRUM_LO + 1, 127);    /* hat1 (F#3): the hats' mute group (API 45) */
    run(KIT_FS / 1000 * 10 / KIT_BLOCK + 1, 0);      /* within 10 ms (R-385) */
    CHECK(kit__track_voices(t) == 1, "the closed hat stops the open one within 10 ms (%d)", kit__track_voices(t));
    run(KIT_FS / KIT_BLOCK * 3, 0);
    /* a pad's shape (API 45, ST-96): level, hold and decay, reverb send, HOLD key */
    {
        long full, low, cut;
        kit_track_note_on(t, KIT_DRUM_LO + 2, 127); full = run(20, 0); run(KIT_FS / KIT_BLOCK * 3, 0);
        kit_drum_pad_shape(t, 2, 40, 10, 0, KIT_DRUM_HOLD_FULL, 80, 0, 0);   /* API 76: LEVEL 0..100 */
        kit_track_note_on(t, KIT_DRUM_LO + 2, 127); low = run(20, 0); run(KIT_FS / KIT_BLOCK * 3, 0);
        CHECK(low * 3 < full * 2 && low > full / 4, "LEVEL 40 is about half of 80 (%ld %ld)", low, full);
        kit_drum_pad_shape(t, 2, 80, 10, 0, 20, 10, 0, 0);
        kit_track_note_on(t, KIT_DRUM_LO + 2, 127); run(KIT_FS / 1000 * 40 / KIT_BLOCK, 0);
        CHECK(kit__track_voices(t) == 0, "HOLD 20 ms and DECAY 10 ms: silent after 40 ms (%d)", kit__track_voices(t));
        kit_drum_pad_shape(t, 2, 80, 0, 0, KIT_DRUM_HOLD_FULL, 80, 0, 0);
        kit_track_note_on(t, KIT_DRUM_LO + 2, 20); cut = run(20, 0); run(KIT_FS / KIT_BLOCK * 3, 0);
        CHECK(cut > full * 9 / 10, "VELOCITY fixed: a soft hit plays as loud as a hard one (%ld %ld)", cut, full);
        kit_drum_pad_shape(t, 2, 80, 10, 0, KIT_DRUM_HOLD_FULL, 80, 0, 0);
    }
    slice_notes_test(t);                        /* (before the effects leave a tail) */
    sample_edit_test(t);
    sustain_test(t);
    sample_mixer_mute_test(t);
    printf("%s: drum kits, %d failed\n", fails ? "FAIL" : "PASS", fails);
    return fails != 0;
}
