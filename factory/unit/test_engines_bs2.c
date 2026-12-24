/* SPDX-License-Identifier: GPL-3.0-only */
/* ST-92: exercise BS2 through the same engine dispatch used by both apps. */
#include <assert.h>
#include <string.h>
#include "kit_internal.h"
#include "../../apps/companion/sb_data.h"
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t key) { (void)key; }
int kit__track_pitch(int t) { (void)t; return 0; }
int kit__track_bend_raw(int track) { (void)track; return 0; }
#include "kit_sine_here.h"
void kit_track_voice(int t, int mode, int ms, int slide)
{ (void)t; (void)mode; (void)ms; (void)slide; }

int main(void)
{
    const int engine = KIT_ENGINE_BS2 - 2;
    enum { UPSTREAM_PRESETS = 11, PRESETS = UPSTREAM_PRESETS + 8 };   /* Clean Punch, then Sub Bass and Bass Guitar (D-288), Moog Bass (D-326),
                                                                      * the trap kit's Trap 808 (D-328), Taurus Pedal, Duo Lead, Tribe S&H (D-344) */
    int32_t block[256];
    _Static_assert(KIT_ENGINE_BS2 == 10, "saved Bass Something 2 engine ID");
    assert(engine < kit__eng_count());
    assert(!strcmp(kit__eng_name(engine), "Bass Something 2"));
    assert(kit__eng_npresets(engine) == PRESETS);
    assert(!strcmp(kit__eng_preset_name(engine, UPSTREAM_PRESETS), "Clean Punch"));
    assert(!strcmp(kit__eng_preset_name(engine, UPSTREAM_PRESETS + 1), "Sub Bass"));
    assert(!strcmp(kit__eng_preset_name(engine, UPSTREAM_PRESETS + 2), "Bass Guitar"));
    assert(!strcmp(kit__eng_preset_name(engine, UPSTREAM_PRESETS + 3), "Moog Bass"));
    assert(!strcmp(kit__eng_preset_name(engine, UPSTREAM_PRESETS + 4), "Trap 808"));   /* D-328 (its kick is the TRAP drum kit's) */
    assert(!strcmp(kit__eng_preset_name(engine, UPSTREAM_PRESETS + 5), "Taurus Pedal"));   /* D-344 */
    assert(!strcmp(kit__eng_preset_name(engine, UPSTREAM_PRESETS + 6), "Duo Lead"));
    assert(!strcmp(kit__eng_preset_name(engine, UPSTREAM_PRESETS + 7), "Tribe S&H"));
    int upstream = 0, clean_punch = 0, trap = 0, amber = 0;
    for (int i = 0; i < SB_NALL; ++i) {
        const sb_entry_t *entry = &SB_ALL[i];
        if (strcmp(SB_ENGINE[entry->engine], kit__eng_name(engine))) continue;
        if (entry->group == SB_INIT) continue;
        if (!strcmp(entry->preset, "Clean Punch")) {
            /* The browser groups sounds by category. The saved engine ID is independent. Clean Punch, then Sub Bass
             * and Bass Guitar (D-288) end the Bass group */
            assert(!strcmp(SB_GROUP[entry->group], "Bass"));
            assert(i + 4 <= SB_NALL && !strcmp(SB_ALL[i + 1].preset, "Sub Bass") && !strcmp(SB_ALL[i + 2].preset, "Bass Guitar"));
            assert(!strcmp(SB_ALL[i + 3].preset, "Moog Bass"));   /* D-326 */
            assert(SB_ALL[i + 3].group == entry->group && !strcmp(SB_ALL[i + 4].preset, "Trap 808"));   /* D-328 */
            assert(SB_ALL[i + 4].group == entry->group && !strcmp(SB_ALL[i + 5].preset, "Taurus Pedal"));   /* D-344 */
            assert(SB_ALL[i + 5].group == entry->group && (i + 6 == SB_NALL || SB_ALL[i + 6].group != entry->group));
            ++clean_punch;
            i += 3;
            continue;
        }
        if (!strcmp(entry->preset, "Trap 808")) {
            /* D-328: Trap 808 follows Moog Bass at the end of the Bass group */
            assert(!strcmp(SB_GROUP[entry->group], "Bass") && !strcmp(SB_ALL[i - 1].preset, "Moog Bass"));
            ++trap;
            continue;
        }
        if (!strcmp(entry->preset, "Taurus Pedal")) { assert(!strcmp(SB_ALL[i - 1].preset, "Trap 808")); ++amber; continue; }
        if (!strcmp(entry->preset, "Duo Lead") || !strcmp(entry->preset, "Tribe S&H")) {   /* D-344: they end the Lead group */
            assert(!strcmp(SB_GROUP[entry->group], "Lead"));
            ++amber;
            continue;
        }
        assert(upstream < UPSTREAM_PRESETS);
        assert(!strcmp(entry->preset, kit__eng_preset_name(engine, upstream)));
        ++upstream;
    }
    assert(upstream == UPSTREAM_PRESETS && clean_punch == 1 && trap == 1 && amber == 3);
    for (int p = 0; p < PRESETS; ++p) {
        int peak = 0;
        kit__eng_select(0, engine, p);
        kit__eng_note_on(0, 57, 100);
        for (int i = 0; i < 256; ++i) {
            memset(block, 0, sizeof block);
            kit__eng_render_part(0, block, 256);
            for (int j = 0; j < 256; ++j) {
                int magnitude = block[j] < 0 ? -block[j] : block[j];
                if (magnitude > peak) peak = magnitude;
            }
        }
        assert(peak > 100 && peak < 60000);
        kit__eng_note_off(0, 57);
        for (int i = 0; i < 10000 && kit__eng_nactive(0); ++i) {
            memset(block, 0, sizeof block);
            kit__eng_render_part(0, block, 256);
        }
        assert(!kit__eng_nactive(0));
    }
    kit__eng_select(1, engine, 1);
    kit__eng_note_on(1, 45, 100);
    kit__eng_note_on(0, 57, 100);
    kit__eng_note_on(0, 69, 100);
    kit__eng_note_off(0, 57);
    assert(kit__eng_nactive(0) == 1 && kit__eng_has(0, 69));
    assert(kit__eng_steal(0) && !kit__eng_nactive(0));
    assert(kit__eng_has(1, 45));
}
