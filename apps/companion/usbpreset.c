/* SPDX-License-Identifier: GPL-3.0-only */
/* USB 0x49, docs/USB-PRESETS.md. The editor auditions in its own copy of Studio.
 * No request changes a track. The only path to Store is a fresh panel HOME. */
enum { PU_NO, PU_ITEM, PU_END, PU_ASK, PU_WRITING, PU_SAVED, PU_CANCEL, PU_ERROR };
static uint8_t pu_state, pu_id, pu_replace, pu_shown, pu_confirmed;
static uint32_t pu_start, pu_heartbeat;
static preset_record_t pu_new, pu_old;

static int pu_ready(void)
{
    return mode == MODE_PRODUCER && !picker && !asleep && !vb_on && !ps_page &&
           !G.on && !game_on() && !kit_playing() && !kit_seq_playing() &&
           !kit_sounds_pending() && !companion_sounds_moving && ux_card() < 0;
}

static void pu_poll(uint32_t now)
{
    if (pu_state == PU_ASK && (!pu_ready() || (int32_t)(now - pu_start) >= 60000 ||
                               (int32_t)(now - pu_heartbeat) >= 1500)) {
        pu_state = PU_CANCEL;
        dirty = 1;
    }
    if (pu_state == PU_WRITING && companion_preset_status != COMPANION_PRESET_PENDING) {
        pu_state = companion_preset_status == COMPANION_PRESET_SAVED ? PU_SAVED : PU_ERROR;
        dirty = 1;
    }
}

/* The expected old record follows the new one on replace. Compare every byte
 * of its identity, name and patch before asking and once more at commit. */
static int pu_target(const preset_record_t *old)
{
    preset_record_t actual;
    return companion_preset_find(sizeof set, old->slot, &actual) == PRESET_VALID &&
           companion_preset_matches(old, &actual);
}

/* D-503: read the saved logical records, never raw flash addresses. sg_buf
 * is the song codec's main-loop scratch, unused between its calls. */
static int pu_archive(const uint8_t *b, uint8_t *out)
{
    int id = b[1], off = b[2] | (b[3] << 8), len, i;
    int take = kit_take_state();
    _Static_assert(SG_NID < 252 && SG_BUF >= KIT_SOUNDS_MAX && SG_BUF >= KIT_STORE_MAX && SG_BUF >= KIT_BANK_PIECE,
                   "archive record bounds");
    if (!pu_ready() || pu_state == PU_ASK || pu_state == PU_WRITING || kit_store_pending() ||
        kit_store_status() < 0 || kit_sounds_status() < 0 || song_kept_state() || (take >= KIT_TAKE_ARMED && take <= KIT_TAKE_ENDING) ||
        kit_bank_old(0, sg_buf, 1)) return 1;
    if (id == 255 && !off) {
        const uint8_t version[] = {8, 255, 1, SG_NID, FM1KIT_API, SG_VERSION, FM1_FEAT_GUIDED};
        for (i = 0; i < (int)sizeof version; i++) out[i] = version[i];
        return (int)sizeof version;
    }
    if (id < SG_NID) len = kit_bank_get(id, sg_buf, KIT_BANK_PIECE);
    else if (id == 252) len = kit_store_load(sg_buf, KIT_STORE_MAX);
    else if (id == 253) len = kit_sounds_load(sg_buf, KIT_SOUNDS_MAX);
    else return 1;
    if (off > len) return 1;
    out[0] = 8; out[1] = b[1]; out[2] = b[2]; out[3] = b[3];
    out[4] = (uint8_t)len; out[5] = (uint8_t)(len >> 8);
    for (i = 0; i < 62 && off + i < len; i++) out[6 + i] = sg_buf[off + i];
    return 6 + i;
}

