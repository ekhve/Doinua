/* SPDX-License-Identifier: GPL-3.0-only */
/* Companion's settings (the store) and USER sounds (their own record, D-261). */
#include "presetcatalog.c"

enum {
    COMPANION_PRESET_IDLE, COMPANION_PRESET_PENDING, COMPANION_PRESET_SAVED,
    COMPANION_PRESET_WRITE_FAILED = -4, COMPANION_PRESET_BUSY = -5
};
/* The USER sounds: their own record (D-261, Decision #186 C). Older firmwares kept them as the settings record's tail;
 * they move over once. One buffer, in the pool: [the settings | the sounds] while they move (the old record as it
 * was, so a settings save keeps the tail until the sounds record is written: a power cut on the way loses nothing),
 * then the sounds alone from its start. The settings themselves are the app's (`set`), saved straight to the store. */
static uint8_t companion_sounds_buf[KIT_SOUNDS_MAX] KIT_BIG;
static unsigned companion_sounds_at, companion_sounds_size;
#define companion_sounds (companion_sounds_buf + companion_sounds_at)
#define companion_sounds_room (KIT_SOUNDS_MAX - companion_sounds_at)
static int companion_sounds_moving;
static int companion_preset_status;

static int companion_settings_load(void *settings, unsigned size, unsigned version)
{
    uint8_t *prefix = settings;
    preset_reader_t reader;
    int read = kit_store_load(companion_sounds_buf, KIT_STORE_MAX);
    unsigned n = read > 0 ? (unsigned)read : 0;
    unsigned i, copied = n < size ? n : size;
    /* Only the current prefix can carry a tail; older versions use the app's migration and had none. */
    int tail = n > size && companion_sounds_buf[0] == version;

    companion_preset_status = COMPANION_PRESET_IDLE;
    for (i = 0; i < copied; ++i) prefix[i] = companion_sounds_buf[i];
    companion_sounds_moving = 0;
    companion_sounds_at = companion_sounds_size = 0;
    read = kit_sounds_load(companion_sounds_buf, KIT_SOUNDS_MAX);   /* (none: the buffer is left as it is) */
    if (read > 0) {
        companion_sounds_size = (unsigned)read;
        if (tail) kit_store_save(settings, (int)size);    /* moved earlier: the old tail goes */
    } else if (tail && preset_catalog_open(&reader, companion_sounds_buf, n, size) == PRESET_VALID) {
        companion_sounds_moving = 1;                        /* the move: the tail, as it is, is the new record */
        companion_sounds_at = size;
        companion_sounds_size = n - size;
        kit_sounds_save(companion_sounds, (int)companion_sounds_size);
    }
    return (int)copied;
}

static void companion_preset_poll(unsigned size, unsigned version)
{
    unsigned i;
    if (companion_sounds_moving && !kit_sounds_pending() && kit_sounds_status() == 0) {
        unsigned at = companion_sounds_at;          /* the record the tail followed (an older, shorter one: #166) */
        kit_store_save(companion_sounds_buf, (int)at);      /* the sounds are in their own record: drop the tail */
        for (i = 0; i < companion_sounds_size; ++i) companion_sounds_buf[i] = companion_sounds_buf[at + i];
        companion_sounds_at = 0;
        companion_sounds_moving = 0;
    }
    (void)size; (void)version;
    if (companion_preset_status != COMPANION_PRESET_PENDING || kit_sounds_pending()) return;
    if (kit_sounds_status() == 0) {
        companion_preset_status = COMPANION_PRESET_SAVED;
    } else {
        /* Back to what is stored: the failed edit is not kept in RAM. */
        int read = kit_sounds_load(companion_sounds_buf, KIT_SOUNDS_MAX);
        companion_sounds_size = read > 0 ? (unsigned)read : 0;
        companion_preset_status = COMPANION_PRESET_WRITE_FAILED;
    }
}

static int companion_settings_save(const void *settings, unsigned size)
{
    const uint8_t *prefix = settings;
    unsigned i;
    if (!size || size > KIT_STORE_MAX) return KIT_STORE_ERR_SIZE;
    companion_preset_poll(size, prefix[0]);
    if (!companion_sounds_moving) return kit_store_save(settings, (int)size);
    for (i = 0; i < size; ++i) companion_sounds_buf[i] = prefix[i];   /* still moving: the tail stays */
    return kit_store_save(companion_sounds_buf, (int)(size + companion_sounds_size));
}

/* Compare the encoded parts only. Bytes beyond the name and payload are workspace. */
static inline int companion_preset_matches(const preset_record_t *a, const preset_record_t *b)
{
    unsigned i;
    if (a->slot != b->slot || a->engine != b->engine || a->base != b->base ||
        a->name_len != b->name_len || a->data_len != b->data_len) return 0;
    for (i = 0; i < a->name_len; ++i) if (a->name[i] != b->name[i]) return 0;
    for (i = 0; i < a->data_len; ++i) if (a->data[i] != b->data[i]) return 0;
    return 1;
}

static inline int companion_preset_find(unsigned size, unsigned slot, preset_record_t *item)
{
    preset_reader_t reader;
    int state = preset_catalog_open(&reader, companion_sounds, companion_sounds_size, 0);
    (void)size;
    if (state != PRESET_VALID) return state;
    while (preset_catalog_next(&reader, item) == PRESET_VALID)
        if (item->slot == slot) return PRESET_VALID;
    return PRESET_ABSENT;
}

/* Scan once and select the first unused nonzero slot. Slot identity is
 * independent of browser order and does not change on overwrite. */
static inline int companion_preset_next_slot(unsigned size)
{
    uint8_t used[32] = {0};
    preset_reader_t reader;
    preset_record_t item;
    unsigned slot;
    int state = preset_catalog_open(&reader, companion_sounds, companion_sounds_size, 0);
    (void)size;
    if (state == PRESET_ABSENT) return 1;
    if (state != PRESET_VALID) return PRESET_EDIT_INVALID;
    while (preset_catalog_next(&reader, &item) == PRESET_VALID)
        used[item.slot >> 3] |= 1u << (item.slot & 7);
    for (slot = 1; slot <= 255; ++slot)
        if (!(used[slot >> 3] & (1u << (slot & 7)))) return (int)slot;
    return PRESET_EDIT_FULL;
}

static inline int companion_preset_save(const void *settings, unsigned size,
                                        const preset_record_t *item, int overwrite)
{
    const uint8_t *prefix = settings;
    preset_record_t current;
    int bytes;
    if (!size || size > KIT_STORE_MAX) return PRESET_EDIT_INVALID;
    companion_preset_poll(size, prefix[0]);
    if (companion_preset_status == COMPANION_PRESET_PENDING) return COMPANION_PRESET_BUSY;
    if (overwrite && companion_preset_find(size, item->slot, &current) == PRESET_VALID &&
        companion_preset_matches(&current, item))
        return companion_preset_status = COMPANION_PRESET_SAVED;

    if (companion_sounds_moving)                            /* the move has not been written (yet) */
        return kit_sounds_pending() ? COMPANION_PRESET_BUSY : (companion_preset_status = COMPANION_PRESET_WRITE_FAILED);
    bytes = preset_catalog_edit(companion_sounds, companion_sounds_size, companion_sounds_room, 0, item, overwrite);
    if (bytes < 0) return bytes;
    companion_sounds_size = (unsigned)bytes;
    if (kit_sounds_save(companion_sounds, bytes) == 0)
        return companion_preset_status = COMPANION_PRESET_PENDING;
    return companion_preset_status = COMPANION_PRESET_WRITE_FAILED;
}
