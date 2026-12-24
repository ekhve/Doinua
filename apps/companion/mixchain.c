/* SPDX-License-Identifier: GPL-3.0-only
 * MIX FX CHAIN (D-340; the lab: docs/labs/chain-lab.html, v5): the fourth MIX view. A map of every track's pedals, in
 * the order the sound goes: DRV CRU FLT PAN (on the track), GLT (through the one GLITCH), CHO DLY REV (the sends),
 * DCK (DUCK, before the fader). ALGORITHM picks the track, SELECT one of three groups (INSERTS, GLITCH + SENDS, DUCK),
 * K1..K4 turn the group's pedals of the picked track (DUCK: K1 its depth, K2 what it listens to). The nine black keys
 * switch the picked track's pedals on and off; off keeps the amount. The white keys mute and solo as on MIX.
 * Included by mixer.c. */

enum { CH_DRV, CH_CRU, CH_FLT, CH_PAN, CH_GLT, CH_CHO, CH_DLY, CH_REV, CH_DCK, CH_N };
static const char *const CH_NAME[CH_N] = { "DRV", "CRU", "FLT", "PAN", "GLT", "CHO", "DLY", "REV", "DCK" };
static const char *const CH_LONG[CH_N] = { "DRIVE", "CRUSH", "CUTOFF", "PAN", "GLITCH", "CHORUS", "DELAY", "REVERB", "DUCK" };
static const int8_t CH_KEY[CH_N] = { 1, 3, 5, 8, 10, 13, 15, 17, 20 };   /* F#3 G#3 A#3 C#4 D#4 F#4 G#4 A#4 C#5 */
static const int8_t CH_ON[CH_N] = { 30, 50, 60, 25, 1, 30, 30, 30, 60 };  /* a pedal switched on with nothing kept */
#define CH_FROM 9                                /* K2 in DUCK */
static const int8_t CH_GRP[3][4] = { { CH_DRV, CH_CRU, CH_FLT, CH_PAN }, { CH_GLT, CH_CHO, CH_DLY, CH_REV }, { CH_DCK, CH_FROM, -1, -1 } };
static const char *const CH_GRPN[3] = { "INSERTS", "GLITCH + SENDS", "DUCK" };
static int ch_grp;
#if FM1_FEAT_GLITCH                             /* GLT: the GLITCH page's track switch; without GLITCH, always off */
#define CH_GLT_OF(t) ((int)(gp_tracks >> (t) & 1u))
#define CH_GLT_SET(t, v) do { if (v) gp_tracks |= 1u << (t); else gp_tracks &= ~(1u << (t)); gp_sync(); } while (0)
#else
#define CH_GLT_OF(t) 0
#define CH_GLT_SET(t, v) do { (void)(t); (void)(v); } while (0)
#endif
static uint16_t ch_off[KIT_NTRACKS];            /* bit b: pedal b switched off, its amount in ch_keep */
static int8_t ch_keep[KIT_NTRACKS][CH_N];

static int ch_pct(int raw) { return (raw * 100 + 63) / 127; }
static int ch_raw(int pct) { return (pct * 127 + 50) / 100; }
static int ch_neutral(int b) { return b == CH_FLT ? 100 : 0; }   /* the filter is off open */

static int ch_get(int t, int b)                 /* the pedal's amount now: % (PAN L50..R50, GLT 0/1, FLT the cutoff) */
{
    kit_dirt_t d;
    switch (b) {
    case CH_DRV: return ch_pct(kit_track_send_of(t, KIT_SEND_DRIVE));
    case CH_CRU: kit_track_dirt_of(t, &d); return ch_pct(d.crush);
    case CH_FLT: return ch_pct(kit_track_mix_filter_of(t, 0));
    case CH_PAN: return mix_pan[t];
    case CH_GLT: return CH_GLT_OF(t);
    case CH_CHO: return ch_pct(kit_track_send_of(t, KIT_SEND_CHORUS));
    case CH_DLY: return ch_pct(kit_track_send_of(t, KIT_SEND_DELAY));
    case CH_REV: return ch_pct(kit_track_send_of(t, KIT_SEND_REVERB));
    default: return kit_track_duck_of(t, 0, 0);
    }
}

static int8_t ch_src[KIT_NTRACKS] = { [0 ... KIT_NTRACKS - 1] = -1 }, ch_skey[KIT_NTRACKS] = { [0 ... KIT_NTRACKS - 1] = -1 };   /* DUCK's FROM: a track (-1 none) and its key (-1 any) */

