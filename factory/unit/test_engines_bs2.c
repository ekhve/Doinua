/* SPDX-License-Identifier: GPL-3.0-only */
/* ST-92: exercise BS2 through the same engine dispatch used by both apps. */
#include <assert.h>
#include <string.h>
#include "kit_internal.h"
#include "../../apps/companion/sb_data.h"
#include "../../tools/presets/bs2_own.h"   /* our sounds as written (D-402) */
#include "bs2/bs2_bank.h"                   /* the bank as imported from upstream */
#include "bs2/bs2_sounds.h"                 /* and every sound as the firmware keeps it */
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t key) { (void)key; }
int kit__track_pitch(int t) { (void)t; return 0; }
int kit__track_bend_raw(int track) { (void)track; return 0; }
#include "kit_sine_here.h"
void kit_track_voice(int t, int mode, int ms, int slide)
{ (void)t; (void)mode; (void)ms; (void)slide; }

static const uint8_t *decode(const uint8_t *b, patch_t *d)   /* one compact sound into a zeroed patch: past its end */
{
    memset(d, 0, sizeof *d);
    for (; *b != 0xFF; b += 2) { assert(b[0] < sizeof *d); ((uint8_t *)d)[b[0]] = b[1]; }
    return b + 1;
}

/* D-497: the owner's drops from the Sound Browser (2026-12-31); their slots stay (named "", no data: Init), songs' numbers stay */
static int dropped(const char *n)
{
    return !strcmp(n, "Bass Guitar Plus") || !strcmp(n, "808 E") || !strcmp(n, "S&H Computer");
}

static void sounds_decode(void)                 /* D-402: each compact sound is the patch it was, in order and named */
{
    const uint8_t *b = BS2_SOUNDS;
    int k = 0;
    patch_t d, v;
    char name[17];
    assert(BS2_PATCH_SIZE == sizeof(patch_t));
    for (; k < BS2_N; k++) {                    /* the bank's, as bs2.c imported them before */
        memset(&v, 0, sizeof v);
        assert(bsx_import(BS2_PATCHES[k], sizeof BS2_PATCHES[k], &v, name));
        b = decode(b, &d);
        if (dropped(BS2_NAMES[k])) { memset(&v, 0, sizeof v); assert(!memcmp(&d, &v, sizeof d) && !BS2_SOUND_NAMES[k][0]); continue; }
        assert(!memcmp(&d, &v, sizeof d) && !strcmp(BS2_SOUND_NAMES[k], BS2_NAMES[k]));
    }
#define CHECK(p, n) { b = decode(b, &d); if (dropped(n)) { memset(&v, 0, sizeof v); assert(!memcmp(&d, &v, sizeof d) && !BS2_SOUND_NAMES[k][0]); } \
                     else { assert(!memcmp(&d, &p, sizeof d)); assert(!strcmp(BS2_SOUND_NAMES[k], n)); } k++; }
    BS2_OWN_LIST(CHECK)
#undef CHECK
    assert(k == BS2_SOUNDS_N && b == BS2_SOUNDS + sizeof BS2_SOUNDS);
}

int main(void)
{
    sounds_decode();
    const int engine = KIT_ENGINE_BS2 - 2;
    enum { UPSTREAM_PRESETS = 11, KEEPS = 26, PRESETS = UPSTREAM_PRESETS + 8 + KEEPS };   /* Clean Punch, then Sub Bass and Bass Guitar (D-288), Moog Bass (D-326),
                                                                      * the trap kit's Trap 808 (D-328), the three made bigger (D-348),
                                                                      * then the owner's audition keeps (#383, D-402) and WHISTLE LEAD (D-506) */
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
    assert(!strcmp(kit__eng_preset_name(engine, UPSTREAM_PRESETS + 5), "Punch Plus"));   /* D-348: the three made bigger */
    assert(!strcmp(kit__eng_preset_name(engine, UPSTREAM_PRESETS + 6), "Sub Bass Plus"));
    assert(!kit__eng_preset_name(engine, UPSTREAM_PRESETS + 7)[0]);   /* Bass Guitar Plus's slot: gone (D-497) */
    assert(!kit__eng_preset_name(engine, 7)[0]);                       /* S&H Computer's */
    int upstream = 0, listed = 0, clean_punch = 0, trap = 0, keeps = 0;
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
            assert(SB_ALL[i + 4].group == entry->group);
            /* D-348: Punch Plus and Sub Bass Plus after Trap 808 (Bass Guitar Plus left the list, D-497) */
            assert(i + 7 <= SB_NALL && !strcmp(SB_ALL[i + 5].preset, "Punch Plus") && !strcmp(SB_ALL[i + 6].preset, "Sub Bass Plus"));
            assert(SB_ALL[i + 6].group == entry->group);
            ++clean_punch;
            i += 3;
            continue;
        }
        if (!strcmp(entry->preset, "Trap 808")) {
            /* D-328: Trap 808 follows Moog Bass at the end of the Bass group */
            assert(!strcmp(SB_GROUP[entry->group], "Bass") && !strcmp(SB_ALL[i - 1].preset, "Moog Bass"));
            ++trap;
            i += 2;                                  /* the Plus two (D-348), checked above */
            continue;
        }
        int own = -1;                             /* the audition's keeps (#383): any group, named as their presets */
        for (int k = UPSTREAM_PRESETS + 8; k < PRESETS; ++k) if (!strcmp(entry->preset, kit__eng_preset_name(engine, k))) own = k;
        if (own >= 0) { ++keeps; continue; }
        while (upstream < UPSTREAM_PRESETS && !kit__eng_preset_name(engine, upstream)[0]) ++upstream;   /* gone slots */
        assert(upstream < UPSTREAM_PRESETS);
        assert(!strcmp(entry->preset, kit__eng_preset_name(engine, upstream)));
        ++upstream; ++listed;
    }
    assert(listed == UPSTREAM_PRESETS - 1 && clean_punch == 1 && trap == 1 && keeps == KEEPS - 2);   /* D-497: the owner's
                                                    drops, S&H Computer of the upstream ones, TXISTU and 808 E of the keeps */
    for (int i = 0; i < SB_NALL; ++i)
        if (!strcmp(SB_ENGINE[SB_ALL[i].engine], kit__eng_name(engine))) assert(!dropped(SB_ALL[i].preset) && strcmp(SB_ALL[i].preset, "TXISTU"));   /* (not in the list: the games' alone) */
    assert(!strcmp(kit__eng_preset_name(engine, 19), "TXISTU") && !strcmp(kit__eng_preset_name(engine, 21), "ROUND BASS"));   /* D-507: Hiru Damatxo and Aldapeko Sagarra play them by number */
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
        for (int i = 0; i < 44100 * 10 / 256 && kit__eng_nactive(0); ++i) {   /* within 10 s (R-1025) */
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
