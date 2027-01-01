/* SPDX-License-Identifier: GPL-3.0-only */
/* smkctl.c: the SMK-37 as a synth or as a controller (D-492), its Bluetooth icon, and SETUP's MIDI INFO and BLUETOOTH.
 * app.c includes it after smkpads.c.
 *
 * PATCH (HOME) held changes the mode; it is kept over power-off. As a CONTROLLER nothing sounds here (kit_sound_on(0): no
 * voice starts, so the processor is free for the radio), Bluetooth is on unless SETUP's BLUETOOTH turned it off (D-493),
 * and the home page is this one:
 *   the keys and pads    their notes and chords, on the track's channel; Easy Chord, HOLD and ARP as ever
 *   K1..K4               CC 24..27     faders CC 20..23     wheels bend and CC 1
 *   SELECT               the channel   ALGORITHM the track  GLOBE: SETUP, MIDI INFO first
 *   PLAY                 the song: each track's notes go out on its own channel, the drums as General MIDI's (D-496);
 *                        MIDI INFO's K1: every track, the one picked only (for an app that plays one sound), or none
 * The buttons whose pages only shape Doinua's own sound (SCALE, FX, SEQ, PARA, the BANKs, SEQ REC) rest. */

static int8_t ck_note[KIT_NKEYS];               /* the note a key started here, + 1 */
static uint8_t ck_cc[4] = { 64, 64, 64, 64 };   /* what K1..K4 sent last */
static uint8_t ck_in[3];                        /* the last MIDI in: status, data */
static uint32_t ck_seen;                        /* what MIDI INFO and the icon show, to redraw when it changes */
static int ck_hold;

static int ctl_on(void) { return sk.ctl; }
static int ctl_mutes_click(void) { return sk.ctl; }   /* nothing sounds here, the click neither */
static int ctl_page(void)                       /* the controller's own page is on screen */
{
    return sk.ctl && mode == MODE_PRODUCER && !song_page && !mix_open && !help && !picker && !ar_page();
}

static int song_out_ch(int t) { return sk.ctl && (sk.song_out == 0 || (sk.song_out == 1 && t == track)) ? channel_of(t) : 0; }
static void song_out_sync(void) { int t; for (t = 0; t < KIT_NTRACKS; t++) kit_seq_midi_out(t, song_out_ch(t)); }
static int midi_note_of(int note) { return sk.ctl ? kit_drum_gm(note) : note; }   /* a drums key's */
static void auto_midi(int t, int note, int vel)  /* AUTO and IDEAS play beside the song: with it */
{
    int ch = song_out_ch(t);
    if (!sk.ctl || (vel && !ch)) return;
    if (vel) kit_midi_note_on(ch, note, vel); else kit_midi_note_off(channel_of(t), note);
}
static void songout_knob(int d)                 /* SETUP, MIDI INFO: K1 */
{
    int v = sk.song_out;
    if (!sk.ctl) return;
    clampi(&v, d, 0, 2);
    if (v == sk.song_out) return;
    sk.song_out = (uint8_t)v;
    song_out_sync();
    sk_keep();
}

static void ctl_set(int on)
{
    sk_release_all();
    chord_release();
    kit_all_notes_off();
    if (kit_seq_playing()) song_stop();
    if (on && armed) rec_tap();                      /* there is no REC here to end it with */
    bass_release_all();                         /* AUTO's notes end out there too, while this is still on */
    sk.ctl = (uint8_t)on;
    song_out_sync();
    home_tap();                                 /* whatever was open closes */
    kit_sound_on(!on);
    kit_ble_enable(on && !sk.ble_off);          /* the note-offs above still reach the phone (ble_radio.c) */
    toast(on ? "CONTROLLER: MIDI only" : "SYNTH: sound on");
    sk_keep();
    dirty = 1;
}

static void ble_knob(int d)                     /* SETUP, BLUETOOTH: K1 */
{
    sk.ble_off = d < 0;
    kit_ble_enable(sk.ctl && !sk.ble_off);
    sk_keep();
}

