/* SPDX-License-Identifier: GPL-3.0-only */
/* engines.c's Juno-106 (ST-71b, D-090), FM-106's engine through juno.c with 28 picks and Basic Bass:
 *   - every pick sounds (a held C4 is heard; the three slow swells excepted), stays below full scale, and ends after its
 *     release
 *   - its pitch follows the key (Flutes: C4 within 15 cents; an octave up, twice the frequency)
 *   - five voices a track (the Juno has six: D-090); a voice can be taken; each track has its own Juno
 *   - the same key twice while held takes one voice, and one note-off ends it (D-468) */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "kit_internal.h"

uint32_t kit__lock(void) { return 0; }             /* the bus's lock (fxbus.c, D-093) */
void kit__unlock(uint32_t k) { (void)k; }
int kit__track_pitch(int track) { (void)track; return 0; }
int kit__track_bend_raw(int track) { (void)track; return 0; }
#include "kit_sine_here.h"
void kit_track_voice(int t, int mode, int ms, int slide)
{ (void)t; (void)mode; (void)ms; (void)slide; }

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)
#define FS 44100
#define E 7                                 /* the host's Juno-106 (the kit's engine 9) */
static int32_t mix[FS * 2];                 /* up to 2 s a render */

static void render(int ms, double *rms, int32_t *peak)
{
    int n = (ms * FS / 1000) / 32 * 32, i;
    double s = 0;
    int32_t p = 0;
    memset(mix, 0, sizeof mix);
    kit__eng_render(mix, n);
    for (i = 0; i < n; i++) { s += (double)mix[i] * mix[i]; if (mix[i] > p) p = mix[i]; if (-mix[i] > p) p = -mix[i]; }
    if (rms) *rms = sqrt(s / n);
    if (peak) *peak = p;
}
static double hz(int ms)                    /* the pitch of the next ms, by autocorrelation between 60 and 1200 Hz */
{
    int n = (ms * FS / 1000) / 32 * 32, lag, best = 0, i;
    double bv = -1;
    static double rs[FS / 60 + 2];
    memset(mix, 0, sizeof mix);
    kit__eng_render(mix, n);
    for (lag = FS / 1200; lag <= FS / 60; lag++) {
        double a = 0, e1 = 1e-9, e2 = 1e-9, r;
        for (i = 0; i + lag < n; i++) { a += (double)mix[i] * mix[i + lag]; e1 += (double)mix[i] * mix[i]; e2 += (double)mix[i + lag] * mix[i + lag]; }
        r = a / sqrt(e1 * e2);
        rs[lag] = r;
        if (r > bv) bv = r;
    }
    for (lag = FS / 1200; lag <= FS / 60; lag++)    /* the shortest lag near the best: not one of its multiples */
        if (rs[lag] >= bv * 0.97 && rs[lag] >= rs[lag - 1] && rs[lag] >= rs[lag + 1]) { best = lag; break; }
    return best ? (double)FS / best : 0;
}
static int find(const char *name)
{
    int p;
    for (p = 0; p < kit__eng_npresets(E); p++)
        if (!strcmp(kit__eng_preset_name(E, p), name)) return p;
    return -1;
}

static void check_live_filter(int preset)
{
    kit_sound_filter_t original, edit, readback;
    uint8_t bands[KIT_SPECTRUM_BANDS];
    double open, closed;
    int i, energy = 0;

    CHECK(preset >= 0, "Combo Organ is in the factory bank");
    if (preset < 0) return;
    kit__eng_select(0, E, preset);
    kit__eng_select(1, E, preset);
    CHECK(kit_track_filter_of(0, &original), "read the Juno's native filter");
    edit = (kit_sound_filter_t){127, 0, 3, 110};
    CHECK(kit_track_filter(0, &edit), "edit the Juno's native filter");
    CHECK(kit_track_filter_of(0, &readback) && !memcmp(&edit, &readback, sizeof edit), "native filter reads back all four values");
    CHECK(kit_track_filter_of(1, &readback) && !memcmp(&original, &readback, sizeof original), "another track retains the factory filter");
    CHECK(kit_track_spectrum_position(0, 127) > kit_track_spectrum_position(0, 0), "Juno cutoff advances on the spectrum axis");
    kit_track_spectrum(0);
    kit__eng_note_on(0, 72, 100);
    render(320, &open, 0);
    CHECK(kit_track_spectrum_read(bands), "the Juno produced a spectrum window");
    for (i = 0; i < KIT_SPECTRUM_BANDS; i++) energy += bands[i];
    CHECK(energy > 0, "a Juno note appears on the selected track's spectrum");
    edit.cutoff = 0;
    kit_track_filter(0, &edit);
    render(400, &closed, 0);
    CHECK(open > 200 && closed < open / 8, "closing the filter changes a held note (%.0f to %.0f)", open, closed);
    kit_track_spectrum(-1);
    kit__eng_select(0, E, preset);
    CHECK(kit_track_filter_of(0, &readback) && !memcmp(&original, &readback, sizeof original), "reloading recalls the factory filter");
}

