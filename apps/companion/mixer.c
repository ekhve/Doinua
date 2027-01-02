/* SPDX-License-Identifier: GPL-3.0-only
 * MIX (ST-102, UC-23, D-182..D-187; the lab: docs/labs/mixer-lab.html, v5). GLO from a track opens it, GLO again shows
 * the song page and GLO there comes back; HOME goes to the track's page. Three views on SCL: TRACK (ALGORITHM picks the
 * track; K1 VOLUME, K2 REVERB, K3 DELAY, K4 DRIVE), VOLUMES (the four tracks' volumes) and CUSTOM (each knob any track
 * and any parameter: EDIT held + the knob chooses the parameter, + ALGORITHM that knob's track). SELECT gives the keys
 * to the mixer (a pair a track, mute then solo: F3 G3, A3 B3, C4 D4, E4 F4 ...; a tap switches, a hold lasts while held; solo beats mute) or to the
 * picked track, which plays and records as its own page does. Volumes, sends and CUSTOM go with the song; mutes and
 * solos do not (R-490, R-491). Included by app.c after the pages it closes. */

enum { MXV_VOLUMES = 0, MXV_TRACK, MXV_CUSTOM, MXV_CHAIN, MXV_N };   /* VOLUMES first (D-217); FX CHAIN last (D-340) */
enum { MXP_VOL = 0, MXP_REVERB, MXP_DELAY, MXP_CHORUS, MXP_DRIVE, MXP_PAN, MXP_WIDTH, MXP_N };   /* PAN: ST-103; WIDTH: D-416 */
static const char *const MXV_NAME[MXV_N] = { "VOLUMES", "TRACK", "CUSTOM", "FX CHAIN" };
static const char *const MXP_NAME[MXP_N] = { "VOLUME", "REVERB", "DELAY", "CHORUS", "DRIVE", "PAN", "WIDTH" };
static const uint8_t MXP_SEND[MXP_N] = { 0, 3, 2, 1, 0, 0, 0 };   /* kit_track_send_of: 0 drive, 1 chorus, 2 delay, 3 reverb */
static const uint8_t MX_TRACKP[4] = { MXP_VOL, MXP_REVERB, MXP_DELAY, MXP_PAN };   /* TRACK's K1..K4 (R-471, R-494) */
/* a white-key pair per track, mute then solo, side by side with no key between (the owner, 2026-12-25: "track 1 mute
 * and solo, next track 2 mute and solo, etc. no key unused in between"; the six-tracks lab v3, option A; D-388):
 * F3 G3, A3 B3, C4 D4, E4 F4, then on Studio G4 A4, B4 C5 */
#if KIT_NTRACKS == 6
static const int8_t MX_MUTE_KEY[KIT_NTRACKS] = { 0, 4, 7, 11, 14, 18 };  /* F3 A3 C4 E4 G4 B4 */
static const int8_t MX_SOLO_KEY[KIT_NTRACKS] = { 2, 6, 9, 12, 16, 19 };  /* G3 B3 D4 F4 A4 C5 */
#else
static const int8_t MX_MUTE_KEY[KIT_NTRACKS] = { 0, 4, 7, 11 };  /* F3 A3 C4 E4 */
static const int8_t MX_SOLO_KEY[KIT_NTRACKS] = { 2, 6, 9, 12 };  /* G3 B3 D4 F4 */
#endif
#define MX_SP (KIT_NTRACKS == 6 ? 38 : 57)     /* a strip's pitch and width: six narrower (#166) */
#define MX_SW (MX_SP - 4)
static int mix_win(void) { return track >= 4 ? 4 : 0; }   /* VOLUMES: the tracks K1.. turn (the outline): 1-4, or 5-6 (D-354) */
static int mix_nwin(void) { return KIT_NTRACKS - mix_win() < 4 ? KIT_NTRACKS - mix_win() : 4; }   /* how many: 4, or 2 */
#define MIX_HOLD_MS 400                         /* a mute or solo key held this long lasts only while held (R-481) */
#define MIX_METER_MS 40                         /* the strips' meters, 25 times a second (R-478; #178, D-256) */

