/* SPDX-License-Identifier: GPL-3.0-only */
/* SCRATCH (D-321, #314; a template since #355 step 3, D-370, the scratch lab v5): Studio only (FM1_FEAT_SCRATCH). A track
 * whose template is SCRATCH is a turntable, chosen in TRACKS like DRUMS. Its sample is the factory AHHH or a MY KIT key
 * holding a slice. SELECT turns between its two play screens, and they stay where you put them:
 *   SET UP: K1 SAMPLE (PRESETS too), K2 START, K3 STROKE, K4 VINYL. A white key holds a pattern (C BABY 1/4, D BABY 1/8,
 *           E BABY 1/16, F PHRASE, G GROOVE, A CALL, B CHIRP), a black key pushes the record by hand (C# a flick .. A# long).
 *   PERFORM: only the record. K1 (or PRESETS) spins it: right forward, left back, as fast as you turn; any key held is the
 *           crossfader (the sound comes through only while one is held, kit_scratch_cut, API 104).
 * EDIT is FEEL: K1 SWING, K2 HUMAN, K3 HAND, K4 the pattern shown, with the pattern as written and as it plays.
 * One turntable at a time, and VOCODER or SCRATCH: the one chosen last takes over. Notes played are recorded as any
 * track's. fm1kit scratch.c does the sound. */
#define SP_SCR KIT_RGB(245, 213, 71)             /* its own yellow (the lab v2: BASS is orange) */
#define SP_GROOVE KIT_RGB(38, 42, 56)
#define SP_VINYL KIT_RGB(21, 23, 31)
#define SP_LINE KIT_RGB(61, 68, 86)
#define SP_BOX KIT_RGB(21, 26, 38)
#define SP_COLS 104
static int sp_view, sp_track = -1, sp_m, sp_key = -1, sp_ahhh = 1, sp_show = 1, sp_shape_of = -1, sp_cut = -1;
static kit_scratch_t sp_set = { 10, 3, 58, 40, 28, 40, 90 };
static uint8_t sp_pos[SP_COLS] KIT_BIG, sp_fd[SP_COLS] KIT_BIG;   /* (the pool: RAM is full) */
static int sp_plat, sp_held = -1;                             /* PERFORM: the last turn, + forward, - back (fades) */
static uint32_t sp_plat_at;
static struct { int8_t slot, track, ahhh; uint8_t idx; int16_t pred; int32_t start, len; } sp_was = { -1, -1, 0, 0, 0, 0, -1 };
static const int8_t SP_SIN[17] = { 0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127 };

static int sp_sin(int a)                        /* a: 64 a turn; 127 full */
{
    int q = a & 63, s = q < 16 ? SP_SIN[q] : q < 32 ? SP_SIN[32 - q] : q < 48 ? -SP_SIN[q - 32] : -SP_SIN[64 - q];
    return s;
}

static int sp_has(int m, int k) { return vp_has(m, k); }   /* MY KIT m's key k holds a slice (vocoderpage.c) */

static int sp_here(void) { return is_scratch() && sp_track == track && (sp_ahhh || sp_has(sp_m, sp_key)); }

static int sp_index(void)                       /* 0 OFF, 1 AHHH, 1 + n: the n-th key holding a slice */
{
    int m, k, n = 1;
    if (sp_track != track) return 0;
    if (sp_ahhh) return 1;
    if (!sp_has(sp_m, sp_key)) return 0;
    for (m = 1; m <= DR_NMY; m++)
        for (k = 0; k < KIT_DRUM_PADS; k++)
            if (sp_has(m, k)) { n++; if (m == sp_m && k == sp_key) return n; }
    return 0;
}

static void sp_choose(int i)
{
    int m, k, n = 1;
    if (!i) { if (sp_track == track) sp_track = -1; return; }
    sp_track = track;
    vp_track = -1;                              /* one of VOCODER and SCRATCH (D-321) */
    if (i == 1) { sp_ahhh = 1; return; }
    for (m = 1; m <= DR_NMY; m++)
        for (k = 0; k < KIT_DRUM_PADS; k++)
            if (sp_has(m, k) && ++n == i) { sp_m = m; sp_key = k; sp_ahhh = 0; return; }
}

