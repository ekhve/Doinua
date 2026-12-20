/* SPDX-License-Identifier: GPL-3.0-only */
/* Companion preset persistence through the production Store and a NOR model. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "kit_internal.h"
#include "../../apps/companion/settingsrecord.c"

enum { SECTOR_BYTES = 4096, SETTINGS_BYTES = 505, SETTINGS_VERSION = 6 };
static uint8_t flash[KIT_STORE_SECTORS][SECTOR_BYTES];
static uint32_t now;
static int playing;

uint32_t kit_ms(void) { return now; }
int kit__core_busy(void) { return 0; }
int kit__synth_active(void) { return 0; }
int kit_playing(void) { return 0; }
int kit_seq_playing(void) { return playing; }

int kit__flash_read(int s, int off, uint8_t *out, int n)
{
    memcpy(out, flash[s] + off, n);
    return 0;
}

int kit__flash_erase(int s)
{
    memset(flash[s], 255, SECTOR_BYTES);
    return 0;
}

int kit__flash_write(int s, int off, const uint8_t *in, int n)
{
    int i;
    for (i = 0; i < n; ++i) flash[s][off + i] &= in[i];
    return 0;
}

static void reboot(void)                /* the app's RAM forgets; the flash stays */
{
    memset(companion_sounds_buf, 0, sizeof companion_sounds_buf);
    companion_sounds_at = companion_sounds_size = 0;
    companion_sounds_moving = 0;
}

static void run_store(void)             /* the main loop until nothing waits (the store's gaps pass) */
{
    int i;
    for (i = 0; i < 8 && (kit_store_pending() || kit_sounds_pending()); ++i) {
        now += KIT_STORE_GAP_MS;
        kit__store_poll(now);
        companion_preset_poll(SETTINGS_BYTES, SETTINGS_VERSION);
    }
}

