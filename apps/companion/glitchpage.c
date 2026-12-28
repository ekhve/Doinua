/* SPDX-License-Identifier: GPL-3.0-only */
/* GLITCH (D-313, docs/labs/glitch-lab.html v4): the fifth FX page, Studio only (FM1_FEAT_GLITCH). SELECT switches its
 * two views: PATTERN, where the 16 white keys are the 16 steps of a bar and each step gets a move (hold steps, turn
 * SELECT), and PLAY, where they are 16 effects you hold. K2 PATTERN turns through patterns that work, then past the last
 * one each click rolls the dice. The first six black keys switch tracks in and out; K3 TRACKS turns through sets. The
 * pattern keeps playing after the page closes; what you hold stops when you let go. fm1kit does the sound (glitch.c). */
#define GP_GREEN KIT_RGB(139, 227, 139)
#define GP_LIT KIT_RGB(58, 65, 96)
#define GP_BAR KIT_RGB(44, 51, 80)
enum { GG_REP, GG_TAPE, GG_TONE, GG_NONE };
static const kit_color_t GP_COL[] = { KIT_RGB(111, 214, 255), KIT_RGB(255, 122, 89), KIT_RGB(255, 107, 154), KIT_RGB(34, 39, 58) };
static const struct { const char *name, *full; uint8_t g; } GP_MOVES[KIT_GL_NMOVES] = {
    { ".", "AS PLAYED", GG_NONE }, { "CUT", "CUT", GG_TAPE }, { "x2", "REPEAT x2", GG_REP }, { "x3", "REPEAT x3", GG_REP },
    { "x4", "REPEAT x4", GG_REP }, { "x8", "REPEAT x8", GG_REP }, { "GRN", "GRAIN", GG_REP }, { "<>", "SHUFFLE", GG_REP },
    { "OCT+", "OCTAVE UP", GG_REP }, { "OCT-", "OCTAVE DOWN", GG_TAPE }, { "REV", "REVERSE", GG_TAPE },
    { "STOP", "TAPE STOP", GG_TAPE }, { "CRSH", "BITCRUSH", GG_TONE }, { "DOWN", "DOWNSAMPLE", GG_TONE },
    { "LP", "LOW-PASS", GG_TONE }, { "GATE", "GATE", GG_TONE }, { "BAND", "BAND", GG_TONE }, { "MP3", "CODEC", GG_TONE },
};
/* PLAY's 16 punch-ins on the white keys F3..G5: a move (one at a time, the newest) or a tone (any, on top) */
static const struct { const char *name, *full, *key; uint8_t g, move, tone; } GP_FX[16] = {
    { "1/4", "REPEAT 1/4", "F3", GG_REP, KIT_GP_R4, 0 }, { "1/8", "REPEAT 1/8", "G3", GG_REP, KIT_GP_R8, 0 },
    { "1/16", "REPEAT 1/16", "A3", GG_REP, KIT_GP_R16, 0 }, { "1/32", "REPEAT 1/32", "B3", GG_REP, KIT_GP_R32, 0 },
    { "1/8T", "TRIPLETS", "C4", GG_REP, KIT_GP_R8T, 0 }, { "RISE", "RISER", "D4", GG_REP, KIT_GP_RISE, 0 },
    { "GATE", "GATE 1/16", "E4", GG_TONE, 0, KIT_GT_GATE }, { "STOP", "TAPE STOP", "F4", GG_TAPE, KIT_GP_STOP, 0 },
    { "REV", "REVERSE", "G4", GG_TAPE, KIT_GP_REV, 0 }, { "SCRT", "SCRATCH", "A4", GG_TAPE, KIT_GP_SCRATCH, 0 },
    { "CRSH", "BITCRUSH", "B4", GG_TONE, 0, KIT_GT_CRUSH }, { "DOWN", "DOWNSAMPLE", "C5", GG_TONE, 0, KIT_GT_DOWN },
    { "LP-", "LOW SWEEP", "D5", GG_TONE, 0, KIT_GT_LPSWEEP }, { "HP+", "HIGH SWEEP", "E5", GG_TONE, 0, KIT_GT_HPSWEEP },
    { "OCT-", "HALF SPEED", "F5", GG_TAPE, KIT_GP_OCT, 0 }, { "ROBO", "ROBOT", "G5", GG_REP, KIT_GP_ROBOT, 0 },
};
static const uint8_t GP_WHITE[16] = { 0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26 };   /* F3..G5 */
static const uint8_t GP_BLACK[6] = { 1, 3, 5, 8, 10, 13 };   /* the first six black keys: the six tracks */
/* patterns that work (the lab's PRESETS): steps 1..16 as "move:arg" pairs, where they play */
typedef struct { const char *name; uint8_t where; uint8_t n; uint8_t s[10][3]; } gp_preset_t;   /* {step 1..16, move, arg} */
static const gp_preset_t GP_PRESETS[] = {
    { "TURNAROUND", KIT_GL_WHERE_TURN, 7, { {9, KIT_GL_X2}, {11, KIT_GL_REVERSE}, {12, KIT_GL_X4}, {13, KIT_GL_SHUFFLE, 5},
        {14, KIT_GL_X8}, {15, KIT_GL_GRAIN}, {16, KIT_GL_STOP} } },
    { "BAR-END FILL", KIT_GL_WHERE_END, 4, { {13, KIT_GL_X3}, {14, KIT_GL_REVERSE}, {15, KIT_GL_X8}, {16, KIT_GL_CUT} } },
    { "MACHINE GUN", KIT_GL_WHERE_BAR, 5, { {8, KIT_GL_X4}, {13, KIT_GL_X4}, {14, KIT_GL_X8}, {15, KIT_GL_X8}, {16, KIT_GL_CUT} } },
    { "ROLLS", KIT_GL_WHERE_BAR, 5, { {4, KIT_GL_X3}, {8, KIT_GL_X4}, {12, KIT_GL_X3}, {14, KIT_GL_X8}, {16, KIT_GL_X4} } },
    { "REARRANGED", KIT_GL_WHERE_BAR, 7, { {2, KIT_GL_SHUFFLE, 4}, {4, KIT_GL_SHUFFLE, 0}, {6, KIT_GL_SHUFFLE, 8},
        {10, KIT_GL_SHUFFLE, 2}, {12, KIT_GL_SHUFFLE, 6}, {14, KIT_GL_SHUFFLE, 10}, {16, KIT_GL_SHUFFLE, 12} } },
    { "CHOP & FLIP", KIT_GL_WHERE_2ND, 6, { {3, KIT_GL_REVERSE}, {6, KIT_GL_SHUFFLE, 1}, {7, KIT_GL_X2}, {11, KIT_GL_REVERSE},
        {14, KIT_GL_SHUFFLE, 9}, {15, KIT_GL_X4} } },
    { "OCTAVE JUMPS", KIT_GL_WHERE_BAR, 5, { {3, KIT_GL_OCT_UP}, {7, KIT_GL_OCT_DOWN}, {11, KIT_GL_OCT_UP}, {15, KIT_GL_OCT_UP},
        {16, KIT_GL_OCT_UP} } },
    { "HALF-TIME DROP", KIT_GL_WHERE_TURN, 8, { {9, KIT_GL_OCT_DOWN}, {10, KIT_GL_OCT_DOWN}, {11, KIT_GL_OCT_DOWN},
        {12, KIT_GL_OCT_DOWN}, {13, KIT_GL_LOWPASS}, {14, KIT_GL_LOWPASS}, {15, KIT_GL_STOP}, {16, KIT_GL_STOP} } },
    { "TAPE TRICKS", KIT_GL_WHERE_END, 4, { {13, KIT_GL_REVERSE}, {14, KIT_GL_REVERSE}, {15, KIT_GL_STOP}, {16, KIT_GL_STOP} } },
    { "STOP & GO", KIT_GL_WHERE_2ND, 3, { {8, KIT_GL_STOP}, {9, KIT_GL_CUT}, {16, KIT_GL_STOP} } },
    { "TONE SLICES", KIT_GL_WHERE_BAR, 8, { {2, KIT_GL_BAND, 0}, {4, KIT_GL_BAND, 2}, {6, KIT_GL_BAND, 1}, {8, KIT_GL_BAND, 2},
        {10, KIT_GL_BAND, 0}, {12, KIT_GL_BAND, 1}, {14, KIT_GL_BAND, 2}, {16, KIT_GL_BAND, 1} } },
    { "BAD MP3", KIT_GL_WHERE_BAR, 8, { {5, KIT_GL_MP3}, {6, KIT_GL_MP3}, {11, KIT_GL_CRUSH}, {12, KIT_GL_DOWN}, {13, KIT_GL_MP3},
        {14, KIT_GL_MP3}, {15, KIT_GL_BAND, 2}, {16, KIT_GL_CUT} } },
    { "GRIT GATES", KIT_GL_WHERE_BAR, 5, { {4, KIT_GL_GATE}, {8, KIT_GL_CRUSH}, {12, KIT_GL_GATE}, {14, KIT_GL_DOWN}, {16, KIT_GL_GATE} } },
    { "GRAIN ZIPS", KIT_GL_WHERE_END, 3, { {14, KIT_GL_GRAIN}, {15, KIT_GL_GRAIN}, {16, KIT_GL_GRAIN} } },
};
#define GP_NPRESETS ((int)(sizeof GP_PRESETS / sizeof GP_PRESETS[0]))
static const char *const GP_WHERE[KIT_GL_NWHERE] = { "BAR", "END", "2ND", "TURN" };
static const char *const GP_SETS[] = { "ALL", "DRUMS", "NO DRUMS", "BASS", "CHORDS", "DRUMS+BASS" };
#define GP_NSETS 6
static const char *const GP_BAND[3] = { "LO", "MID", "HI" };
static const char *const GP_BAND_FULL[3] = { "BAND LOW", "BAND MID", "BAND HIGH" };

