/* SPDX-License-Identifier: GPL-3.0-only */
/* Companion integration probe. Run with factory/sound_edit_audit.py. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "apps/companion/app.c"

void kit__synth_init(void);
void kit__synth_render_st(int16_t *out, int count);
static const char *names[] = {"NATIVE 1", "NATIVE 2", "OSC", "FILTER", "F.ENV", "A.ENV", "VOICE", "LFO", "MOD", "OSC MIX", "OSC 1", "OSC 2"};

int main(void)
{
    kit__synth_init();
    mode = MODE_PRODUCER;
    track = KIT_TRACK_MELODY;
    unsigned total = 0, init_engines = 0;
    sb_init();
    for (int i = 0; i < SB_NALL; ++i) {
        if (SB_ALL[i].group != SB_INIT) continue;
        int engine, preset;
        assert(sb_snd[i] >= 0);
        sound_of(sb_snd[i], &engine, &preset);
        assert(!(init_engines & (1u << engine)));
        assert(preset == kit_init_preset(engine));
        init_engines |= 1u << engine;
    }
    for (int engine = 0; engine < kit_engine_count(); ++engine) {
        if (engine == KIT_ENGINE_DRUMS) continue;
        int count = kit_preset_count(engine), init = kit_init_preset(engine);
        assert(init >= count && (init_engines & (1u << engine)));
        unsigned engine_pages = 0;
        for (int item = 0; item <= count; ++item) {
            int preset = item == count ? init : item;
            kit_track_sound_local(track, engine, preset);
            sound_mod_reset(track);
            unsigned pages = sed_pages();
            if (!engine_pages) engine_pages = pages;
            assert(pages == engine_pages && (pages & (1u << SED_VOICE)));
            assert(kit_track_engine(track) == engine && kit_track_preset(track) == preset);
            assert(kit_preset_name(engine, preset)[0] != '?');
            if (item == count) {
                int16_t block[64];
                int peak = 0;
                kit_track_note_on(track, 60, 100);
                for (int i = 0; i < 1100; ++i) {
                    kit__synth_render_st(block, 32);
                    for (int j = 0; j < 64; ++j) {
                        int sample = block[j] < 0 ? -block[j] : block[j];
                        if (sample > peak) peak = sample;
                    }
                }
                if (peak < 100) {
                    fprintf(stderr, "%s silent at C4 (peak %d)\n", kit_preset_name(engine, preset), peak);
                    return 1;
                }
                kit_track_notes_off(track);
            }
            int first = sed_step(pages, -1, 0), current = first;
            do {
                preset_record_t before = {0}, after = {0}, recalled = {0};
                if (!preset_patch_capture(track, &before)) {
                    fprintf(stderr, "Cannot capture %s / %s (page %d)\n", kit_engine_name(engine),
                            kit_preset_name(engine, preset), current);
                    return 1;
                }
                sed_page = current;
                sound_edit_draw();
                /* On VOICE exercise Glide itself. Other knobs must not mask a missing glide. */
                int first_knob = current == SED_VOICE ? 1 : 0;
                int knob_end = current == SED_VOICE ? 2 : 4;
                for (int knob = first_knob; knob < knob_end; ++knob) {
                    const kit_event_t event = {.type = KIT_EV_ENC, .id = KIT_ENC_KNOB1 + knob, .delta = 1};
                    assert(sound_edit_event(&event));
                }
                assert(preset_patch_capture(track, &after));
                if (current == SED_VOICE && before.data_len == after.data_len &&
                    !memcmp(before.data, after.data, after.data_len)) {
                    const kit_event_t down = {.type = KIT_EV_ENC, .id = KIT_ENC_KNOB2, .delta = -1};
                    assert(sound_edit_event(&down));
                    assert(preset_patch_capture(track, &after));
                }
                assert(before.data_len != after.data_len || memcmp(before.data, after.data, after.data_len));
                assert(preset_patch_recall(track, &after));
                assert(preset_patch_capture(track, &recalled));
                assert(recalled.data_len == after.data_len && !memcmp(recalled.data, after.data, after.data_len));
                current = sed_step(pages, current, 1);
            } while (current != first);
            ++total;
        }
        printf("%s\t%d factory + INIT", kit_engine_name(engine), count);
        for (int page = 0; page < SED_NPAGES; ++page)
            if (engine_pages & (1u << page)) {
                const char *name = page <= SED_NATIVE2 ? kit_native_page(engine, page) : names[page];
                printf("\t%s", name);
            }
        puts("");
    }
    printf("PASS: %u pitched sounds\n", total);
}