static void ch_put(int t, int b, int v)         /* sets it on the FM-1; MOTION records what it records (R-294) */
{
    kit_dirt_t d;
    int s[4], i;
    if (b == CH_PAN) { mix_pan[t] = (int8_t)v; mix_apply(); mo_touched(t, MO_PAN); return; }
    if (b == CH_GLT) { CH_GLT_SET(t, v); return; }
    if (b == CH_DCK) { kit_track_duck(t, v, ch_src[t], ch_skey[t] < 0 ? KIT_DUCK_ANY : KIT_DRUM_LO + ch_skey[t]); return; }
    if (b == CH_CRU) { kit_track_dirt_of(t, &d); d.crush = (uint8_t)ch_raw(v); kit_track_dirt(t, &d); return; }
    if (b == CH_FLT) { kit_track_mix_filter(t, ch_raw(v), kit_track_mix_filter_of(t, 1)); return; }
    for (i = 0; i < 4; i++) s[i] = kit_track_send_of(t, i);
    i = b == CH_DRV ? KIT_SEND_DRIVE : b == CH_CHO ? KIT_SEND_CHORUS : b == CH_DLY ? KIT_SEND_DELAY : KIT_SEND_REVERB;
    s[i] = ch_raw(v);
    kit_track_sends(t, s[0], s[1], s[2], s[3]);
    if (mo_of_send(i) >= 0) mo_touched(t, mo_of_send(i));
}

static int ch_is_on(int t, int b) { return ch_get(t, b) != ch_neutral(b); }

static void ch_from_default(int t)              /* the first other drums track's first key (the kick), else the track before */
{
    int s;
    for (s = 0; s < KIT_NTRACKS; s++) if (s != t && set.role[s] == ROLE_DRUMS) { ch_src[t] = (int8_t)s; ch_skey[t] = 0; return; }
    ch_src[t] = (int8_t)(t ? t - 1 : 1);
    ch_skey[t] = -1;
}

static void ch_switch(int t, int b)             /* a black key: on keeps nothing new, off keeps the amount (R-947) */
{
    if (ch_is_on(t, b)) {
        ch_keep[t][b] = (int8_t)ch_get(t, b);
        ch_off[t] |= (uint16_t)(1u << b);
        ch_put(t, b, ch_neutral(b));
    } else {
        int v = ch_off[t] >> b & 1u ? ch_keep[t][b] : CH_ON[b];
        if (v == ch_neutral(b)) v = CH_ON[b];
        if (b == CH_DCK && ch_src[t] < 0) ch_from_default(t);
        ch_off[t] &= (uint16_t)~(1u << b);
        ch_put(t, b, v);
    }
}

static void ch_from_turn(int t, int d)          /* FROM: the other tracks; a drums track's twelve keys (F3..E4) one by one */
{
    int s = ch_src[t] < 0 ? 0 : ch_src[t], k = ch_src[t] < 0 ? -1 : ch_skey[t], n;
    for (n = 0; n < 6 * 14; n++) {
        if (d > 0) { if (set.role[s] == ROLE_DRUMS && k < 11) k++; else { s = (s + 1) % KIT_NTRACKS; k = -1; } }
        else { if (k >= 0) k--; else { s = (s + KIT_NTRACKS - 1) % KIT_NTRACKS; k = set.role[s] == ROLE_DRUMS ? 11 : -1; } }
        if (s != t) break;
    }
    ch_src[t] = (int8_t)s;
    ch_skey[t] = (int8_t)k;
    if (kit_track_duck_of(t, 0, 0)) ch_put(t, CH_DCK, kit_track_duck_of(t, 0, 0));
}

static void ch_turn(int k, int d)               /* K1..K4 on the picked track; an off pedal turned comes on (R-945) */
{
    int b = CH_GRP[ch_grp][k], v, lo, hi;
    if (b < 0) return;
    if (b == CH_FROM) { if (ch_src[track] < 0) ch_from_default(track); else ch_from_turn(track, d > 0 ? 1 : -1); return; }
    if (b == CH_GLT) { if ((d > 0) != ch_is_on(track, b)) ch_switch(track, b); return; }
    v = ch_is_on(track, b) ? ch_get(track, b) : ch_off[track] >> b & 1u ? ch_keep[track][b] : ch_neutral(b);
    lo = b == CH_PAN ? KIT_PAN_MIN : 0;
    hi = b == CH_PAN ? KIT_PAN_MAX : 100;
    clampi(&v, d * (b == CH_PAN ? 2 : 5), lo, hi);
    if (b == CH_DCK && ch_src[track] < 0) ch_from_default(track);
    ch_off[track] &= (uint16_t)~(1u << b);
    ch_put(track, b, v);
}