static kit_glitch_step_t gp_pat[KIT_GLITCH_STEPS];
static int gp_view;                             /* 0 PATTERN, 1 PLAY */
static int gp_preset;                           /* K2: 0 off, 1..GP_NPRESETS a pattern, GP_NPRESETS + 1 the dice */
static int gp_dice, gp_edited, gp_amount = 60, gp_where, gp_depth = 60, gp_latch, gp_mix = 100,   /* 0..100 (#225, D-374) */ gp_set;
static unsigned gp_tracks = (1u << KIT_NTRACKS) - 1u;
static uint16_t gp_held, gp_sel;                /* PLAY: the keys held (or latched); PATTERN: the steps held */
static uint8_t gp_order[16], gp_norder;         /* PLAY: the order they were pressed in (the newest move plays) */
static int gp_step_drawn = -2;
static uint8_t gp_buf[12288] KIT_BIG;           /* the glitch's read-back, 0.56 s (12 KB of the pool) */
static uint32_t gp_seed = 1;

static int gp_white(int key) { int i; for (i = 0; i < 16; i++) if (GP_WHITE[i] == key) return i; return -1; }
static int gp_black(int key) { int i; for (i = 0; i < 6; i++) if (GP_BLACK[i] == key) return i; return -1; }
static void gp_clear(void) { int i; for (i = 0; i < 16; i++) { gp_pat[i].move = 0; gp_pat[i].arg = 0; } }
static int gp_any(void) { int i; for (i = 0; i < 16; i++) if (gp_pat[i].move) return 1; return 0; }