static void sp_sync(void)                       /* the kit told of a new record or track, once */
{
    int on, t;
    if (sp_track >= 0 && set.role[sp_track] != ROLE_SCRATCH) sp_track = -1;   /* no longer a SCRATCH track */
    if (is_scratch() && sp_track != track) {    /* a SCRATCH track shown takes the turntable (one at a time) */
        sp_track = track;
        vp_track = -1;
        if (!sp_has(sp_m, sp_key)) sp_ahhh = 1;
    }
    if (sp_cut != sp_view) { sp_cut = sp_view; kit_scratch_cut(sp_view == 1); }   /* PERFORM: the keys are the crossfader */
    on = sp_track >= 0 && (sp_ahhh || sp_has(sp_m, sp_key));
    t = on ? sp_track : -1;
    if (vp_track >= 0 && sp_track >= 0) sp_track = -1, on = 0, t = -1;   /* VOCODER chosen since: it took over */
    if (sp_was.track != t) {
        kit_scratch_track(t);
        sp_was.track = (int8_t)t;
        if (t >= 0) vp_was.track = -1;          /* the vocoder let go (the kit) */
    }
    if (on && sp_ahhh) {
        if (!sp_was.ahhh) { kit_scratch_sound(KIT_SCRATCH_AHHH, 0, 0, 0); sp_was.ahhh = 1; sp_was.len = -1; dirty = 1; }
    } else if (on) {
        const dr_pad_t *d = &dr_mykit[sp_m - 1].pads[sp_key];
        if (sp_was.ahhh || sp_was.slot != d->sslot || sp_was.start != d->sstart || sp_was.len != d->slen ||
            sp_was.pred != d->spred || sp_was.idx != d->sidx) {
            kit_ima_t st;
            st.pred = d->spred;
            st.idx = d->sidx;
            kit_scratch_sound(d->sslot, (int)d->sstart, (int)d->slen, &st);
            sp_was.slot = d->sslot; sp_was.start = d->sstart; sp_was.len = d->slen; sp_was.pred = d->spred;
            sp_was.idx = d->sidx; sp_was.ahhh = 0;
            dirty = 1;
        }
    }
    if (sp_set.bpm != song.bpm) { sp_set.bpm = (uint16_t)song.bpm; kit_scratch_set(&sp_set); }
}

static int sp_count(void)                        /* the samples: AHHH, then every MY KIT key holding a slice */
{
    int n = 1, m, k;
    for (m = 1; m <= DR_NMY; m++) for (k = 0; k < KIT_DRUM_PADS; k++) n += sp_has(m, k);
    return n;
}

static void sp_knob(int knob, int d)            /* SET UP */
{
    int v;
    if (knob == 0) { v = sp_index(); clampi(&v, d, 1, sp_count()); sp_choose(v); sp_sync(); return; }
    if (knob == 1) { v = sp_set.start; clampi(&v, d * 2, 0, 100); sp_set.start = (uint8_t)v; }
    else if (knob == 2) { v = sp_set.stroke; clampi(&v, d, 1, 10); sp_set.stroke = (uint8_t)v; }
    else { v = sp_set.vinyl; clampi(&v, d * 5, 0, 100); sp_set.vinyl = (uint8_t)v; }
    kit_scratch_set(&sp_set);
}

static void sp_feel_knob(int knob, int d)       /* EDIT: FEEL */
{
    int v;
    if (knob == 0) { v = sp_set.swing; clampi(&v, d, 50, 75); sp_set.swing = (uint8_t)v; }
    else if (knob == 1) { v = sp_set.human; clampi(&v, d * 5, 0, 100); sp_set.human = (uint8_t)v; }
    else if (knob == 2) { v = sp_set.hand; clampi(&v, d * 2, 5, 60); sp_set.hand = (uint8_t)v; }
    else { clampi(&sp_show, d, 0, KIT_SCRATCH_PATTERNS - 1); dirty = 1; return; }
    kit_scratch_set(&sp_set);
    dirty = 1;
}

static void sp_spin(int d)                      /* PERFORM: the knob turns the record */
{
    if (sp_track == track) kit_scratch_platter(d);
    sp_plat = d;
    sp_plat_at = kit_ms();
}

