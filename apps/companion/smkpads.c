/* SPDX-License-Identifier: GPL-3.0-only */
/* smkpads.c: what an SMK-37 adds to Doinua (FM1_FEAT_PADS, D-491): the 16 pads, Easy Chord, the ten outer keys, the
 * faders and the wheels. app.c includes it after arp.c. The ideas are chad37's (Michael Wilson and others, MPL-2.0),
 * and so is easy_chord.c; the pads follow Doinua's song key, tracks and ARP.
 *
 *   <  >            the pads' bank: KEY, then the 16 own banks
 *   bank KEY        the song key's chords: the bottom row its triads I..vii and I above, the top row the same in sevenths
 *   own banks       a pad plays the notes put on it: hold CHORD and press a pad: the keys held go there; with no key held,
 *                   an empty pad takes the last chord played, a full one is emptied
 *   CHORD           a tap: Easy Chord on and off: a key plays a chord, the keys just below it choose which
 *   NOTE REPEAT     a tap: HOLD on and off: a pad's chord goes on until another pad, or the same again
 *   on DRUMS        the pads play the kit's first 16 sounds
 *   faders          CC 20..23 on the track's channel; the wheels bend and modulate the track, and go out
 *
 * Every chord goes where the keys' notes go: the track's sound, the recording, MIDI out, and into the ARP when it is on. */
#include "easy_chord.c"

#define SK_BANKS 16
#define SK_NOTES 6
#define SK_VERSION 4                            /* 2: ctl (D-492); 3: ble_off (D-493); 4: song_out (D-496) */
typedef struct { uint8_t n, note[SK_NOTES]; } sk_chord_t;
static struct { uint8_t version, bank, hold, easy, ctl, ble_off, song_out; sk_chord_t c[SK_BANKS][KIT_NPADS]; } sk KIT_BIG;   /* bank 0: KEY, 1..16 own */
_Static_assert(sizeof sk <= KIT_PADS_MAX, "the pads' record");

static uint8_t sk_ref[128], sk_vel[128];        /* how many pads, keys and chords hold a note; its last velocity */
static uint8_t ck_fader[4];
static int sk_track, sk_ar;                     /* the track and the way (1: the ARP) those notes went */
static sk_chord_t sk_on[KIT_NPADS];             /* what each pad started (n 0: nothing) */
static uint16_t sk_down;                        /* the pads a finger is on */
static sk_chord_t sk_ez, sk_last;               /* Easy Chord's chord now; the last chord the keys played */
static int sk_ez_root = -1;
static uint8_t sk_keys[16];                     /* Easy Chord: the keys held, a bit a note */
static uint8_t sk_xnote[KIT_NXKEYS];            /* an outer key's note + 1 while it sounds */
static uint8_t sk_chord_btn;                    /* CHORD: 1 down, 2 down and used with a pad */

static void sk_out(int note, int on)            /* one note, the way sk_track and sk_ar say */
{
    int t = track;
    track = sk_track;
    if (sk_ar) { if (on) ar_note_down(note, sk_vel[note]); else ar_note_up(note); }
    else if (on) { kit_seq_note_on(track, note, sk_vel[note]); kit_midi_note_on(channel_of(track), note, sk_vel[note]); }
    else { kit_seq_note_off(track, note); kit_midi_note_off(channel_of(track), note); }
    track = t;
    if (on && is_chords()) midi_held[note >> 5] |= 1u << (note & 31);   /* PLAY names what sounds */
    if (!on) midi_held[note >> 5] &= ~(1u << (note & 31));
}
static void sk_note_on(int note, int vel)
{
    if (note < 0 || note > 127) return;
    sk_vel[note] = (uint8_t)vel;
    if (sk_ref[note]++) sk_out(note, 0);        /* two chords share it: it is struck again, and ends with the last */
    sk_out(note, 1);
}
static void sk_note_off(int note)
{
    if (note < 0 || note > 127 || !sk_ref[note]) return;
    if (!--sk_ref[note]) sk_out(note, 0);
}
static void sk_chord_on(const sk_chord_t *c, int vel) { int i; for (i = 0; i < c->n; i++) sk_note_on(c->note[i], vel); }
static void sk_chord_off(sk_chord_t *c) { int i; for (i = 0; i < c->n; i++) sk_note_off(c->note[i]); c->n = 0; }

