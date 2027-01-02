/* SPDX-License-Identifier: GPL-3.0-only */
/* envpage.c: ENV on the DRUMS track (ST-100, D-121, D-137, R-428..R-440): the key played last, across the keys, as the
 * sampler lab's LEVELS page and the MPC's 16 Levels. app.c includes it after drumpage.c, sampler.c and chordplay.c.
 *
 *   NOTES    K1 MODE: 16 LEVELS (the white keys play it from 6 % to 100 %, or K2 TUNE: 7 semitones down to 8 up),
 *            FREE (each key its own note), KEY (the same, the song's scale lit, its tonic full), WHITES (the white
 *            keys play the scale from its tonic); K2 KEY (the song's), K3 SCALE, K4 SOUNDS (the note it sounds)
 *   CHORDS   the white keys play the song key's chord on their letter (C = I), the black keys held a colour, F5 NEXT
 *            (the progression's next chord), F#5 LOCK (keeps the colour), G5 AGAIN: as the CHORDS track's pads
 *            (chordplay.c); K1 CHORD (triads, 7ths, power), K2 PROGRESSION, K3 VOICING, K4 the key major or minor
 * ENV again: the other page; HOME: back; OCT- and OCT+ an octave. Each note is a note of the drums track with
 * KIT_VEL_ENV (API 52): it plays the ENV key's sound at its pitch, and REC keeps it with its pitch (R-440). */

#define EV_LEVELS 0
#define EV_FREE 1
#define EV_KEY 2
#define EV_WHITES 3
static const char *const EV_MODES[4] = { "16 LEVELS", "FREE", "KEY", "WHITES" };
static const char *const EV_BASES[3] = { "triads", "7ths", "power" };
static const char *const EV_VOICES[KIT_NVOICINGS] = { "root", "inv 1", "inv 2", "open", "wide" };
/* the lab's progressions, as degrees of the key */
static const struct { const char *name; uint8_t n; int8_t d[4]; } EV_PROGS[] = {
    { "i VI III VII", 4, { 0, 5, 2, 6 } }, { "i iv v i", 4, { 0, 3, 4, 0 } }, { "i VII VI VII", 4, { 0, 6, 5, 6 } },
    { "I V vi IV", 4, { 0, 4, 5, 3 } }, { "vi IV I V", 4, { 5, 3, 0, 4 } }, { "ii V I", 3, { 1, 4, 0, 0 } },
    { "I IV V IV", 4, { 0, 3, 4, 3 } } };
#define EV_NPROGS 7
static const char *const EV_ROMAN[7] = { "I", "II", "III", "IV", "V", "VI", "VII" };

static int ev_page = -1;                        /* 0 NOTES, 1 CHORDS; -1: closed */
static int ev_pad, ev_root = 6000, ev_found;    /* the key, the note it sounds (cents), found in the sound or not */
static int ev_mode, ev_tune, ev_oct, ev_scale = 1, ev_base, ev_prog, ev_step, ev_voice;
static int ev_lastkey = -1;
static char ev_last[24];
static uint8_t ev_on[KIT_NKEYS][KIT_CHORD_MAX], ev_non[KIT_NKEYS];   /* the notes each key started */
static ph_chord_t ev_chord;                     /* the chord played last (AGAIN) */
static int ev_chord_on;
static int ev_chord_base;                       /* its base (power chords are not degrees) */

static int ev_white(int key)                    /* a white key's index, F3 = 0 .. G5 = 15; -1: black */
{
    int i, w = 0;
    if (!kit_is_white(KIT_KEY0_NOTE + key)) return -1;
    for (i = 0; i < key; i++) if (kit_is_white(KIT_KEY0_NOTE + i)) w++;
    return w;
}
static int ev_rootnote(void) { return (ev_root + 50) / 100; }
static struct { uint8_t pad; int16_t root; } ev_t[KIT_NTRACKS];   /* each drums track's ENV key and its note, kept with the song */
static void ev_apply(void)
{
    ev_t[track].pad = (uint8_t)ev_pad; ev_t[track].root = (int16_t)ev_root;
    kit_drum_env(track, ev_pad, ev_root);
}
static void ev_restore(void)                    /* after a song is read: the recorded ENV notes play their key again */
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) kit_drum_env(t, ev_t[t].pad, ev_t[t].root ? ev_t[t].root : 6000);
}