/* the play screens' knobs, SELECT and PRESETS (the keys play through the track) */
static int sp_event(const kit_event_t *e)
{
    if (is_scratch() && (e->type == KIT_EV_KEY_DOWN || e->type == KIT_EV_KEY_UP)) {   /* which black key pushes (drawn lit) */
        static const int8_t BLACK[12] = { -1, 0, -1, 1, -1, -1, 3, -1, 4, -1, 5, -1 };   /* by the white key before it */
        int b = BLACK[(key_note(e->id) % 12 + 12) % 12];
        if (e->type == KIT_EV_KEY_DOWN) { if (b >= 0) sp_held = b; } else if (b == sp_held) sp_held = -1;
        return 0;
    }
    if (!is_scratch() || e->type != KIT_EV_ENC) return 0;
    if (e->id == KIT_ENC_SELECT) { sp_view = !sp_view; sp_plat = 0; sp_sync(); dirty = 1; return 1; }
    if (e->id == KIT_ENC_PRESETS || e->id == KIT_ENC_KNOB1) {
        if (sp_view) sp_spin(e->delta); else sp_knob(0, e->delta);
        dirty = 1;
        return 1;
    }
    if (e->id >= KIT_ENC_KNOB2 && e->id <= KIT_ENC_KNOB4) {
        if (!sp_view) sp_knob(e->id - KIT_ENC_KNOB1, e->delta);
        dirty = 1;
        return 1;
    }
    return 0;
}

static void sp_frame(void)
{
    kit_scratch_meter_t m;
    static int was;
    int on;
    sp_sync();
    if (!is_scratch()) return;
    on = kit_scratch_meter(&m);
    if (on && m.pattern >= 0) sp_show = m.pattern;
    if (sp_plat && kit_ms() - sp_plat_at > 250u) { sp_plat = 0; dirty = 1; }   /* it stops when you stop */
    if (on || on != was) dirty = 1;             /* the record and the fader move while it plays */
    was = on;
}

/* ---- the screens (the lab v5) ---- */
static int fx_dial_up;
static void fx_dial(int cx, const char *label, const char *value, int percent, kit_color_t col);   /* soundfx.c */
static const kit_color_t SP_KNOB[4] = { KIT_RGB(255, 107, 107), KIT_RGB(255, 209, 102), KIT_RGB(111, 214, 255), KIT_RGB(199, 155, 255) };
static const char *const SP_KEYS[KIT_SCRATCH_PATTERNS] = { "1/4", "1/8", "1/16", "PHR", "GRV", "CALL", "CHRP" };

static void sp_head(const char *page, int n, int sel)   /* the one top: the name, the page, a bar each page */
{
    int i, w = (228 - (n - 1) * 4) / n;
    kit_clear(FX_BG);
    kit_text(6, 4, "SCRATCH", KIT_FONT_SMALL, KIT_ALIGN_LEFT, FX_INK);
    kit_text(234, 7, page, KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, SP_SCR);
    for (i = 0; i < n; i++) kit_rect(6 + i * (w + 4), 25, w, 3, i == sel ? SP_SCR : FX_GRID);
}

static void sp_sample_name(char *v, int full)   /* "AHHH", "MY KIT 1 . A4" (full) or "1 A4" (a dial) */
{
    v[0] = 0;
    if (!sp_here() && sp_track != track && !full) cat(v, "OFF");
    else if (sp_ahhh || !sp_has(sp_m, sp_key)) cat(v, "AHHH");
    else if (!full) vp_key_name(v, sp_m, sp_key, 0);
    else {
        char *e = cat_int(cat(v, "MY KIT "), sp_m);
        cat_int(cat(cat(e, " . "), kit_note_name(KIT_DRUM_LO + sp_key, KIT_NAMES_LETTERS)), kit_octave(KIT_DRUM_LO + sp_key));
    }
}

static void sp_row_name(char *s)                /* a SCRATCH track's row in TRACKS */
{
    char v[20];
    sp_sample_name(v, 1);
    cat(cat(s, "Sample: "), v);
}

static void sp_vinyl(int cx, int cy, int r, int ang)   /* the record, its grooves, the label and the hand's line */
{
    int q, k, step = r / 11 < 3 ? 3 : r / 11, cs = sp_sin(ang + 16), sn = sp_sin(ang), w = r > 40 ? 1 : 0;
    kit_circle(cx, cy, r, SP_VINYL);
    for (q = r - 1; q > r * 38 / 100; q -= step) { kit_circle(cx, cy, q, SP_GROOVE); kit_circle(cx, cy, q - 1, SP_VINYL); }
    kit_circle(cx, cy, r * 3 / 10, SP_SCR);
    kit_rect(cx - 1, cy - 1, 3, 3, FX_BG);
    for (k = -w; k <= w + 1; k++) {
        kit_line(cx + cs * r * 32 / 12700 + k, cy + sn * r * 32 / 12700, cx + cs * r * 98 / 12700 + k, cy + sn * r * 98 / 12700, FX_INK);
        kit_line(cx + cs * r * 32 / 12700, cy + sn * r * 32 / 12700 + k, cx + cs * r * 98 / 12700, cy + sn * r * 98 / 12700 + k, FX_INK);
    }
}

