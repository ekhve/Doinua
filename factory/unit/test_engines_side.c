/* SPDX-License-Identifier: GPL-3.0-only */
/* D-408: a stereo engine's L-R (OberVave's SPREAD) through the sound's motion (render_edited_part): vibrato only moves
 * the pitch, so the chord stays wide; a cutoff motion filters the mix here, which the side would pass by, so mono. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "kit_internal.h"

uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t key) { (void)key; }
int kit__track_pitch(int track) { (void)track; return 0; }
int kit__track_bend_raw(int track) { (void)track; return 0; }
#include "kit_sine_here.h"
void kit_track_voice(int t, int mode, int ms, int slide)
{ (void)t; (void)mode; (void)ms; (void)slide; }

static int64_t energy(const int32_t *x, int from, int to)
{
    int64_t e = 0;
    for (int i = from; i < to; i++) e += (int64_t)x[i] * x[i];
    return e;
}

int main(void)
{
    const int engine = KIT_ENGINE_OBERVAVE - 2;
    int preset = -1;
    for (int p = 0; p < kit__eng_npresets(engine); p++)
        if (!strcmp(kit__eng_preset_name(engine, p), "NEON PAD")) preset = p;
    assert(preset >= 0);
    for (int c = 0; c < 3; c++) {                  /* plain, vibrato, cutoff motion */
        kit_sound_mod_t mod = {c == 2 ? -60 : 0, 0, 0, 0, 0, 0, c == 1 ? 100 : 0};
        int64_t mid = 0, sd = 0;
        kit__eng_select(0, engine, preset);
        kit_track_mod_shape(0, &mod);
        kit__eng_note_on(0, 60, 100);
        kit__eng_note_on(0, 64, 100);
        kit__eng_note_on(0, 67, 100);
        for (int b = 0; b < 200; b++) {
            int32_t mix[KIT_BLOCK] = {0}, side[KIT_BLOCK] = {0};
            kit__side_dst[0] = side;
            kit__side_got[0] = 0;
            kit__eng_render_part(0, mix, KIT_BLOCK);
            kit__side_dst[0] = 0;
            if (b >= 100 && kit__side_got[0]) sd += energy(side, 0, KIT_BLOCK);
            if (b >= 100) mid += energy(mix, 0, KIT_BLOCK);
        }
        printf("side, case %d: mid %lld, side %lld\n", c, (long long)mid, (long long)sd);
        assert(mid > 0);
        if (c < 2) assert(sd * 50 > mid);          /* wide: the side over 2 % of the mid's energy */
        else assert(sd == 0);                      /* mono */
    }
    {                                              /* D-414: CoralFlower's HAZE (its SPREAD) wide too */
        const int cf = KIT_ENGINE_CF_VA - 2;
        int64_t mid = 0, sd = 0;
        int haze = -1;
        for (int p = 0; p < kit__eng_npresets(cf); p++)
            if (!strcmp(kit__eng_preset_name(cf, p), "HAZE")) haze = p;
        assert(haze >= 0);
        kit__eng_select(0, cf, haze);
        kit__eng_note_on(0, 60, 100);
        kit__eng_note_on(0, 64, 100);
        kit__eng_note_on(0, 67, 100);
        for (int b = 0; b < 300; b++) {
            int32_t mix[KIT_BLOCK] = {0}, side[KIT_BLOCK] = {0};
            kit__side_dst[0] = side;
            kit__side_got[0] = 0;
            kit__eng_render_part(0, mix, KIT_BLOCK);
            kit__side_dst[0] = 0;
            if (b >= 100) { mid += energy(mix, 0, KIT_BLOCK); if (kit__side_got[0]) sd += energy(side, 0, KIT_BLOCK); }
        }
        printf("side, HAZE: mid %lld, side %lld\n", (long long)mid, (long long)sd);
        assert(mid > 0 && sd * 50 > mid);
    }
    printf("PASS: engines side (D-408, D-414)\n");
    return 0;
}
