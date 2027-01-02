/* SPDX-License-Identifier: GPL-3.0-only */
/* engines.c's GRAIN (#142, D-300), the granular engine on its factory samples:
 *   - every preset sounds (a held C4 is heard within 300 ms), stays below full scale, and is silent after its release
 *   - its pitch follows the key: D4 is C4's spectrum two semitones up, C5 twelve
 *   - both presets play the one factory sample, SOFT CHORDS (D-424); INIT GRAIN keeps the track's
 *   - while a note sounds the pages can draw its grains (where each reads) and the sample's outline */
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
static int32_t mix[FS * 2];                 /* up to 2 s a render */
static int E = -1;                          /* the host's GRAIN (the kit's engine 13) */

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
static void spectrum(int ms, double *e)   /* the energy of each semitone of the next ms, C3 and 48 up, by Goertzel */
{
    int n = (ms * FS / 1000) / 32 * 32, k, i;
    memset(mix, 0, sizeof mix);
    kit__eng_render(mix, n);
    for (k = 0; k < 48; k++) {
        double f = 130.81 * pow(2, k / 12.0), w = 2 * cos(2 * M_PI * f / FS), s1 = 0, s2 = 0;
        for (i = 0; i < n; i++) { double s0 = mix[i] + w * s1 - s2; s2 = s1; s1 = s0; }
        e[k] = sqrt(s1 * s1 + s2 * s2 - w * s1 * s2);
    }
}
static int shift(const double *a, const double *b)   /* the semitones b is a moved up by, 0..14: the best correlation */
{
    int s, k, best = 0;
    double bv = -1;
    for (s = 0; s <= 14; s++) {
        double c = 0, ea = 1e-9, eb = 1e-9;
        for (k = 0; k + s < 48; k++) { c += a[k] * b[k + s]; ea += a[k] * a[k]; eb += b[k + s] * b[k + s]; }
        c /= sqrt(ea * eb);
        if (c > bv) { bv = c; best = s; }
    }
    return best;
}
static int find(const char *name)
{
    int p;
    for (p = 0; p < kit__eng_npresets(E); p++)
        if (!strcmp(kit__eng_preset_name(E, p), name)) return p;
    return -1;
}

int main(void)
{
    int i, p;
    for (i = 0; i < kit__eng_count(); i++) if (!strcmp(kit__eng_name(i), "Grain")) E = i;
    CHECK(E >= 0, "an engine named Grain");
    if (E < 0) return 1;
    CHECK(kit_grain_factory_count() == 1, "one factory sample (D-424: %d)", kit_grain_factory_count());
    CHECK(kit_grain_factory_name(0) && !strcmp(kit_grain_factory_name(0), "SOFT CHORDS"), "factory 0 is SOFT CHORDS");
    CHECK(!kit_grain_factory_name(1), "no factory sample 1");
    CHECK(kit_track_grain_source(0) == -1, "no sample before a Grain sound is chosen");

    for (p = -1; p < kit__eng_npresets(E); p++) {    /* every preset (and Init Grain) sounds, stays below full scale, stops */
        double on, after;
        int32_t peak;
        kit__eng_select(0, E, p < 0 ? KIT__INIT_PRESET : p);
        kit__eng_note_on(0, 60, 100);
        render(300, &on, &peak);
        CHECK(on > 200, "%s: a held C4 is heard (%.1f RMS)", kit__eng_preset_name(E, p < 0 ? KIT__INIT_PRESET : p), on);
        CHECK(peak < 32767, "%s: below full scale (peak %d)", kit__eng_preset_name(E, p < 0 ? KIT__INIT_PRESET : p), (int)peak);
        kit__eng_note_off(0, 60);
        render(1900, 0, 0);
        render(100, &after, 0);
        CHECK(after < 2, "%s: silent after its release (%.1f RMS)", kit__eng_preset_name(E, p < 0 ? KIT__INIT_PRESET : p), after);
        kit__eng_all_off(0);
    }

    {                                       /* the one sample, and its pitch follows the key */
        static const char *const names[] = { "PIANO CLOUDS", "CHOIR HYMN" };
        static const int notes[] = { 60, 62, 72 };
        static double sp[3][48];
        int k, j;
        for (k = 0; k < 2; k++) {
            p = find(names[k]);
            CHECK(p >= 0, "a %s preset", names[k]);
            if (p < 0) continue;
            kit__eng_select(0, E, p);
            CHECK(kit_track_grain_source(0) == 0, "%s plays SOFT CHORDS, factory sample 0 (%d)", names[k], kit_track_grain_source(0));
            for (j = 0; j < 3; j++) {
                int r, q;                   /* eight notes' energies summed: a grain reads a chance moment of a chord, so one
                                             * note may hold other notes of it than the next (D-516) */
                memset(sp[j], 0, sizeof sp[j]);
                for (r = 0; r < 8; r++) {
                    double one[48];
                    kit__eng_note_on(0, notes[j], 100);
                    render(200, 0, 0);
                    spectrum(600, one);
                    for (q = 0; q < 48; q++) sp[j][q] += one[q];
                    kit__eng_note_off(0, notes[j]);
                    render(1900, 0, 0);
                }
            }
            CHECK(shift(sp[0], sp[1]) == 2, "%s: D4 is C4 two semitones up (%d)", names[k], shift(sp[0], sp[1]));
            CHECK(shift(sp[0], sp[2]) == 12, "%s: C5 is C4 an octave up (%d)", names[k], shift(sp[0], sp[2]));
        }
    }
    p = find("CHOIR HYMN");
    if (p >= 0) {
        kit__eng_select(0, E, p);
        kit__eng_select(0, E, KIT__INIT_PRESET);
        CHECK(kit_track_grain_source(0) == 0, "INIT GRAIN keeps the track's sample (%d)", kit_track_grain_source(0));
    }
    CHECK(kit_track_grain_factory(0, 0) && kit_track_grain_source(0) == 0, "a factory sample chosen by its number");
    CHECK(!kit_track_grain_factory(0, 99), "no factory sample 99");

    {                                       /* the pages' pictures: grains while a note sounds, the outline */
        kit_grain_head_t h[24];
        uint8_t peaks[64];
        int n, nz = 0;
        p = find("PIANO CLOUDS");
        kit__eng_select(0, E, p);
        CHECK(kit_track_grain_heads(0, h, 24) == 0, "no grains before a note");
        kit__eng_note_on(0, 60, 100);
        render(150, 0, 0);
        n = kit_track_grain_heads(0, h, 24);
        CHECK(n >= 1, "a held note shows its grains (%d)", n);
        for (i = 0; i < n; i++) CHECK(h[i].pos <= 1000, "a grain reads inside the sample (%d)", h[i].pos);
        kit__eng_all_off(0);
        n = kit_track_grain_peaks(0, peaks, 64);
        CHECK(n == 2304, "the outline, and the sample's length: 23040 at 10 kHz is 2304 ms (%d)", n);
        for (i = 0; i < 64; i++) nz += peaks[i] > 8;
        CHECK(nz > 32, "SOFT CHORDS' outline is mostly sound (%d of 64 columns)", nz);
    }
    printf("%s: grain engine (%s)\n", fails ? "FAIL" : "ok", fails ? "see above" : "all checks");
    return fails != 0;
}
