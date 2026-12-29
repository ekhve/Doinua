/* SPDX-License-Identifier: GPL-3.0-only */
/* For compare_juno.py. Exercise the real mixer on one thread, including
 * both voice partitions and the fallback if the worker refuses a job. */
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "juno.c"

static int split, capture, pitch;
static int32_t spectrum[256];
int32_t *volatile kit__side_dst[KIT_NTRACKS];
volatile uint8_t kit__side_got[KIT_NTRACKS];
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t key) {}
void kit_track_voice(int t, int mode, int ms, int slide) {}
int kit__track_pitch(int t) { return pitch; }
int kit__eng_edit_pitch(int t) { return 0; }
int kit__track_bend_raw(int t) { return pitch * 128; }
int kit__spectrum_wants(int t) { return capture; }
void kit__spectrum_capture(const int32_t *out, int count)
{
    if (out) memcpy(spectrum, out, count * sizeof(*out));
}
int kit__core2_on(void) { return split != 0; }
int kit__core2_run(kit_job_fn fn, uint32_t arg)
{
    if (split != 1) return 0;
    fn(arg);
    return 1;
}
int kit__core2_wait(void) { return 0; }

static void custom(int k)
{
    kit_sound_filter_t f = {(k & 1) ? 127 : 37, (k & 2) ? 127 : 0,
                            (k & 4) ? 127 : 0, (k & 8) ? 127 : 0};
    assert(kit__juno_filter(0, &f));
    assert(kit_track_juno_mode(0, k % KIT_JUNO_NMODES));
    assert(kit_track_juno_glide(0, k & 1 ? 80 : 0));
    assert(kit__juno_envelope(0, KIT_ENV_ATTACK, k & 2 ? 55 : 0));
    assert(kit__juno_envelope(0, KIT_ENV_RELEASE, k & 4 ? 127 : 0));
    assert(kit_track_juno_param(0, KIT_JUNO_PULSE, !!(k & 1)));
    assert(kit_track_juno_param(0, KIT_JUNO_SAW, !(k & 1) || (k & 2)));
    assert(kit_track_juno_param(0, KIT_JUNO_PWM_MANUAL, !!(k & 4)));
    assert(kit_track_juno_param(0, KIT_JUNO_PWM, k & 8 ? 127 : 0));
    assert(kit_track_juno_param(0, KIT_JUNO_SUB_ON, !!(k & 2)));
    assert(kit_track_juno_param(0, KIT_JUNO_SUB, 127));
    assert(kit_track_juno_param(0, KIT_JUNO_NOISE, k & 16 ? 127 : 0));
    assert(kit_track_juno_param(0, KIT_JUNO_HPF, (k >> 1) & 3));
    assert(kit_track_juno_param(0, KIT_JUNO_CHORUS_I, !!(k & 8)));
    assert(kit_track_juno_param(0, KIT_JUNO_CHORUS_II, !!(k & 16)));
}

int main(void)
{
    const int notes[] = {36, 48, 60, 72, 84};
    int presets = kit__juno_npresets();
    for (int p = 0; p < presets + 33; p++) {
        /* Follow the last edit (maximum release) for over ten seconds after note-off. */
        int blocks = p == presets + 32 ? 14500 : 1400;
        assert(kit__juno_select(0, p < presets ? p : KIT__INIT_PRESET));
        if (p > presets) custom(p - presets - 1);
        for (int b = 0; b < blocks; b++) {
            int32_t mix[256] = {0}, side[256] = {0};
            int n = b % 101 ? KIT_BLOCK : 256;
            memset(spectrum, 0, sizeof spectrum);
            capture = b % 4 != 1;
            split = b % 3;
            pitch = b >= 160 && b < 250 ? -24 : 0;
            kit__side_dst[0] = b % 5 ? side : NULL;
            if (b < 5) kit__juno_note_on(0, notes[b], 1 + b * 31);
            if (p > presets && b == 90) {
                /* Invalidate the filter cache while the five keys are down. */
                kit_sound_filter_t f = {91, 120, 110, 63};
                assert(kit__juno_filter(0, &f));
            }
            if (b == 130) kit__juno_note_on(0, 60, 127);
            if (b == 260) kit__juno_note_glide(0, 67, 82, 60 * 16);
            if (b == 380) kit__juno_note_off(0, 67);
            if (b == 500) kit__juno_all_off(0);
            kit__juno_render(0, mix, n);
            fwrite(mix, sizeof(*mix), n, stdout);
            fwrite(side, sizeof(*side), n, stdout);
            fwrite(spectrum, sizeof(*spectrum), n, stdout);
        }
    }
    fprintf(stderr, "%d factory patches, Init and 32 edits\n", presets);
    return fflush(stdout) != 0;
}