static void check_shared_envelope(int preset)
{
    uint8_t original[4] = {0}, filter[4] = {0}, amp[4] = {0};
    kit_sound_motion_t held = {0}, release = {0};

    if (preset < 0) return;
    kit__eng_select(0, E, preset);
    kit__eng_select(1, E, preset);
    CHECK(kit_track_envelope_of(0, KIT_ENV_FILTER, original), "read the native ADSR");
    CHECK(kit_track_envelope(0, KIT_ENV_FILTER, KIT_ENV_ATTACK, 0), "edit Juno attack from F.ENV");
    CHECK(kit_track_envelope(0, KIT_ENV_AMP, KIT_ENV_SUSTAIN, 100), "edit Juno sustain from A.ENV");
    CHECK(kit_track_envelope(0, KIT_ENV_AMP, KIT_ENV_RELEASE, 80), "edit Juno release from A.ENV");
    CHECK(kit_track_envelope_of(0, KIT_ENV_FILTER, filter) && kit_track_envelope_of(0, KIT_ENV_AMP, amp) &&
          !memcmp(filter, amp, sizeof amp) && filter[0] == 0 && filter[2] == 100 && filter[3] == 80,
          "both pages see the same native ADSR");
    CHECK(kit_track_envelope_of(1, KIT_ENV_AMP, amp) && !memcmp(original, amp, sizeof amp), "the ADSR is per track");
    CHECK(kit_track_envelope_stage_ms(0, KIT_ENV_ATTACK, 0) == 0 &&
          kit_track_envelope_stage_ms(0, KIT_ENV_ATTACK, 127) > 3000 &&
          kit_track_envelope_stage_ms(0, KIT_ENV_RELEASE, 80) > kit_track_envelope_stage_ms(0, KIT_ENV_RELEASE, 0),
          "native ADSR stage times follow their dials");
    CHECK(!kit_track_motion_of(0, &held), "the Juno is idle before a note");
    kit__eng_note_on(0, 72, 100);
    render(300, 0, 0);
    CHECK(kit_track_motion_of(0, &held) && held.amp_stage == 2 && held.amp_level >= 100 &&
          held.amp_level == held.filter_level, "the two markers report the same held ADSR");
    kit__eng_note_off(0, 72);
    render(100, 0, 0);
    CHECK(kit_track_motion_of(0, &release) && release.amp_stage == 3 && release.filter_stage == 3 &&
          release.amp_level < held.amp_level && release.amp_level == release.filter_level,
          "the two markers follow the same decreasing release");
    for (int i = 0; i < 10 && kit_track_motion_of(0, &release); i++) render(1000, 0, 0);
    CHECK(!kit_track_motion_of(0, &release), "both markers clear at the end of release");
    kit__eng_select(0, E, preset);
    CHECK(kit_track_envelope_of(0, KIT_ENV_AMP, amp) && !memcmp(original, amp, sizeof amp), "reloading recalls the original ADSR");
}

