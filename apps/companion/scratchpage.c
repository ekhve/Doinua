/* SPDX-License-Identifier: GPL-3.0-only */
/* SCRATCH (D-321, #314, the scratch lab v5's FM-1 screen): the seventh FX page, Studio only (FM1_FEAT_SCRATCH). The track
 * is a turntable: K1 RECORD (OFF, the factory AHHH or a MY KIT key holding a slice) puts a record on it. Its keys move the
 * hand: a white key holds a pattern (C BABY 1/4, D BABY 1/8, E BABY 1/16, F PHRASE, G GROOVE, A CALL, B CHIRP), a black
 * key pushes the record by hand (C# a flick .. A# a long push; harder, faster), PRESETS is the PLATTER (a detent a click;
 * a held white key gives its fader). SELECT turns between RECORD (K1 RECORD, K2 START, K3 STROKE, K4 VINYL) and FEEL
 * (K1 SWING, K2 HUMAN, K3 HAND speed, K4 the pattern shown). One turntable at a time, and VOCODER or SCRATCH: the one
 * chosen last takes over. Notes played are recorded as any track's, so the scratch plays back in the song. fm1kit
 * scratch.c does the sound. */
#define SP_ORANGE KIT_RGB(255, 159, 67)
#define SP_GROOVE KIT_RGB(38, 42, 56)
#define SP_VINYL KIT_RGB(21, 23, 31)
#define SP_LINE KIT_RGB(58, 64, 84)
#define SP_COLS 104
static int sp_view, sp_track = -1, sp_m, sp_key = -1, sp_ahhh, sp_show = 0, sp_shape_of = -1, sp_shape_sw = -1;
static kit_scratch_t sp_set = { 0, 3, 58, 100, 28, 40, 90 };
static uint8_t sp_pos[SP_COLS] KIT_BIG, sp_fd[SP_COLS] KIT_BIG;   /* (the pool: RAM is full) */
static int16_t sp_trail[SP_COLS] KIT_BIG;
static uint8_t sp_trail_n;
static uint8_t sp_ang[7] KIT_BIG;              /* the mark's last angles (64 a turn): the scratch drawn on the big vinyl */
static uint32_t sp_big_until, sp_knob_until;    /* A (the owner, 2026-12-22): the vinyl fills the screen while you play */
static struct { int8_t slot, track, ahhh; uint8_t idx; int16_t pred; int32_t start, len; } sp_was = { -1, -1, 0, 0, 0, 0, -1 };
static const int8_t SP_SIN[17] = { 0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127 };

static int sp_sin(int a)                        /* a: 64 a turn; 127 full */
{
    int q = a & 63, s = q < 16 ? SP_SIN[q] : q < 32 ? SP_SIN[32 - q] : q < 48 ? -SP_SIN[q - 32] : -SP_SIN[64 - q];
    return s;
}

static int sp_has(int m, int k) { return vp_has(m, k); }   /* MY KIT m's key k holds a slice (vocoderpage.c) */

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
    int on = sp_track >= 0 && (sp_ahhh || sp_has(sp_m, sp_key)), t = on ? sp_track : -1;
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

static void sp_knob(int knob, int d)
{
    int v;
    if (sp_view == 0) {
        if (knob == 0) {
            int n = 1, m, k;
            for (m = 1; m <= DR_NMY; m++) for (k = 0; k < KIT_DRUM_PADS; k++) n += sp_has(m, k);
            v = sp_index();
            clampi(&v, d, 0, n);
            sp_choose(v);
            sp_sync();
            return;
        }
        if (knob == 1) { v = sp_set.start; clampi(&v, d * 2, 0, 100); sp_set.start = (uint8_t)v; }
        else if (knob == 2) { v = sp_set.stroke; clampi(&v, d, 1, 10); sp_set.stroke = (uint8_t)v; }
        else { v = sp_set.vinyl; clampi(&v, d * 5, 0, 100); sp_set.vinyl = (uint8_t)v; }
    } else {
        if (knob == 0) { v = sp_set.swing; clampi(&v, d, 50, 75); sp_set.swing = (uint8_t)v; }
        else if (knob == 1) { v = sp_set.human; clampi(&v, d * 5, 0, 100); sp_set.human = (uint8_t)v; }
        else if (knob == 2) { v = sp_set.hand; clampi(&v, d * 2, 5, 60); sp_set.hand = (uint8_t)v; }
        else { clampi(&sp_show, d, 0, KIT_SCRATCH_PATTERNS - 1); return; }
    }
    kit_scratch_set(&sp_set);
}