static int mix_view, mix_play;                  /* mix_play: SELECT gave the keys to the picked track (R-487) */
static int8_t mix_vol[KIT_NTRACKS];             /* dB, KIT_VOL_OFF .. KIT_VOL_MAX (R-476) */
static uint8_t mix_mute[KIT_NTRACKS], mix_solo[KIT_NTRACKS];
static uint8_t mix_width[KIT_NTRACKS];          /* 0..100 %, 0 at start (D-416) */
static int8_t mix_pan[KIT_NTRACKS];            /* L50 -50 .. R50 50, 0 the centre (ST-103, R-494) */
static uint8_t mix_cust[4][2] = { { 1, MXP_DRIVE }, { 2, MXP_DELAY }, { 3, MXP_VOL }, { 0, MXP_REVERB } };   /* track, parameter */
static int mix_slot = -1;                       /* CUSTOM: the knob turned last with EDIT held (R-475) */
static uint32_t mix_keys;                       /* the keys the mixer took (their release is its own) */
static uint32_t mix_key_at[KIT_NKEYS];
static uint32_t mix_drawn;
static int8_t mix_lvl[KIT_NTRACKS];             /* the meter shown, dB (falls back slowly) */
static uint32_t mix_over_at[KIT_NTRACKS + 1];   /* when a track (or OUT, the last) last went over: red for MIX_OVER_MS */
#define MIX_OVER_MS 2000
static uint8_t mix_clip;                        /* the last OVER was a clip (LIMIT off), not the limiter (D-400) */
static int mix_over(int i) { return mix_over_at[i] && kit_ms() - mix_over_at[i] < MIX_OVER_MS; }


static kit_color_t mix_col(int t)               /* the track's colour, as on every screen (D-270) */
{
    return trk_col(t);
}
#define MX_OFFC KIT_RGB(91, 98, 112)
#define MX_CUSTC KIT_RGB(199, 146, 234)
#define MX_STRIP KIT_RGB(17, 21, 28)
#define MX_WELL KIT_RGB(26, 31, 41)
#define MX_BAR KIT_RGB(38, 45, 58)

static int mix_any_solo(void) { int t; for (t = 0; t < KIT_NTRACKS; t++) if (mix_solo[t]) return 1; return 0; }
static int mix_heard(int t) { return mix_any_solo() ? mix_solo[t] != 0 : !mix_mute[t]; }   /* solo beats mute (R-482, R-483) */

static void mix_apply(void)                     /* the faders as the kit plays them: only the producer mode has a mix */
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++)
    {
        kit_track_volume(t, mode != MODE_PRODUCER ? 0 : mix_heard(t) ? mix_vol[t] : KIT_VOL_OFF);
        kit_track_pan(t, mode != MODE_PRODUCER ? 0 : mix_pan[t]);
        kit_track_width(t, mode != MODE_PRODUCER ? 0 : mix_width[t]);
    }
}

static int mix_get(int t, int p)                /* VOLUME in dB, the sends in % */
{
    return p == MXP_VOL ? mix_vol[t] : p == MXP_PAN ? mix_pan[t] : p == MXP_WIDTH ? mix_width[t]
         : (kit_track_send_of(t, MXP_SEND[p]) * 100 + 63) / 127;
}

static void mix_turn(int t, int p, int d)
{
    int s[4], i, v;
    if (p == MXP_VOL) {
        v = mix_vol[t];
        clampi(&v, d, KIT_VOL_OFF, KIT_VOL_MAX); /* 1 dB a click, OFF one below -40 (R-476) */
        mix_vol[t] = (int8_t)v;
        mix_apply();
        mo_touched(t, MO_LVL);                  /* MOTION records it (R-294) */
        return;
    }
    if (p == MXP_PAN) {
        v = mix_pan[t];
        clampi(&v, d * 2, KIT_PAN_MIN, KIT_PAN_MAX);   /* 2 steps a click, L50 to R50 (R-494) */
        mix_pan[t] = (int8_t)v;
        mix_apply();
        mo_touched(t, MO_PAN);
        return;
    }
    if (p == MXP_WIDTH) {
        v = mix_width[t];
        clampi(&v, d * 5, 0, KIT_WIDTH_MAX);    /* 5 % a click, as the sends */
        mix_width[t] = (uint8_t)v;
        mix_apply();
        return;
    }
    for (i = 0; i < 4; i++) s[i] = kit_track_send_of(t, i);
    v = mix_get(t, p);
    clampi(&v, d * 5, 0, 100);                  /* 5 % a click, as the lab */
    s[MXP_SEND[p]] = (v * 127 + 50) / 100;
    kit_track_sends(t, s[0], s[1], s[2], s[3]);
    if (mo_of_send(MXP_SEND[p]) >= 0) mo_touched(t, mo_of_send(MXP_SEND[p]));
}