static int ch_key(int key)                      /* the pedal a black key switches, or -1 */
{
    int b;
    for (b = 0; b < CH_N; b++) if (CH_KEY[b] == key) return b;
    return -1;
}

/* ---- the screen, as the lab draws it (D-084) ---- */
#define CH_X0 46
#define CH_CW 19
static int ch_cx(int b) { return CH_X0 + b * 20 + (b >= CH_GLT ? 3 : 0) + (b >= CH_DCK ? 3 : 0); }
static int ch_framed(int b) { int k; for (k = 0; k < 4; k++) if (CH_GRP[ch_grp][k] == b) return 1; return 0; }

static void ch_fmt(char *s, int b, int v)
{
    if (b == CH_PAN) { if (!v) cat(s, "C"); else cat_int(cat(s, v < 0 ? "L" : "R"), v < 0 ? -v : v); return; }
    if (b == CH_GLT) { cat(s, v ? "ON" : "OFF"); return; }
    cat_int(s, v);
}

static kit_color_t ch_mix(kit_color_t a, kit_color_t b, int f)   /* a toward b, f/100 */
{
    int ar = a >> 11 & 31, ag = a >> 5 & 63, ab = a & 31, br = b >> 11 & 31, bg = b >> 5 & 63, bb = b & 31;
    return (kit_color_t)(((ar + (br - ar) * f / 100) << 11) | ((ag + (bg - ag) * f / 100) << 5) | (ab + (bb - ab) * f / 100));
}