static int sp_event(const kit_event_t *e)
{
    if (e->type != KIT_EV_ENC) return 0;        /* the keys play the turntable */
    if (e->id == KIT_ENC_SELECT) { sp_view = !sp_view; sp_knob_until = kit_ms() + 1500; dirty = 1; return 1; }
    if (e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) { sp_knob_until = kit_ms() + 1500; sp_knob(e->id - KIT_ENC_KNOB1, e->delta); dirty = 1; return 1; }
    return 0;
}

static void sp_frame(void)
{
    kit_scratch_meter_t m;
    static int was;
    int on;
    sp_sync();
    if (fx_page != FXP_SCRATCH) return;
    on = kit_scratch_meter(&m);
    if (on) {
        if (m.pattern >= 0) sp_show = m.pattern;
        {   /* playing (a key held, a push, the platter) shows the big vinyl; a new press brings it back over the knobs */
            static int8_t was_p = -1; static uint8_t was_m;
            if (sp_track == track && (m.pattern >= 0 || m.mode >= 2)) {
                if (m.pattern != was_p || (m.mode != was_m && m.mode >= 2)) sp_knob_until = 0;
                sp_big_until = kit_ms() + 1000;
            }
            was_p = m.pattern; was_m = m.mode;
        }
        { int i; for (i = 6; i > 0; i--) sp_ang[i] = sp_ang[i - 1]; sp_ang[0] = (uint8_t)((m.hand * 64 * 111 / 10000 - 16) & 63); }
        if (sp_trail_n < SP_COLS) sp_trail[sp_trail_n++] = m.hand;
        else { int i; for (i = 1; i < SP_COLS; i++) sp_trail[i - 1] = sp_trail[i]; sp_trail[SP_COLS - 1] = m.hand; }
    }
    if (on || on != was || (sp_big_until && (int32_t)(kit_ms() - sp_big_until) < 100)) dirty = 1;             /* the record, the hand and the fader move while it plays */
    was = on;
}

static int fx_dial_up;
static void fx_dial(int cx, const char *label, const char *value, int percent, kit_color_t col);   /* soundfx.c */
static const kit_color_t SP_KNOB[4] = { KIT_RGB(255, 107, 107), KIT_RGB(255, 209, 102), KIT_RGB(83, 214, 232), KIT_RGB(199, 155, 255) };
static const char *const SP_KEYS[KIT_SCRATCH_PATTERNS] = { "1/4", "1/8", "1/16", "PHR", "GRV", "CALL", "CHRP" };

static void sp_draw_big(const kit_scratch_meter_t *m, int live, int held)
{
    int i, k;
    kit_clear(FX_BG);
    kit_text(8, 2, "FX  RECORD", KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FX_DIM);
    kit_text(232, 2, "SCRATCH", KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, FX_INK);
    if (live) { kit_rect(112, 0, 40, 14, FX_ORANGE); kit_text(132, 2, "LIVE", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, FX_BG); }
    kit_circle(120, 110, 88, SP_VINYL);
    for (i = 85; i > 34; i -= 5) { kit_circle(120, 110, i, SP_GROOVE); kit_circle(120, 110, i - 1, SP_VINYL); }
    kit_circle(120, 110, 30, FX_PINK);
    kit_circle(120, 110, 3, FX_BG);
    for (k = 6; k >= 0; k--) {                  /* the scratch: the mark, and where it was, fading */
        int cs = sp_sin(sp_ang[k] + 16), sn = sp_sin(sp_ang[k]), w = k ? 1 : 2, j;
        kit_color_t c = k ? KIT_RGB(70 + (6 - k) * 20, 74 + (6 - k) * 20, 86 + (6 - k) * 20) : FX_INK;
        for (j = -w + 1; j < w; j++) {
            kit_line(120 + cs * 33 / 127 + j, 110 + sn * 33 / 127, 120 + cs * 85 / 127 + j, 110 + sn * 85 / 127, c);
            kit_line(120 + cs * 33 / 127, 110 + sn * 33 / 127 + j, 120 + cs * 85 / 127, 110 + sn * 85 / 127 + j, c);
        }
    }
    kit_text(120, 92, live && !held ? "HAND" : SP_KEYS[sp_show], KIT_FONT_XSMALL, KIT_ALIGN_CENTER, FX_BG);
    kit_text(8, 206, live && !held ? "BY HAND" : m->mode == 2 && !held ? "PUSH" : kit_scratch_name(sp_show), KIT_FONT_SMALL, KIT_ALIGN_LEFT, FX_ORANGE);
    kit_rect(140, 208, 92, 1, FX_GRID); kit_rect(140, 221, 92, 1, FX_GRID);
    kit_rect(140, 208, 1, 14, FX_GRID); kit_rect(231, 208, 1, 14, FX_GRID);
    if (m->fader) kit_rect(142, 210, 89 * m->fader / 255, 10, FX_ORANGE);
}