static void gp_apply_pattern(void) { kit_glitch_pattern(gp_pat, gp_where); }
static void gp_apply_punch(void)
{
    int j, move = 0;
    unsigned tones = 0;
    for (j = 0; j < gp_norder; j++) {
        int i = gp_order[j];
        if (GP_FX[i].move) move = GP_FX[i].move;
        tones |= GP_FX[i].tone;
    }
    kit_glitch_punch(move, tones, gp_depth, gp_mix);
}
static void gp_release_all(void)
{
    gp_held = 0; gp_norder = 0; gp_sel = 0;
    gp_apply_punch();
}

static void gp_load(int n)                      /* a pattern that works */
{
    const gp_preset_t *p = &GP_PRESETS[n];
    int k;
    gp_clear();
    for (k = 0; k < p->n; k++) { gp_pat[p->s[k][0] - 1].move = p->s[k][1]; gp_pat[p->s[k][0] - 1].arg = p->s[k][2]; }
    gp_where = p->where;
}
static int gp_rnd(int n) { gp_seed = gp_seed * 1103515245u + 12345u; return (int)((gp_seed >> 16) & 0x7FFF) * n >> 15; }
static void gp_roll(void)                       /* the lab's dice: weighted moves, the first step stays */
{
    static const uint8_t W[KIT_GL_NMOVES] = { 0, 3, 4, 2, 3, 2, 2, 6, 2, 2, 3, 1, 2, 2, 2, 2, 2, 2 };
    int i, total = 0, from = gp_where == KIT_GL_WHERE_END ? 12 : gp_where == KIT_GL_WHERE_TURN ? 8 : 1;
    int chance = gp_where == KIT_GL_WHERE_END || gp_where == KIT_GL_WHERE_TURN ? 40 + gp_amount * 6 / 10 : gp_amount * 75 / 100;   /* % */
    for (i = 0; i < KIT_GL_NMOVES; i++) total += W[i];
    gp_dice++;
    gp_seed = (uint32_t)gp_dice * 7919u;
    for (i = 0; i < 16; i++) {
        int r, m;
        gp_pat[i].move = 0; gp_pat[i].arg = 0;
        if (i < from || gp_rnd(100) >= chance) continue;
        r = gp_rnd(total);
        for (m = 1; m < KIT_GL_NMOVES - 1 && r >= W[m]; m++) r -= W[m];
        gp_pat[i].move = (uint8_t)m;
        if (m == KIT_GL_SHUFFLE) { int a; do a = gp_rnd(16); while (a == i); gp_pat[i].arg = (uint8_t)a; }
        if (m == KIT_GL_BAND) gp_pat[i].arg = (uint8_t)gp_rnd(3);
    }
}