static int pu_request(const uint8_t *b, int n, uint8_t *out)
{
    preset_record_t item, old;
    preset_reader_t reader;
    preset_patch_view_t view;
    uint32_t now = kit_ms();
    out[0] = PU_NO;
    if (n < 2) return 1;
    if (b[0] == 4 && n == 4) return pu_archive(b, out);
    pu_poll(now);
    if (!b[0] && n == 2 && !kit_sounds_pending() && !companion_sounds_moving) {
        int state = preset_catalog_open(&reader, companion_sounds, companion_sounds_size, 0);
        if (state == PRESET_CORRUPT) return 1;
        out[0] = PU_END;
        if (state == PRESET_ABSENT || b[1] >= reader.remaining) return 1;
        for (int i = 0; i <= b[1]; ++i) preset_catalog_next(&reader, &item);
        out[0] = PU_ITEM;
        return (int)(preset_record_write(out + 1, &item) - out);
    }
    if (b[0] == 1 && n > 2 && pu_state != PU_ASK && pu_state != PU_WRITING &&
        pu_ready() && !kit_btn_held(KIT_BTN_HOME)) {
        /* Slot 255 is valid. For a copy the request has no second record and
         * its first slot is a placeholder, always replaced by the free slot. */
        reader = (preset_reader_t){b + 2, b + n, 2};
        if (preset_catalog_next(&reader, &item) != PRESET_VALID || !engine_on(item.engine) ||
            !preset_patch_open(&item, &view)) return 1;
        if (reader.next != reader.end) {
            if (preset_catalog_next(&reader, &old) != PRESET_VALID || reader.next != reader.end ||
                item.slot != old.slot || !pu_target(&old)) return 1;
            pu_old = old;
            pu_replace = 1;
        } else {
            int slot = companion_preset_next_slot(sizeof set);
            if (slot < 1) return 1;
            item.slot = (uint8_t)slot;
            pu_replace = 0;
        }
        pu_new = item;
        pu_id = b[1];
        pu_start = pu_heartbeat = now;
        pu_shown = pu_confirmed = 0;
        pu_state = PU_ASK;
        startup_visible = 0;
        dirty = 1;
    } else if (n == 2 && b[1] == pu_id && (b[0] == 2 || b[0] == 3)) {
        if (b[0] == 3 && pu_state == PU_ASK) { pu_state = PU_CANCEL; dirty = 1; }
        if (b[0] == 2) pu_heartbeat = now;
        /* Require a live browser after HOME too. An unplugged request expires
         * without a write, even if the player presses HOME during the grace period. */
        if (pu_state == PU_ASK && pu_confirmed) {
            int r = PRESET_EDIT_SLOT;
            if (pu_replace ? pu_target(&pu_old) : companion_preset_next_slot(sizeof set) == pu_new.slot)
                r = companion_preset_save(&set, sizeof set, &pu_new, pu_replace);
            pu_state = r == COMPANION_PRESET_PENDING ? PU_WRITING :
                       r == COMPANION_PRESET_SAVED ? PU_SAVED : PU_ERROR;
            dirty = 1;
        }
    } else return 1;
    out[0] = pu_state;
    out[1] = pu_new.slot;
    return 2;
}

static int pu_event(const kit_event_t *e)
{
    if (pu_state != PU_ASK && pu_state != PU_WRITING) return 0;
    if (e->type == KIT_EV_ENC) return 1;
    if (e->type != KIT_EV_BTN_DOWN && e->type != KIT_EV_KEY_DOWN) return 0;
    if (pu_state == PU_WRITING) {
        if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_HOME) home_long = 1;
        return 1;
    }
    pu_poll(kit_ms());
    if (pu_state != PU_ASK) return 1;
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_HOME && pu_shown &&
        kit_ms() - pu_start >= 300u) pu_confirmed = 1;
    else pu_state = PU_CANCEL;
    home_long = 1;
    dirty = 1;
    return 1;
}

static void pu_name(const preset_record_t *p, int y)
{
    char name[PRESET_NAME_MAX + 1];
    for (int i = 0; i < p->name_len; ++i) name[i] = (char)p->name[i];
    name[p->name_len] = 0;
    ctext(120, y, name, kit_text_width(name, KIT_FONT_SMALL) > 204 ? KIT_FONT_XSMALL : KIT_FONT_SMALL, FG);
}

static void pu_draw(void)
{
    if (pu_state != PU_ASK && pu_state != PU_WRITING) return;
    char title[32];
    kit_round_rect(10, 48, 220, 144, 10, CARD2);
    kit_rect_outline(10, 48, 220, 144, 2, UX_COL);
    cat_int(cat(title, pu_replace ? "Replace USER " : "New USER "), pu_new.slot);
    ctext(120, 68, title, KIT_FONT_SMALL, UX_COL);
    if (pu_replace) {
        pu_name(&pu_old, 92);
        ctext(120, 112, "with", KIT_FONT_XSMALL, MUTED);
    }
    pu_name(&pu_new, pu_replace ? 134 : 114);
    ctext(120, 169, pu_state == PU_ASK ? "HOME yes   other cancel" : "Saving...", KIT_FONT_XSMALL, UX_COL);
    pu_shown = 1;
}