/* the note the key's sound makes: its slice's pitch (kit_smp_root), else a pitched drum's note; C4 when none */
static void ev_find_root(void)
{
    dr_pad_t *d = &dr_pads[track][ev_pad];
    int r = -1;
    if (d->sslot >= 0 && d->slen > 0) {
        kit_ima_t st;
        st.pred = d->spred; st.idx = d->sidx;
        r = kit_smp_root(d->sslot, (int)d->sstart, (int)d->slen, &st);
        if (r >= 0) r += d->tune * 100;
    } else {
        int n = kit_drum_note(dr_src_kit(track, ev_pad), d->src, d->tune);
        if (n >= 0) r = n * 100;
    }
    ev_found = r >= 0;
    ev_root = r >= 0 ? r : 6000;
    ev_oct = (ev_rootnote() - 60 + (ev_rootnote() >= 60 ? 6 : -6)) / 12;
    ev_apply();
}

static void ev_stop(int k);
static void ev_close(void)
{
    int k;
    for (k = 0; k < KIT_NKEYS; k++) ev_stop(k);
    ev_page = -1;
    dirty = 1;
}
static void sm_close(void);
static void ev_open(void)
{
    if (sm_page >= 0) sm_close();
    dr_ed = -1; dr_fxp = -1;
    ev_pad = dr_last[track];
    ev_find_root();
    ev_scale = pads[track].minor ? 1 : 0;
    keys_let_go();                              /* the keys are this page's now (R-1159) */
    ev_page = 0;
    ev_last[0] = 0;
    ev_lastkey = -1;
    dirty = 1;
}

static int ev_deg_note(int d)                   /* degree d (any integer) of the scale from the song's tonic, as semitones */
{
    const kit_scale_t *sc = &KIT_SCALES[ev_scale];
    int o = d >= 0 ? d / sc->n : -((-d + sc->n - 1) / sc->n);
    return o * 12 + sc->iv[d - o * sc->n];
}

/* NOTES: what key k plays: a note and a velocity (0: nothing) */
static int ev_note(int k, int vel, int *out_vel)
{
    int w = ev_white(k), t = pads[track].tonic;
    *out_vel = vel;
    if (ev_mode == EV_LEVELS) {
        if (w < 0) return -1;
        if (!ev_tune) { *out_vel = (127 * (w + 1) + 8) / 16; return ev_rootnote(); }   /* R-430 */
        return ev_rootnote() + w - 7;           /* R-431 */
    }
    if (ev_mode == EV_WHITES) {                 /* R-434: the scale from its tonic, C4's octave */
        if (w < 0) return -1;
        return 60 + 12 * ev_oct + t - (t > 5 ? 12 : 0) + ev_deg_note(w - 4);
    }
    return KIT_KEY0_NOTE + k + 12 * ev_oct;     /* FREE, KEY: each key its own note (R-432) */
}

static void ch_chord_name(const ph_chord_t *c, char *out, int len);   /* chdraw.c: as the CHORDS track names it */
static uint8_t ev_arp[KIT_NKEYS];               /* #190: key k's notes went to the ARP */
static void ev_start(int k, int note, int vel)
{
    if (note < 0 || note > 127 || ev_non[k] >= KIT_CHORD_MAX) return;
    vel = vel < 1 ? 1 : vel > 127 ? 127 : vel;
    if (!ev_non[k]) ev_arp[k] = (uint8_t)ar_env_takes();
    if (ev_arp[k]) ar_env_down(note, vel);      /* ARP on: the arpeggio plays them (#190) */
    else kit_seq_note_on(track, note, vel | KIT_VEL_ENV);   /* R-440: REC keeps it */
    ev_on[k][ev_non[k]++] = (uint8_t)note;
}
static void ev_stop(int k)                      /* key k's notes let go, or leave the arpeggio */
{
    int i;
    for (i = 0; i < ev_non[k]; i++) {
        if (ev_arp[k]) ar_note_up(ev_on[k][i]);
        else kit_seq_note_off(track, ev_on[k][i]);
    }
    ev_non[k] = 0;
}