static unsigned gp_set_mask(int which)           /* K3's sets, by the tracks' roles */
{
    unsigned m = 0;
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) {
        int r = set.role[t], d = r == ROLE_DRUMS, in;
        switch (which) {
        case 1: in = d; break;
        case 2: in = !d; break;
        case 3: in = r == ROLE_BASS; break;
        case 4: in = r == ROLE_CHORDS; break;
        case 5: in = d || r == ROLE_BASS; break;
        default: in = 1; break;
        }
        if (in) m |= 1u << t;
    }
    return m;
}

/* the kit glitches these tracks while the page shows, a pattern plays or a key is held: otherwise none (no cost) */
static void gp_sync(void)
{
    static int lent = -1;
    int i, open = fx_page == FXP_GLITCH, want = open || gp_any() || gp_norder, need = open;
    for (i = 0; i < 16 && !need; i++) {         /* the moves that read back: the buffer even with the page closed */
        int m = gp_pat[i].move;
        need = m == KIT_GL_X8 || m == KIT_GL_GRAIN || m == KIT_GL_REVERSE || m == KIT_GL_STOP || m == KIT_GL_MP3;
    }
    if (need != lent) { kit_glitch_buffer(need ? gp_buf : 0, need ? (int)sizeof gp_buf : 0); lent = need; }
    kit_glitch_tracks(want ? gp_tracks : 0u);
}