static void ch_draw(void)
{
    int b, t, k, y, f0 = 999, f1 = 0;
    char s[24];
    for (b = 0; b < CH_N; b++) {                /* the pedals' names over their columns; the group's in blue */
        int fr = ch_framed(b);
        kit_text(ch_cx(b) + CH_CW / 2, 30, CH_NAME[b], KIT_FONT_TINY, KIT_ALIGN_CENTER, fr ? ACC : MUTED);
        if (fr) { if (ch_cx(b) < f0) f0 = ch_cx(b); if (ch_cx(b) + CH_CW > f1) f1 = ch_cx(b) + CH_CW; }
    }
    kit_rect(f0, 40, f1 - f0, 1, ACC);
    for (t = 0; t < KIT_NTRACKS; t++) {         /* a row a track: each pedal on shows its amount */
        int pick = t == track, rh = KIT_NTRACKS > 4 ? 22 : 30;
        kit_color_t tc = mix_heard(t) ? mix_col(t) : MX_OFFC;
        y = 44 + t * rh;
        if (pick) { kit_round_rect(3, y - 2, 234, rh, 4, FG); kit_round_rect(4, y - 1, 232, rh - 2, 3, BG); }
        kit_text(8, y + 5, track_short(t), KIT_FONT_TINY, KIT_ALIGN_LEFT, tc);
        if (set.role[t] == ROLE_DRUMS) kit_text(8, y + 13, "+keys", KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
        for (b = 0; b < CH_N; b++) {
            int x = ch_cx(b), on = ch_is_on(t, b), v = ch_get(t, b);
            kit_color_t c = b == CH_GLT ? KIT_RGB(242, 163, 58) : mix_col(t);
            if (b == CH_DCK && !on) kit_rect_outline(x, y, CH_CW, 18, 1, KIT_RGB(58, 66, 82));
            else kit_round_rect(x, y, CH_CW, 18, 3, on ? ch_mix(CARD, c, pick && ch_framed(b) ? 55 : 35) : CARD);
            s[0] = 0;
            if (on) { ch_fmt(s, b, v); kit_text(x + CH_CW / 2, y + 5, b == CH_GLT ? "" : s, KIT_FONT_TINY, KIT_ALIGN_CENTER, FG); }
            else kit_rect(x + CH_CW / 2 - 1, y + 8, 2, 2, KIT_RGB(58, 66, 82));
        }
    }
    s[0] = 0;
    cat(cat(cat(s, track_short(track)), " . "), CH_GRPN[ch_grp]);
    kit_text(8, 178, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, mix_col(track));
    kit_text(232, 178, "SELECT: next group", KIT_FONT_TINY, KIT_ALIGN_RIGHT, MUTED);
    for (k = 0; k < 4; k++) {                   /* the four knobs, small: K, the name, the number */
        int x = 8 + k * 57, on, v, vw;
        b = CH_GRP[ch_grp][k];
        kit_round_rect(x, 190, 53, 44, 5, CARD);
        s[0] = 0;
        cat_int(cat(s, "K"), k + 1);
        kit_text(x + 5, 222, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
        if (b < 0) continue;
        if (b == CH_FROM) {
            kit_text(x + 5, 194, "FROM", KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
            on = ch_is_on(track, CH_DCK) ? FG : MX_OFFC;   /* the track, and under it the key (a drums track's) */
            kit_text(x + 5, 204, ch_src[track] < 0 ? "-" : track_short(ch_src[track]), KIT_FONT_TINY, KIT_ALIGN_LEFT, (kit_color_t)on);
            if (ch_src[track] >= 0 && ch_skey[track] >= 0) kit_text(x + 5, 213, dr_name(ch_src[track], ch_skey[track]), KIT_FONT_TINY, KIT_ALIGN_LEFT, (kit_color_t)on);
            continue;
        }
        on = ch_is_on(track, b);
        v = on ? ch_get(track, b) : ch_off[track] >> b & 1u ? ch_keep[track][b] : ch_neutral(b);
        kit_text(x + 5, 194, CH_LONG[b], KIT_FONT_TINY, KIT_ALIGN_LEFT, on ? FG : MX_OFFC);
        s[0] = 0;
        ch_fmt(s, b, b == CH_GLT ? on : v);
        vw = kit_text(x + 5, 205, s, KIT_FONT_SMALL, KIT_ALIGN_LEFT, on ? FG : KIT_RGB(63, 70, 84));
        if (b != CH_PAN && b != CH_GLT) kit_text(x + 7 + vw, 211, "%", KIT_FONT_TINY, KIT_ALIGN_LEFT, on ? MUTED : KIT_RGB(63, 70, 84));
        if (!on && b != CH_GLT) kit_text(x + 48, 222, "OFF", KIT_FONT_TINY, KIT_ALIGN_RIGHT, MX_OFFC);
    }
}

static void ch_lights(void)                     /* the picked track's pedals on the black keys: ON lit, off dim */
{
    int b;
    for (b = 0; b < CH_N; b++) kit_key_light(CH_KEY[b], ch_is_on(track, b) ? KIT_LIGHT_ON : KIT_LIGHT_DIM);
}

/* the song file (songsave.c): each track's switched-off pedals with their amounts, and DUCK (R-950) */
static void ch_reset(void)                      /* a new song, or one without FX CHAIN: nothing off, no DUCK */
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) { ch_off[t] = 0; ch_src[t] = -1; ch_skey[t] = -1; kit_track_duck(t, 0, -1, -1); }
}
static void ch_rec(uint8_t *o)                  /* CH_REC bytes */
{
    int t, b;
    for (t = 0; t < KIT_NTRACKS; t++) {
        *o++ = (uint8_t)ch_off[t]; *o++ = (uint8_t)(ch_off[t] >> 8);
        for (b = 0; b < CH_N; b++) *o++ = (uint8_t)ch_keep[t][b];
        *o++ = (uint8_t)kit_track_duck_of(t, 0, 0); *o++ = (uint8_t)ch_src[t]; *o++ = (uint8_t)ch_skey[t];
    }
}
static void ch_unrec(const uint8_t *in)
{
    int t, b, d;
    for (t = 0; t < KIT_NTRACKS; t++) {
        ch_off[t] = (uint16_t)((in[0] | in[1] << 8) & ((1u << CH_N) - 1u)); in += 2;
        for (b = 0; b < CH_N; b++) { int v = (int8_t)*in++; ch_keep[t][b] = (int8_t)(v < -50 ? -50 : v > 100 ? 100 : v); }
        d = *in++; ch_src[t] = (int8_t)*in++; ch_skey[t] = (int8_t)*in++;
        if (ch_src[t] < -1 || ch_src[t] >= KIT_NTRACKS || ch_src[t] == t) ch_src[t] = -1;
        if (ch_skey[t] < -1 || ch_skey[t] > 11) ch_skey[t] = -1;
        ch_put(t, CH_DCK, ch_src[t] < 0 || d > 100 ? 0 : d);
    }
}