/* CHORDS: a degree's chord (or the last one) voiced as the CHORDS track's pads, in the key's octave */
static void ev_play_chord(int k, const ph_chord_t *c, int base, int vel)
{
    int pcs[8], n, deg, i, oct = KIT_KEY0_NOTE + k < 60 ? -12 : KIT_KEY0_NOTE + k >= 72 ? 12 : 0;
    uint8_t v[KIT_CHORD_MAX];
    ph_chord_t cc = *c;
    char *q;
    if (base == 2 && cc.deg >= 0) {             /* power: the root and its fifth */
        int r = ph_scale(cc.deg, 0);
        cc.deg = -1; cc.root = (int8_t)pmod(r, 12); cc.iv = (uint16_t)((1u << 0) | (1u << 7));
    } else if (base == 1 && cc.deg >= 0 && cc.col == CC_NONE) cc.col = CC_7;
    n = ph_chord_pcs(&cc, pcs, &deg);
    n = ph_voice(pcs, n, ev_voice, v);
    for (i = 0; i < n; i++) ev_start(k, v[i] + oct + 12 * ev_oct, vel);
    ev_chord = *c; ev_chord_base = base; ev_chord_on = 1;
    q = cat(ev_last, kit_note_name_in_key(pmod(pcs[0], 12) + 60, pads[track].tonic, pads[track].minor, KIT_NAMES_LETTERS));
    if (base == 2) q = cat(q, "5");
    else {                                      /* named by the notes it plays: Cmaj7, Bm7b5 (R-1150) */
        char nm[16];
        ch_chord_name(&cc, nm, sizeof nm);
        if (nm[0]) { q = cat(ev_last, nm); if (q[-1] == 1) q = cat(q - 1, "dim"); }   /* the degree sign: dim, as the chords' row */
        else {                                  /* no name for all its notes (an 11th): its third, its seventh, its colour */
            int c7 = ph_scale(cc.deg < 0 ? 0 : cc.deg, 6) - ph_scale(cc.deg < 0 ? 0 : cc.deg, 0);
            if (pmod(pcs[1] - pcs[0], 12) == 3) q = cat(q, "m");
            if (c7 == 11 && (cc.col == CC_9 || cc.col == CC_11 || cc.col == CC_13)) q = cat(q, "maj");
            q = cat(q, CC_NAMES[cc.col]);
        }
    }
    if (c->deg >= 0) { q = cat(q, "  "); cat(q, EV_ROMAN[c->deg % 7]); }
}