static void sk_release_all(void)
{
    int i;
    for (i = 0; i < 128; i++) if (sk_ref[i]) { sk_ref[i] = 0; sk_out(i, 0); }
    for (i = 0; i < KIT_NPADS; i++) sk_on[i].n = 0;
    for (i = 0; i < KIT_NXKEYS; i++) sk_xnote[i] = 0;
    for (i = 0; i < 16; i++) sk_keys[i] = 0;
    sk_ez.n = 0;
    sk_ez_root = -1;
}
/* another track: what sounds ends there. ARP turned on or off: the notes held go into it, or come out of it */
static void sk_sync(void)
{
    int i, a = ar_takes();
    if (track != sk_track || mode != MODE_PRODUCER) { sk_release_all(); sk_track = track; sk_ar = a; return; }
    if (a == sk_ar) return;
    for (i = 0; i < 128; i++) if (sk_ref[i]) sk_out(i, 0);
    sk_ar = a;
    for (i = 0; i < 128; i++) if (sk_ref[i]) sk_out(i, 1);
}

/* pad p's chord: the key's own (bank KEY), or what was put on it */
static void sk_pad_chord(int p, sk_chord_t *out)
{
    out->n = 0;
    if (sk.bank) { *out = sk.c[sk.bank - 1][p]; return; }
    {
        int col = p & 7, d = col % 7, pcs[KIT_CHORD_MAX + 1], n = ph_deg_notes(d, p < 8 ? CC_7 : CC_NONE, pcs);
        int tonic = pads[track].tonic, root = pcs[0] + (tonic > 6 ? 36 : 48) + 12 * (col / 7) + oct12();
        uint8_t v[KIT_CHORD_MAX + 1];
        while (root < 0) root += 12;
        n = ph_voice_from(pcs, n, KIT_VOICE_ROOT, root, 0, v);
        for (col = 0; col < n && col < SK_NOTES; col++) out->note[out->n++] = v[col];
    }
}

static void sk_keep(void) { sk.version = SK_VERSION; kit_pads_save(&sk, sizeof sk); }

static void sk_store(int p)                     /* CHORD + pad */
{
    static char m[40];
    char *w;
    uint8_t h[SK_NOTES];
    sk_chord_t c;
    int i, n;
    c.n = 0;
    if (!sk.bank) sk.bank = 1;   /* (KEY's pads are the key's: the first own bank) */
    if (sk_ez.n) c = sk_ez;
    else {
        n = play_held(h, SK_NOTES);
        for (i = 0; i < n; i++) {               /* the keys' (the outer ones too), not what a pad holds */
            int k, key = !sk_ref[h[i]];
            for (k = 0; k < KIT_NXKEYS; k++) key |= sk_xnote[k] == h[i] + 1;
            if (key) c.note[c.n++] = h[i];
        }
    }
    w = cat(cat_int(cat(m, "Bank "), sk.bank), " pad ");
    w = cat_int(w, p + 1);
    if (!c.n && !sk.c[sk.bank - 1][p].n) c = sk_last;
    if (c.n || sk.c[sk.bank - 1][p].n) {
        sk_chord_off(&sk_on[p]);
        sk.c[sk.bank - 1][p] = c;
        cat(w, c.n ? " saved" : " cleared");
        sk_keep();
    } else cat(m, "Play a chord first");
    toast(m);
}

