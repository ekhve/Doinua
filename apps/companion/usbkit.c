/* SPDX-License-Identifier: GPL-3.0-only */
/* MY KIT from the computer (#324, D-332, fm1kit API 94): the web page reads MY KIT 1 and 2 and their keys and, after a
 * yes here, replaces one. The card over the page is docs/labs/usb-samples-lab.html: ask (HOME yes, any other button no),
 * loading with its bar, done for two seconds, stopped until a button. The keys keep playing the other kit meanwhile. */
#define UX_COL KIT_RGB(255, 158, 203)
#define UX_OK KIT_RGB(120, 214, 140)
#define UX_BAD KIT_RGB(239, 91, 91)
static uint32_t ux_done_until;                  /* the done card's end (0: none) */
static uint8_t ux_n, ux_slot;                   /* the done or stopped card: its keys and slot */
static int ux_shown = -1;                       /* what the card last drew: state * 128 + the bar */

static int ux_keys(int slot, kit_smx_key_t *out, int max)   /* MY KIT n's keys that play its slot */
{
    int p, n = 0;
    if (slot < 0 || slot >= DR_NMY || !dr_mykit[slot].used) return 0;
    for (p = 0; p < KIT_DRUM_PADS && n < max; p++) {
        const dr_pad_t *d = &dr_mykit[slot].pads[p];
        if (d->sslot != slot || d->slen <= 0) continue;
        out[n].key = (uint8_t)p; out[n].start = d->sstart; out[n].len = d->slen;
        n++;
    }
    return n;
}

static int ux_set(int slot, const kit_smx_key_t *k, int n)   /* n 0: the slot is being replaced, its keys go */
{
    int p, i;
    int32_t used = 0;
    if (slot < 0 || slot >= DR_NMY) return -1;
    if (!n) {
        sm_unkey(slot + 1);
        sm.fill[slot] = kit_smp_bytes(slot);    /* PUT waits: the slot is the computer's until it is done */
        ux_slot = (uint8_t)slot;
        return 0;
    }
    if (!dr_mykit[slot].used) {                 /* an unsaved MY KIT starts as Dusty (as PUT, sm_copy) */
        dr_mykit[slot].used = 1; dr_mykit[slot].base = 0;
        for (p = 0; p < KIT_DRUM_PADS; p++) { dr_pad_t *q = &dr_mykit[slot].pads[p]; dr_reset(q, p); q->kit = 0; q->src = (int8_t)p; }
    }
    for (i = 0; i < n; i++) {
        dr_pad_t *d = &dr_mykit[slot].pads[k[i].key];
        kit_ima_t st;
        int32_t e = (k[i].start + k[i].len + 1) / 2;
        kit_smp_state_at(slot, (int)k[i].start, &st);
        sm_keyset(d, slot, k[i].start, k[i].len, &st);
        d->tune = 0;
        if (e > used) used = e;
        sm_tracks(slot + 1, k[i].key);
    }
    sm.fill[slot] = used;                       /* a later PUT adds after the computer's sounds */
    ux_n = (uint8_t)n; ux_slot = (uint8_t)slot;
    ux_done_until = kit_ms() + 2000;
    if (!ux_done_until) ux_done_until = 1;
    dirty = 1;                                  /* the song (MY KIT's keys) is kept by song_keep as any change */
    return 0;
}

static int ux_take_bytes(void) { return (sm.len + 1) / 2; }
static const kit_smx_app_t UX_APP = { ux_keys, ux_set, ux_take_bytes };
static void ux_init(void) { kit_smx_register(&UX_APP); }

static int ux_card(void)                        /* the card to show: a state, KIT_SMX_IDLE + 100 the done card, or -1 */
{
    int s = kit_smx_state();
    if (s == KIT_SMX_ASK || s == KIT_SMX_ERASING || s == KIT_SMX_LOADING || s == KIT_SMX_KEYS || s == KIT_SMX_FAILED) return s;
    return ux_done_until ? 100 : -1;
}