static int ctl_event(const kit_event_t *e)      /* before the pages' own; 1: taken */
{
    int i;
    if (!sk.ctl || mode != MODE_PRODUCER || picker || help) return 0;
    if (e->type == KIT_EV_BTN_UP && e->id == KIT_BTN_GLO) {   /* no MIX here: SETUP */
        song_page = !song_page;
        song_sub = SUB_INFO;
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_KEY_UP && e->id < KIT_NKEYS && ck_note[e->id] && !sk.easy) {   /* wherever the screen is by now */
        sk_note_off((uint8_t)ck_note[e->id] - 1);
        ck_note[e->id] = 0;
        dirty = 1;
        return 1;
    }
    if (!ctl_page()) return 0;
    if (e->type == KIT_EV_KEY_DOWN && !is_drums() && !sk.easy) {
        int n = key_note(e->id);
        if (n < 0 || n > 126) return 1;
        sk_sync();
        if (ck_note[e->id]) sk_note_off((uint8_t)ck_note[e->id] - 1);
        sk_note_on(n, e->vel);
        ck_note[e->id] = (int8_t)(n + 1);
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_ENC && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) {
        i = e->id - KIT_ENC_KNOB1;
        { int v = ck_cc[i]; clampi(&v, e->delta, 0, 127); if (v != ck_cc[i]) { ck_cc[i] = (uint8_t)v; kit_midi_cc(channel_of(track), 24 + i, v); } }
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_SELECT) {
        int v = set.ch[track];
        clampi(&v, e->delta, 1, 16);
        if (v != set.ch[track]) { sk_release_all(); for (i = 0; i < KIT_NKEYS; i++) ck_note[i] = 0; set.ch[track] = (uint8_t)v; settings_save(); }
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_PRESETS) return 1;
    if ((e->type == KIT_EV_BTN_DOWN || e->type == KIT_EV_BTN_UP) &&
        (e->id == KIT_BTN_SCL || e->id == KIT_BTN_FX || e->id == KIT_BTN_SEQ || e->id == KIT_BTN_EDIT || e->id == KIT_BTN_ENV ||
         e->id == KIT_BTN_LFO || e->id == KIT_BTN_REC || e->id == KIT_BTN_SAVE)) return 1;
    return 0;
}

static void ctl_midi_in(const kit_event_t *e)   /* MIDI INFO: the last thing that came in */
{
    int st = e->type == KIT_EV_MIDI_NOTE_ON ? 0x90 : e->type == KIT_EV_MIDI_NOTE_OFF ? 0x80 : e->type == KIT_EV_MIDI_CC ? 0xB0
           : e->type == KIT_EV_MIDI_BEND ? 0xE0 : 0;
    if (!st) return;
    ck_in[0] = (uint8_t)(st | ((e->delta - 1) & 15));
    ck_in[1] = e->id;
    ck_in[2] = e->vel;
}

/* ---- the Bluetooth icon, on every page's top line: grey off, blinking while it waits, blue when connected ---- */
static int bt_lit(void) { return kit_ble_state() == KIT_BLE_WAITING && (kit_ms() / 500u & 1u); }
static kit_color_t bt_col(void)
{
    int b = kit_ble_state();
    return b == KIT_BLE_CONNECTED || (b == KIT_BLE_WAITING && bt_lit()) ? KIT_RGB(70, 150, 255) : KIT_RGB(104, 112, 132);
}
static void bt_icon(int x, int y)
{
    static const uint8_t R[11] = { 0x08, 0x0C, 0x0A, 0x49, 0x2A, 0x1C, 0x2A, 0x49, 0x0A, 0x0C, 0x08 };   /* 7 x 11, bit 6 the left */
    kit_color_t c = bt_col();
    int i, j;
    for (i = 0; i < 11; i++) for (j = 0; j < 7; j++) if (R[i] >> (6 - j) & 1u) kit_pixel(x + j, y + i, c);
}