static void check_init_juno(void)
{
    static const uint8_t expected_env[4] = {4, 42, 96, 20};
    uint8_t env[4];
    kit_sound_filter_t filter;
    double rms;
    int32_t peak;

    CHECK(!strcmp(kit__eng_preset_name(E, KIT__INIT_PRESET), "Init Juno"), "stable Init Juno name");
    kit__eng_select(0, E, KIT__INIT_PRESET);
    CHECK(kit_track_filter_of(0, &filter) && filter.cutoff == 127 && filter.resonance == 0,
          "Init Juno opens with a neutral filter");
    CHECK(kit_track_envelope_of(0, KIT_ENV_AMP, env) && !memcmp(env, expected_env, sizeof env),
          "Init Juno provides its own ADSR");
    filter.cutoff = 45;
    kit_track_filter(0, &filter);
    kit__eng_select(0, E, KIT__INIT_PRESET);
    CHECK(kit_track_filter_of(0, &filter) && filter.cutoff == 127, "reselecting Init Juno resets edits");
    kit__eng_note_on(0, 60, 100);
    render(1200, &rms, &peak);
    CHECK(rms > 200 && peak < 60000, "Init Juno is audible below the clip margin (%.0f, %d)", rms, peak);
    kit__eng_all_off(0);
    kit__eng_select(1, E, KIT__INIT_PRESET);
    CHECK(kit_track_juno_mode_of(0) == KIT_JUNO_POLY_I, "Init Juno uses Poly I");
    CHECK(!kit_track_juno_mode(0, KIT_JUNO_NMODES), "unknown Juno mode is rejected");
    CHECK(kit_track_juno_mode(0, KIT_JUNO_MONO), "switch to the native mono mode");
    kit__eng_note_on(0, 60, 100);
    kit__eng_note_on(0, 67, 100);
    CHECK(!kit__eng_has(0, 60) && kit__eng_has(0, 67), "Mono follows the latest key");
    kit__eng_note_off(0, 67);
    CHECK(kit__eng_has(0, 60), "Mono returns to the held key");
    CHECK(kit_track_juno_mode(0, KIT_JUNO_POLY_II), "switch to native Poly II");
    CHECK(!kit__eng_has(0, 60), "changing allocation releases the previous mono gate");
    kit__eng_note_on(0, 60, 100);
    kit__eng_note_on(0, 67, 100);
    CHECK(kit__eng_has(0, 60) && kit__eng_has(0, 67), "Poly II holds both notes");
    CHECK(kit_track_juno_mode_of(1) == KIT_JUNO_POLY_I, "editing a track leaves the other on Poly I");
    kit__eng_select(0, E, KIT__INIT_PRESET);
    CHECK(kit_track_juno_mode_of(0) == KIT_JUNO_POLY_I, "reselecting restores the preset's mode");
}

static void check_basic_bass(void)
{
    const uint8_t expected[] = {0, 127, 36, 39};
    uint8_t env[4];
    kit_sound_filter_t filter;
    int base = find("Meow Bass"), derived = find("Basic Bass");

    CHECK(base >= 0 && derived == kit__eng_npresets(E) - 1, "Basic Bass is appended after the existing presets");
    if (base < 0 || derived < 0) return;
    kit__eng_select(0, E, derived);
    CHECK(kit_track_filter_of(0, &filter) && filter.cutoff == 37 && filter.resonance == 19 &&
          filter.amount == 7 && filter.keytrack == 65, "Basic Bass uses the requested filter and original key tracking");
    CHECK(kit_track_envelope_of(0, KIT_ENV_FILTER, env) && !memcmp(env, expected, sizeof expected), "Basic Bass shared ADSR");
    CHECK(kit_track_envelope_stage_ms(0, KIT_ENV_ATTACK, 0) == 0 &&
          kit_track_envelope_stage_ms(0, KIT_ENV_DECAY, 127) == 12736 &&
          kit_track_envelope_stage_ms(0, KIT_ENV_RELEASE, 39) == 271, "Basic Bass envelope times");
    kit__eng_select(0, E, base);
    CHECK(kit_track_filter_of(0, &filter) && filter.cutoff == 45 && filter.resonance == 100,
          "Meow Bass keeps its original factory filter");
}

/* D-475: the LFOs in time with the song: at 85 BPM a 1/4 is 60/85 s, whole through a tempo turned while stopped; while the
 * song plays the cycle starts on its beats, over the end of a loop a length doesn't fit in too */