static void gp_key(int key, int down)
{
    int w = gp_white(key), b = gp_black(key);
    if (b >= 0) {
        if (down && b < KIT_NTRACKS) { gp_tracks ^= 1u << b; gp_sync(); }
        return;
    }
    if (w < 0) return;
    if (gp_view == 0) {
        if (down) gp_sel |= (uint16_t)(1u << w); else gp_sel &= (uint16_t)~(1u << w);
        return;
    }
    if (down) {
        if (gp_latch && (gp_held >> w & 1u)) down = 0;   /* latched: a second tap lets it go */
        else if (!(gp_held >> w & 1u)) { gp_held |= (uint16_t)(1u << w); gp_order[gp_norder++] = (uint8_t)w; }
        if (down) { gp_apply_punch(); gp_sync(); return; }
    } else if (gp_latch) return;
    if (gp_held >> w & 1u) {
        int j, k = 0;
        gp_held &= (uint16_t)~(1u << w);
        for (j = 0; j < gp_norder; j++) if (gp_order[j] != w) gp_order[k++] = gp_order[j];
        gp_norder = (uint8_t)k;
        gp_apply_punch();
    }
}

static void gp_knob(int knob, int d)
{
    if (knob == 2) {
        wrap(&gp_set, d, GP_NSETS);
        gp_tracks = gp_set_mask(gp_set);
    } else if (gp_view == 1) {
        if (knob == 0) knob_turn(&gp_depth, d, 0, 100);
        else if (knob == 1) { gp_latch = !gp_latch; if (!gp_latch) gp_release_all(); }
        else knob_turn(&gp_mix, d, 0, 100);
        gp_apply_punch();
    } else if (knob == 0) {
        knob_turn(&gp_amount, d, 0, 100);
    } else if (knob == 1) {
        if (d > 0 && gp_preset >= GP_NPRESETS) { gp_preset = GP_NPRESETS + 1; gp_roll(); }   /* past the last: the dice */
        else {
            clampi(&gp_preset, d, 0, GP_NPRESETS);
            if (gp_preset) gp_load(gp_preset - 1); else gp_clear();
        }
        gp_edited = 0;
        gp_apply_pattern();
    } else {
        wrap(&gp_where, d, KIT_GL_NWHERE);
        if (gp_preset > GP_NPRESETS && !gp_edited) gp_roll();   /* the dice fill the steps WHERE plays */
        gp_apply_pattern();
    }
    gp_sync();
}

static void gp_select(int d)
{
    int i;
    if (gp_view == 0 && gp_sel) {               /* steps held: SELECT picks their move */
        for (i = 0; i < 16; i++) {
            int m;
            if (!(gp_sel >> i & 1u)) continue;
            m = gp_pat[i].move;
            wrap(&m, d, KIT_GL_NMOVES);
            gp_pat[i].move = (uint8_t)m;
            gp_pat[i].arg = m == KIT_GL_SHUFFLE ? (uint8_t)((i + 4 + gp_rnd(8)) & 15) : m == KIT_GL_BAND ? (uint8_t)gp_rnd(3) : 0;
        }
        gp_edited = 1;
        gp_apply_pattern();
        gp_sync();
        return;
    }
    gp_view = !gp_view;
    gp_release_all();
}

static int gp_event(const kit_event_t *e)
{
    if (e->type == KIT_EV_KEY_DOWN || e->type == KIT_EV_KEY_UP) {
        gp_key(e->id, e->type == KIT_EV_KEY_DOWN);
        dirty = 1;
        return 1;                               /* the keys are the glitch's while it shows */
    }
    if (e->type != KIT_EV_ENC) return 0;
    if (e->id == KIT_ENC_SELECT) { gp_select(e->delta); dirty = 1; return 1; }
    if (e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) { gp_knob(e->id - KIT_ENC_KNOB1, e->delta); dirty = 1; return 1; }
    return 0;
}