static void sk_pad(int p, int vel, int down)
{
    if (is_drums()) {                           /* the kit's first 16 sounds, from the bottom left */
        if (down) sk_down |= (uint16_t)(1u << p); else sk_down &= (uint16_t)~(1u << p);
        kit_event_t k = { (uint8_t)(down ? KIT_EV_KEY_DOWN : KIT_EV_KEY_UP), (uint8_t)(p ^ 8), (uint8_t)vel, 0 };
        app_event(&k);
        return;
    }
    if (!down) {
        sk_down &= (uint16_t)~(1u << p);
        if (!sk.hold) sk_chord_off(&sk_on[p]);
        return;
    }
    if (sk_chord_btn) { sk_chord_btn = 2; sk_store(p); return; }
    sk_down |= (uint16_t)(1u << p);
    if (sk.hold) {
        int i, was = sk_on[p].n;
        for (i = 0; i < KIT_NPADS; i++) if (!(sk_down >> i & 1u) || i == p) sk_chord_off(&sk_on[i]);
        if (was) return;                        /* the same pad again: it ends */
    }
    sk_chord_off(&sk_on[p]);
    sk_pad_chord(p, &sk_on[p]);
    sk_chord_on(&sk_on[p], vel);
}

/* Easy Chord: the highest key is the root, those just below it the kind (easy_chord.c). A new key changes the chord; it
 * ends with its root's key */
static void sk_easy(int note, int vel, int down)
{
    struct easy_chord ec;
    if (note < 0 || note > 127) return;
    if (!down) {
        sk_keys[note >> 3] &= (uint8_t)~(1u << (note & 7));
        if (note == sk_ez_root) { sk_chord_off(&sk_ez); sk_ez_root = -1; }
        return;
    }
    sk_keys[note >> 3] |= (uint8_t)(1u << (note & 7));
    if (easy_chord_resolve(sk_keys, &ec, 1)) {
        int i;
        if (ec.root == sk_ez_root && sk_ez.n) vel = sk_vel[ec.root];   /* a modifier: as loud as the root */
        sk_chord_off(&sk_ez);
        for (i = 0; i < ec.tone_count; i++) sk_ez.note[sk_ez.n++] = ec.tones[i];
        sk_ez_root = ec.root;
        sk_chord_on(&sk_ez, vel);
        sk_last = sk_ez;
    }
}

static void sk_event(const kit_event_t *e)      /* the SMK-37's own events */
{
    int ch = channel_of(track), i;
    sk_sync();
    if (mode != MODE_PRODUCER || picker) return;
    dirty = 1;
    switch (e->type) {
    case KIT_EV_PAD_DOWN: sk_pad(e->id, e->vel, 1); break;
    case KIT_EV_PAD_UP: sk_pad(e->id, 0, 0); break;
    case KIT_EV_XBTN_DOWN:
        if (e->id == KIT_XBTN_CHORD) sk_chord_btn = 1;
        else if (e->id == KIT_XBTN_REPEAT) {
            sk.hold = !sk.hold;
            if (!sk.hold) for (i = 0; i < KIT_NPADS; i++) if (!(sk_down >> i & 1u)) sk_chord_off(&sk_on[i]);
            toast(sk.hold ? "Pads HOLD on" : "Pads HOLD off");
        } else {
            static char m[16];
            int b = sk.bank + (e->id == KIT_XBTN_RIGHT ? 1 : -1);
            sk.bank = (uint8_t)(b < 0 ? SK_BANKS : b > SK_BANKS ? 0 : b);
            if (sk.bank) cat_int(cat(m, "Pads: bank "), sk.bank); else cat(m, "Pads: the key");
            toast(m);
        }
        break;
    case KIT_EV_XBTN_UP:
        if (e->id != KIT_XBTN_CHORD) break;
        if (sk_chord_btn == 1) {
            sk.easy = !sk.easy;
            sk_chord_off(&sk_ez);
            sk_ez_root = -1;
            for (i = 0; i < 16; i++) sk_keys[i] = 0;
            toast(sk.easy ? "EASY CHORD on" : "EASY CHORD off");
        }
        sk_chord_btn = 0;
        break;
    case KIT_EV_XKEY_DOWN:
    case KIT_EV_XKEY_UP: {
        int k = e->id < KIT_KEY0_NOTE ? e->id - 48 : e->id - 75, down = e->type == KIT_EV_XKEY_DOWN, note = e->id + oct12();
        if (is_drums()) break;
        if (sk.easy) { sk_easy(note, e->vel, down); break; }
        note += play_shift();
        if (sk_xnote[k]) { sk_note_off(sk_xnote[k] - 1); sk_xnote[k] = 0; }
        if (down && note >= 0 && note < 127) { sk_note_on(note, e->vel); sk_xnote[k] = (uint8_t)(note + 1); }
        break;
    }
    case KIT_EV_FADER: ck_fader[e->id & 3] = e->vel; kit_midi_cc(ch, 20 + e->id, e->vel); break;
    case KIT_EV_WHEEL:
        if (e->id) { sound_fx_mod(track, e->vel); kit_midi_cc(ch, 1, e->vel); }
        else { i = e->vel << 7 | (e->delta & 127); sound_fx_bend(track, i - 8192); kit_midi_bend(ch, i); }
        break;
    }
}

