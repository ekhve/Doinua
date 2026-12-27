/* SPDX-License-Identifier: GPL-3.0-only */
/* ST-73: the selected bank and its note lifecycle through fm1kit's engine dispatch. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "kit_internal.h"
#include "../../apps/companion/sb_data.h"

uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t key) { (void)key; }
int kit__track_pitch(int track) { (void)track; return 0; }
int kit__track_bend_raw(int track) { (void)track; return 0; }
#include "kit_sine_here.h"
void kit_track_voice(int t, int mode, int ms, int slide)
{ (void)t; (void)mode; (void)ms; (void)slide; }

int main(void)
{
    const int engine = KIT_ENGINE_CF_VA - 2;
    const uint8_t sends[][4] = {
        {0, 0, 10, 10}, {0, 50, 20, 65}, {0, 60, 20, 70},
        {0, 55, 15, 70}, {0, 70, 30, 80}, {0, 65, 20, 75},
        {0, 55, 25, 75}, {0, 70, 15, 65}, {0, 25, 20, 40},
        {30, 50, 20, 30},                       /* VA BRASS STAB, ours (va_own.h, #383) */
    };
    _Static_assert(KIT_ENGINE_CF_VA == 12, "saved CoralFlower VA engine ID");
    assert(!strcmp(kit__eng_name(engine), "VA"));
    assert(kit__eng_npresets(engine) == sizeof sends / sizeof sends[0]);
    assert(kit__eng_preset_mono(engine, 0));
    unsigned displayed = 0;
    unsigned init_displayed = 0;
    for (unsigned i = 0; i < SB_NALL; ++i) {
        const sb_entry_t *entry = &SB_ALL[i];
        if (strcmp(SB_ENGINE[entry->engine], kit__eng_name(engine))) continue;
        if (entry->group == SB_INIT) {
            assert(!strcmp(entry->preset, kit__eng_preset_name(engine, KIT__INIT_PRESET)));
            ++init_displayed;
            continue;
        }
        assert(!strcmp(entry->preset, kit__eng_preset_name(engine, displayed)));
        ++displayed;
    }
    assert(displayed == sizeof sends / sizeof sends[0]);
    assert(init_displayed == 1);

    for (unsigned preset = 0; preset < displayed; ++preset) {
        assert(!!kit__eng_preset_mono(engine, preset) == (preset == 0));
        kit__eng_select(0, engine, preset);
        uint8_t actual_sends[4], bus[12];
        kit__eng_fx(0, actual_sends, bus);
        assert(!memcmp(sends[preset], actual_sends, sizeof actual_sends));
        assert(!kit__eng_nactive(0));
        kit__eng_note_on(0, 60, 100);
        int32_t peak = 0;
        for (unsigned i = 0; i < 384; ++i) {
            int32_t mix[256] = {0};
            kit__eng_render_part(0, mix, 256);
            for (unsigned frame = 0; frame < 256; ++frame) {
                int32_t value = mix[frame] < 0 ? -mix[frame] : mix[frame];
                if (value > peak) peak = value;
            }
        }
        assert(peak > 100 && peak < 60000);
        kit__eng_note_off(0, 60);
        assert(kit__eng_nreleasing(0) == 1);
        for (unsigned i = 0; i < 3500 && kit__eng_nactive(0); ++i) {
            int32_t mix[256] = {0};
            kit__eng_render_part(0, mix, 256);
        }
        assert(!kit__eng_nactive(0));
    }

    kit__eng_select(0, engine, KIT__INIT_PRESET);
    uint8_t init_sends[4], bus[12];
    kit__eng_fx(0, init_sends, bus);
    assert(!memcmp(init_sends, (uint8_t[4]){0}, sizeof init_sends));
    kit__eng_note_on(0, 60, 100);
    kit__eng_note_on(0, 67, 100);
    int32_t init_mix[256] = {0};
    kit__eng_render_part(0, init_mix, 256);
    assert(kit__eng_has(0, 60) && kit__eng_has(0, 67));
    int audible = 0;
    for (unsigned i = 0; i < 256; ++i) audible |= init_mix[i] != 0;
    assert(audible);
    kit__eng_select(0, engine, KIT__INIT_PRESET);
    assert(!kit__eng_nactive(0));
    kit_sound_filter_t filter, readback;
    assert(kit_track_filter_of(0, &filter));
    assert(filter.cutoff == 127 && filter.resonance == 0 && filter.amount == 64);
    filter.cutoff = 3;
    filter.resonance = 25;
    filter.amount = 0;
    filter.keytrack = 127;
    assert(kit_track_filter(0, &filter));
    assert(kit_track_filter_of(0, &readback) && !memcmp(&filter, &readback, sizeof filter));
    assert(kit_track_spectrum_position(0, 100) > kit_track_spectrum_position(0, 0));
    kit__eng_note_on(0, 60, 100);
    uint32_t closed_peak = 0, open_peak = 0;
    for (unsigned i = 0; i < 16; ++i) {
        int32_t mix[256] = {0};
        kit__eng_render_part(0, mix, 256);
        for (unsigned j = 0; j < 256; ++j) {
            uint32_t sample = mix[j] < 0 ? -mix[j] : mix[j];
            if (sample > closed_peak) closed_peak = sample;
        }
    }
    filter.cutoff = 127;
    assert(kit_track_filter(0, &filter));
    for (unsigned i = 0; i < 16; ++i) {
        int32_t mix[256] = {0};
        kit__eng_render_part(0, mix, 256);
        for (unsigned j = 0; j < 256; ++j) {
            uint32_t sample = mix[j] < 0 ? -mix[j] : mix[j];
            if (sample > open_peak) open_peak = sample;
        }
    }
    assert(open_peak > 2 * closed_peak && open_peak > 100);
    uint8_t bands[KIT_SPECTRUM_BANDS];
    kit_track_spectrum(0);
    for (unsigned i = 0; i < 4; ++i) {
        int32_t mix[256] = {0};
        kit__eng_render_part(0, mix, 256);
    }
    assert(kit_track_spectrum_read(bands));
    unsigned energy = 0;
    for (unsigned i = 0; i < KIT_SPECTRUM_BANDS; ++i) energy += bands[i];
    assert(energy > 0);
    kit_track_spectrum(-1);
    kit__eng_select(0, engine, KIT__INIT_PRESET);
    assert(kit_track_filter_of(0, &readback) && readback.cutoff == 127 && readback.amount == 64);
    uint8_t amp[4], contour[4];
    assert(kit_track_envelope_of(0, KIT_ENV_AMP, amp) && amp[KIT_ENV_SUSTAIN] == 127);
    assert(kit_track_envelope_of(0, KIT_ENV_FILTER, contour) && contour[KIT_ENV_SUSTAIN] == 0);
    for (int control = 0; control <= KIT_ENV_RELEASE; ++control) {
        assert(kit_track_envelope(0, KIT_ENV_FILTER, control, 33 + control));
        assert(kit_track_envelope(0, KIT_ENV_AMP, control, 63 + control));
    }
    assert(kit_track_envelope_of(0, KIT_ENV_AMP, amp));
    assert(kit_track_envelope_of(0, KIT_ENV_FILTER, contour));
    for (int control = 0; control <= KIT_ENV_RELEASE; ++control) {
        assert(amp[control] == 63 + control);
        assert(contour[control] == 33 + control);
    }
    assert(kit_track_envelope_stage_ms(0, KIT_ENV_ATTACK, 127) > kit_track_envelope_stage_ms(0, KIT_ENV_ATTACK, 0));
    kit__eng_select(0, engine, KIT__INIT_PRESET);
    assert(kit_track_envelope_of(0, KIT_ENV_AMP, amp) && amp[KIT_ENV_SUSTAIN] == 127);

    kit__eng_select(0, engine, 1);
    kit__eng_select(1, engine, 2);
    kit__eng_note_on(0, 60, 100);
    kit__eng_note_on(0, 67, 100);
    kit__eng_note_on(1, 48, 90);
    assert(kit__eng_nactive(0) == 2 && kit__eng_nactive(1) == 1);
    assert(kit__eng_steal(0));
    assert(kit__eng_has(0, 67) && kit__eng_has(1, 48));
    puts("PASS: CoralFlower VA bank, factory effects, independent tracks and release");
}