/* ---- words ---- */
static void midi_words(char *d, const uint8_t *m)   /* "C4 on, channel 1" */
{
    int k = m[0] & 0xF0;
    if (!m[0]) { cat(d, "nothing yet"); return; }
    if (k == 0x90 || k == 0x80) {
        d = cat(d, kit_note_name(m[1], KIT_NAMES_LETTERS));
        d = cat(cat_int(d, m[1] / 12 - 1), k == 0x90 && m[2] ? " on" : " off");
    } else if (k == 0xB0) d = cat_int(cat(cat_int(cat(d, "CC "), m[1]), " = "), m[2]);
    else d = cat_int(cat(d, "bend "), (m[2] << 7 | m[1]) - 8192);
    cat_int(cat(d, "  ch "), (m[0] & 15) + 1);
}
static const char *bt_words(void)
{
    static const char *const W[] = { "not in this build", "off", "waiting for a device", "connected", "did not start" };
    return kit_ble_state() == KIT_BLE_OFF && !sk.ctl && !sk.ble_off ? "off as a synth" : W[kit_ble_state()];
}

/* ---- the pages ---- */
static void info_draw(void)                     /* SETUP, MIDI INFO: where MIDI goes and what went last */
{
    char s[40];
    uint8_t m[3];
    static const char *const OUT[3] = { "every track", "this track only", "nothing" };
    int b = kit_ble_state();
    row(34, "Mode", sk.ctl ? "Controller" : "Synth", sk.ctl);
    row(54, "USB", kit_midi_connected() ? "connected" : "no computer", kit_midi_connected());
    row(74, "Bluetooth", bt_words(), b == KIT_BLE_CONNECTED);
    row(94, "MIDI OUT jack", "always sends", 0);
    cat(cat(cat_int(cat(s, "channel "), channel_of(track)), "  "), track_name(track));
    row(114, "Keys and pads", s, 0);
    row(134, "K1  The song sends", sk.ctl ? OUT[sk.song_out] : "only as controller", sk.ctl && sk.song_out < 2);
    kit_midi_last_out(m);
    midi_words(s, m);
    row(160, "Last out", s, 0);
    midi_words(s, ck_in);
    row(180, "Last in", s, 0);
}

static void bt_draw(void)                       /* SETUP, BLUETOOTH */
{
    int b = kit_ble_state();
    static const char *const T[] = { "Not in this build", "Off", "Waiting", "Connected", "Did not start" };
    static const char *const H[][2] = {
        { "USB and the MIDI OUT jack work.", "" }, { "K1 turns it on.", "" },
        { "Pick it in your music app's", "Bluetooth MIDI list." }, { "Your app gets what you play.", "" },
        { "Turn K1 off and on to try again.", "" } };
    const char *const *h = H[b];
    static const char *const SYNTH[2] = { "It is on while this is a", "controller: hold PATCH." };
    if (b == KIT_BLE_OFF && !sk.ctl && !sk.ble_off) h = SYNTH;
    card(0, "RADIO", sk.ble_off ? "Off" : "On", !sk.ble_off);
    kit_circle(28, 88, 15, b == KIT_BLE_CONNECTED ? KIT_RGB(20, 52, 104) : CARD);
    bt_icon(25, 83);
    kit_text(54, 77, T[b], KIT_FONT_MEDIUM, KIT_ALIGN_LEFT, b == KIT_BLE_WAITING || b == KIT_BLE_CONNECTED ? FG : MUTED);
    row(116, "Name", KIT_BLE_NAME, 0);
    row(136, "Sends", "notes, controls, clock", 0);
    kit_text(8, 162, h[0], KIT_FONT_XSMALL, KIT_ALIGN_LEFT, MUTED);
    kit_text(8, 178, h[1], KIT_FONT_XSMALL, KIT_ALIGN_LEFT, MUTED);
}