static void sp_draw(void)
{
    char v[4][12];
    const char *lab[4];
    int pc[4], i, n = 1, m2, k2;
    kit_scratch_meter_t m;
    int here = sp_track == track && (sp_ahhh || sp_has(sp_m, sp_key)), on = here && kit_scratch_meter(&m);
    int live = on && m.mode == 3, held = on && m.pattern >= 0, p = sp_show, x0 = 76, x1 = 232, y0 = 92, y1 = 146;
    if (!on) { m.hand = 0; m.fader = 0; m.phase = 0; m.mode = 0; }
    if (here && sp_big_until && (int32_t)(kit_ms() - sp_big_until) < 0 && (int32_t)(kit_ms() - sp_knob_until) >= 0) { sp_draw_big(&m, live, held); return; }
    kit_clear(FX_BG);
    kit_text(8, 2, sp_view ? "FX  FEEL" : "FX  RECORD", KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FX_DIM);
    kit_text(232, 2, "SCRATCH", KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, FX_INK);
    if (live) { kit_rect(112, 0, 40, 14, FX_ORANGE); kit_text(132, 2, "LIVE", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, FX_BG); }
    /* the record: grooves, the label, the mark turning with the hand */
    kit_circle(36, 119, 30, SP_VINYL);
    for (i = 27; i > 12; i -= 4) { kit_circle(36, 119, i, SP_GROOVE); kit_circle(36, 119, i - 1, SP_VINYL); }
    kit_circle(36, 119, 9, here ? FX_PINK : FX_DIM);
    kit_circle(36, 119, 2, FX_BG);
    {
        int ang = m.hand * 64 * 111 / 10000 - 16, cs = sp_sin(ang + 16), sn = sp_sin(ang), k;
        for (k = -1; k <= 1; k++)
            kit_line(36 + cs * 10 / 127 + k, 119 + sn * 10 / 127, 36 + cs * 28 / 127 + k, 119 + sn * 28 / 127, FX_INK);
    }
    /* the pattern: the hand over one turn of it, bright where the fader is open; or the hand's trail on the platter */
    kit_rect(x0, y0, x1 - x0 + 1, 1, FX_GRID); kit_rect(x0, y1, x1 - x0 + 1, 1, FX_GRID);
    kit_rect(x0, y0, 1, y1 - y0, FX_GRID); kit_rect(x1, y0, 1, y1 - y0, FX_GRID);
    if (sp_shape_of != p || sp_shape_sw != sp_set.swing) {
        kit_scratch_shape(p, sp_pos, sp_fd, SP_COLS);
        sp_shape_of = p; sp_shape_sw = sp_set.swing;
    }
    {
        int beats = p == 1 || p == 2 || p == 6 ? 1 : 4;
        for (i = 1; i < beats * 4; i++) kit_rect(x0 + (x1 - x0) * i / (beats * 4), y0 + 1, 1, y1 - y0 - 1, i % 4 ? SP_VINYL : FX_GRID);
    }
    if (live) {
        int mx = 5, mn = 0, h = y1 - y0 - 8;
        for (i = 0; i < sp_trail_n; i++) { if (sp_trail[i] > mx) mx = sp_trail[i]; if (sp_trail[i] < mn) mn = sp_trail[i]; }
        for (i = 1; i < sp_trail_n; i++)
            kit_line(x0 + (i - 1) * (x1 - x0) / SP_COLS, y1 - 4 - (sp_trail[i - 1] - mn) * h / (mx - mn), x0 + i * (x1 - x0) / SP_COLS,
                     y1 - 4 - (sp_trail[i] - mn) * h / (mx - mn), m.fader > 127 ? FX_ORANGE : SP_LINE);
    } else
        for (i = 0; i + 1 < SP_COLS; i++) {
            kit_color_t col = sp_fd[i] ? (held ? FX_ORANGE : FX_CYAN) : SP_LINE;
            int xa = x0 + i * (x1 - x0) / SP_COLS, xb = x0 + (i + 1) * (x1 - x0) / SP_COLS;
            int ya = y1 - 4 - sp_pos[i] * (y1 - y0 - 8) / 255, yb = y1 - 4 - sp_pos[i + 1] * (y1 - y0 - 8) / 255;
            kit_line(xa, ya, xb, yb, col);
            kit_line(xa, ya - 1, xb, yb - 1, col);
        }
    if (held && !live) kit_rect(x0 + m.phase * (x1 - x0) / 1000, y0 + 1, 1, y1 - y0 - 1, FX_INK);
    /* what the hand does, and the fader */
    kit_text(8, 152, !here ? "K1: a record" : live && !held ? "BY HAND" : m.mode == 2 ? "PUSH" : kit_scratch_name(p),
             KIT_FONT_SMALL, KIT_ALIGN_LEFT, on ? FX_ORANGE : FX_INK);
    kit_rect(176, 155, 56, 1, FX_GRID); kit_rect(176, 163, 56, 1, FX_GRID);
    kit_rect(176, 155, 1, 9, FX_GRID); kit_rect(231, 155, 1, 9, FX_GRID);
    if (m.fader) kit_rect(178, 157, 52 * m.fader / 255, 5, held || live ? FX_ORANGE : FX_DIM);
    /* the keys: what each does (an octave: white keys the patterns, black keys a push, longer up the octave) */
    for (i = 0; i < 7; i++) {
        int x = 8 + i * 32, lit = held && m.pattern == i;
        kit_rect(x, 172, 31, 35, lit ? FX_ORANGE : i == p ? KIT_RGB(205, 210, 222) : KIT_RGB(150, 156, 172));
        kit_text(x + 15, 194, SP_KEYS[i], KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_BG);
    }
    for (i = 0; i < 6; i++) {
        static const uint8_t LEN[6] = { 1, 2, 0, 3, 4, 6 };
        int x = 8 + i * 32 + 22;
        if (!LEN[i]) continue;
        kit_rect(x, 172, 19, 19, FX_BG);
        kit_rect(x + 4, 188 - LEN[i] * 2, 11, LEN[i] * 2, m.mode == 2 ? FX_ORANGE : FX_PINK);   /* the push's length */
    }
    kit_text(120, 214, "white: pattern   black: push   PRESETS: platter", KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_DIM);
    for (m2 = 1; m2 <= DR_NMY; m2++) for (k2 = 0; k2 < KIT_DRUM_PADS; k2++) n += sp_has(m2, k2);
    for (i = 0; i < 4; i++) v[i][0] = 0;
    if (sp_view == 0) {
        if (!here) cat(v[0], "OFF");
        else if (sp_ahhh) cat(v[0], "AHHH");
        else vp_key_name(v[0], sp_m, sp_key, 0);
        cat(cat_int(v[1], sp_set.start), "%");
        cat_int(v[2], sp_set.stroke);
        cat(cat_int(v[3], sp_set.vinyl), "%");
        lab[0] = "RECORD"; lab[1] = "START"; lab[2] = "STROKE"; lab[3] = "VINYL";
        pc[0] = sp_index() * 100 / n; pc[1] = sp_set.start; pc[2] = (sp_set.stroke - 1) * 100 / 9; pc[3] = sp_set.vinyl;
    } else {
        cat(cat_int(v[0], sp_set.swing), "%");
        cat(cat_int(v[1], sp_set.human), "%");
        cat_int(v[2], sp_set.hand);
        cat(v[3], SP_KEYS[sp_show]);
        lab[0] = "SWING"; lab[1] = "HUMAN"; lab[2] = "HAND"; lab[3] = "PATTERN";
        pc[0] = (sp_set.swing - 50) * 4; pc[1] = sp_set.human; pc[2] = (sp_set.hand - 5) * 100 / 55; pc[3] = sp_show * 100 / 6;
    }
    fx_dial_up = 146;                           /* the knobs on top (the owner, 2026-12-21) */
    for (i = 0; i < 4; i++) fx_dial(30 + i * 60, lab[i], v[i], pc[i], SP_KNOB[i]);
    fx_dial_up = 0;
}