static void ux_frame(uint32_t now)              /* every frame: redraw when the card or its bar changes */
{
    int c, slot, bytes, done, sh;
    if (ux_done_until && (int32_t)(now - ux_done_until) >= 0) ux_done_until = 0;
    c = ux_card();
    kit_smx_asked(&slot, &bytes, &done);
    sh = c < 0 ? -1 : c * 128 + (bytes > 0 ? done * 100 / bytes : 0);
    if (sh != ux_shown) { ux_shown = sh; dirty = 1; }
}

static int ux_event(const kit_event_t *e)       /* the card's buttons: 1 when it took the event */
{
    int c = ux_card();
    if (c < 0 || c == 100 || (e->type != KIT_EV_BTN_DOWN && e->type != KIT_EV_KEY_DOWN))
        return c >= 0 && c != 100 && (e->type == KIT_EV_BTN_UP || e->type == KIT_EV_KEY_UP);
    if (c == KIT_SMX_ASK) kit_smx_answer(e->id == KIT_BTN_HOME);   /* HOME yes, any other no (as the mode switch) */
    else if (c == KIT_SMX_FAILED) kit_smx_answer(0);                /* seen */
    home_long = 1;                              /* the press was the card's: HOME held opens no mode picker, its release no tap */
    dirty = 1;
    return 1;
}

static void ux_draw(void)
{
    int c = ux_card(), slot, bytes, done;
    char s[32];
    kit_color_t edge;
    if (c < 0) return;
    kit_smx_asked(&slot, &bytes, &done);
    if (c == 100) slot = ux_slot;
    edge = c == 100 ? UX_OK : c == KIT_SMX_FAILED ? UX_BAD : UX_COL;
    kit_round_rect(16, 64, 208, 112, 10, CARD2);
    kit_rect_outline(16, 64, 208, 112, 2, edge);
    if (c == KIT_SMX_ASK) {
        int ds = bytes / 1103;                  /* tenths of a second: 22050 samples a second, two a byte */
        char *q = cat(s, "Load MY KIT ");
        q = cat_int(q, slot + 1);
        cat(q, "?");
        ctext(120, 86, s, KIT_FONT_SMALL, FG);
        q = cat_int(cat(s, "From the computer: "), ds / 10);
        q = cat_int(cat(q, "."), ds % 10);
        cat(q, " s");
        ctext(120, 108, s, KIT_FONT_XSMALL, MUTED);
        ctext(120, 124, "Replaces its sounds now", KIT_FONT_XSMALL, MUTED);
        ctext(120, 152, "HOME yes     other: no", KIT_FONT_XSMALL, UX_COL);
    } else if (c == KIT_SMX_FAILED) {
        cat_int(cat(s, "MY KIT "), slot + 1);
        ctext(120, 92, "Load stopped", KIT_FONT_SMALL, FG);
        cat(s + 8, " is empty");
        ctext(120, 114, s, KIT_FONT_XSMALL, UX_BAD);
        ctext(120, 152, "Load it again from the computer", KIT_FONT_XSMALL, MUTED);
    } else if (c == 100) {
        cat(cat_int(cat(s, "MY KIT "), slot + 1), " loaded");
        ctext(120, 100, s, KIT_FONT_SMALL, FG);
        cat(cat_int(s, ux_n), ux_n == 1 ? " sound" : " sounds");
        ctext(120, 124, s, KIT_FONT_XSMALL, UX_OK);
    } else {
        int pct = bytes > 0 ? done * 100 / bytes : 0;        /* a slot is under 400 KB: no overflow */
        if (pct > 100) pct = 100;
        cat_int(cat(s, "Loading MY KIT "), slot + 1);
        ctext(120, 90, s, KIT_FONT_SMALL, FG);
        cat(cat_int(s, pct), " %");
        ctext(120, 112, s, KIT_FONT_XSMALL, MUTED);
        kit_rect(36, 128, 168, 8, BG);
        kit_rect(36, 128, 168 * pct / 100, 8, UX_COL);
        ctext(120, 156, "Keep the cable in", KIT_FONT_XSMALL, MUTED);
    }
}