static int ph_was;
static int tops(int ms, int f0, int bpm, int loop, double *at)   /* the times (samples) the own LFO passes its top; f0 < 0: stopped */
{
    int i, n = ms * FS / 1000 / KIT_BLOCK, k = 0;
    for (i = 0; i < n; i++) {
        int f = f0 < 0 ? -1 : (int)((long long)(f0 / (bpm * 8.0 / 1250) + i * KIT_BLOCK * 1000LL / FS) * bpm * 8 / 1250) % loop, ph;
        kit__lfo_clock(f, bpm, loop, 0);
        memset(mix, 0, KIT_BLOCK * sizeof mix[0]);
        kit__eng_render(mix, KIT_BLOCK);
        ph = kit_juno_lfo_phase(0);
        if (ph < 64 && ph_was >= 192 && k < 64) at[k++] = (i + 1.0) * KIT_BLOCK;
        ph_was = ph;
    }
    return k;
}
static void check_song_lfo(void)
{
    static const double BEATS[] = { 16, 8, 4, 2, 1, .5, 1.0 / 3, .25, 1.0 / 6 };
    double at[64], beat = FS * 60.0 / 85, worst = 0;
    int n, i, r;
    kit__eng_select(0, E, find("Rolling Wah"));
    CHECK(kit_track_juno_param_of(0, KIT_JUNO_LFO_RATE) == 36 && kit_track_juno_param_of(0, KIT_JUNO_LFO_CUT) == 127,
          "Rolling Wah: its own LFO at 36 on the cutoff");
    kit_lfo_tempo(85);
    kit__eng_note_on(0, 60, 100);
    for (r = 2; r < KIT_LFO_NSYNC; r++) {
        CHECK(kit_track_juno_param(0, KIT_JUNO_LFO_RATE, KIT_LFO_SYNC + r), "the own LFO takes a note length");
        n = tops(r < 3 ? 9000 : 5000, -1, 0, 0, at);
        CHECK(n >= 3, "length %d: %d cycles", r, n);
        if (n < 3) continue;
        CHECK(fabs((at[n - 1] - at[0]) / (n - 1) / (beat * BEATS[r]) - 1) < 0.01, "85 BPM, length %d: a cycle of %.0f samples, want %.0f",
              r, (at[n - 1] - at[0]) / (n - 1), beat * BEATS[r]);
    }
    kit_track_juno_param(0, KIT_JUNO_LFO_RATE, KIT_LFO_SYNC + 4);
    kit_lfo_tempo(120);
    n = tops(4000, -1, 0, 0, at);
    CHECK(n >= 3 && fabs((at[n - 1] - at[0]) / (n - 1) / 22050 - 1) < 0.01, "120 BPM: 1/4 follows the tempo");
    n = tops(12000, 0, 85, 1536, at);              /* playing one bar round and round, from its first beat */
    CHECK(n >= 15, "playing: a cycle a beat (%d)", n);
    for (i = 1; i < n; i++) { double b = at[i] / beat, d = fabs(b - floor(b + .5)); if (d > worst) worst = d; }
    CHECK(worst < 0.03, "playing: each cycle starts on a beat (%.3f of a beat off)", worst);
    kit_track_juno_param(0, KIT_JUNO_LFO_RATE, KIT_LFO_SYNC + 1);
    tops(100, -1, 0, 0, at);                       /* STOP */
    n = tops(24000, 0, 85, 1536 * 3, at);          /* two bars in a loop of three: every other bar, over the loop's end */
    for (worst = 0, i = 0; i < n; i++) { double b = at[i] / beat / 8, d = fabs(b - floor(b + .5)); if (d > worst) worst = d; }
    CHECK(n >= 3 && worst < 0.01, "2 BARS in a loop of 3 goes on over its end (%d, %.3f)", n, worst);
    {
        kit_sound_lfo_t lfo = { KIT_LFO_SYNC + 99, 100, KIT_LFO_VOLUME, KIT_LFO_SQUARE };
        CHECK(kit_track_lfo(0, &lfo) && kit_track_lfo_of(0, &lfo) && lfo.rate == KIT_LFO_SYNC + KIT_LFO_NSYNC - 1, "the added LFO: the last length at most");
    }
    kit__eng_all_off(0);
}