static void ev_key_down(int k, int vel)
{
    ev_stop(k);
    ev_lastkey = k;
    if (ev_page == 0) {
        int v2, n = ev_note(k, vel, &v2);
        char *q;
        if (n < 0) return;
        ev_start(k, n, v2);
        if (ev_mode == EV_LEVELS && !ev_tune) { q = cat_int(ev_last, 100 * (ev_white(k) + 1) / 16); cat(q, " %"); }
        else if (ev_mode == EV_LEVELS) { q = ev_last; if (ev_white(k) - 7 > 0) q = cat(q, "+"); cat(cat_int(q, ev_white(k) - 7), " st"); }
        else cat_int(cat(ev_last, kit_note_name_in_key(n, pads[track].tonic, pads[track].minor, KIT_NAMES_LETTERS)), kit_octave(n));
        dirty = 1;
        return;
    }
    {
        int d = ph_pad_deg(k);
        ph_chord_t c;
        const int8_t *pr = EV_PROGS[ev_prog].d;
        int pn = EV_PROGS[ev_prog].n;
        if (d >= 0) {                           /* R-435, R-436 */
            int col = ph_held_colour();
            c.deg = (int8_t)d; c.col = (uint8_t)(col >= 0 ? col : CC_NONE); c.root = 0; c.iv = 0;
            if (d == pr[ev_step % pn]) ev_step++;
            ev_play_chord(k, &c, ev_base, vel);
        } else if (k == PK_NEXT) {              /* R-437 */
            c.deg = pr[ev_step % pn]; c.col = (uint8_t)ph_lock[track]; c.root = 0; c.iv = 0;
            ev_step++;
            ev_play_chord(k, &c, ev_base, vel);
        } else if (k == PK_AGAIN) {             /* R-438 */
            if (ev_chord_on) ev_play_chord(k, &ev_chord, ev_chord_base, vel);
        } else if (k == PK_LOCK) {              /* R-439: the colour held kept on every chord; again: let go */
            int h = -1, j;
            uint32_t at = 0;
            for (j = 0; j < PK_NEXT; j++)
                if (PH_BLACK[j] >= 0 && kit_key_held(j) && black_at[j] >= at) { at = black_at[j]; h = PH_BLACK[j]; }
            ph_lock[track] = h >= 0 && h != ph_lock[track] ? h : CC_NONE;
            cat(cat(ev_last, "LOCK "), ph_lock[track] != CC_NONE ? CC_NAMES[ph_lock[track]] : "off");
        } else if (PH_BLACK[k] >= 0) {
            black_at[k] = ++presses;
            cat(ev_last, CC_NAMES[PH_BLACK[k]]);
        }
        dirty = 1;
    }
}

static void ev_key_up(int k) { ev_stop(k); }

static void ev_knob(int id, int d)
{
    int v;
    if (ev_page == 0) {
        if (id == KIT_ENC_KNOB1) { v = ev_mode; clampi(&v, d, 0, 3); ev_mode = v; ev_last[0] = 0; ev_lastkey = -1; }
        if (id == KIT_ENC_KNOB2) {
            if (ev_mode == EV_LEVELS) { v = ev_tune; clampi(&v, d, 0, 1); ev_tune = v; ev_last[0] = 0; ev_lastkey = -1; }
            else { kit_song_lock_key(&song, pmod(pads[track].tonic + d, 12), pads[track].minor); update_key(); }   /* the song's key */
        }
        if (id == KIT_ENC_KNOB3 && ev_mode != EV_LEVELS) { v = ev_scale; clampi(&v, d, 0, KIT_NSCALES - 1); ev_scale = v; }
        if (id == KIT_ENC_KNOB4) {              /* the note it sounds: set by hand, a semitone at a time */
            ev_root = (ev_rootnote() + d) * 100;
            if (ev_root < 1200) ev_root = 1200;
            if (ev_root > 10800) ev_root = 10800;
            ev_found = 0;
            ev_apply();
        }
    } else {
        if (id == KIT_ENC_KNOB1) { v = ev_base; clampi(&v, d, 0, 2); ev_base = v; }
        if (id == KIT_ENC_KNOB2) { v = ev_prog; clampi(&v, d, 0, EV_NPROGS - 1); ev_prog = v; ev_step = 0; }
        if (id == KIT_ENC_KNOB3) { v = ev_voice; clampi(&v, d, 0, KIT_NVOICINGS - 1); ev_voice = v; }
        if (id == KIT_ENC_KNOB4) { kit_song_lock_key(&song, pads[track].tonic, d > 0); update_key(); ev_scale = pads[track].minor ? 1 : 0; }   /* NOTES follows */
    }
    dirty = 1;
}