/* the 27 keys, where no page's own card took them: Easy Chord (1: taken); and the last chord they played, for CHORD + pad */
static int sk_key(const kit_event_t *e)
{
    uint8_t h[SK_NOTES];
    int i, n;
    if ((e->type != KIT_EV_KEY_DOWN && e->type != KIT_EV_KEY_UP) || is_drums()) return 0;
    sk_sync();
    if (sk.easy) { sk_easy(key_note(e->id), e->vel, e->type == KIT_EV_KEY_DOWN); dirty = 1; return 1; }
    if (e->type == KIT_EV_KEY_DOWN && (n = play_held(h, SK_NOTES)) >= 2) {
        sk_last.n = 0;
        for (i = 0; i < n; i++) sk_last.note[sk_last.n++] = h[i];
    }
    return 0;
}

/* the pads' lights: KEY by what a chord does in the key (home blue, away green, back orange), own chords violet, held white */
static void sk_frame(void)
{
    static const uint8_t FN[8] = { 0, 1, 0, 1, 2, 0, 2, 0 };   /* I ii iii IV V vi vii I */
    static const kit_color_t COL[3] = { KIT_RGB(0, 16, 72), KIT_RGB(0, 48, 8), KIT_RGB(72, 24, 0) };
    int p;
    sk_sync();
    for (p = 0; p < KIT_NPADS; p++) {
        kit_color_t c = 0;
        if (mode != MODE_PRODUCER || asleep) c = 0;
        else if (is_drums()) c = sk_down >> p & 1u ? KIT_RGB(120, 120, 120) : KIT_RGB(48, 24, 0);
        else if (sk_on[p].n) c = KIT_RGB(120, 120, 120);
        else if (!sk.bank) c = COL[FN[p & 7]];
        else if (sk.c[sk.bank - 1][p].n) c = KIT_RGB(48, 0, 64);
        kit_pad_light(p, c);
    }
    kit_xbtn_light(KIT_XBTN_CHORD, sk.easy ? KIT_LIGHT_ON : KIT_LIGHT_OFF);
    kit_xbtn_light(KIT_XBTN_REPEAT, sk.hold ? KIT_LIGHT_ON : KIT_LIGHT_OFF);
    kit_xbtn_light(KIT_XBTN_LEFT, KIT_LIGHT_DIM);
    kit_xbtn_light(KIT_XBTN_RIGHT, KIT_LIGHT_DIM);
}

static void sk_init(void)
{
    int b, p, i;
    if (kit_pads_load(&sk, sizeof sk) != (int)sizeof sk || sk.version != SK_VERSION) {
        uint8_t *z = (uint8_t *)&sk;
        for (i = 0; i < (int)sizeof sk; i++) z[i] = 0;
    }
    sk.easy = sk.hold = 0;                      /* they start off: the keys are keys */
    if (sk.bank > SK_BANKS) sk.bank = 0;
    for (b = 0; b < SK_BANKS; b++) for (p = 0; p < KIT_NPADS; p++) {
        if (sk.c[b][p].n > SK_NOTES) sk.c[b][p].n = 0;
        for (i = 0; i < SK_NOTES; i++) sk.c[b][p].note[i] &= 127;
    }
    sk_track = track;
    sk.ctl = sk.ctl == 1;
    sk.ble_off = sk.ble_off == 1;
    if (sk.song_out > 2) sk.song_out = 0;
    kit_sound_on(!sk.ctl);                      /* as it was left: a synth or a controller (D-492) */
    kit_ble_enable(sk.ctl && !sk.ble_off);
}