int main(void)
{
    int p, i, flute = find("Flutes"), pad = find("Synth Pad"), n0;
    double r, f;
    int32_t pk;
    CHECK(!strcmp(kit__eng_name(E), "Juno-106") && kit__eng_npresets(E) == 29,
          "Juno-106 with 28 picks and Basic Bass (%s, %d)", kit__eng_name(E), kit__eng_npresets(E));
    CHECK(kit__eng_count() > E + 1 && !strcmp(kit__eng_name(E + 1), "Bass Something 2"), "BS2 follows the Juno (%d)", kit__eng_count());
    CHECK(!strcmp(kit__eng_preset_name(E, 20), "Orchestral"), "names without the bank number or trailing spaces (%s)", kit__eng_preset_name(E, 20));
    for (p = 0; p < kit__eng_npresets(E); p++) {
        double held, after;
        kit__eng_select(0, E, p);
        CHECK(!kit__eng_nactive(0), "%s starts silent", kit__eng_preset_name(E, p));
        kit__eng_note_on(0, 60, 100);
        render(1500, &held, &pk);
        if (kit__eng_npresets(E) && strcmp(kit__eng_preset_name(E, p), "Orchestral") && strcmp(kit__eng_preset_name(E, p), "FX Rise 2") && strcmp(kit__eng_preset_name(E, p), "FX Sweep 1"))
            CHECK(held > 200, "%s sounds while held (rms %.0f)", kit__eng_preset_name(E, p), held);
        CHECK(pk < 60000, "%s stays below 60000, the mix's clip less a margin (peak %d)", kit__eng_preset_name(E, p), pk);
        kit__eng_note_off(0, 60);
        for (i = 0; i < 40 && kit__eng_nactive(0); i++) render(500, &after, 0);
        CHECK(!kit__eng_nactive(0), "%s ends after its release", kit__eng_preset_name(E, p));
    }
    CHECK(flute >= 0 && pad >= 0, "Flutes and Synth Pad are picks");
    kit__eng_select(0, E, flute);
    kit__eng_note_on(0, 60, 100);
    render(300, 0, 0);
    f = hz(400);
    CHECK(fabs(1200 * log2(f / 261.63)) < 15, "Flutes' C4 is C4 (%.1f Hz)", f);
    kit__eng_all_off(0);
    for (i = 0; i < 40 && kit__eng_nactive(0); i++) render(500, &r, 0);
    kit__eng_note_on(0, 72, 100);
    render(300, 0, 0);
    f = hz(400);
    CHECK(fabs(1200 * log2(f / 523.25)) < 15, "and C5 is an octave up (%.1f Hz)", f);
    kit__eng_note_on(0, 76, 100);
    render(300, 0, 0);
    CHECK(kit__eng_has(0, 72) && kit__eng_has(0, 76) && kit__eng_nactive(0) == 2, "two keys, two voices");
    kit__eng_note_on(0, 60, 30);
    render(300, &r, 0);
    kit__eng_all_off(0);
    for (i = 0; i < 40 && kit__eng_nactive(0); i++) render(500, 0, 0);
    /* D-468 (FM-106 d6190b8): the same key again while it holds retriggers its voice, not a second one, and its one
     * note-off ends it */
    kit__eng_note_on(0, 64, 100);
    render(100, 0, 0);
    kit__eng_note_on(0, 64, 100);
    render(100, 0, 0);
    n0 = kit__eng_nactive(0);
    CHECK(n0 == 1, "the same key twice while held: one voice (%d)", n0);
    kit__eng_note_off(0, 64);
    for (i = 0; i < 40 && kit__eng_nactive(0); i++) render(500, 0, 0);
    CHECK(!kit__eng_nactive(0), "and its one note-off ends it");
    kit__eng_all_off(0);
    for (i = 0; i < 40 && kit__eng_nactive(0); i++) render(500, 0, 0);
    CHECK(!kit__eng_nactive(0), "all off ends every voice");
    kit__eng_select(0, E, pad);
    for (i = 0; i < 6; i++) kit__eng_note_on(0, 60 + i * 2, 100);
    n0 = kit__eng_nactive(0);
    CHECK(n0 == 5, "six notes on Synth Pad: five voices, the cap (D-090) (%d)", n0);
    CHECK(kit__eng_steal(0) && kit__eng_nactive(0) == 4, "a voice taken leaves four (%d)", kit__eng_nactive(0));
    kit__eng_select(0, E, flute);
    kit__eng_select(1, E, flute);
    kit__eng_note_on(0, 60, 100);
    kit__eng_note_on(1, 60, 20);
    render(300, 0, 0);
    kit__eng_all_off(1);
    render(300, &r, 0);
    kit__eng_all_off(0);
    for (i = 0; i < 40 && kit__eng_nactive(0); i++) render(500, 0, 0);
    CHECK(r > 200, "two tracks with their own Junos: one's all off leaves the other (rms %.0f)", r);
    kit__eng_select(0, E - 1, 0);
    kit__eng_note_on(0, 60, 100);
    render(300, &r, 0);
    CHECK(r > 100 && !kit__eng_has(1, 60), "another engine on the track takes the Juno off it (rms %.0f)", r);
    check_live_filter(find("Combo Organ"));
    {   /* #351 (D-356): the voice guard counts a Juno track's chorus only while it is on */
        int dry = find("Rolling Wah"), wet = find("Synth Pad");
        CHECK(dry >= 0 && wet >= 0, "Rolling Wah and Synth Pad are in the factory bank");
        kit__eng_select(0, E, dry);
        kit__eng_select(1, E, wet);
        CHECK(!kit__juno_chorus_on(0), "Rolling Wah: its chorus is off, so the guard leaves the chorus out");
        CHECK(kit__juno_chorus_on(1), "Synth Pad: its chorus is on, so the guard counts it");
    }
    check_shared_envelope(flute);
    check_song_lfo();
    check_init_juno();
    check_basic_bass();
    printf("engines juno: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