static void mix_fmt(char *d, int p, int v, int unit)   /* "-6 dB", "OFF", "+3 dB", "40 %" */
{
    if (p == MXP_VOL && v <= KIT_VOL_OFF) { cat(d, "OFF"); return; }
    if (p == MXP_PAN) { if (!v) cat(d, "C"); else cat_int(cat(d, v < 0 ? "L" : "R"), v < 0 ? -v : v); return; }   /* C, L20, R24 */
    if (p == MXP_VOL && v > 0) *d++ = '+';
    d = cat_int(d, v);
    if (unit) cat(d, p == MXP_VOL ? " dB" : " %");
}

static void mix_release(void)                   /* the picked track's notes stop: the keys change hands or tracks */
{
    st_release_keys();
    if (is_ideas()) ci_leave();
    if (is_auto()) au_release();
    chord_release();
    kit_track_notes_off(track);
    bass_release_all();                         /* (CHORDS PLAY's keys too) */
    if (is_melody()) mel_release_all();
}

static void mix_show(int from_track)            /* GLO: MIX, over the track's page (R-464, R-466) */
{
    ar_close_page();                            /* what was open over the track closes, as HOME does */
    sound_fx_close();
    sound_edit_close();
    dr_ed = -1;
    dr_fxp = -1;
    if (sm_page >= 0) sm_close();
    if (ev_page >= 0) ev_close();
    sq_view = -1;
    pend_track = -1;
    rl_close();
    song_page = 0;
    if (from_track) mix_view = MXV_VOLUMES;     /* R-468, D-217 */
    if (!mix_open) { int t; for (t = 0; t < KIT_NTRACKS; t++) mix_lvl[t] = KIT_VOL_OFF; }
    mix_open = 1;
    mix_slot = -1;
    kit_track_meters(1);                        /* the meters cost only while they show (D-187) */
    kit_out_meter(0);                           /* OUT starts again: what went over before MIX showed is not shown (D-398) */
    dirty = 1;
}

static void mix_hide(void)
{
    if (!mix_open) return;
    mix_open = 0;
    mix_keys = 0;
    kit_track_meters(0);
    dirty = 1;
}

static int mix_key(int k, int *solo)            /* the track a mixer key switches, or -1 */
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) {
        if (k == MX_MUTE_KEY[t]) { *solo = 0; return t; }
        if (k == MX_SOLO_KEY[t]) { *solo = 1; return t; }
    }
    return -1;
}

static void mix_flip(int t, int solo)
{
    if (solo) mix_solo[t] ^= 1;
    else mix_mute[t] ^= 1;
    mix_apply();
}

#include "mixchain.c"                           /* the FX CHAIN view (D-340) */