static void gp_frame(void)
{
    int s = kit_glitch_step();
    if (fx_page != FXP_GLITCH && (gp_held || gp_sel)) gp_release_all();   /* closed: what was held lets go */
    gp_sync();
    if (fx_page == FXP_GLITCH && s != gp_step_drawn) { gp_step_drawn = s; dirty = 1; }
}

static void gp_tracks_text(char *out)
{
    static const char ROLE_CH[NROLES] = { 'C', 'B', 'M', 'D', 'S' };
    int t, n = 0;
    for (t = 0; t < KIT_NTRACKS; t++) n += gp_tracks >> t & 1u;
    if (n == KIT_NTRACKS) { cat(out, "ALL"); return; }
    if (!n) { cat(out, "NONE"); return; }
    for (t = 0; t < KIT_NTRACKS; t++)
        if (gp_tracks >> t & 1u) {
            int r = set.role[t];
            if (out[0]) out = cat(out, " ");
            *out++ = r >= 0 && r < NROLES ? ROLE_CH[r] : '?';
            *out = 0;
        }
}

static void gp_knobs(const char *const n[4], const char *const v[4])
{
    int i;
    for (i = 0; i < 4; i++) {
        kit_text(8 + i * 58, 200, n[i], KIT_FONT_TINY, KIT_ALIGN_LEFT, FX_DIM);
        kit_text(8 + i * 58, 212, v[i], KIT_FONT_SMALL, KIT_ALIGN_LEFT, FX_INK);
    }
}

static void gp_label(char *out)
{
    if (gp_edited && gp_any()) cat(out, "MY PATTERN");
    else if (gp_preset > GP_NPRESETS) cat_int(cat(out, "DICE #"), gp_dice);
    else if (gp_preset) cat(out, GP_PRESETS[gp_preset - 1].name);
    else out[0] = 0;
}