static int sp_angle(const kit_scratch_meter_t *m) { return m->hand * 64 * 111 / 10000 - 16; }

static void sp_draw(void)                       /* the play screens: SET UP and PERFORM */
{
    char v[4][16];
    int i, on, x0 = 70, y0 = 46, y1 = 90;
    kit_scratch_meter_t m;
    on = sp_here() && kit_scratch_meter(&m);
    if (!on) { m.hand = 0; m.fader = 0; m.mode = 0; m.pattern = -1; m.phase = 0; }
    sp_head(sp_view ? "PERFORM" : "SET UP", 2, sp_view);
    char full[20];
    for (i = 0; i < 4; i++) v[i][0] = 0;
    sp_sample_name(v[0], 0);
    sp_sample_name(full, 1);
    if (!sp_view) {
        sp_vinyl(34, 68, 26, sp_angle(&m));
        kit_round_rect(68, 42, 166, 52, 4, SP_BOX);
        if (sp_shape_of != sp_show) { kit_scratch_shape(sp_show, sp_pos, sp_fd, SP_COLS); sp_shape_of = sp_show; }
        for (i = 0; i + 1 < SP_COLS; i++) {     /* the hand over the pattern */
            int xa = x0 + i * 160 / SP_COLS, xb = x0 + (i + 1) * 160 / SP_COLS;
            int ya = y1 - sp_pos[i] * (y1 - y0) / 255, yb = y1 - sp_pos[i + 1] * (y1 - y0) / 255;
            kit_line(xa, ya, xb, yb, FX_CYAN);
            kit_line(xa, ya - 1, xb, yb - 1, FX_CYAN);
        }
        if (m.pattern >= 0) kit_rect(x0 + m.phase * 160 / 1000, 44, 1, 48, FX_INK);
        {
            char s[32];
            cat(cat(s, "Sample: "), full);
            kit_text(8, 102, s, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, SP_SCR);
            cat(m.pattern < 0 ? cat(s, "PATTERN ") : s, kit_scratch_name(sp_show));
            kit_text(234, 102, s, KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, m.pattern < 0 ? FX_DIM : SP_SCR);
        }
        for (i = 0; i < 7; i++) {               /* the keys: white the patterns, black the pushes (lit: the one held) */
            int x = 6 + i * 326 / 10;
            kit_rect(x, 120, 31, 30, m.pattern == i ? SP_SCR : KIT_RGB(201, 206, 216));
            kit_text(x + 15, 136, SP_KEYS[i], KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_BG);
        }
        for (i = 0; i < 7; i++) {
            int x = 6 + (i + 1) * 326 / 10 - 8, push = m.mode == 2 && sp_held == i;
            if (i == 2 || i >= 6) continue;
            kit_rect(x, 120, 16, 14, push ? SP_SCR : KIT_RGB(34, 38, 52));
            kit_rect(x + 4, 125, 8, 4, push ? FX_BG : FX_PINK);
        }
        kit_text(120, 152, "white: a pattern  black: a push  SELECT: PERFORM", KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_DIM);
        cat(cat_int(v[1], sp_set.start), "%");
        cat_int(v[2], sp_set.stroke);
        cat(cat_int(v[3], sp_set.vinyl), "%");
        {
            static const char *const LAB[4] = { "SAMPLE", "START", "STROKE", "VINYL" };
            int pc[4];
            pc[0] = sp_count() > 1 ? (sp_index() - 1) * 100 / (sp_count() - 1) : 0;
            pc[1] = sp_set.start; pc[2] = (sp_set.stroke - 1) * 100 / 9; pc[3] = sp_set.vinyl;
            for (i = 0; i < 4; i++) fx_dial(30 + i * 60, LAB[i], v[i], pc[i], SP_KNOB[i]);
        }
        return;
    }
    /* PERFORM (the lab v5, the owner's idea): only the record; the knob spins it, a held key is the crossfader */
    sp_vinyl(120, 112, 62, sp_angle(&m));
    {
        int len = sp_plat < 0 ? -sp_plat : sp_plat, a, r;
        len = len * 64 * 25 / 628;               /* .25 rad a detent .. */
        if (len > 26) len = 26;                  /* .. at most 2.6 rad (64ths of a turn) */
        if (!sp_plat) len = 0;
        for (a = 0; a < len; a++)
            for (r = 68; r <= 71; r++) {
                int a0 = sp_plat > 0 ? -16 + a : -16 - a, a1 = sp_plat > 0 ? a0 + 1 : a0 - 1;
                kit_line(120 + sp_sin(a0 + 16) * r / 127, 112 + sp_sin(a0) * r / 127, 120 + sp_sin(a1 + 16) * r / 127, 112 + sp_sin(a1) * r / 127, SP_SCR);
            }
        if (len) {                               /* the arrow's head */
            int ae = sp_plat > 0 ? -16 + len : -16 - len, d = sp_plat > 0 ? 16 : -16, j;
            int x = 120 + sp_sin(ae + 16) * 70 / 127, y = 112 + sp_sin(ae) * 70 / 127;
            int tx = x + sp_sin(ae + d + 16) * 8 / 127, ty = y + sp_sin(ae + d) * 8 / 127;
            for (j = -6; j <= 6; j++)
                kit_line(x + sp_sin(ae + 16) * j / 127, y + sp_sin(ae) * j / 127, tx, ty, SP_SCR);
        }
    }
    kit_text(8, 184, sp_plat > 0 ? "FORWARD" : sp_plat < 0 ? "BACK" : "", KIT_FONT_XSMALL, KIT_ALIGN_LEFT, SP_SCR);
    kit_text(232, 184, full, KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, FX_DIM);
    {
        int open = m.fader > 127;
        kit_round_rect(20, 202, 200, 14, 7, SP_BOX);
        kit_round_rect(open ? 20 : 120, 202, 100, 14, 7, open ? SP_SCR : KIT_RGB(44, 50, 71));
        kit_text(120, 222, open ? "SOUND ON" : "hold a key: sound on", KIT_FONT_TINY, KIT_ALIGN_CENTER, open ? SP_SCR : FX_DIM);
    }
}