/* the events while MIX shows; 0 lets one through to the track (the play keys, PLAY, REC, ARP, MIDI) */
static int mix_event(const kit_event_t *e)
{
    int t, s, k;
    switch (e->type) {
    case KIT_EV_KEY_DOWN:
        if (mix_play) return 0;                 /* the play keys: the track's page plays them (R-488, R-489) */
        mix_keys |= 1u << e->id;
        mix_key_at[e->id] = kit_ms();
        t = mix_key(e->id, &s);
        if (t >= 0) mix_flip(t, s);             /* R-816, R-817 */
        else if (mix_view == MXV_CHAIN && ch_key(e->id) >= 0) ch_switch(track, ch_key(e->id));   /* R-947 */
        dirty = 1;
        return 1;
    case KIT_EV_KEY_UP:
        if (!(mix_keys >> e->id & 1u)) return 0;
        mix_keys &= ~(1u << e->id);
        t = mix_key(e->id, &s);
        if (t >= 0 && kit_ms() - mix_key_at[e->id] >= MIX_HOLD_MS) mix_flip(t, s);   /* held: back as it was (R-481) */
        dirty = 1;
        return 1;
    case KIT_EV_ENC:
        if (e->id == KIT_ENC_SELECT && mix_view == MXV_CHAIN) {   /* FX CHAIN: the next or previous group (R-944) */
            clampi(&ch_grp, e->delta > 0 ? 1 : -1, 0, 2);
        } else if (e->id == KIT_ENC_SELECT) {   /* left the mixer keys, right the play keys (R-487) */
            int p = e->delta > 0;
            if (p != mix_play) { if (!p) mix_release(); mix_play = p; }
        } else if (e->id == KIT_ENC_ALGORITHM) {
            if (kit_btn_held(KIT_BTN_EDIT) && mix_view == MXV_CUSTOM && mix_slot >= 0) {   /* R-475 */
                int v = mix_cust[mix_slot][0];
                clampi(&v, e->delta, 0, KIT_NTRACKS - 1);
                mix_cust[mix_slot][0] = (uint8_t)v;
            } else if (!kit_btn_held(KIT_BTN_EDIT)) {   /* R-470 */
                mix_release();
                if (KIT_NTRACKS > 4 && mix_view == MXV_VOLUMES)   /* VOLUMES: tracks 1-4 or 5-6, a click each (D-388) */
                    track = e->delta > 0 ? 4 : 0;
                else
                    wrap(&track, e->delta, KIT_NTRACKS);
                octave = pads[track].octave;
                if (armed) { kit_seq_record(track); rec_snap_begin(); }
            }
        } else if (e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) {
            k = e->id - KIT_ENC_KNOB1;
            if (mix_view == MXV_CHAIN) ch_turn(k, e->delta);                      /* R-945 */
            else if (mix_view == MXV_TRACK) mix_turn(track, MX_TRACKP[k], e->delta);   /* R-471 */
            else if (mix_view == MXV_VOLUMES) { if (k < mix_nwin()) mix_turn(mix_win() + k, MXP_VOL, e->delta); }   /* R-472, R-964 */
            else if (kit_btn_held(KIT_BTN_EDIT)) {   /* R-474 */
                int p = mix_cust[k][1];
                wrap(&p, e->delta > 0 ? 1 : -1, MXP_N);
                mix_cust[k][1] = (uint8_t)p;
                mix_slot = k;
            } else mix_turn(mix_cust[k][0], mix_cust[k][1], e->delta);         /* R-473 */
        } else return 0;                        /* PRESETS: the track's sound, as on its page */
        dirty = 1;
        return 1;
    case KIT_EV_BTN_DOWN:
    case KIT_EV_BTN_UP:
        switch (e->id) {
        case KIT_BTN_SCL:
            if (e->type == KIT_EV_BTN_DOWN) {   /* R-469, R-942 */
                wrap(&mix_view, 1, MXV_N);
                if (mix_view == MXV_CHAIN && mix_play) { mix_release(); mix_play = 0; }   /* FX CHAIN: the keys are the mixer's */
            }
            break;
        case KIT_BTN_EDIT:
            if (e->type == KIT_EV_BTN_DOWN) mix_slot = -1;
            break;
        case KIT_BTN_FX:                        /* FX: the track's FX pages, as on its page; GLO comes back */
            if (e->type == KIT_EV_BTN_DOWN) mix_hide();
            return 0;
        case KIT_BTN_OCT_DOWN:
        case KIT_BTN_OCT_UP:
            if (mix_play) return 0;
            break;
        case KIT_BTN_PLAY:
        case KIT_BTN_REC:
        case KIT_BTN_ARP:
            return 0;
        default:
            break;
        }
        dirty = 1;
        return 1;
    default:
        return 0;
    }
}

/* ---- the screen, as the lab draws it (D-084) ---- */
static const uint16_t MX_DBFS[41] = {           /* 32767 * 10^(dB/20), -40 .. 0 dB: the meter's steps */
    328, 368, 413, 463, 519, 583, 654, 734, 823, 924, 1036, 1163, 1305, 1464, 1642, 1843, 2068, 2320, 2603, 2921,
    3277, 3677, 4125, 4629, 5193, 5827, 6538, 7336, 8231, 9235, 10362, 11627, 13045, 14637, 16423, 18427, 20675,
    23198, 26029, 29205, 32767 };
static int mix_peak_db(int pk)                  /* the peak in dB below full scale, KIT_VOL_OFF under -40 */
{
    int i;
    if (pk < MX_DBFS[0]) return KIT_VOL_OFF;
    for (i = 40; i > 0; i--) if (pk >= MX_DBFS[i]) break;
    return i - 40;
}

#define MX_FY 98
#define MX_FH 84
static int mix_db_y(int db)                     /* the fader's scale: OFF at the foot, +6 dB at the top */
{
    int n = db - KIT_VOL_OFF;
    if (n < 0) n = 0;
    if (n > KIT_VOL_MAX - KIT_VOL_OFF) n = KIT_VOL_MAX - KIT_VOL_OFF;
    return MX_FY + MX_FH - MX_FH * n / (KIT_VOL_MAX - KIT_VOL_OFF);
}

static void mix_fader(int t)                    /* the strip's fader: what plays now (fill) under the volume (cap) */
{
    int x = 8 + t * MX_SP, fx = x + MX_SW / 2 - 6, off = !mix_heard(t), live = off ? KIT_VOL_OFF : mix_lvl[t], y;
    kit_color_t c = off ? MX_OFFC : mix_col(t);
    kit_rect(fx - 4, MX_FY - 2, 20, MX_FH + 4, t == track ? BG : MX_STRIP);
    kit_rect(fx, MX_FY, 12, MX_FH, MX_WELL);
    y = mix_db_y(live < mix_vol[t] ? live : mix_vol[t]);
    if (y < MX_FY + MX_FH) kit_rect(fx, y, 12, MX_FY + MX_FH - y, c);
    y = mix_db_y(mix_vol[t]);
    kit_rect(fx - 4, y - 1, 20, 3, off ? KIT_RGB(122, 129, 144) : FG);
    if (mix_over(t)) kit_rect(fx, MX_FY - 2, 12, 2, REC);   /* the track reached full scale (D-398) */
}