static int ev_event(const kit_event_t *e)
{
    if (!is_drums() || song_page || help) return 0;
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_ENV) {   /* R-428, R-429 */
        if (ev_page < 0) ev_open();
        else { ev_page = !ev_page; ev_last[0] = 0; ev_lastkey = -1; dirty = 1; }
        return 1;
    }
    if (ev_page < 0) return 0;
    if (e->type == KIT_EV_BTN_UP && (e->id == KIT_BTN_ENV || e->id == KIT_BTN_HOME)) return 1;
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_HOME) { ev_close(); return 1; }
    if (e->type == KIT_EV_BTN_DOWN && (e->id == KIT_BTN_LFO || e->id == KIT_BTN_FX || e->id == KIT_BTN_EDIT)) { ev_close(); return 0; }
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_ALGORITHM) { ev_close(); return 0; }
    if (e->type == KIT_EV_BTN_DOWN && (e->id == KIT_BTN_OCT_UP || e->id == KIT_BTN_OCT_DOWN)) {
        int v = ev_oct;
        clampi(&v, e->id == KIT_BTN_OCT_UP ? 1 : -1, -3, 3);
        ev_oct = v; dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_BTN_UP && (e->id == KIT_BTN_OCT_UP || e->id == KIT_BTN_OCT_DOWN)) return 1;
    if (e->type == KIT_EV_KEY_DOWN) { ev_key_down(e->id, e->vel); return 1; }
    if (e->type == KIT_EV_KEY_UP) { ev_key_up(e->id); return 1; }
    if (e->type == KIT_EV_ENC && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) { ev_knob(e->id, e->delta); return 1; }
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_SELECT && ev_page == 1) { ev_step += e->delta > 0 ? 1 : -1; if (ev_step < 0) ev_step = 0; dirty = 1; return 1; }
    return 0;
}

/* the keys: lit = plays, full = the tonic, the progression's next chord, the colour held */
static int ev_level(int k)
{
    int w = ev_white(k);
    if (kit_key_held(k)) return KIT_LIGHT_ON;
    if (ev_page == 0) {
        int v, n;
        if (ev_mode == EV_LEVELS) return w < 0 ? KIT_LIGHT_OFF : ev_tune && w == 7 ? KIT_LIGHT_ON : KIT_LIGHT_HALF;
        if (ev_mode == EV_FREE) return KIT_LIGHT_DIM;
        n = ev_note(k, 100, &v);
        if (n < 0) return KIT_LIGHT_OFF;
        if (!kit_scale_has(&KIT_SCALES[ev_scale], pads[track].tonic, n)) return ev_mode == EV_WHITES ? KIT_LIGHT_HALF : KIT_LIGHT_OFF;
        return pmod(n - pads[track].tonic, 12) == 0 ? KIT_LIGHT_ON : KIT_LIGHT_HALF;   /* R-433 */
    }
    if (k == PK_LOCK) return ph_lock[track] != CC_NONE ? KIT_LIGHT_ON : KIT_LIGHT_HALF;
    if (k == PK_NEXT || k == PK_AGAIN) return KIT_LIGHT_HALF;
    if (PH_BLACK[k] >= 0) return ph_held_colour() == PH_BLACK[k] ? KIT_LIGHT_ON : KIT_LIGHT_DIM;
    if (w < 0) return KIT_LIGHT_OFF;
    return ph_pad_deg(k) == EV_PROGS[ev_prog].d[ev_step % EV_PROGS[ev_prog].n] ? KIT_LIGHT_ON : KIT_LIGHT_HALF;
}
static void ev_lights(void)
{
    int k;
    for (k = 0; k < KIT_NKEYS; k++) kit_key_light(k, ev_level(k));
}