static void sp_draw_feel(void)                  /* EDIT: FEEL, the pattern as written (dim) and as it plays (yellow) */
{
    char v[4][12];
    int i, b, pass, p = sp_show, sw = (sp_set.swing - 50) * 4, hu = sp_set.human, h = (sp_set.hand - 5) * 100 / 55;
    sp_head("FEEL", 1, 0);
    kit_round_rect(8, 40, 224, 110, 6, SP_BOX);
    for (b = 0; b <= 4; b++) kit_rect(12 + b * 54, 44, 1, 102, b % 2 ? KIT_RGB(31, 36, 51) : KIT_RGB(44, 50, 71));
    if (sp_shape_of != p) { kit_scratch_shape(p, sp_pos, sp_fd, SP_COLS); sp_shape_of = p; }
    for (pass = 0; pass < 2; pass++) {
        int px = 0, py = 0;
        for (i = 0; i <= 216; i++) {            /* two turns of the pattern across the box */
            int t = i * 1000 / 108, beat = t * 4 / 1000, ph = t * 4 % 1000, tt, c, y;   /* t: thousandths of a turn, 0..2000 */
            if (pass && beat % 2) { ph += sw * (1000 - ph) / 200; if (ph > 1000) ph = 1000; }   /* SWING: every second move late */
            tt = pass ? (beat * 1000 + ph) / 4 : t;
            c = tt % 1000 * SP_COLS / 1000;
            y = sp_pos[c];
            if (pass) y = y * (40 + h * 60 / 100) / 100 + sp_sin(i * 377 / 108) * hu * 15 / 12700;   /* HAND: how high; HUMAN: a wobble */
            y = 140 - y * 90 / 255;
            if (i) {
                kit_line(12 + px, py, 12 + i, y, pass ? SP_SCR : SP_LINE);
                if (pass) { kit_line(12 + px, py - 1, 12 + i, y - 1, SP_SCR); kit_line(12 + px, py + 1, 12 + i, y + 1, SP_SCR); }
            }
            px = i; py = y;
        }
    }
    kit_text(120, 152, "SWING: late moves  HUMAN: a wobble  HAND: how high", KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_DIM);
    for (i = 0; i < 4; i++) v[i][0] = 0;
    cat(cat_int(v[0], sp_set.swing), "%");
    cat(cat_int(v[1], sp_set.human), "%");
    cat_int(v[2], sp_set.hand);
    cat(v[3], SP_KEYS[p]);
    {
        static const char *const LAB[4] = { "SWING", "HUMAN", "HAND", "PATTERN" };
        int pc[4];
        pc[0] = (sp_set.swing - 50) * 4; pc[1] = sp_set.human; pc[2] = h; pc[3] = p * 100 / 6;
        for (i = 0; i < 4; i++) fx_dial(30 + i * 60, LAB[i], v[i], pc[i], SP_KNOB[i]);
    }
}