static int mix_fall(int pk, int was)            /* a peak as the meter shows it: up at once, down 1 dB a look */
{
    int db = mix_peak_db(pk);
    if (db < was - 1) db = was - 1;
    return db < KIT_VOL_OFF ? KIT_VOL_OFF : db;
}

static void mix_meters(void)                    /* the peaks since the last look; a meter falls 1 dB a look (25 dB a second) */
{
    int t, pk, over;
    for (t = 0; t < KIT_NTRACKS; t++) {
        pk = kit_track_meter(t);
        if (pk >= 32767) mix_over_at[t] = kit_ms() | 1u;   /* the track reached full scale: its strip's top goes red */
        mix_lvl[t] = (int8_t)mix_fall(pk, mix_lvl[t]);
    }
    kit_out_meter(&over);                       /* the output (D-398): the limiter turned it down, or (LIMIT off) it clipped */
    if (over) { mix_over_at[KIT_NTRACKS] = kit_ms() | 1u; mix_clip = (set.explain & 4) != 0; }   /* LIMIT off: it clipped */
}

static void mix_out_meter(void)                 /* OVER in the top line for 2 s: amber, the limiter turned it down; red, it clipped (D-398, D-400) */
{
    kit_rect(100, 6, 29, 12, BG);
    if (mix_over(KIT_NTRACKS)) kit_text(126, 7, "OVER", KIT_FONT_TINY, KIT_ALIGN_RIGHT, mix_clip ? REC : WARN);
}

static void mix_icon_faders(int x, int y, kit_color_t c)
{
    int i;
    static const int8_t DX[3] = { 0, 5, 10 }, CY[3] = { 4, 9, 2 };
    for (i = 0; i < 3; i++) { kit_rect(x + DX[i] + 1, y, 1, 12, c); kit_rect(x + DX[i] - 1, y + CY[i], 5, 3, c); }
}

static void mix_icon_keys(int x, int y, kit_color_t c)
{
    int i;
    kit_rect_outline(x, y, 17, 12, 1, c);
    for (i = 4; i <= 12; i += 4) kit_rect(x + i, y + 1, 1, 11, c);
    for (i = 3; i <= 11; i += 4) kit_rect(x + i, y + 1, 3, 6, c);
}

static void mix_header(void)
{
    int w, i, len = song.bars * KIT_TICKS_PER_BAR, pos = -1;
    char s[12];
    kit_rect(0, 0, KIT_W, 2, MODE_COL);
    w = kit_text(8, 5, "MIX", KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FG);
    kit_text(14 + w, 7, MXV_NAME[mix_view], KIT_FONT_TINY, KIT_ALIGN_LEFT,
             mix_view == MXV_TRACK ? mix_col(track) : mix_view == MXV_VOLUMES ? FG : mix_view == MXV_CHAIN ? ACC : MX_CUSTC);
    if (mix_view != MXV_CHAIN) {                /* SELECT: the mixer keys or the play keys (R-487); on FX CHAIN, the groups */
        mix_out_meter();
        mix_icon_faders(132, 7, mix_play ? MX_OFFC : FG);
        mix_icon_keys(150, 7, mix_play ? FG : MX_OFFC);
    }
    if (armed) kit_round_rect(177, 10, 8, 8, 4, REC);
    cat_int(s, song.bpm);
    w = kit_text(232, 7, s, KIT_FONT_TINY, KIT_ALIGN_RIGHT, kit_seq_playing() ? OK : MUTED);
    if (kit_seq_playing()) for (i = 0; i < 5; i++) { kit_rect(224 - w, 8 + i, i + 1, 1, OK); kit_rect(224 - w, 16 - i, i + 1, 1, OK); }
    else kit_rect(223 - w, 9, 6, 6, MUTED);     /* playing or stopped, before the tempo */
    if (kit_seq_playing() && kit_seq_tick() >= 0 && len > 0) pos = kit_seq_tick() * 32 / len;
    for (i = 0; i < 32; i++)
        kit_rect(8 + i * 7, 23, 6, 2, i == pos ? (armed ? REC : OK) : i % 4 == 0 ? KIT_RGB(58, 66, 82) : KIT_RGB(34, 41, 54));
}