static void ctl_draw(void)                      /* the controller's page */
{
    char s[40], v[8], *d;
    uint8_t h[16];
    int i, n, root;
    kit_clear(BG);
    top_title = "CONTROLLER";
    top(0);
    top_title = 0;
    for (i = 0; i < 4; i++) {
        char l[8];
        cat_int(cat(l, "CC "), 24 + i);
        cat_int(v, ck_cc[i]);
        card(i, l, v, 0);
    }
    n = play_held(h, 16);
    if (sk.easy) { n = 0; for (i = 0; i < 128 && n < 16; i++) if (sk_ref[i]) h[n++] = (uint8_t)i; }   /* what is sent, not the keys */
    s[0] = 0;
    if (n >= 3 && !kit_identify_chord(h, n, pads[track].tonic, pads[track].minor, s, 24, &root)) s[0] = 0;
    if (!s[0] && n) cat_int(cat(s, kit_note_name(h[0], KIT_NAMES_LETTERS)), h[0] / 12 - 1);
    if (n) kit_text(8, 74, s, KIT_FONT_LARGE, KIT_ALIGN_LEFT, FG);
    else { cat_int(cat(s, "Channel "), channel_of(track)); kit_text(8, 80, s, KIT_FONT_MEDIUM, KIT_ALIGN_LEFT, MUTED); }
    d = sk.bank ? cat_int(cat(s, "Pads: bank "), sk.bank) : cat(s, "Pads: the key");
    if (sk.easy) d = cat(d, "   EASY CHORD");
    if (sk.hold) d = cat(d, "   HOLD");
    if (arps[track].on) cat(d, "   ARP");
    kit_text(8, 122, s, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, MUTED);
    for (i = 0; i < 4; i++) {                   /* the faders as they were last moved */
        int x = 8 + i * 58, w = 50 * ck_fader[i] / 127;
        cat_int(cat(s, "CC "), 20 + i);
        kit_text(x, 142, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
        cat_int(v, ck_fader[i]);
        kit_text(x + 50, 142, v, KIT_FONT_TINY, KIT_ALIGN_RIGHT, FG);
        kit_round_rect(x, 157, 50, 6, 3, CARD2);
        if (w > 5) kit_round_rect(x, 157, w, 6, 3, MODE_COLS[1]);
    }
    kit_circle(14, 182, 4, kit_midi_connected() ? KIT_RGB(60, 207, 122) : LINE);
    kit_text(24, 175, "USB", KIT_FONT_XSMALL, KIT_ALIGN_LEFT, kit_midi_connected() ? FG : MUTED);
    bt_icon(78, 177);
    kit_text(92, 175, kit_ble_state() == KIT_BLE_CONNECTED ? "Bluetooth on" : kit_ble_state() == KIT_BLE_WAITING ? "Bluetooth waits" :
             kit_ble_state() == KIT_BLE_FAILED ? "No Bluetooth" : "Bluetooth off",
             KIT_FONT_XSMALL, KIT_ALIGN_LEFT, kit_ble_state() == KIT_BLE_CONNECTED ? FG : MUTED);
    if (kit_seq_playing()) {                    /* the song, going out */
        int cb = kit_seq_tick() / KIT_TICKS_PER_BAR + 1;
        cat_int(cat(cat_int(cat(s, "Song: bar "), cb), " of "), kit_seq_song()->bars);
        kit_text(232, 216, s, KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, FG);
    } else kit_text(232, 216, "PLAY: the song", KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, MUTED);
    kit_text(8, 216, "PATCH held: synth", KIT_FONT_XSMALL, KIT_ALIGN_LEFT, MUTED);
}

static void ctl_frame(uint32_t now)
{
    uint8_t m[3];
    song_out_sync();                            /* the track picked or a channel may have changed */
    uint32_t c = (uint32_t)kit_ble_state() | (uint32_t)bt_lit() << 3 | (uint32_t)kit_midi_connected() << 4;
    if (song_page && song_sub == SUB_INFO) c = (c * 31u + (uint32_t)kit_midi_last_out(m)) * 31u + (ck_in[0] * 65536u + ck_in[1] * 256u + ck_in[2]);
    if (c != ck_seen) { ck_seen = c; dirty = 1; }
    if (!kit_btn_held(KIT_BTN_HOME)) ck_hold = 0;
    else if (!ck_hold && !home_long && now - home_at >= HOLD_MS) { ck_hold = home_long = 1; ctl_set(!sk.ctl); }   /* PATCH held */
}