static void gp_draw(void)
{
    char trk[24] = "", a[8], b[16], line[48];
    const char *names[4], *vals[4];
    int i, step = kit_glitch_step();
    kit_clear(FX_BG);
    kit_text(8, 6, gp_view ? "FX  PLAY" : "FX  PATTERN", KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FX_DIM);
    kit_text(232, 6, "GLITCH", KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, FX_INK);
    gp_tracks_text(trk);
    if (gp_view == 0) {
        int show = -1;
        char lab[24] = "";
        gp_label(lab);
        for (i = 0; i < 16; i++) {
            const kit_glitch_step_t *p = &gp_pat[i];
            int x = 8 + (i & 7) * 28, y = 28 + (i >> 3) * 40, on = i == step, lit = on && p->move;
            kit_color_t c = GP_COL[GP_MOVES[p->move].g];
            char nm[8], num[4];
            kit_rect(x, y, 26, 34, on ? (p->move ? c : GP_LIT) : FX_GRID);
            kit_rect(x, y, 26, 3, p->move ? c : GP_BAR);
            if (gp_sel >> i & 1u) kit_rect_outline(x + 1, y + 1, 24, 32, 2, GP_GREEN);
            nm[0] = 0;
            if (p->move == KIT_GL_SHUFFLE) cat_int(cat(nm, "<>"), p->arg + 1);
            else cat(nm, p->move == KIT_GL_BAND ? GP_BAND[p->arg > 2 ? 2 : p->arg] : GP_MOVES[p->move].name);
            num[0] = 0;
            cat_int(num, i + 1);
            kit_text(x + 13, y + 10, nm, KIT_FONT_TINY, KIT_ALIGN_CENTER, lit ? FX_BG : FX_INK);
            kit_text(x + 13, y + 22, num, KIT_FONT_TINY, KIT_ALIGN_CENTER, lit ? FX_BG : FX_DIM);
        }
        for (i = 0; i < 16; i++) if (gp_sel >> i & 1u) { show = i; break; }
        if (show < 0) show = step;
        if (show >= 0 && gp_pat[show].move) {
            const kit_glitch_step_t *p = &gp_pat[show];
            char big[16] = "";
            if (p->move == KIT_GL_SHUFFLE) cat_int(cat(big, "STEP "), p->arg + 1);
            else cat(big, p->move == KIT_GL_BAND ? GP_BAND_FULL[p->arg > 2 ? 2 : p->arg] : GP_MOVES[p->move].full);
            kit_text(120, 118, big, KIT_FONT_MEDIUM, KIT_ALIGN_CENTER, GP_COL[GP_MOVES[p->move].g]);
        } else {
            kit_text(120, 126, gp_sel ? "turn SELECT: a move" : lab[0] ? lab : "K2: a pattern", KIT_FONT_SMALL,
                     KIT_ALIGN_CENTER, FX_DIM);
        }
        line[0] = 0;
        cat(lab[0] ? cat(cat(line, lab), "  .  ") : line, trk[0] == 'A' ? "every track" : trk);
        kit_text(120, 154, line, KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_DIM);
        for (i = 0; i < 16; i++) kit_rect(8 + i * 14, 178, 12, 4, i == step ? FX_INK : i % 4 == 0 ? GP_LIT : FX_GRID);
        {
            int bar = 0, f = kit_seq_tick_fine();
            if (f >= 0) bar = f / (96 * 16) % 4;
            for (i = 0; i < 4; i++) kit_rect(200 + i * 9, 160, 7, 7, i == bar ? FX_INK : GP_LIT);
        }
        cat_int(a, gp_amount);
        b[0] = 0;
        if (gp_preset > GP_NPRESETS) cat_int(cat(b, "#"), gp_dice);
        else if (gp_preset) cat_int(b, gp_preset);
        else cat(b, "OFF");
        names[0] = "AMOUNT"; names[1] = "PATTERN"; names[2] = "TRACKS"; names[3] = "WHERE";
        vals[0] = a; vals[1] = b; vals[2] = trk; vals[3] = GP_WHERE[gp_where];
    } else {
        char rest[48] = "";
        int head = -1, j;
        for (i = 0; i < 16; i++) kit_rect(8 + i * 14, 28, 12, 14, i == step ? FX_INK : i % 4 == 0 ? GP_BAR : FX_GRID);
        if (gp_norder) {
            head = gp_order[gp_norder - 1];
            for (j = 0; j < gp_norder - 1; j++) { if (rest[0]) cat(rest, " + "); cat(rest, GP_FX[gp_order[j]].name); }
            kit_text(120, 48, GP_FX[head].full, KIT_FONT_MEDIUM, KIT_ALIGN_CENTER, GP_COL[GP_FX[head].g]);
            kit_text(120, 80, rest, KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_INK);
        } else {
            kit_text(120, 54, "hold a key", KIT_FONT_SMALL, KIT_ALIGN_CENTER, FX_DIM);
        }
        for (i = 0; i < 16; i++) {
            int x = 8 + (i & 7) * 28, y = 102 + (i >> 3) * 42, on = gp_held >> i & 1u;
            kit_color_t c = GP_COL[GP_FX[i].g];
            kit_rect(x, y, 26, 36, on ? c : FX_GRID);
            kit_rect(x, y, 26, 3, on ? FX_BG : c);
            kit_text(x + 13, y + 11, GP_FX[i].name, KIT_FONT_TINY, KIT_ALIGN_CENTER, on ? FX_BG : FX_INK);
            kit_text(x + 13, y + 23, GP_FX[i].key, KIT_FONT_TINY, KIT_ALIGN_CENTER, on ? FX_BG : FX_DIM);
        }
        cat_int(a, gp_depth);
        b[0] = 0;
        cat_int(b, gp_mix);
        names[0] = "DEPTH"; names[1] = "LATCH"; names[2] = "TRACKS"; names[3] = "MIX";
        vals[0] = a; vals[1] = gp_latch ? "ON" : "OFF"; vals[2] = trk; vals[3] = b;
    }
    gp_knobs(names, vals);
}