static void mix_draw(void)
{
    int i, t;
    char s[16];
    kit_clear(BG);
    mix_header();
    if (mix_view == MXV_CHAIN) { ch_draw(); mix_drawn = kit_ms(); return; }   /* D-340 */
    for (i = 0; i < 4; i++) {                   /* the four boxes: what K1-K4 do now */
        int x = 8 + i * 57, w = 53, tt, p, v, lo, hi, vw;
        kit_color_t c;
        if (mix_view == MXV_TRACK) { tt = track; p = MX_TRACKP[i]; }
        else if (mix_view == MXV_VOLUMES) {
            if (i >= mix_nwin()) { kit_round_rect(x, 29, w, 44, 5, CARD); continue; }   /* tracks 5-6: K3, K4 turn nothing (D-354) */
            tt = mix_win() + i; p = MXP_VOL;
        }
        else { tt = mix_cust[i][0]; p = mix_cust[i][1]; }
        c = mix_view == MXV_TRACK ? mix_col(track) : mix_col(tt);
        v = mix_get(tt, p);
        lo = p == MXP_VOL ? KIT_VOL_OFF : p == MXP_PAN ? KIT_PAN_MIN : 0;
        hi = p == MXP_VOL ? KIT_VOL_MAX : p == MXP_PAN ? KIT_PAN_MAX : 100;
        if (mix_view == MXV_CUSTOM && kit_btn_held(KIT_BTN_EDIT) && mix_slot == i) {   /* the knob being assigned */
            kit_round_rect(x, 29, w, 44, 5, MX_CUSTC);
            kit_round_rect(x + 1, 30, w - 2, 42, 4, CARD);
        } else kit_round_rect(x, 29, w, 44, 5, CARD);
        if (mix_view == MXV_CUSTOM) {
            kit_text(x + 5, 30, track_name(tt), KIT_FONT_TINY, KIT_ALIGN_LEFT, mix_heard(tt) ? mix_col(tt) : MX_OFFC);
            kit_text(x + 5, 40, MXP_NAME[p], KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
            mix_fmt(s, p, v, 0);
            vw = kit_text(x + 5, 50, s, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FG);
            if (p != MXP_PAN && !(p == MXP_VOL && v <= KIT_VOL_OFF)) kit_text(x + 7 + vw, 53, p == MXP_VOL ? "dB" : "%", KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
        } else {
            kit_text(x + 5, 31, mix_view == MXV_TRACK ? MXP_NAME[p] : track_name(tt), KIT_FONT_TINY, KIT_ALIGN_LEFT,
                     mix_view == MXV_TRACK ? MUTED : mix_heard(tt) ? mix_col(tt) : MX_OFFC);
            mix_fmt(s, p, v, 0);
            vw = kit_text(x + 5, 44, s, KIT_FONT_SMALL, KIT_ALIGN_LEFT, FG);
            if (p != MXP_PAN && !(p == MXP_VOL && v <= KIT_VOL_OFF)) kit_text(x + 7 + vw, 49, p == MXP_VOL ? "dB" : "%", KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
        }
        kit_rect(x + 5, 66, w - 10, 3, MX_BAR);
        if (p == MXP_PAN) {                     /* from the centre, as the lab */
            int cx = x + w / 2, pw = (w - 10) / 2 * v / KIT_PAN_MAX;
            kit_rect(pw < 0 ? cx + pw : cx, 66, pw < -2 || pw > 2 ? (pw < 0 ? -pw : pw) : 2, 3, c);
        } else kit_rect(x + 5, 66, (w - 10) * (v - lo) / (hi - lo), 3, c);
    }
    if (KIT_NTRACKS > 4 && mix_view == MXV_VOLUMES)   /* the four strips K1..K4 turn (the six-tracks lab) */
        kit_rect(8 + mix_win() * MX_SP, 75, mix_nwin() * MX_SP - 4, 1, ACC);
    for (t = 0; t < KIT_NTRACKS; t++) {         /* the strips: the fader with its meter, dB, M and S */
        int x = 8 + t * MX_SP, w = MX_SW, off = !mix_heard(t), j;
        kit_color_t c = off ? MX_OFFC : mix_col(t);
        if (t == track) {
            int th = mix_play ? 2 : 1;
            kit_round_rect(x, 78, w, 158, 6, mix_play ? mix_col(t) : FG);
            kit_round_rect(x + th, 78 + th, w - 2 * th, 158 - 2 * th, 6 - th, BG);
        } else kit_round_rect(x, 78, w, 158, 6, MX_STRIP);
        kit_text(x + w / 2, 83, KIT_NTRACKS > 4 ? track_short(t) : track_name(t), KIT_FONT_TINY, KIT_ALIGN_CENTER, c);
        mix_fader(t);
        mix_fmt(s, MXP_VOL, mix_vol[t], 0);     /* as the lab: the number alone under the fader */
        kit_text(x + w / 2, 186, s, KIT_FONT_XSMALL, KIT_ALIGN_CENTER, off ? MX_OFFC : FG);
        mix_fmt(s, MXP_PAN, mix_pan[t], 0);     /* the pan under it, only when panned (D-400) */
        if (mix_pan[t]) kit_text(x + w / 2, 200, s, KIT_FONT_TINY, KIT_ALIGN_CENTER, MUTED);
        for (j = 0; j < 2; j++) {               /* M and S: what the keys set */
            int bw = KIT_NTRACKS > 4 ? 13 : 15, bx = x + w / 2 - bw - (KIT_NTRACKS > 4 ? 1 : 2) + j * (bw + (KIT_NTRACKS > 4 ? 2 : 4)), on = j ? mix_solo[t] : mix_mute[t];
            kit_color_t fg = j ? KIT_RGB(242, 184, 75) : KIT_RGB(239, 106, 106);
            kit_color_t bg = j ? KIT_RGB(90, 69, 18) : KIT_RGB(90, 30, 34);
            kit_round_rect(bx, 216, bw, 13, 3, on ? fg : KIT_RGB(52, 59, 72));
            kit_round_rect(bx + 1, 217, bw - 2, 11, 2, on ? bg : MX_STRIP);
            kit_text(bx + bw / 2 + 1, 218, j ? "S" : "M", KIT_FONT_TINY, KIT_ALIGN_CENTER, on ? fg : KIT_RGB(74, 81, 96));
        }
    }
    mix_drawn = kit_ms();
}

static void mix_frame(uint32_t now)             /* the meters move between full draws (R-478) */
{
    int t;
    if (now - mix_drawn < MIX_METER_MS || mix_view == MXV_CHAIN) return;
    mix_meters();
    for (t = 0; t < KIT_NTRACKS; t++) mix_fader(t);
    mix_out_meter();
    mix_drawn = now;
}

static void mix_lights(void)                    /* only the eight mixer keys, white: ON or DIM (R-484..R-486) */
{
    int k, t;
    for (k = 0; k < KIT_NKEYS; k++) kit_key_light(k, KIT_LIGHT_OFF);
    for (t = 0; t < KIT_NTRACKS; t++) {
        kit_key_light(MX_MUTE_KEY[t], mix_mute[t] ? KIT_LIGHT_DIM : KIT_LIGHT_ON);
        kit_key_light(MX_SOLO_KEY[t], mix_solo[t] ? KIT_LIGHT_ON : KIT_LIGHT_DIM);
    }
    if (mix_view == MXV_CHAIN) ch_lights();
    kit_btn_light(KIT_BTN_ARP, KIT_LIGHT_OFF);
    kit_btn_light(KIT_BTN_EDIT, KIT_LIGHT_OFF);
}

static void mix_draw_help(void)                 /* GLO held on MIX: its help, with the eight keys drawn (R-492) */
{
    const help_t *h = &HELPS[HP_MIX];
    int i;
    kit_clear(BG);
    kit_rect(0, 0, KIT_W, 2, MODE_COL);
    kit_text(8, 6, h->title, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FG);
    kit_text(232, 8, "GLO", KIT_FONT_TINY, KIT_ALIGN_RIGHT, ACC);
    kit_rect(8, 25, 224, 1, LINE);
    for (i = 0; i < HELP_LINES && h->lines[i]; i++) {   /* "KEY: what it does": the key, then what it does */
        const char *l = h->lines[i], *c = l;
        char k[16];
        int n = 0;
        while (*c && *c != ':') c++;
        if (*c) { while (l + n < c && n < 15) { k[n] = l[n]; n++; } k[n] = 0; c++; while (*c == ' ') c++; }
        else { k[0] = 0; c = l; }
        kit_text(10, 31 + i * 15, k, KIT_FONT_TINY, KIT_ALIGN_LEFT, FG);
        kit_text(76, 31 + i * 15, c, KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
    }
    kit_text(10, 142, "KEYS (mixer): tap on/off, hold: while held", KIT_FONT_TINY, KIT_ALIGN_LEFT, FG);
#if KIT_NTRACKS == 6
    for (i = 0; i < 12; i++) {                   /* a pair per track: mute (its number), solo (S) (#166) */
        static const char *const pair_notes[KIT_NTRACKS] = { "F3 G3", "A3 B3", "C4 D4", "E4 F4", "G4 A4", "B4 C5" };
        int t = i >> 1, mute = !(i & 1), x = 6 + t * 38 + (i & 1) * 17;
        char s[2] = { mute ? (char)('1' + t) : 'S', 0 };
        kit_round_rect(x, 158, 15, 34, 3, mute ? KIT_RGB(244, 246, 250) : MX_OFFC);
        kit_rect(x + 3, 184, 9, 3, mix_col(t));
        kit_text(x + 7, 169, s, KIT_FONT_TINY, KIT_ALIGN_CENTER, mute ? KIT_RGB(20, 23, 28) : FG);
        if (mute) kit_text(x + 16, 196, pair_notes[t], KIT_FONT_TINY, KIT_ALIGN_CENTER, KIT_RGB(93, 101, 115));
    }
    kit_text(120, 207, "each pair: mute, then solo", KIT_FONT_TINY, KIT_ALIGN_CENTER, MUTED);
#else
    for (i = 0; i < 8; i++) {                    /* a pair per track: mute (its letter), solo (S) */
        static const char *const pair_notes[KIT_NTRACKS] = { "F3  G3", "A3  B3", "C4  D4", "E4  F4" };
        int p = i >> 1, mute = !(i & 1), x = 10 + p * 58 + (i & 1) * 24;
        char s[2] = { 0, 0 };
        s[0] = mute ? track_name(p)[0] : 'S';
        kit_round_rect(x, 158, 22, 34, 3, mute ? KIT_RGB(244, 246, 250) : MX_OFFC);
        kit_text(x + 11, 169, s, KIT_FONT_TINY, KIT_ALIGN_CENTER, mute ? KIT_RGB(20, 23, 28) : FG);
        if (mute) kit_text(x + 23, 195, pair_notes[p], KIT_FONT_TINY, KIT_ALIGN_CENTER, KIT_RGB(93, 101, 115));
    }
    kit_text(120, 207, "each pair: mute, then solo", KIT_FONT_TINY, KIT_ALIGN_CENTER, MUTED);
#endif
    kit_text(120, 223, "lit: playing / solo   dim: muted / free", KIT_FONT_TINY, KIT_ALIGN_CENTER, MUTED);
}

/* the song file (songsave.c): the mix, kept and taken back */
static void mix_record(mix_rec_t *r)
{
    int t, i;
    for (t = 0; t < KIT_NTRACKS; t++) {
        r->vol[t] = mix_vol[t];
        for (i = 0; i < 4; i++) r->sends[t][i] = (uint8_t)kit_track_send_of(t, i);
    }
    for (i = 0; i < 4; i++) { r->cust[i][0] = mix_cust[i][0]; r->cust[i][1] = mix_cust[i][1]; }
    for (t = 0; t < KIT_NTRACKS; t++) { r->pan[t] = mix_pan[t]; r->width[t] = mix_width[t]; }
}

static void mix_restore(void)                   /* after the sounds are picked: the mix as kept, no mutes or solos (R-491) */
{
    int t, i;
    for (t = 0; t < KIT_NTRACKS; t++) mix_mute[t] = mix_solo[t] = 0;
    if (mix_have_loaded) {
        for (t = 0; t < KIT_NTRACKS; t++) {
            int v = mix_loaded.vol[t];
            mix_vol[t] = (int8_t)(v < KIT_VOL_OFF ? KIT_VOL_OFF : v > KIT_VOL_MAX ? KIT_VOL_MAX : v);
            mix_pan[t] = (int8_t)(mix_loaded.pan[t] < KIT_PAN_MIN ? KIT_PAN_MIN : mix_loaded.pan[t] > KIT_PAN_MAX ? KIT_PAN_MAX : mix_loaded.pan[t]);
            mix_width[t] = mix_loaded.width[t] > KIT_WIDTH_MAX ? KIT_WIDTH_MAX : mix_loaded.width[t];
            kit_track_sends(t, mix_loaded.sends[t][0], mix_loaded.sends[t][1], mix_loaded.sends[t][2], mix_loaded.sends[t][3]);
        }
        for (i = 0; i < 4; i++)
            if (mix_loaded.cust[i][0] < KIT_NTRACKS && mix_loaded.cust[i][1] < MXP_N) {
                mix_cust[i][0] = mix_loaded.cust[i][0];
                mix_cust[i][1] = mix_loaded.cust[i][1];
            }
        mix_have_loaded = 0;
    }
    mix_apply();
}