int main(void)
{
    uint8_t settings[SETTINGS_BYTES] = {SETTINGS_VERSION}, restarted[SETTINGS_BYTES] = {0};
    static uint8_t raw[KIT_STORE_MAX];
    const preset_record_t item = {1, 8, 1, 9, 2, {'T','I','N','E',' ','S','O','L','O'}, {40,10}};
    const preset_record_t item2 = {2, 3, 0, 4, 3, {'K','I','C','K'}, {1,2,3}};
    preset_record_t recalled;
    int n;
    memset(flash, 255, sizeof flash);
    assert(companion_settings_load(settings, sizeof settings, SETTINGS_VERSION) == 0);
    settings[4] = 29;
    companion_settings_save(settings, sizeof settings);
    assert(companion_preset_save(settings, sizeof settings, &item, 0) == COMPANION_PRESET_PENDING);
    playing = 1;
    now = KIT_STORE_SETTLE_MS;
    kit__store_poll(now);
    kit__store_poll(++now);
    assert(kit_sounds_pending() && kit_store_pending());
    assert(kit_sounds_load(raw, sizeof raw) == 0);
    playing = 0;
    kit__store_poll(++now);                                 /* the settings */
    kit__store_poll(++now);                                 /* the sounds, the pass after */
    companion_preset_poll(sizeof settings, SETTINGS_VERSION);
    assert(!kit_sounds_pending() && companion_preset_status == COMPANION_PRESET_SAVED);

    reboot();
    assert(companion_settings_load(restarted, sizeof restarted, SETTINGS_VERSION) == SETTINGS_BYTES);
    assert(restarted[4] == 29);
    assert(companion_preset_find(sizeof restarted, item.slot, &recalled) == PRESET_VALID);
    assert(companion_preset_matches(&item, &recalled));
    assert(kit_store_load(raw, sizeof raw) == SETTINGS_BYTES);     /* the sounds are not in the settings */
    puts("PASS: Companion Store defers during playback and reloads the committed preset and settings.");

    /* D-261: an older firmware's record, the sounds as the settings' tail, moves over once */
    memset(flash, 255, sizeof flash);
    reboot();
    memset(raw, 0, sizeof raw);
    raw[0] = SETTINGS_VERSION; raw[4] = 17;
    n = preset_catalog_write(raw, sizeof raw, SETTINGS_BYTES, &item, 1);
    assert(n > SETTINGS_BYTES);
    n = preset_catalog_edit(raw, (unsigned)n, sizeof raw, SETTINGS_BYTES, &item2, 0);
    assert(n > SETTINGS_BYTES);
    assert(kit__store_write(raw, n) == 0);
    assert(companion_settings_load(restarted, sizeof restarted, SETTINGS_VERSION) == SETTINGS_BYTES);
    assert(restarted[4] == 17 && companion_sounds_moving && kit_sounds_pending());
    assert(companion_preset_find(sizeof restarted, item2.slot, &recalled) == PRESET_VALID);   /* usable at once */
    {
        preset_record_t other = item2;
        other.slot = 9;
        assert(companion_preset_save(restarted, sizeof restarted, &other, 0) == COMPANION_PRESET_BUSY);   /* not mid-move */
    }
    restarted[4] = 18;                                      /* a settings save mid-move keeps the tail */
    assert(companion_settings_save(restarted, sizeof restarted) == 0);
    now += KIT_STORE_GAP_MS;
    kit__store_poll(now);                                   /* (the settings: one erase a pass) */
    assert(kit_sounds_pending());
    assert(kit_store_load(raw, sizeof raw) == n && raw[4] == 18);
    /* a power cut before the sounds are written: the next start moves them again, nothing lost */
    reboot();
    assert(companion_settings_load(restarted, sizeof restarted, SETTINGS_VERSION) == SETTINGS_BYTES);
    assert(companion_sounds_moving && companion_preset_find(sizeof restarted, item.slot, &recalled) == PRESET_VALID);
    run_store();
    assert(!companion_sounds_moving);
    assert(kit_store_load(raw, sizeof raw) == SETTINGS_BYTES && raw[4] == 18);  /* the tail is gone, settings kept */
    reboot();
    assert(companion_settings_load(restarted, sizeof restarted, SETTINGS_VERSION) == SETTINGS_BYTES);
    assert(!companion_sounds_moving && restarted[4] == 18);
    assert(companion_preset_find(sizeof restarted, item.slot, &recalled) == PRESET_VALID && companion_preset_matches(&item, &recalled));
    assert(companion_preset_find(sizeof restarted, item2.slot, &recalled) == PRESET_VALID && companion_preset_matches(&item2, &recalled));

    /* a power cut after the sounds are written but before the tail went: the record wins, the tail goes */
    memset(flash, 255, sizeof flash);
    reboot();
    n = preset_catalog_write(raw, sizeof raw, SETTINGS_BYTES, &item, 1);
    assert(kit__store_write(raw, n) == 0);
    assert(kit__sounds_write(raw + SETTINGS_BYTES, n - SETTINGS_BYTES) == 0);
    assert(companion_settings_load(restarted, sizeof restarted, SETTINGS_VERSION) == SETTINGS_BYTES);
    assert(!companion_sounds_moving && kit_store_pending());
    run_store();
    assert(kit_store_load(raw, sizeof raw) == SETTINGS_BYTES);
    assert(companion_preset_find(sizeof restarted, item.slot, &recalled) == PRESET_VALID);

    /* #166: the tail of an older, shorter record moves while the app's own record has grown (six tracks): the move
     * keeps the record it was read at and the sounds as they were (the poll gets the larger size) */
    memset(flash, 255, sizeof flash);
    reboot();
    memset(raw, 0, sizeof raw);
    raw[0] = SETTINGS_VERSION; raw[4] = 21;
    n = preset_catalog_write(raw, sizeof raw, SETTINGS_BYTES, &item, 1);
    n = preset_catalog_edit(raw, (unsigned)n, sizeof raw, SETTINGS_BYTES, &item2, 0);
    assert(kit__store_write(raw, n) == 0);
    assert(companion_settings_load(restarted, sizeof restarted, SETTINGS_VERSION) == SETTINGS_BYTES);
    assert(companion_sounds_moving);
    {
        int i;
        for (i = 0; i < 8 && (kit_store_pending() || kit_sounds_pending() || companion_sounds_moving); ++i) {
            now += KIT_STORE_GAP_MS;
            kit__store_poll(now);
            companion_preset_poll(SETTINGS_BYTES + 4, SETTINGS_VERSION + 1);
        }
    }
    assert(!companion_sounds_moving);
    assert(kit_store_load(raw, sizeof raw) == SETTINGS_BYTES && raw[4] == 21);  /* the old record, its tail gone */
    assert(companion_preset_find(sizeof restarted, item.slot, &recalled) == PRESET_VALID && companion_preset_matches(&item, &recalled));
    assert(companion_preset_find(sizeof restarted, item2.slot, &recalled) == PRESET_VALID && companion_preset_matches(&item2, &recalled));
    reboot();
    assert(companion_settings_load(restarted, sizeof restarted, SETTINGS_VERSION) == SETTINGS_BYTES);
    assert(companion_preset_find(sizeof restarted, item.slot, &recalled) == PRESET_VALID && companion_preset_matches(&item, &recalled));
    assert(companion_preset_find(sizeof restarted, item2.slot, &recalled) == PRESET_VALID && companion_preset_matches(&item2, &recalled));

    /* room: far more than the settings' tail held (about 9 fully edited sounds) */
    memset(flash, 255, sizeof flash);
    reboot();
    assert(companion_settings_load(restarted, sizeof restarted, SETTINGS_VERSION) == 0);
    {
        preset_record_t big = {0, 1, 0, PRESET_NAME_MAX, PRESET_DATA_MAX, {0}, {0}};
        int k, saved = 0, r;
        for (k = 0; k < PRESET_NAME_MAX; ++k) big.name[k] = 'A' + k;
        for (k = 1; k <= 60; ++k) {
            big.slot = (uint8_t)k;
            r = companion_preset_save(restarted, sizeof restarted, &big, 0);
            if (r != COMPANION_PRESET_PENDING) { assert(r == PRESET_EDIT_FULL); break; }
            run_store();
            assert(companion_preset_status == COMPANION_PRESET_SAVED);
            saved++;
        }
        printf("PASS: USER sounds move to their own record once (power cuts on the way lose nothing); %d fully edited sounds fit\n", saved);
        assert(saved >= 30);
    }
    return 0;
}