static void ev_chord_label(int d, char *out)    /* degree d's chord, short: "Fm", "Ab", "Ddim", "C5" (CHORD K1) */
{
    int pcs[8], t3, t5;
    char *q;
    ph_deg_notes(d, CC_NONE, pcs);
    t3 = pmod(pcs[1] - pcs[0], 12); t5 = pmod(pcs[2] - pcs[0], 12);
    q = cat(out, kit_note_name_in_key(pmod(pcs[0], 12) + 60, pads[track].tonic, pads[track].minor, KIT_NAMES_LETTERS));
    if (ev_base == 2) cat(q, "5");
    else if (t3 == 3 && t5 == 6) cat(q, "dim");
    else if (t3 == 3) cat(q, "m");
}
/* #120: a scale's name short enough for its dial: "pentatonic" as "pent.", "dominant" as "dom." (Minor pent.) */
static void ev_scale_short(char *out, const char *n)
{
    static const char *const LONG[2] = { "pentatonic", "dominant" }, *const SHORT[2] = { "pent.", "dom." };
    int k, m;
    while (*out) out++;
    while (*n) {
        for (k = 0; k < 2; k++) {
            for (m = 0; LONG[k][m] && n[m] == LONG[k][m]; m++) ;
            if (!LONG[k][m]) break;
        }
        if (k < 2) { const char *s = SHORT[k]; while (*s) *out++ = *s++; n += m; }
        else *out++ = *n++;
    }
    *out = 0;
}
static void draw_env(void)
{
    static const char *const LB[2][4] = { { "MODE", "KEY", "SCALE", "SOUNDS" }, { "CHORD", "PROGRESS.", "VOICING", "SCALE" } };
    kit_color_t col = KIT_RGB(255, 158, 203);
    char val[4][16], s[48], *q;
    int i, k, pct[4] = { 0, 0, 0, 0 }, on[4] = { 1, 1, 1, 1 }, ww = 14, x0 = 8, ky = ev_page ? 82 : 58, kh = ev_page ? 50 : 70;
    int note = KIT_DRUM_LO + ev_pad;
    kit_clear(DE_BG);
    q = cat_int(cat(s, kit_note_name(note, KIT_NAMES_LETTERS)), kit_octave(note));
    cat(cat(q, "  "), dr_title(track, ev_pad));
    kit_text(6, 4, s, KIT_FONT_SMALL, KIT_ALIGN_LEFT, DE_INK);
    kit_text(234, 7, ev_page ? "CHORDS" : "NOTES", KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, col);
    for (i = 0; i < 2; i++) kit_rect(6 + 114 * i, 25, 110, 3, i == ev_page ? col : DE_GRID);
    kit_rect_outline(4, 34, 232, 120, 1, DE_GRID);
    if (ev_page == 0 && ev_mode == EV_LEVELS) cat(s, ev_tune ? "A semitone a key" : "Soft to loud");
    else {
        q = cat(s, kit_note_name(pads[track].tonic + 60, KIT_NAMES_LETTERS));
        q = cat(cat(q, " "), ev_page ? (pads[track].minor ? "minor" : "major") : KIT_SCALES[ev_scale].name);
        if (ev_page) cat(cat(q, "  "), EV_PROGS[ev_prog].name);
    }
    kit_text(10, 40, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, DE_DIM);
    if (ev_page == 1) {                         /* the key's seven chords by name, the next one lit (the owner, 2026-11-29) */
        int d, nx = EV_PROGS[ev_prog].d[ev_step % EV_PROGS[ev_prog].n];
        for (d = 0; d < 7; d++) {
            char cn[8];
            int cx = 8 + d * 32;
            cn[0] = 0;
            ev_chord_label(d, cn);
            kit_round_rect(cx, 51, 30, 28, 3, d == nx ? col : KIT_RGB(42, 49, 61));
            kit_text(cx + 15, 53, cn, KIT_FONT_XSMALL, KIT_ALIGN_CENTER, d == nx ? DE_BG : DE_INK);
            kit_text(cx + 15, 68, EV_ROMAN[d], KIT_FONT_TINY, KIT_ALIGN_CENTER, d == nx ? DE_BG : KIT_RGB(170, 176, 192));
        }
    }
    for (k = 0; k < KIT_NKEYS; k++) {           /* the keyboard as it plays: white keys, then the black ones over them */
        int w = ev_white(k), lv = ev_level(k), x;
        char lab[8];
        if (w < 0) continue;
        x = x0 + w * ww;
        kit_rect(x, ky, ww - 1, kh, lv == KIT_LIGHT_ON ? col : lv == KIT_LIGHT_HALF ? KIT_RGB(122, 74, 112) : lv == KIT_LIGHT_DIM ? KIT_RGB(42, 49, 61) : KIT_RGB(22, 27, 36));
        lab[0] = 0;
        if (ev_page == 0) {
            int v, n = ev_note(k, 100, &v);
            if (ev_mode == EV_LEVELS && !ev_tune) cat_int(lab, 100 * (w + 1) / 16);   /* the lab's: % of its level */
            else if (ev_mode == EV_LEVELS) { q = lab; if (w - 7 > 0) q = cat(q, "+"); cat_int(q, w - 7); }
            else if (n >= 0) cat(lab, kit_note_name_in_key(n, pads[track].tonic, pads[track].minor, KIT_NAMES_LETTERS));
        } else if (ph_pad_deg(k) >= 0) cat(lab, EV_ROMAN[ph_pad_deg(k)]);
        else if (k == PK_NEXT) cat(lab, ">");
        else if (k == PK_AGAIN) cat(lab, "=");
        kit_text(x + ww / 2, ky + kh - 12, lab, KIT_FONT_TINY, KIT_ALIGN_CENTER, lv >= KIT_LIGHT_ON && lv != KIT_LIGHT_BREATH ? DE_BG : DE_INK);

        if (k == ev_lastkey) kit_rect_outline(x, ky, ww - 1, kh, 1, DE_INK);
    }
    for (k = 0; k < KIT_NKEYS; k++) {
        int w, lv = ev_level(k), x;
        if (ev_white(k) >= 0) continue;
        w = ev_white(k - 1);
        x = x0 + (w + 1) * ww - 4;
        kit_rect(x, ky, 8, kh / 2, lv == KIT_LIGHT_ON ? col : lv == KIT_LIGHT_HALF ? KIT_RGB(94, 54, 86) : lv == KIT_LIGHT_DIM ? KIT_RGB(58, 47, 85) : KIT_RGB(5, 7, 11));

    }
    kit_text(120, 138, ev_last[0] ? ev_last : ev_page ? "C is I: hold a black key for a colour" : "", ev_last[0] ? KIT_FONT_SMALL : KIT_FONT_TINY, KIT_ALIGN_CENTER, ev_last[0] ? DE_INK : DE_DIM);
    for (i = 0; i < 4; i++) val[i][0] = 0;
    if (ev_page == 0) {
        cat(val[0], EV_MODES[ev_mode]); pct[0] = ev_mode * 100 / 3;
        if (ev_mode == EV_LEVELS) { cat(val[1], ev_tune ? "tune" : "velocity"); pct[1] = ev_tune * 100; on[2] = 0; }
        else {
            cat(val[1], kit_note_name(pads[track].tonic + 60, KIT_NAMES_LETTERS)); pct[1] = pads[track].tonic * 100 / 11;
            ev_scale_short(val[2], KIT_SCALES[ev_scale].name); pct[2] = ev_scale * 100 / (KIT_NSCALES - 1);
        }
        q = cat_int(cat(val[3], kit_note_name(ev_rootnote(), KIT_NAMES_LETTERS)), kit_octave(ev_rootnote()));
        pct[3] = ev_rootnote() * 100 / 127;
        if (!ev_found) on[3] = 1;
    } else {
        cat(val[0], EV_BASES[ev_base]); pct[0] = ev_base * 50;
        cat(val[1], EV_PROGS[ev_prog].name); pct[1] = ev_prog * 100 / (EV_NPROGS - 1);
        cat(val[2], EV_VOICES[ev_voice]); pct[2] = ev_voice * 100 / (KIT_NVOICINGS - 1);
        cat(val[3], pads[track].minor ? "minor" : "major"); pct[3] = pads[track].minor ? 100 : 0;
    }
    for (i = 0; i < 4; i++) {
        const char *lb = LB[ev_page][i];
        if (ev_page == 0 && ev_mode == EV_LEVELS && i == 1) lb = "LEVELS";
        if (ev_page == 0 && ev_mode == EV_LEVELS && i == 2) continue;
        fx_dial(30 + i * 60, lb, val[i], pct[i], on[i] ? DE_KNOB_COL[i] : DE_DIM);
    }
}
