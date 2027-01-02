/* SPDX-License-Identifier: GPL-3.0-only */
/* The drums template's PLAY page (ST-30, ST-38, ST-39; D-053), included by app.c before app_frame. Every key is its
 * own sound of the track's kit (27 a kit, fm1kit's drum kits), named on the screen as it plays; the octave does not
 * move them. PRESETS changes the kit, named on the top line; a key held and PRESETS puts the next sound of any kit
 * on that key (My kit). K1 REPEAT, K2 TUNE and K3 DECAY are the key played last's own: a held key with a repeat
 * plays again at that interval of the song's tempo (recorded as it plays), a tuned pitched sound names its note. */

#ifndef FM1_FEAT_SILENCE
#define FM1_FEAT_SILENCE 0                      /* EDIT SILENCE (#315, D-320): Studio only (variants.py) */
#endif
#define DR_NREPEATS 7
static const char *const DR_REPEATS[DR_NREPEATS] = { "off", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
static const uint8_t DR_REPEAT_TICKS[DR_NREPEATS] = { 0, 24, 12, 8, 6, 4, 3 };
#define DR_NDECAYS 9
static const uint8_t DR_DECAYS[DR_NDECAYS] = { 16, 24, 32, 48, 64, 90, 128, 180, 255 };   /* x/64 of the sound's */
static const char *const DR_DECAY_NAMES[DR_NDECAYS] = { "25 %", "38 %", "50 %", "75 %", "100 %", "140 %", "200 %", "280 %", "400 %" };

typedef struct { int8_t kit, src, tune; uint8_t decay, repeat, level, vel, att, hold, dec, grp, rvb, pp, pc, dly; int8_t sslot; uint8_t sidx; int16_t spred; int32_t sstart, slen; int32_t lo, hi; int16_t lpred; uint8_t lidx, rev; uint16_t gq; int8_t fine; uint8_t dfrom; kit_sample_edit_t edit; kit_sample_loop_t loop; } dr_pad_t;   /* pp, pc, dly: sends (ST-97); sslot..slen: a slice of a sample slot on the key (-1: none; ST-99) */   /* kit -1: the track's own kit */
typedef char dr_pad_size[sizeof(dr_pad_t) == 44 + 12 + 4 && sizeof(kit_sample_edit_t) == 12 ? 1 : -1];   /* fine (D-149) and dfrom (D-242) sit in what was padding: saved songs keep their layout */
/* a pad's shape (ST-96, API 45): EDIT SOUND's ATTACK, HOLD and DECAY in ms; HOLD ends with full (the whole sound) and key */
#define DR_NATTS 12                             /* #293: up to 2 s, the kit's longest (the first eight as before) */
static const uint16_t DR_ATTS[DR_NATTS] = { 0, 1, 2, 5, 10, 20, 50, 100, 200, 500, 1000, 2000 };
/* #121 (D-215): no HOLD. A key's hold field is its PLAY: 0 ONE SHOT, DR_NOTE_ON NOTE ON (the old HOLD key's index, so a song
 * saved with HOLD key plays NOTE ON); DECAY fades from the end of ATTACK (ONE SHOT) or from the release (NOTE ON), FULL: no fade.
 * A song saved before: HOLD full (21) is DECAY FULL, a HOLD in ms is dropped (dr_norm). */
#define DR_HOLD_FULL 21
#define DR_NOTE_ON 22
/* D-242 (owner, 2026-12-09): DECAY in fine steps, 5 ms to 3 s, and DECAY FROM (an MPC's Decay Mode): END, the fade ends
 * where the sound ends (new keys), or START, from the end of ATTACK (as before). dfrom 0 is a key saved before: its dec is
 * an index of the old table { 5, 10, 20, 40, 80, 150, 300, 600, 1200, FULL } and it keeps how it sounded (START). */
#define DR_NDECS 62
#define DR_DEC_FULL 61
static const uint16_t DR_DECS[DR_NDECS] = {
    5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 100,
    125, 150, 175, 200, 225, 250, 275, 300, 325, 350, 375, 400, 425, 450, 475, 500,
    600, 700, 800, 900, 1000, 1100, 1200, 1300, 1400, 1500, 1600, 1700, 1800, 1900, 2000,
    2100, 2200, 2300, 2400, 2500, 2600, 2700, 2800, 2900, 3000, 5 };   /* ms; FULL's 5: NOTE ON's release */
enum { DR_FROM_OLD = 0, DR_FROM_END, DR_FROM_START };
static const uint8_t DR_DEC_OLD[10] = { 0, 1, 3, 7, 15, 21, 27, 36, 42, DR_DEC_FULL };   /* the old table's steps in this one */
enum { DE_KIT = 0, DE_SOUND, DE_TRIM, DE_SILENCE, DE_LOOP, DE_FILTER, DE_EQ, DE_STEREO, DE_PADFX, DE_N };
static const char *const DR_ED[DE_N] = { "KIT", "SOUND", "TRIM", "SILENCE", "LOOP", "FILTER", "EQ", "STEREO", "PAD FX" };
static int dr_ed = -1;                          /* EDIT on a drums track: its tab, or -1 (ST-96) */
/* #315 (D-320): EDIT SILENCE, a part of a sample made silent for good (R-884..): FROM and TO 5 ms a click, the fades at its
 * edges, the pauses found; SELECT asks first. The rewrite is fm1kit's (kit_smp_silence); the keys on the slot follow it. */
#if FM1_FEAT_SILENCE
#define SI_STEP 110                             /* 5 ms a click at 22.05 kHz */
#define SI_W 11025                              /* zoomed: half a second round the edge that moves */
static const uint8_t SI_FADES[4] = { 2, 5, 10, 20 };   /* ms */
static struct { int8_t t, p, fade, pause, ask, edge, up; int32_t from, to; uint32_t zoom, msg; char m[24]; } si = { -1, -1, 1, -1, 0, 0, -1, 0, 0, 0, 0, {0} };
static int si_gen;                              /* a part rewritten: the zoom reads again */
static int si_apply(dr_pad_t *d, int from, int to, int fade);   /* sampler.c: the rewrite and the keys that follow it */
#endif
static int dr_all;                              /* EDIT PAD FX shows the track's keys together (R-809); a tap of EDIT ends it (R-812) */
/* MY KIT 1-3 (R-388..R-391): a kit's keys as saved, each its own kit's sound (never -1), kept with the song (songsave.c) */
#define DR_NMY 2                                /* MY KIT 1 and 2; dr_my 3 is the SAMPLE kit (D-132) */
#define DR_SAMPLE 3
static int sm_was, sm_was_t;                    /* the MY KIT the track played when the sampler opened (0: another kit), its track (R-1056) */
static struct { uint8_t used, base; dr_pad_t pads[KIT_DRUM_PADS]; } dr_mykit[DR_NMY];
static uint8_t dr_my[KIT_NTRACKS];              /* the track plays MY KIT n (1..3), or 0 */
static uint8_t dr_feelg[KIT_NTRACKS][KIT_DRUM_PADS];   /* #117, D-205: a key's feel group kept over a kit change (its
                                                   drum's kind + 1), or 0: its sound's own (kept with the song) */
static int dr_ask = -1;                         /* #117: the kit a track with notes is asked to change to, or -1 */
static int dr_save_to;                          /* the save panel is open on MY KIT n (1..3), or 0 */
static int dr_hat_key(int p) { return p == 1 || p == 3 || p == 13 || p == 15 || p == 17; }   /* the drum map's hats: group A */
/* In the RAM pool on both variants (Learn: its lessons use the ordinary RAM; Studio: six tracks, D-296).
 * Keep the same pad layout and song encoding on both variants. */
static dr_pad_t dr_pads[KIT_NTRACKS][KIT_DRUM_PADS] KIT_BIG;
static int dr_last[KIT_NTRACKS];                /* the pad played last (the knobs' pad) */
static uint32_t dr_next[KIT_DRUM_PADS];         /* a held key's next repeat, ms (0: none) */
static uint32_t dr_shown_until;                 /* a held key's sound changed: say so */

/* IDEAS and AUTO (ST-32, ST-33, D-054): the styles of drumstyle.c */
enum { DR_PLAY = 0, DR_IDEAS, DR_AUTO, DR_SHUF, DR_NPAGES = FM1_FEAT_SHUFFLE ? DR_SHUF + 1 : DR_SHUF };
static const char *const DR_PAGE[DR_SHUF + 1] = { "PLAY", "IDEAS", "AUTO", "SHUFFLE" };
static void sh_init(void);                      /* shuffle.c: SHUFFLE (#472) */
static void sh_open(void);
static void sh_poll(void);
static void sh_lights(void);
static int sh_event(const kit_event_t *e);
static kit_color_t sh_col(int p);
static void draw_drums_shuffle(void);
static const char *const DR_FILLS[3] = { "off", "4 bars", "8 bars" };
static const char *const DR_GHOSTS[3] = { "off", "soft", "more" };
typedef struct { uint8_t page, istyle, ivar, speed, hear, astyle, fills, ghosts; } dr_track_t;
static dr_track_t drt[KIT_NTRACKS];
static int dr_pad_var = -1;                     /* AUTO: the variant pad held (-1: none) */
static int dr_auto_started, dr_prev_tick = -1, dr_bars, dr_loops;
static const int8_t DR_VAR_KEY[DV_N] = { 0, 2, 4, 6, 7 };   /* AUTO's pads: F3 G3 A3 B3 C4: main busy fill break drop */

static const char *const DR_FX_NAMES[KIT_NFX] = { "off", "Punch", "MPC", "Lofi", "Tape" };
static int is_drums(void) { return set.role[track] == ROLE_DRUMS; }
static int dr_kit(int t) { int e, p; sound_of(snd[t], &e, &p); return e == KIT_ENGINE_DRUMS ? p : 0; }

/* a key's LEVEL 0..100, 1 a click (D-267, R-739; was 0..10); saved as LEVEL + DR_LVL0 so that a song saved before still reads:
 * dr_norm makes an old 0..10 ten times, as it sounded (80 is unity, as 8 was) */
#define DR_LVL0 100
#define DR_LVL(v) ((uint8_t)(DR_LVL0 + (v)))
static int dr_lv(const dr_pad_t *d) { return (int)d->level - DR_LVL0; }
static void dr_level_turn(dr_pad_t *d, int delta) { int v = dr_lv(d); knob_turn(&v, delta, 0, 100); d->level = DR_LVL(v); }
static void dr_level_text(char *s, const dr_pad_t *d) { cat_int(s, dr_lv(d)); }
/* the amounts of 100 steps (#225, D-374; were 0..10): a key's VELOCITY, sends and REVERB, the kit's FX amounts, FEEDBACK
 * and SIZE. Kept as amount + DR_A0, so that a song or kit saved before (0..10) reads as ten times, as it sounded. */
#define DR_A0 100
static int dr_am(uint8_t x) { return x >= DR_A0 ? x - DR_A0 : x * 10; }
static void dr_am_turn(uint8_t *x, int delta) { int v = dr_am(*x); knob_turn(&v, delta, 0, 100); *x = (uint8_t)(DR_A0 + v); }

static void dr_reset(dr_pad_t *d, int p)        /* a key's settings to their defaults (R-381) */
{
    d->tune = 0; d->decay = 4; d->repeat = 0; d->level = DR_LVL(80); d->vel = 10; d->att = 0; d->hold = 0; d->dec = DR_DEC_FULL;
    d->grp = (uint8_t)(dr_hat_key(p) ? 1 : 0); d->rvb = 0; d->pp = 10; d->pc = 10; d->dly = 0;   /* the lab's sends (R-396) */
    d->sslot = -1; d->slen = 0;
    d->lo = d->hi = 0; d->lpred = 0; d->lidx = 0; d->rev = 0; d->gq = 256; d->fine = 0; d->dfrom = DR_FROM_END;
    d->edit = (kit_sample_edit_t)KIT_SAMPLE_DEFAULT;
    d->loop = (kit_sample_loop_t){0};
}
static void dr_kfx_init(void);
static void dr_init(void)
{
    int t, p;
    dr_kfx_init();
    if (FM1_FEAT_SHUFFLE) sh_init();
    for (t = 0; t < KIT_NTRACKS; t++) {
        for (p = 0; p < KIT_DRUM_PADS; p++) { dr_pads[t][p].kit = -1; dr_pads[t][p].src = (int8_t)p; dr_reset(&dr_pads[t][p], p); dr_feelg[t][p] = 0; }
        dr_last[t] = 0;
        drt[t].page = DR_PLAY; drt[t].istyle = 0; drt[t].ivar = 0; drt[t].speed = MEL_NSPEEDS - 1; drt[t].hear = HEAR_LISTEN;
        drt[t].astyle = 0; drt[t].fills = 0; drt[t].ghosts = 1;
    }
}
static void dr_norm(dr_pad_t *d)                /* a key as saved before #121: HOLD full is DECAY FULL, a HOLD in ms goes */
{
    if (d->hold == DR_HOLD_FULL) { d->hold = 0; d->dec = DR_DEC_FULL; }
    else if (d->hold != DR_NOTE_ON) d->hold = 0;
    if (d->dfrom == DR_FROM_OLD) { d->dec = DR_DEC_OLD[d->dec < 10 ? d->dec : 9]; d->dfrom = DR_FROM_START; }   /* D-242: as it sounded */
    if (d->dfrom > DR_FROM_START) d->dfrom = DR_FROM_END;
    if (d->dec >= DR_NDECS) d->dec = DR_DEC_FULL;
    if (d->att >= DR_NATTS) d->att = DR_NATTS - 1;
    if (d->level <= 10) d->level = DR_LVL(d->level * 10);   /* D-267: a LEVEL saved as 0..10 */
    if (d->level < DR_LVL0 || d->level > DR_LVL(100)) d->level = DR_LVL(80);
}
static int sh_used(int t);
static void dr_send(int t, int p)               /* the pad's sound to fm1kit */
{
    dr_pad_t *d = &dr_pads[t][p];
    int slice = d->sslot >= 0 && d->slen > 0, full;
    kit_drum_pad_set(t, p, d->kit, d->src, d->tune, DR_DECAYS[d->decay]);
    kit_drum_pad_edit(t, p, &d->edit);
    kit_drum_pad_fine(t, p, d->fine);   /* TUNE's snap (R-445, D-149) */
    dr_norm(d);
    full = d->dec == DR_DEC_FULL;               /* a slice fades in 2 ms and out in 8, so that its cut does not click (#472) */
    kit_drum_pad_shape(t, p, dr_lv(d), dr_am(d->vel), slice && DR_ATTS[d->att] < 2 ? 2 : DR_ATTS[d->att],
                       d->hold == DR_NOTE_ON ? KIT_DRUM_HOLD_KEY : full && !slice ? KIT_DRUM_HOLD_FULL : full || d->dfrom == DR_FROM_END ? KIT_DRUM_HOLD_END : 0,
                       full && slice ? 8 : DR_DECS[d->dec], d->grp, dr_am(d->rvb) * 12 / 10);
    kit_drum_pad_sends(t, p, dr_am(d->pp), dr_am(d->pc), dr_am(d->dly));
    {   /* a slice on the key (ST-99), or the kit's own sound */
        kit_ima_t st;
        st.pred = d->spred; st.idx = d->sidx;
        kit_drum_pad_sample(t, p, d->sslot, (int)d->sstart, d->sslot >= 0 ? (int)d->slen : 0, &st);
        if (d->sslot >= 0) kit_drum_pad_loop(t, p, d->sslot, &d->loop);
        kit_drum_pad_trim(t, p, slice ? (FM1_FEAT_SHUFFLE && sh_used(t) ? 2 : 0) | (d->rev != 0) : 0, d->gq ? d->gq : 256);
    }
}
static void dr_keep(int t, int p);
static void dr_apply(int t, int p)              /* a key changed: to fm1kit, and kept in its MY KIT at once (#117) */
{
    dr_send(t, p);
    dr_keep(t, p);
}
/* TRIM (ST-99, R-425..R-427, D-135): START and END within the part the key may reach (lo..hi: the take while it is
 * there, else what was kept), REVERSE, and GAIN in dB steps up to the gain that brings the peak to 0 dBFS (24 dB at most) */
#define DR_NGAIN 25
static const uint16_t DR_GAIN[DR_NGAIN] = { 256, 287, 322, 362, 406, 455, 511, 573, 643, 722, 810, 908, 1019, 1144, 1283,
                                            1440, 1615, 1812, 2033, 2282, 2560, 2872, 3223, 3616, 4057 };   /* 10^(dB/20), Q8 */
static int dr_is_sample(const dr_pad_t *d) { return d->sslot >= 0 && d->slen > 0 && d->hi > d->lo; }
static char *sm_pc(char *q, int k);            /* sampler.c */
static void sm_analyse(int slot, int start, int len, kit_ima_t st, int *root, int *key, int *bpm);   /* sampler.c */
static struct { int8_t slot; int32_t start, len; int root, key; } dr_an = { -1, 0, 0, -1, -1 };
static void dr_found(const dr_pad_t *d, int *root, int *key)   /* a slice's note (cents) or key, as TAKE finds them; cached */
{
    if (!dr_is_sample(d)) { *root = *key = -1; return; }
    if (dr_an.slot != d->sslot || dr_an.start != d->sstart || dr_an.len != d->slen) {
        kit_ima_t st;
        int bpm;
        st.pred = d->spred; st.idx = d->sidx;
        sm_analyse(d->sslot, (int)d->sstart, (int)d->slen, st, &dr_an.root, &dr_an.key, &bpm);
        dr_an.slot = d->sslot; dr_an.start = d->sstart; dr_an.len = d->slen;
    }
    *root = dr_an.root; *key = dr_an.key;
}
#define DR_TUNE_MAX 24                          /* D-265: two octaves each way */
static void dr_tune_turn(dr_pad_t *d, int delta)   /* TUNE: a slice's first turn snaps it to the nearest note, then semitones (R-445) */
{
    int r, k, off = 0, v;
    dr_found(d, &r, &k);
    if (r >= 0) { int m = r + d->fine; off = m - (m + 50) / 100 * 100; }
    if (off) d->fine = (int8_t)(d->fine - off);
    else { v = d->tune; clampi(&v, delta, -DR_TUNE_MAX, DR_TUNE_MAX); d->tune = (int8_t)v; }
}
static void dr_tune_text(char *out, int kit, const dr_pad_t *d)   /* TUNE: a pitched sound names its note (R-131), a slice its
                                                 * note and cents or its key (R-445); else semitones */
{
    int n2 = kit_drum_note(kit, d->src, d->tune), r, ky;
    char *q;
    out[0] = 0;
    dr_found(d, &r, &ky);
    if (r >= 0) {
        int m = r + d->fine + d->tune * 100, c;
        n2 = (m + 50) / 100; c = m - n2 * 100;
        q = sm_pc(out, -1 - n2 % 12); q = cat_int(q, kit_octave(n2));
        if (c) { q = cat(q, c > 0 ? " +" : " "); cat(cat_int(q, c), "c"); }   /* as the lab: C#3 +15c */
    } else if (ky >= 0) {
        q = sm_pc(out, -1 - ((ky % 12 + d->tune) % 12 + 24) % 12);   /* as the lab: Am, Bbm */
        if (ky >= 12) cat(q, "m");
    } else if (n2 >= 0) cat_int(cat(out, kit_note_name(n2, KIT_NAMES_LETTERS)), kit_octave(n2));
    else { q = out; if (d->tune > 0) q = cat(q, "+"); cat(cat_int(q, d->tune), " st"); }
}
static int dr_trim_max(const dr_pad_t *d)       /* GAIN's MAX, Q8 (R-426) */
{
    kit_ima_t st;
    int top;
    st.pred = d->spred; st.idx = d->sidx;
    top = kit_smp_scan(d->sslot, (int)d->sstart, (int)(d->sstart + d->slen), &st, 0, 0);
    if (top <= 0) return 256;
    top = 32767 * 256 / top;
    return top < 256 ? 256 : top > DR_GAIN[DR_NGAIN - 1] ? DR_GAIN[DR_NGAIN - 1] : top;
}
static int dr_gain_db(int gq) { int i = 0; while (i + 1 < DR_NGAIN && DR_GAIN[i + 1] <= gq) i++; return i; }
/* D-472: DECAY FROM END of a ONE SHOT follows the fade's line: from FULL (no fade), left, 5 ms at the sound's end and
 * longer from there, until it covers the sound. FROM START and NOTE ON's release: longer to the right, as before (R-643) */
static int de_heard(int ms, const dr_pad_t *d);
static int dr_dec_end(const dr_pad_t *d) { return d->hold != DR_NOTE_ON && d->dfrom != DR_FROM_START; }
static int dr_dec_most(int t, int p)            /* the shortest step that covers the key's sound after its ATTACK */
{
    const dr_pad_t *d = &dr_pads[t][p];
    int i = 0, len = dr_is_sample(d) ? de_heard((int)(d->slen * 10 / (KIT_SMP_RATE / 100)), d)
                                     : kit_drum_len_ms(dr_src_kit(t, p), d->src) * DR_DECAYS[d->decay] / 64;
    while (i < DR_DEC_FULL - 1 && DR_DECS[i] < len - DR_ATTS[d->att]) i++;
    return i;
}
static void dr_dec_turn(int t, int p, int delta)
{
    dr_pad_t *d = &dr_pads[t][p];
    int v = d->dec, most;
    if (!dr_dec_end(d)) clampi(&v, delta, 0, DR_NDECS - 1);
    else {
        most = dr_dec_most(t, p);
        v = v == DR_DEC_FULL ? 0 : (v > most ? most : v) + 1;   /* 0: FULL, 1: 5 ms, 2: 10 ms ... */
        clampi(&v, -delta, 0, most + 1);
        v = v ? v - 1 : DR_DEC_FULL;
    }
    d->dec = (uint8_t)v;
}
static int dr_dec_pct(int t, int p)             /* the dial: it falls as the knob turns left, either way */
{
    const dr_pad_t *d = &dr_pads[t][p];
    int most;
    if (!dr_dec_end(d)) return d->dec * 100 / (DR_NDECS - 1);
    if (d->dec == DR_DEC_FULL) return 100;
    most = dr_dec_most(t, p);
    return d->dec >= most ? 0 : 100 - (d->dec + 1) * 100 / (most + 1);
}
static void dr_trim_knob(dr_pad_t *d, int k, int delta)
{
    int32_t a0 = d->sstart, a1 = d->sstart + d->slen, step = (d->hi - d->lo) / 200;
    if (step < 16) step = 16;
    if (k == 0 || k == 1) {
        if (k == 0) { a0 += delta * step; if (a0 < d->lo) a0 = d->lo; if (a0 > a1 - 256) a0 = a1 - 256; }
        else { a1 += delta * step; if (a1 > d->hi) a1 = d->hi; if (a1 < a0 + 256) a1 = a0 + 256; }
        if (a0 < d->lo) a0 = d->lo;             /* a part shorter than 256 samples stays as it is */
        if (a1 > d->hi) a1 = d->hi;
        if (a0 != d->sstart) {                  /* the decoder's state at the new START, read from lo */
            kit_ima_t st;
            st.pred = d->lpred; st.idx = d->lidx;
            kit_smp_advance(d->sslot, (int)d->lo, (int)a0, &st);
            d->spred = st.pred; d->sidx = st.idx;
        }
        d->sstart = a0; d->slen = a1 - a0;
        { int mx = dr_trim_max(d); if (d->gq > mx) d->gq = (uint16_t)mx; }
    } else if (k == 2) d->rev = (uint8_t)(delta > 0);
    else {
        int mx = dr_trim_max(d), i = dr_gain_db(d->gq);
        if (delta > 0) d->gq = (uint16_t)(i + 1 < DR_NGAIN && DR_GAIN[i + 1] < mx ? DR_GAIN[i + 1] : mx);
        else d->gq = (uint16_t)(d->gq > DR_GAIN[i] ? DR_GAIN[i] : i > 0 ? DR_GAIN[i - 1] : 256);
    }
}

/* the part a key may reach, read once (TRIM, LOOP, SILENCE: R-425..R-427): a peak a column of 220 */
static struct { int t, p; int32_t lo, hi; uint8_t pk[220]; } de_wc = { -1, -1, 0, 0, {0} };
static void de_wave_read(const dr_pad_t *d)
{
    if (de_wc.t != track || de_wc.p != dr_last[track] || de_wc.lo != d->lo || de_wc.hi != d->hi) {
        kit_ima_t st;
        st.pred = d->lpred; st.idx = d->lidx;
        kit_smp_scan(d->sslot, (int)d->lo, (int)d->hi, &st, de_wc.pk, 220);
        de_wc.t = track; de_wc.p = dr_last[track]; de_wc.lo = d->lo; de_wc.hi = d->hi;
    }
}
#if FM1_FEAT_SILENCE
static int si_fade_n(void) { return SI_FADES[si.fade] * 2205 / 100; }   /* the fade in samples */
static void si_clamp(const dr_pad_t *d)         /* FROM after the fade out's room, TO before the landing's (D-320) */
{
    int32_t f = si_fade_n(), lo = d->lo + f, hi = d->hi - f - 108;
    if (si.to > hi) si.to = hi;
    if (si.from > si.to - SI_STEP) si.from = si.to - SI_STEP;
    if (si.from < lo) si.from = lo;
    if (si.to < si.from + SI_STEP) si.to = si.from + SI_STEP;
}
static int si_fits(const dr_pad_t *d) { return d->hi - d->lo > 2 * 441 + 108 + 2 * SI_STEP; }   /* long enough to silence a part of */
static void si_open(const dr_pad_t *d)          /* a key the page has not shown: 30 % to 40 % of its part (as the lab) */
{
    int32_t span = d->hi - d->lo;
    if (si.t == track && si.p == dr_last[track]) { si_clamp(d); return; }
    si.t = (int8_t)track; si.p = (int8_t)dr_last[track]; si.pause = -1; si.ask = 0; si.zoom = 0;
    si.from = d->lo + span * 3 / 10; si.to = d->lo + span * 4 / 10;
    si_clamp(d);
}
/* the pauses (R-88x): quiet for 0.12 s or more, below a twentieth of the loudest column; the n-th's part; how many */
static int si_pauses(const dr_pad_t *d, int n, int32_t *a, int32_t *b)
{
    int32_t span = d->hi - d->lo;
    int c, mx = 0, st = -1, count = 0, need = (int)(2646 * 220 / (span > 0 ? span : 1)) + 1;
    de_wave_read(d);
    for (c = 0; c < 220; c++) if (de_wc.pk[c] > mx) mx = de_wc.pk[c];
    for (c = 0; c <= 220; c++) {
        int q = c < 220 && de_wc.pk[c] * 20 < mx;
        if (q && st < 0) st = c;
        if (!q && st >= 0) {
            int32_t pa = d->lo + span * (st + 1) / 220, pb = d->lo + span * (c - 1) / 220;
            if (c - st >= need && pb - pa >= SI_STEP) {
                if (count == n && a) { *a = pa; *b = pb; }
                count++;
            }
            st = -1;
        }
    }
    return count;
}
static void si_knob(dr_pad_t *d, int k, int delta)
{
    int v;
    if (si.ask) { si.ask = 0; return; }        /* a knob turned while it asks: no */
    if (k <= 1) { si.edge = (int8_t)k; si.zoom = kit_ms() + 1500; if (!si.zoom) si.zoom = 1; }
    if (k == 0) { si.from += delta * SI_STEP; if (si.from > si.to - SI_STEP) si.from = si.to - SI_STEP; }
    if (k == 1) { si.to += delta * SI_STEP; if (si.to < si.from + SI_STEP) si.to = si.from + SI_STEP; }
    if (k == 2) { v = si.fade; clampi(&v, delta, 0, 3); si.fade = (int8_t)v; }
    if (k == 3) {
        int n = si_pauses(d, 0, 0, 0);
        if (n) { v = si.pause < 0 && delta < 0 ? 0 : si.pause + delta; si.pause = (int8_t)(((v % n) + n) % n); si_pauses(d, si.pause, &si.from, &si.to); }
    }
    si_clamp(d);
}
static void si_yes(dr_pad_t *d)                 /* PLAY on the question: the part silenced (R-88x) */
{
    int32_t len = si.to - si.from, c = len * 100 / KIT_SMP_RATE;
    char *q;
    si.ask = 0;
    if (si_apply(d, (int)si.from, (int)si.to, si_fade_n()) < 0) cat(si.m, "Could not silence it");
    else { q = cat_int(cat(si.m, "Silenced "), (int)(c / 100)); q = cat(q, "."); if (c % 100 < 10) q = cat(q, "0"); cat(cat_int(q, (int)(c % 100)), " s"); }
    de_wc.t = -1; si.pause = -1; si_gen++;
    si.msg = kit_ms() + 2000; if (!si.msg) si.msg = 1;
}
#endif
static int dr_custom(int t)                     /* a key plays another sound than the kit's: My kit */
{
    int p;
    for (p = 0; p < KIT_DRUM_PADS; p++) if (dr_pads[t][p].kit >= 0 || dr_pads[t][p].src != p) return 1;
    return 0;
}
static int dr_src_kit(int t, int p) { return dr_pads[t][p].kit < 0 ? dr_kit(t) : dr_pads[t][p].kit; }
static const char *dr_name(int t, int p)        /* a key a slice was put on is named SLICE (#118, the owner 2026-12-08) */
{
    return dr_is_sample(&dr_pads[t][p]) ? "SLICE" : kit_drum_name(dr_src_kit(t, p), dr_pads[t][p].src);
}
/* the drum map v2 (D-121, R-364): F3..E4 hold the 12 sounds AUTO and IDEAS play; their keys are named by their role */
static const char *const DR_ROLE[12] = { "KICK", "HAT", "SNARE", "OPEN HAT", "CLAP", "SHAKER", "RIM", "TOM 1", "GHOST", "TOM 2", "PERC", "TOM 3" };
static const char *dr_title(int t, int p) { return p >= 0 && p < 12 && !dr_is_sample(&dr_pads[t][p]) ? DR_ROLE[p] : dr_name(t, p); }   /* its role until a slice is put on it */
static const char *dr_kit_title(int t)
{
    static const char *const MY[DR_NMY] = { "MY KIT 1", "MY KIT 2" };
    if (dr_my[t] == DR_SAMPLE) return "SAMPLE";
    if (dr_my[t]) return MY[dr_my[t] - 1];
    return dr_custom(t) ? "My kit" : kit_drum_kit_name(dr_kit(t));
}
static void sm_kit_pads(int t);
static void dr_load_kit(int t, int my)          /* a built-in kit's own sounds (my 0), MY KIT my as saved (an unsaved one: Dusty's), or SAMPLE (3) */
{
    if (my == DR_SAMPLE) { kit_track_notes_off(t); dr_my[t] = DR_SAMPLE; snd[t] = sound_index(KIT_ENGINE_DRUMS, 0); pick_sound(t); sm_kit_pads(t); return; }
    int p, base = my && dr_mykit[my - 1].used ? dr_mykit[my - 1].base : my ? 0 : dr_kit(t);
    kit_track_notes_off(t);
    dr_my[t] = (uint8_t)my;
    snd[t] = sound_index(KIT_ENGINE_DRUMS, base);
    pick_sound(t);
    for (p = 0; p < KIT_DRUM_PADS; p++) {
        if (my && dr_mykit[my - 1].used) dr_pads[t][p] = dr_mykit[my - 1].pads[p];
        else { dr_pads[t][p].kit = -1; dr_pads[t][p].src = (int8_t)p; dr_reset(&dr_pads[t][p], p); }
        if (dr_pads[t][p].kit == base) dr_pads[t][p].kit = -1;   /* its own kit's: as the kit plays it */
        dr_send(t, p);                          /* loaded, not changed: nothing to keep */
    }
}
static void dr_keep(int t, int p)               /* #117, D-205: a MY KIT key's change kept in that MY KIT at once */
{
    int my = dr_my[t], u, q;
    if (my < 1 || my > DR_NMY) return;
    if (!dr_mykit[my - 1].used) {               /* an unsaved MY KIT (Dusty's) becomes the kit as the track has it */
        dr_mykit[my - 1].used = 1;
        dr_mykit[my - 1].base = (uint8_t)dr_kit(t);
        for (q = 0; q < KIT_DRUM_PADS; q++) {
            dr_mykit[my - 1].pads[q] = dr_pads[t][q];
            if (dr_pads[t][q].kit < 0) dr_mykit[my - 1].pads[q].kit = (int8_t)dr_kit(t);
        }
    }
    dr_mykit[my - 1].pads[p] = dr_pads[t][p];
    if (dr_pads[t][p].kit < 0) dr_mykit[my - 1].pads[p].kit = (int8_t)dr_kit(t);
    for (u = 0; u < KIT_NTRACKS; u++)            /* the other tracks on the same MY KIT play it too */
        if (u != t && dr_my[u] == my) {
            dr_pads[u][p] = dr_mykit[my - 1].pads[p];
            if (dr_pads[u][p].kit == dr_kit(u)) dr_pads[u][p].kit = -1;
            dr_send(u, p);
        }
}
static int dr_feel_group(int t, int p)          /* the feel's kind for a key: kept over a kit change (#117), or its sound's */
{
    return dr_feelg[t][p] ? dr_feelg[t][p] - 1 : kit_drum_group(dr_src_kit(t, p), dr_pads[t][p].src);
}
static int dr_has_notes(int t)                  /* any section has notes on the track */
{
    int i;
    for (i = 0; i < KIT_NSEQS; i++) if (seqs[i].count[t]) return 1;
    return 0;
}
static void dr_kit_to(int t, int i)             /* PRESETS's kit: the built-in kits, then MY KIT 1, 2, SAMPLE (R-391, R-454) */
{
    int n = kit_preset_count(KIT_ENGINE_DRUMS), p;
    sm_was = 0;                                 /* a kit chosen over CHOP stays when the sampler closes (R-1056) */
    for (p = 0; p < KIT_DRUM_PADS; p++)         /* #117, D-205: the laid notes keep the feel they have; with none, */
        dr_feelg[t][p] = dr_has_notes(t) ? (uint8_t)(dr_feel_group(t, p) + 1) : 0;   /* the feel follows the sounds */
    if (i >= n) dr_load_kit(t, i - n + 1);
    else if (dr_my[t]) { snd[t] = sound_index(KIT_ENGINE_DRUMS, i); dr_load_kit(t, 0); }
    else { snd[t] = sound_index(KIT_ENGINE_DRUMS, i); pick_sound(t); }
    rl_apply(t);
}
static const char *dr_kit_name_of(int i)        /* a PRESETS kit index's name */
{
    int n = kit_preset_count(KIT_ENGINE_DRUMS);
    static const char *const MY[3] = { "MY KIT 1", "MY KIT 2", "SAMPLE" };
    return i >= n ? MY[i - n] : kit_drum_kit_name(i);
}
static void toast(const char *m);
static void dr_save_held(void)                  /* SAVE held on EDIT: the panel opens; held again on it: the kit is kept (R-388, R-389) */
{
    int p;
    if (!dr_save_to) { dr_save_to = dr_my[track] && dr_my[track] <= DR_NMY ? dr_my[track] : 1; dirty = 1; return; }
    dr_mykit[dr_save_to - 1].used = 1;
    dr_mykit[dr_save_to - 1].base = (uint8_t)dr_kit(track);
    for (p = 0; p < KIT_DRUM_PADS; p++) {
        dr_mykit[dr_save_to - 1].pads[p] = dr_pads[track][p];
        if (dr_pads[track][p].kit < 0) dr_mykit[dr_save_to - 1].pads[p].kit = (int8_t)dr_kit(track);
    }
    dr_my[track] = (uint8_t)dr_save_to;
    { static char m[20]; cat(cat(m, dr_kit_title(track)), " saved"); toast(m); }
    dr_save_to = 0;
    dirty = 1;
}

static uint32_t dr_repeat_ms(int ticks) { return (uint32_t)ticks * 60000u / ((uint32_t)song.bpm * KIT_TICKS_PER_BEAT); }

static void dr_hit(int key, int vel)
{
    int note = KIT_DRUM_LO + key;
    dr_hand++;                                  /* a key played by hand: the rows may scroll to it (#218) */
    kit_seq_note_on(track, note, vel);
    kit_midi_note_on(channel_of(track), note, vel);
}

/* EDIT (ST-96): KIT, SOUND, TRIM, PAD FX in turn (R-378) */
/* the kit's FX (ST-97, R-392..R-395, D-129): PUNCH, COLOR, SPACE; FX steps them, HOME closes */
typedef struct { kit_drum_fx_t f; uint8_t dtime, dfb, rtype, rsize; } dr_kfx_t;   /* f's amounts, dfb, rsize: dr_am (D-374) */
static kit_drum_fx_t dr_kfx_amt(const dr_kfx_t *k)   /* the kit's FX as fm1kit takes them, 0..100 */
{
    kit_drum_fx_t f = k->f;
    f.comp = (uint8_t)dr_am(k->f.comp); f.clip = (uint8_t)dr_am(k->f.clip);
    f.tape = (uint8_t)dr_am(k->f.tape); f.lofi = (uint8_t)dr_am(k->f.lofi); f.drive = (uint8_t)dr_am(k->f.drive); f.crush = (uint8_t)dr_am(k->f.crush);
    return f;
}
static dr_kfx_t dr_kfx[KIT_NTRACKS];
static void dr_kfx_send(int t) { kit_drum_fx_t f = dr_kfx_amt(&dr_kfx[t]); kit_drum_fx(t, &f); }
static int dr_fxp = -1;                         /* the FX page shown, or -1 */
enum { DF_PUNCH = 0, DF_COLOR, DF_SPACE, DF_N };
static const char *const DR_FXP[DF_N] = { "PUNCH", "COLOR", "SPACE" };
static const char *const DR_SPEEDS[3] = { "fast", "medium", "slow" }, *const DR_SHAPES[2] = { "soft", "hard" };
#define DR_NDLY 5
static const char *const DR_DLYN[DR_NDLY] = { "1/16", "1/8", "1/8 dot", "1/4", "1/4 dot" };
static const uint8_t DR_DLYB[DR_NDLY] = { 1, 2, 3, 4, 6 };   /* in sixteenths */
#define DR_NRVB 4
static const char *const DR_RVBN[DR_NRVB] = { "room", "plate", "hall", "spring" };
static void dr_kfx_init(void)
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) { dr_kfx_t z = { { 0, 1, 0, 0, 0, 0, 0, 0 }, 1, 4, 0, 5 }; dr_kfx[t] = z; }
}
static void dr_space_apply(int t)               /* SPACE: the bus's delay at the song's tempo and its reverb (shared, D-093) */
{
    static const uint8_t M[DR_NRVB] = { 5, 16, 28, 12 }, DAMP[DR_NRVB] = { 60, 15, 35, 70 }, PRE[DR_NRVB] = { 4, 0, 25, 8 };
    dr_kfx_t *k = &dr_kfx[t];
    kit_fx_t b;
    kit_reverb_shape_t r;
    int rs = dr_am(k->rsize), ms = DR_DLYB[k->dtime] * 15000 / song.bpm, sz = M[k->rtype] * (4 + (rs % 10 ? (rs * 12 + 50) / 100 : rs / 10 * 12 / 10)) * 127 / 448;
    kit_fx_bus_of(&b);
    b.dly_time = (uint8_t)kit_delay_time_for(ms);
    b.dly_fb = (uint8_t)(dr_am(k->dfb) * 12 / 10);
    if (!b.dly_mix) b.dly_mix = 100;
    kit_fx_bus(&b);
    r.size = (uint8_t)(sz > 127 ? 127 : sz); r.damp = DAMP[k->rtype]; r.pre_ms = PRE[k->rtype];
    kit_reverb_shape(&r);
    kit_reverb_type(k->rtype);                  /* room, plate, hall, spring: KIT_REVERB_ROOM.. (D-286) */
}
static int dr_punch_on(int t) { return dr_am(dr_kfx[t].f.comp) || dr_am(dr_kfx[t].f.clip); }
static int dr_color_on(int t) { const kit_drum_fx_t *f = &dr_kfx[t].f; return dr_am(f->tape) || dr_am(f->lofi) || dr_am(f->drive) || dr_am(f->crush); }
static int dr_fx_event(const kit_event_t *e)    /* the FX pages' events, while they show */
{
    dr_kfx_t *k = &dr_kfx[track];
    int v;
    if (e->type == KIT_EV_BTN_DOWN && (e->id == KIT_BTN_HOME || e->id == KIT_BTN_SCL || e->id == KIT_BTN_EDIT)) { dr_fxp = -1; dirty = 1; return e->id != KIT_BTN_EDIT; }
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_ALGORITHM) { dr_fxp = -1; return 0; }
    if (e->type != KIT_EV_ENC || e->id < KIT_ENC_KNOB1 || e->id > KIT_ENC_KNOB4) return 0;
    v = e->id - KIT_ENC_KNOB1;
    if (dr_fxp == DF_PUNCH) {                   /* R-393 */
        uint8_t *a[4] = { &k->f.comp, &k->f.speed, &k->f.clip, &k->f.shape };
        static const uint8_t hi[4] = { 100, 2, 100, 1 };
        if (v == 0 || v == 2) dr_am_turn(a[v], e->delta);   /* COMP, CLIP 0..100 (D-374) */
        else { int x = *a[v]; clampi(&x, e->delta, 0, hi[v]); *a[v] = (uint8_t)x; }
    } else if (dr_fxp == DF_COLOR) {            /* R-394 */
        uint8_t *a[4] = { &k->f.tape, &k->f.lofi, &k->f.drive, &k->f.crush };
        dr_am_turn(a[v], e->delta);
    } else {                                    /* R-395 */
        uint8_t *a[4] = { &k->dtime, &k->dfb, &k->rtype, &k->rsize };
        static const uint8_t hi[4] = { DR_NDLY - 1, 100, DR_NRVB - 1, 100 };
        if (v == 1 || v == 3) dr_am_turn(a[v], e->delta);   /* FEEDBACK, SIZE 0..100 (D-374) */
        else { int x = *a[v]; clampi(&x, e->delta, 0, hi[v]); *a[v] = (uint8_t)x; }
        dr_space_apply(track);
    }
    dr_kfx_send(track);
    dirty = 1;
    return 1;
}
static int dl_key;
static void dr_skip_sample(void)
{
    const dr_pad_t *d = &dr_pads[track][dr_last[track]];
    if (!FM1_FEAT_SILENCE && dr_ed == DE_SILENCE) dr_ed = DE_LOOP;   /* Studio only (D-320) */
    if (dr_ed == DE_LOOP && d->hold != DR_NOTE_ON) dr_ed = DE_FILTER;
    if (dr_ed >= DE_SILENCE && dr_ed <= DE_STEREO && !dr_is_sample(d)) dr_ed = DE_PADFX;
}
static void dr_edit_tap(void)
{
    dr_fxp = -1; dl_key = -1; dr_all = 0;
    dr_ed = dr_ed < 0 ? DE_KIT : (dr_ed + 1) % DE_N;
    dr_skip_sample();
    dirty = 1;
}

static void dr_edit_knob(kit_sample_edit_t *a, int knob, int delta)
{
    int v;
#define DR_ADJUST(field, lo, hi) do { v = a->field; clampi(&v, delta, lo, hi); a->field = v; } while (0)
    if (dr_ed == DE_FILTER) {
        if (knob == 0) DR_ADJUST(type, 0, 3);
        if (knob == 1) DR_ADJUST(cutoff, 0, 30);
        if (knob == 2) DR_ADJUST(resonance, 0, 100);
        if (knob == 3) DR_ADJUST(env, -100, 100);
    } else if (dr_ed == DE_EQ) {
        if (knob == 0) DR_ADJUST(low, -12, 12);
        if (knob == 1) DR_ADJUST(mid, -12, 12);
        if (knob == 2) DR_ADJUST(high, -12, 12);
        if (knob == 3) DR_ADJUST(freq, 0, 20);
    } else {
        if (knob == 0) DR_ADJUST(width, 0, 100);
        if (knob == 1) DR_ADJUST(delay, 5, 35);
        if (knob == 2) DR_ADJUST(detune, 0, 15);
        if (knob == 3) DR_ADJUST(mix, 0, 100);
    }
#undef DR_ADJUST
}
static void dr_new_sound(int key, int kit, int src)   /* R-379..R-381: a new sound on a key, its settings the defaults */
{
    dr_pad_t *d = &dr_pads[track][key];
    d->kit = (int8_t)kit; d->src = (int8_t)src;
    if (d->kit == dr_kit(track) && d->src == key) d->kit = -1;
    dr_reset(d, key);
    dr_apply(track, key);
    rl_apply(track);
    dr_hit(key, 100);
}
/* the sound list: kit by kit; in a kit, kicks first, then snares and claps, hats, toms and percussion (key order within) */
static void dr_list_at(int i, int *kit, int *src)
{
    int g, k, n = 0;
    *kit = i / KIT_DRUM_PADS; i %= KIT_DRUM_PADS; *src = 0;
    for (g = 0; g < 4; g++)
        for (k = 0; k < KIT_DRUM_PADS; k++)
            if (kit_drum_group(*kit, k) == g) { if (n == i) { *src = k; return; } n++; }
}
static int dr_list_pos(int kit, int src)
{
    int i;
    for (i = 0; i < KIT_DRUM_PADS; i++) { int kk, ss; dr_list_at(kit * KIT_DRUM_PADS + i, &kk, &ss); if (ss == src) return kit * KIT_DRUM_PADS + i; }
    return kit * KIT_DRUM_PADS;
}
/* The drum sound list (#121, R-634, R-636, R-637, D-215), as the sound browser: PRESETS on EDIT KIT (the key played last) or
 * with a key held opens it over the page and walks the sounds, on into the next group at the end of one; while it shows,
 * K1 jumps a group, back to the sound it was left on. The groups: each MY KIT's slices (when it has some), then the kits,
 * their sounds by kind. It closes 2 s after the last turn (a key held keeps it), and with HOME. Drawn in sbrowse.c. */
#define DL_NG (DR_NMY + 8)
#define DL_OPEN_MS 2000u
static int dl_key = -1;                         /* the key the list is for; -1: closed */
static uint32_t dl_at;
static int dl_g, dl_i;                          /* the group and the sound in it shown */
static int16_t dl_pos[DL_NG];                   /* where each group was left while the list is open, -1: its first */
static void dl_draw(void);                      /* sbrowse.c */
static int dl_ngroups(void) { int n = DR_NMY + kit_preset_count(KIT_ENGINE_DRUMS); return n > DL_NG ? DL_NG : n; }
static int dl_mypad(int g, int i)               /* MY KIT g+1's i-th key with a slice, or its count when i < 0 */
{
    int j, n = 0;
    if (!dr_mykit[g].used) return i < 0 ? 0 : -1;
    for (j = 0; j < KIT_DRUM_PADS; j++) if (dr_is_sample(&dr_mykit[g].pads[j])) { if (n == i) return j; n++; }
    return i < 0 ? n : -1;
}
static int dl_count(int g) { return g < DR_NMY ? dl_mypad(g, -1) : KIT_DRUM_PADS; }
static void dl_open(int key)                    /* on the key's sound: its slice in its MY KIT, else its kit's sound */
{
    dr_pad_t *d = &dr_pads[track][key];
    int g, j, i;
    dl_key = key;
    for (g = 0; g < DL_NG; g++) dl_pos[g] = -1;
    if (dr_is_sample(d))
        for (g = 0; g < DR_NMY; g++)
            for (i = 0; (j = dl_mypad(g, i)) >= 0; i++)
                if (dr_mykit[g].pads[j].sslot == d->sslot && dr_mykit[g].pads[j].sstart == d->sstart) { dl_g = g; dl_i = i; return; }
    i = dr_src_kit(track, key);
    dl_g = DR_NMY + i;
    dl_i = dr_list_pos(i, d->src) - i * KIT_DRUM_PADS;
}
static void dl_apply(void)                      /* the sound shown on the key: a new sound, its settings the defaults (R-381) */
{
    int key = dl_key;
    if (dl_g < DR_NMY) {                        /* a slice of a MY KIT, as it is there (the lab: its trim, reverse, gain) */
        const dr_pad_t *m = &dr_mykit[dl_g].pads[dl_mypad(dl_g, dl_i)];
        dr_pad_t *d = &dr_pads[track][key];
        dr_reset(d, key);
        d->kit = -1; d->src = (int8_t)key;
        d->sslot = m->sslot; d->sidx = m->sidx; d->spred = m->spred; d->sstart = m->sstart; d->slen = m->slen;
        d->lo = m->lo; d->hi = m->hi; d->lpred = m->lpred; d->lidx = m->lidx; d->rev = m->rev; d->gq = m->gq; d->fine = m->fine; d->edit = m->edit; d->loop = m->loop;
        if (d->loop.mode) { d->hold = m->hold; d->dec = m->dec; }
        if (dr_is_sample(d)) d->pp = 0;         /* a sample starts without PUNCH (R-808) */
        dr_apply(track, key);
        rl_apply(track);
        dr_hit(key, 100);
    } else {
        int k, src;
        dr_list_at((dl_g - DR_NMY) * KIT_DRUM_PADS + dl_i, &k, &src);
        dr_new_sound(key, k, src);
    }
    dr_last[track] = key;
}
static void dl_turn(int key, int delta)         /* PRESETS: a sound at a time, on into the next group (R-634, R-637) */
{
    int s = delta > 0 ? 1 : -1, n = dl_ngroups(), guard;
    if (dl_key != key) dl_open(key);
    while (delta) {
        dl_i += s;
        for (guard = 0; guard <= n && (dl_i < 0 || dl_i >= dl_count(dl_g)); guard++) {   /* on into the next group with sounds */
            dl_g = (dl_g + s + n) % n;
            dl_i = s > 0 ? 0 : dl_count(dl_g) - 1;
        }
        delta -= s;
    }
    dl_apply();
    dl_at = kit_ms();
    dirty = 1;
}
static void dl_group(int delta)                 /* K1 GROUP while it shows (R-636): the next group, where it was left */
{
    int s = delta > 0 ? 1 : -1, n = dl_ngroups(), guard;
    dl_pos[dl_g] = (int16_t)dl_i;
    for (guard = 0; guard < n; guard++) { dl_g = (dl_g + s + n) % n; if (dl_count(dl_g)) break; }
    dl_i = dl_pos[dl_g] >= 0 && dl_pos[dl_g] < dl_count(dl_g) ? dl_pos[dl_g] : 0;
    dl_apply();
    dl_at = kit_ms();
    dirty = 1;
}
static void dl_frame(uint32_t now)
{
    int k;
    if (dl_key < 0) return;
    if (!is_drums()) { dl_key = -1; dirty = 1; return; }
    for (k = 0; k < KIT_NKEYS; k++) if (kit_key_held(k)) { dl_at = now; break; }   /* a key held keeps it open */
    if ((int32_t)(now - dl_at) >= (int32_t)DL_OPEN_MS) { dl_key = -1; dirty = 1; }
}
static int dr_edit_event(const kit_event_t *e)
{
    int p = dr_last[track], v;
    dr_pad_t *d = &dr_pads[track][p];
    if (dr_save_to) {                           /* the save panel: K1 picks MY KIT 1-3, HOME cancels */
        if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_HOME) { dr_save_to = 0; dirty = 1; return 1; }
        if (e->type == KIT_EV_ENC && e->id == KIT_ENC_KNOB1) { v = dr_save_to - 1; clampi(&v, e->delta, 0, DR_NMY - 1); dr_save_to = v + 1; dirty = 1; return 1; }
        if (e->type == KIT_EV_ENC) return 1;
    }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_HOME && dl_key >= 0) { dl_key = -1; home_long = 1; dirty = 1; return 1; }   /* HOME: the list first */
    if (e->type == KIT_EV_BTN_DOWN && (e->id == KIT_BTN_HOME || e->id == KIT_BTN_SCL)) { dr_ed = -1; dl_key = -1; dirty = 1; return 1; }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_FX) { dr_ed = -1; dr_fxp = DF_PUNCH; dirty = 1; return 1; }
    if (e->type == KIT_EV_KEY_DOWN) { dr_last[track] = e->id; dr_skip_sample(); dr_hit(e->id, e->vel); dirty = 1; return 1; }
    if (e->type == KIT_EV_KEY_UP) { kit_seq_note_off(track, KIT_DRUM_LO + e->id); kit_midi_note_off(channel_of(track), KIT_DRUM_LO + e->id); return 1; }
    if (e->type != KIT_EV_ENC) return 0;
    if (e->id == KIT_ENC_ALGORITHM) { dr_ed = -1; return 0; }
    if (dr_ed == DE_KIT && e->id == KIT_ENC_PRESETS) {   /* the drum sound list for the key played last (R-379, R-634) */
        dl_turn(p, e->delta);
    } else if (dr_ed == DE_KIT && e->id == KIT_ENC_KNOB1 && dl_key >= 0) {   /* K1 GROUP while it shows (R-636) */
        dl_group(e->delta);
    } else if (dr_ed == DE_KIT && (e->id == KIT_ENC_KNOB1 || e->id == KIT_ENC_KNOB2)) {
        if (e->id == KIT_ENC_KNOB1) dr_level_turn(d, e->delta);
        else dr_am_turn(&d->vel, e->delta);   /* R-382: fixed (0) .. 100 (D-374) */
        dr_apply(track, p);
    } else if (dr_ed == DE_SOUND && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) {   /* R-629, silent (R-384) */
        if (e->id == KIT_ENC_KNOB1) dr_tune_turn(d, e->delta);
        if (e->id == KIT_ENC_KNOB2 && dr_is_sample(d)) { int n = e->delta < 0 ? -e->delta : e->delta; while (n--) dr_trim_knob(d, 3, e->delta); }   /* GAIN, a dB a detent (R-635: a sample's) */
        if (e->id == KIT_ENC_KNOB3 && dr_is_sample(d)) dr_trim_knob(d, 2, e->delta);   /* REVERSE */
        if (e->id == KIT_ENC_KNOB4) d->hold = (uint8_t)(e->delta > 0 ? DR_NOTE_ON : 0);   /* PLAY: ONE SHOT or NOTE ON */
        dr_apply(track, p);
    } else if (dr_ed == DE_SOUND && e->id == KIT_ENC_SELECT) {   /* the mute group: off, A, B, C, D (R-385) */
        v = d->grp; wrap(&v, e->delta > 0 ? 1 : -1, 5); d->grp = (uint8_t)v;
        dr_apply(track, p);
#if FM1_FEAT_SILENCE
    } else if (dr_ed == DE_SILENCE && dr_is_sample(d) && (e->id == KIT_ENC_SELECT || (e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4))) {
        si_open(d);                             /* #315 (R-88x): K1 FROM, K2 TO, K3 FADE, K4 PAUSE; SELECT asks */
        if (e->id == KIT_ENC_SELECT) { if (!si.ask && si_fits(d)) si.ask = 1; else si.ask = 0; }
        else si_knob(d, e->id - KIT_ENC_KNOB1, e->delta);
#endif
    } else if (dr_ed == DE_TRIM && e->id == KIT_ENC_SELECT) {   /* D-242: DECAY FROM END or START */
        d->dfrom = (uint8_t)(d->dfrom == DR_FROM_START ? DR_FROM_END : DR_FROM_START);
        dr_apply(track, p);
    } else if (dr_ed == DE_TRIM && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) {   /* R-628: START, END (a sample's), ATTACK, DECAY */
        if (e->id <= KIT_ENC_KNOB2 && dr_is_sample(d)) dr_trim_knob(d, e->id - KIT_ENC_KNOB1, e->delta);
        if (e->id == KIT_ENC_KNOB3) { v = d->att; clampi(&v, e->delta, 0, DR_NATTS - 1); d->att = (uint8_t)v; }
        if (e->id == KIT_ENC_KNOB4) dr_dec_turn(track, p, e->delta);
        dr_apply(track, p);
    } else if (dr_ed == DE_LOOP && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) {
        kit_sample_loop_t *l = &d->loop;
        if (e->id == KIT_ENC_KNOB1) {
            v = l->mode;
            clampi(&v, e->delta, 0, KIT_LOOP_PING);
            if (!l->mode && v) {
                *l = (kit_sample_loop_t){0, 40, 85, 20};
                if (d->dec == DR_DEC_FULL) d->dec = 21;   /* 150 ms release */
            }
            l->mode = v;
        } else if (l->mode) {
            if (l->mode == KIT_LOOP_AUTO) {
                int mode = kit_drum_pad_loop_mode(track,p);
                l->mode = mode ? mode : KIT_LOOP_FORWARD;
            }
            if (e->id == KIT_ENC_KNOB2) { v = l->start; clampi(&v,e->delta,0,l->end-1); l->start = v; }
            if (e->id == KIT_ENC_KNOB3) { v = l->end; clampi(&v,e->delta,l->start+1,100); l->end = v; }
            if (e->id == KIT_ENC_KNOB4) {
                l->mode = KIT_LOOP_FORWARD;
                v = l->fade; clampi(&v,e->delta,0,100); l->fade = v;
            }
        }
        dr_apply(track,p);
    } else if (dr_ed >= DE_FILTER && dr_ed <= DE_STEREO && dr_is_sample(d) &&
               e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) {
        dr_edit_knob(&d->edit, e->id - KIT_ENC_KNOB1, e->delta);
        dr_apply(track, p);
    } else if (dr_ed == DE_PADFX && e->id == KIT_ENC_SELECT) {   /* the key played last, or the track's keys together (R-809) */
        dr_all = !dr_all;
    } else if (dr_ed == DE_PADFX && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) {   /* the key's sends (R-396); every key's by the same turn (R-810) */
        int q, from = dr_all ? 0 : p, to = dr_all ? KIT_DRUM_PADS : p + 1;
        for (q = from; q < to; q++) {
            dr_pad_t *b = &dr_pads[track][q];
            uint8_t *a[4] = { &b->pp, &b->pc, &b->dly, &b->rvb };
            dr_am_turn(a[e->id - KIT_ENC_KNOB1], e->delta);
            dr_apply(track, q);
        }
    }
    dirty = 1;
    return 1;
}

/* the drums' events: 1 when the event was theirs */
static int dr_ask_up = -1;                      /* the button that answered: its release is the answer's too */
static int dr_ask_event(const kit_event_t *e)   /* #117: before every page's own buttons: PLAY yes, any other button no */
{
#if FM1_FEAT_SILENCE
    if (e->type == KIT_EV_BTN_UP && si.up >= 0 && e->id == si.up) { si.up = -1; return 1; }
    if (si.ask && (!is_drums() || dr_ed != DE_SILENCE)) si.ask = 0;
    if (si.ask && e->type == KIT_EV_BTN_DOWN) {  /* #315: SILENCE asks; PLAY yes, any other button no (as the sampler asks) */
        if (e->id == KIT_BTN_PLAY) si_yes(&dr_pads[track][dr_last[track]]); else si.ask = 0;
        if (e->id == KIT_BTN_HOME) { home_at = kit_ms(); home_long = 1; }
        si.up = (int8_t)e->id;
        dirty = 1;
        return 1;
    }
#endif
    if (e->type == KIT_EV_BTN_UP && e->id == dr_ask_up) { dr_ask_up = -1; return 1; }
    if (dr_ask < 0 || (e->type == KIT_EV_ENC && e->id == KIT_ENC_PRESETS)) return 0;   /* PRESETS still chooses */
    if (e->type == KIT_EV_BTN_DOWN) {
        if (e->id == KIT_BTN_PLAY) dr_kit_to(track, dr_ask);
        if (e->id == KIT_BTN_HOME) { home_at = kit_ms(); home_long = 1; }   /* the answer, not a HOME held */
        dr_ask = -1;
        dr_ask_up = e->id;
        dirty = 1;
        return 1;
    }
    return e->type == KIT_EV_ENC || e->type == KIT_EV_KEY_DOWN;   /* a question takes the knobs and new keys (R-242) */
}
static int dr_event(const kit_event_t *e)
{
    if (!is_drums() || song_page || help) return 0;
    if (dr_ed >= 0) return dr_edit_event(e);
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_HOME && dl_key >= 0) { dl_key = -1; home_long = 1; dirty = 1; return 1; }   /* HOME: the list */
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_FX) {   /* the kit's FX: PUNCH, COLOR, SPACE in turn (R-392) */
        dr_fxp = dr_fxp < 0 ? DF_PUNCH : (dr_fxp + 1) % DF_N;
        dirty = 1;
        return 1;
    }
    if (dr_fxp >= 0 && dr_fx_event(e)) return 1;
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_SCL) {   /* the pages: PLAY, IDEAS, AUTO, SHUFFLE */
        int v = drt[track].page;
        wrap(&v, 1, DR_NPAGES);
        drt[track].page = (uint8_t)v;
        dr_pad_var = -1;
        if (FM1_FEAT_SHUFFLE && v == DR_SHUF) sh_open();
        dirty = 1;
        return 1;
    }
    if (FM1_FEAT_SHUFFLE && drt[track].page == DR_SHUF && sh_event(e)) return 1;
    if (drt[track].page == DR_AUTO && (e->type == KIT_EV_KEY_DOWN || e->type == KIT_EV_KEY_UP)) {
        int v, which = -1;
        for (v = 0; v < DV_N; v++) if (DR_VAR_KEY[v] == e->id) which = v;
        if (e->type == KIT_EV_KEY_DOWN && which >= 0) {   /* a pad: its beat; the song starts with it */
            dr_pad_var = which;
            if (!kit_seq_playing() && !kit_seq_counting()) { kit_seq_follow(0); kit_seq_play(&song); dr_auto_started = 1; dr_bars = 0; }
        } else if (e->type == KIT_EV_KEY_UP && which == dr_pad_var) {
            int k, other = -1;
            for (v = 0; v < DV_N; v++) for (k = 0; k < KIT_NKEYS; k++) if (k == DR_VAR_KEY[v] && k != e->id && kit_key_held(k)) other = v;
            dr_pad_var = other;
            if (other < 0 && dr_auto_started && !armed) { kit_seq_stop(); bar = -1; dr_auto_started = 0; }
        }
        dirty = 1;
        return 1;
    }
    if (drt[track].page != DR_PLAY && e->type == KIT_EV_ENC && ((e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) || e->id == KIT_ENC_SELECT)) {
        dr_track_t *d = &drt[track];
        int v;
        if (d->page == DR_IDEAS) {
            if (e->id == KIT_ENC_KNOB1) { v = d->istyle; wrap(&v, e->delta, DS_NSTYLES); d->istyle = (uint8_t)v; }
            if (e->id == KIT_ENC_KNOB2 || e->id == KIT_ENC_SELECT) { v = d->ivar; wrap(&v, e->delta > 0 ? 1 : -1, DV_N); d->ivar = (uint8_t)v; }
            if (e->id == KIT_ENC_KNOB3) { v = d->speed; clampi(&v, e->delta > 0 ? 1 : -1, 0, MEL_NSPEEDS - 1); d->speed = (uint8_t)v; }
            if (e->id == KIT_ENC_KNOB4) { v = d->hear; wrap(&v, e->delta, BASS_NHEARS); d->hear = (uint8_t)v; }
        } else {
            if (e->id == KIT_ENC_KNOB1 || e->id == KIT_ENC_SELECT) { v = d->astyle; wrap(&v, e->delta > 0 ? 1 : -1, DS_NSTYLES); d->astyle = (uint8_t)v; }
            if (e->id == KIT_ENC_KNOB2) { v = d->fills; clampi(&v, e->delta, 0, 2); d->fills = (uint8_t)v; }
            if (e->id == KIT_ENC_KNOB4) { v = d->ghosts; clampi(&v, e->delta, 0, 2); d->ghosts = (uint8_t)v; }   /* ST-84, R-273: K3 FEEL, K4 GHOSTS */
            if (e->id == KIT_ENC_KNOB3) { v = rl_feel[track]; wrap(&v, e->delta, rl_nfeels()); rl_feel[track] = (uint8_t)v; rl_apply(track); }
        }
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_KEY_DOWN) {
        dr_last[track] = e->id;
        last_note = KIT_DRUM_LO + e->id;
        last_channel = 0;
        dr_hit(e->id, e->vel);
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_KEY_UP) {
        int note = KIT_DRUM_LO + e->id;
        dr_next[e->id] = 0;
        kit_seq_note_off(track, note);
        kit_midi_note_off(channel_of(track), note);
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_PRESETS) {
        int k, held = -1;
        for (k = 0; k < KIT_NKEYS; k++) if (kit_key_held(k)) held = k;
        if (held >= 0) {                        /* a key held: the drum sound list for that key (R-637; #116: a slice leaves it) */
            dl_turn(held, e->delta);
            dr_shown_until = kit_ms() + 1500;
        } else {                                /* the kit: the built-in kits, then MY KIT 1-3 (R-391) */
            int n = kit_preset_count(KIT_ENGINE_DRUMS), i = dr_ask >= 0 ? dr_ask : dr_my[track] ? n + dr_my[track] - 1 : dr_kit(track);
            wrap(&i, e->delta > 0 ? 1 : -1, n + DR_NMY + 1);   /* the built-in kits, MY KIT 1, MY KIT 2, SAMPLE (R-454) */
            if (dr_has_notes(track)) dr_ask = i;   /* #117, D-205: asked first; PRESETS still chooses which */
            else dr_kit_to(track, i);
        }
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_KNOB1 && dl_key >= 0) { dl_group(e->delta); return 1; }   /* K1 GROUP (R-636) */
    if (e->type == KIT_EV_ENC && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) {   /* PLAY: edit the last manual hit (#216) */
        int p = dr_last[track];
        dr_pad_t *d = &dr_pads[track][p];
        if (e->id == KIT_ENC_KNOB1) { dr_level_turn(d, e->delta); dr_apply(track, p); }
        if (e->id == KIT_ENC_KNOB2) { dr_tune_turn(d, e->delta); dr_apply(track, p); }   /* D-265: TUNE */
        if (e->id == KIT_ENC_KNOB3) { dr_dec_turn(track, p, e->delta); dr_apply(track, p); }
        if (e->id == KIT_ENC_KNOB4) { dr_am_turn(&d->rvb, e->delta); dr_apply(track, p); }
        dirty = 1;
        return 1;
    }
    return 0;
}

static void dr_frame(uint32_t now)
{
    int k;
    dl_frame(now);
    if (!is_drums()) return;
    (void)k;
    if (dr_shown_until && (int32_t)(now - dr_shown_until) >= 0) { dr_shown_until = 0; dirty = 1; }
#if FM1_FEAT_SILENCE
    if (si.zoom && (int32_t)(now - si.zoom) >= 0) { si.zoom = 0; dirty = 1; }   /* #315: the zoom and the note end */
    if (si.msg && (int32_t)(now - si.msg) >= 0) { si.msg = 0; dirty = 1; }
#endif
}

/* the keys, coloured by what they are: kicks, snares and claps, hats and shakers, toms and percussion */
static const kit_color_t DR_GROUP_COL[4] = { KIT_RGB(235, 110, 90), KIT_RGB(242, 175, 70), KIT_RGB(110, 200, 210), KIT_RGB(170, 140, 245) };
static void dr_keyboard(int y, int h, int dots)
{
    int k, wi = 0, last = dr_last[track];
    for (k = 0; k < KIT_NKEYS; k++) {
        int n = KIT_DRUM_LO + k, g = kit_drum_group(dr_src_kit(track, k), dr_pads[track][k].src);
        kit_color_t col = kit_key_held(k) ? FG : DR_GROUP_COL[g];
        if (!kit_is_white(n)) continue;
        kit_rect(wi * 15, y, 14, h, k == last ? col : KEY_W);
        kit_rect(wi * 15, y + h - 6, 14, 6, col);   /* the group's colour at the foot of each key */
        if (dots && dr_is_sample(&dr_pads[track][k])) kit_circle(wi * 15 + 7, y + h - 13, 2, KIT_RGB(255, 122, 182));
        wi++;
    }
    wi = 0;
    for (k = 0; k < KIT_NKEYS; k++) {
        int n = KIT_DRUM_LO + k, g = kit_drum_group(dr_src_kit(track, k), dr_pads[track][k].src), x, bh = h * 58 / 100;
        if (kit_is_white(n)) { wi++; continue; }
        x = wi * 15 - 5;
        kit_rect(x, y, 9, bh, kit_key_held(k) ? FG : k == last ? DR_GROUP_COL[g] : KEY_B);
        kit_rect(x + 2, y + bh - 5, 5, 4, DR_GROUP_COL[g]);
        if (dots && dr_is_sample(&dr_pads[track][k])) kit_circle(x + 4, y + bh - 11, 2, KIT_RGB(255, 122, 182));
    }
}

/* a drums track's sequence (#218, R-746..R-751): a row a key it uses, in keyboard order, 8 px or more; more than fit
 * scroll to a key played by hand; each hit where it plays, a line back to where it was played */
static uint8_t dr_scroll[KIT_NTRACKS];          /* #218: the first row shown when the sounds used do not fit */
static uint16_t dr_hand_seen[KIT_NTRACKS];     /* dr_hand when the rows last followed a key */
#define X_MORE 229
static void dr_more(int y, int up, int count)  /* rows out of sight: a small triangle and how many (#218) */
{
    char m[8];
    int i;
    for (i = 0; i < 4; i++) kit_rect(X_MORE - i, up ? y + i : y + 3 - i, 2 * i + 1, 1, MUTED);
    cat_int(m, count);
    kit_text(X_MORE - 6, y - 2, m, KIT_FONT_TINY, KIT_ALIGN_RIGHT, MUTED);
}
static void dr_step_label(int t, int k, int y, int h, int focus)   /* STEPS (#217): a drum row, its name in its group's colour, as dr_bar */
{
    char nm[8];
    const char *s = dr_title(t, k);
    int i, g = kit_drum_group(dr_src_kit(t, k), dr_pads[t][k].src);
    kit_rect(2, y, 42, h - 1, focus ? KIT_RGB(29, 42, 68) : KIT_RGB(18, 23, 34));
    kit_rect(2, y, 2, h - 1, DR_GROUP_COL[g]);
    for (i = 0; i < 6 && s[i]; i++) nm[i] = s[i];
    nm[i] = 0;
    kit_text(7, y + h / 2 - 4, nm, KIT_FONT_TINY, KIT_ALIGN_LEFT, DR_GROUP_COL[g]);
}
static void dr_bar(void)
{
    const int X0 = 44, W = 190, Y0 = 70, AH = 146;
    int n = 0, h, r, i, fit, s0, y = Y0 + 1, b = kit_seq_playing() ? kit_seq_tick() / KIT_TICKS_PER_BAR : 0;
    int8_t used[KIT_DRUM_PADS];
    uint32_t has = 0;
    int dim = mo_shown();                       /* MOTION: the beat dimmed under its lines (#222) */
    for (i = 0; i < song.count[track]; i++) has |= 1u << kit_drum_pad_of(kit_song_notes(&song, track)[i].note);
    for (i = 0; i < KIT_DRUM_PADS; i++) if (has >> i & 1u) used[n++] = (int8_t)i;   /* keyboard order (#218) */
    kit_round_rect(6, Y0 - 1, 228, AH + 2, 4, CARD);
    for (i = 0; i <= 16; i++) kit_rect(X0 + W * i / 16, Y0, 1, AH, sq_mix(i % 4 ? KIT_RGB(29, 35, 46) : KIT_RGB(58, 66, 82), CARD, dim ? 40 : 100));
    if (!n && dim) { mo_overlay(X0, Y0, W, AH, b * KIT_TICKS_PER_BAR, KIT_TICKS_PER_BAR); return; }
    if (!n) {                                   /* the track's sequence, empty: how to record live, how to open STEPS (#218) */
        ctext(120, Y0 + AH / 2 - 12, "REC + PLAY, then play: your beat appears here", KIT_FONT_TINY, MUTED);
        ctext(120, Y0 + AH / 2 + 2, "SEQ: STEPS, to put sounds in by hand", KIT_FONT_TINY, MUTED);
        return;
    }
    h = (AH - n) / n;
    if (h > 24) h = 24;
    if (h < 8) h = 8;                           /* rows 8 px or more (the owner, #218); more than fit scroll */
    fit = (AH + 1) / (h + 1);
    s0 = dr_scroll[track];
    if (dr_hand_seen[track] != dr_hand) {       /* a key played by hand: its row shows; the beat playing never moves them */
        for (r = 0; r < n && used[r] != dr_last[track]; r++) ;
        if (r < n) {                            /* (a key just recorded has its row once its note is in) */
            dr_hand_seen[track] = dr_hand;
            if (r < s0) s0 = r;
            if (r >= s0 + fit) s0 = r - fit + 1;
        }
    }
    if (s0 > n - fit) s0 = n - fit;
    if (s0 < 0) s0 = 0;
    dr_scroll[track] = (uint8_t)s0;
    for (r = s0; r < n && r < s0 + fit; r++, y += h + 1) {
        int k = used[r], g = kit_drum_group(dr_src_kit(track, k), dr_pads[track][k].src);
        kit_color_t col = DR_GROUP_COL[g], ncol = dim ? sq_mix(col, BG, 40) : col;
        {
            char nm[8];
            const char *t = dr_title(track, k);
            for (i = 0; i < 6 && t[i]; i++) nm[i] = t[i];
            nm[i] = 0;
            kit_text(9, y + h / 2 - 4, nm, KIT_FONT_TINY, KIT_ALIGN_LEFT, col);
        }
        if (dr_is_sample(&dr_pads[track][k])) kit_circle(40, y + h / 2, 2, KIT_RGB(255, 122, 182));
        for (i = 0; i < song.count[track]; i++) {
            const kit_song_note_t *v = &kit_song_notes(&song, track)[i];
            int at, gt, x, gx, vh;
            if (kit_drum_pad_of(v->note) != k) continue;
            at = kit_seq_place(&song, track, i);
            gt = v->start;                      /* where it was recorded (on the GRID, R-371) */
            if (at / 16 / KIT_TICKS_PER_BAR != b && gt / KIT_TICKS_PER_BAR != b) continue;
            x = X0 + (at - b * KIT_TICKS_PER_BAR * 16) * W / (KIT_TICKS_PER_BAR * 16);
            gx = X0 + (gt - b * KIT_TICKS_PER_BAR) * W / KIT_TICKS_PER_BAR;
            if (x < X0 - 4 || x > X0 + W + 4) continue;
            if (h >= 9 && x != gx) kit_rect(gx < x ? gx : x, y + h / 2, (x > gx ? x - gx : gx - x) + 1, 1, dim ? sq_mix(MUTED, BG, 40) : MUTED);
            vh = (h - 4) * (v->vel ? v->vel : 100) / 127;
            if (vh < 2) vh = 2;
            {   /* its left edge where it plays (on the grid line), as long as it was held (the owner, 2026-11-27) */
                int wd = v->len * W / KIT_TICKS_PER_BAR;
                if (wd < 4) wd = 4;
                if (x + wd > X0 + W) wd = X0 + W - x;
                if (wd < 2) wd = 2;
                kit_round_rect(x, y + (h - vh) / 2, wd, vh, vh < 4 ? vh / 2 : 2, ncol);
            }
        }
    }
    if (s0) dr_more(Y0 + 3, 1, s0);
    if (n > s0 + fit) dr_more(Y0 + AH - 7, 0, n - s0 - fit);
    if (dim) mo_overlay(X0, Y0, W, AH, b * KIT_TICKS_PER_BAR, KIT_TICKS_PER_BAR);   /* its lines, the playhead, the moves left */
    else if (kit_seq_playing())                      /* the playhead at its 1/16 step (D-253): the same picture whenever in the step
                                                 * the page is drawn */
        kit_rect(X0 + W * (kit_seq_tick() % KIT_TICKS_PER_BAR / (KIT_TICKS_PER_BAR / 16)) / 16, Y0, 2, AH, KIT_RGB(60, 207, 122));
}
static void sm_play_map(int selected); /* sampler.c owns the TAKE boundaries and peak cache */
static void draw_drums(void)
{
    int p = dr_last[track], note = KIT_DRUM_LO + p, kit = dr_src_kit(track, p);
    int take = dr_my[track] == DR_SAMPLE;
    dr_pad_t *d = &dr_pads[track][p];
    char v[20], s[64], *q;
    kit_color_t col = DR_GROUP_COL[kit_drum_group(kit, d->src)];
    kit_clear(BG);
    top("PLAY");
    v[0] = 0; dr_level_text(v, d);
    card(0, "LEVEL", v, dr_lv(d) != 80);
    dr_tune_text(v, kit, d);
    card(1, "TUNE", v, d->tune != 0 || d->fine != 0);
    if (d->dec == DR_DEC_FULL) cat(v, "FULL"); else cat(cat_int(v, DR_DECS[d->dec]), " ms");
    card(2, "DECAY", v, d->dec != DR_DEC_FULL);
    cat_int(v, dr_am(d->rvb));
    card(3, "REVERB", v, dr_am(d->rvb) != 0);

    if (take && dr_is_sample(d)) cat_int(cat(v, "SLICE "), p + 1);
    else cat(v, take ? "EMPTY" : dr_title(track, p));
    kit_text(8, 63, v, KIT_FONT_MEDIUM, KIT_ALIGN_LEFT, col);
    q = cat_int(cat(s, kit_note_name(note, KIT_NAMES_LETTERS)), kit_octave(note));
    if (dr_is_sample(d)) {
        q = cat_int(cat(q, "  "), d->slen * 1000 / KIT_SMP_RATE);   /* the part the key plays (R-1151) */
        q = cat(q, " ms");
    } else if (!take) {
        q = cat(cat(q, "  "), dr_name(track, p));
        q = cat(cat(q, "  "), kit_drum_kit_name(kit));
    }
    kit_text(8, 95, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, dr_shown_until ? ACC : MUTED);
    q = cat(s, d->hold == DR_NOTE_ON ? "NOTE ON" : "ONE SHOT");
    if (d->rev) q = cat(q, "  REVERSE");
    if (d->grp) {
        char group[2] = { (char)('A' + d->grp - 1), 0 };
        cat(cat(q, "  GROUP "), group);
    }
    kit_text(8, 118, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, FG);
    if (take) sm_play_map(p);
    else dr_keyboard(150, 90, 1);
    if (dl_key >= 0) dl_draw();                 /* a held key's drum sound list over the page (R-637) */
}

/* the track's sequence on a drums track (D-266, R-732..R-734): the DRUMS PLAY page with the sequence on the top line, a pink
 * dot by the keys that play a sample; K1 LEVEL and K2 TUNE of the key played last, K3 QUANTIZE, K4 LENGTH */
static void dr_seq_knob(int id, int d)
{
    int p = dr_last[track], v;
    dr_pad_t *pd = &dr_pads[track][p];
    if (id == KIT_ENC_KNOB1) { dr_level_turn(pd, d); dr_apply(track, p); }
    if (id == KIT_ENC_KNOB2) { dr_tune_turn(pd, d); dr_apply(track, p); }
}
static void draw_drums_seq(void)
{
    int p = dr_last[track], note = KIT_DRUM_LO + p;
    dr_pad_t *d = &dr_pads[track][p];
    char v[16], s[40], *q;
    kit_clear(BG);
    cat_int(cat(v, "SEQ "), cur_seq + 1);
    if (mo_shown()) { char *e = v; while (*e) e++; cat(e, " MOTION"); }
    top(v);
    dr_bar();
    q = cat_int(cat(s, kit_note_name(note, KIT_NAMES_LETTERS)), kit_octave(note));
    cat(cat(q, "  "), dr_title(track, p));
    kit_text(6, 222, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, dr_shown_until ? ACC : MUTED);
    if (mo_shown()) { mo_cards(); sq_toast(); return; }   /* MOTION (#222) */
    v[0] = 0; dr_level_text(v, d);
    card(0, "LEVEL", v, dr_lv(d) != 80);
    dr_tune_text(v, dr_src_kit(track, p), d);
    card(1, "TUNE", v, d->tune != 0 || d->fine != 0);
    card(2, "QUANTIZE", SQ_QN[sq_q[track]], sq_q[track] != 0);
    cat(cat_int(v, song.bars), song.bars > 1 ? " bars" : " bar");
    card(3, "LENGTH", v, 0);
    sq_toast();
}

/* EDIT on a drums track (ST-96), drawn as the Sound Edit pages are and as the sampler lab draws it (D-084): the key and
 * its page on top, the four pages as segments, a panel with the sound, the four knobs as dials */
static void fx_dial(int cx, const char *label, const char *value, int percent, kit_color_t col);
#define DE_INK KIT_RGB(233, 236, 242)
#define DE_BG KIT_RGB(14, 16, 23)
#define DE_DIM KIT_RGB(108, 115, 134)
#define DE_GRID KIT_RGB(38, 44, 58)
#define DE_FAINT KIT_RGB(120, 78, 100)    /* PAD FX's colour at half: a send some keys have (R-811) */
#define DE_DIMMER KIT_RGB(70, 76, 92)
static const kit_color_t DE_PAGE_COL[DE_N] = { KIT_RGB(111, 183, 255), KIT_RGB(126, 224, 138), KIT_RGB(255, 179, 71), KIT_RGB(176, 184, 204), KIT_RGB(255, 209, 102), KIT_RGB(83, 214, 232), KIT_RGB(199, 155, 255), KIT_RGB(106, 226, 180), KIT_RGB(255, 158, 203) };
static const kit_color_t DE_KNOB_COL[4] = { KIT_RGB(255, 107, 107), KIT_RGB(255, 209, 102), KIT_RGB(83, 214, 232), KIT_RGB(199, 155, 255) };

static int de_env(int t, int len, const dr_pad_t *d)   /* the pad's shape at t ms of a sound len ms long, 0..1000 (full: 1000) */
{
    int at = DR_ATTS[d->att], de = DR_DECS[d->dec];
    if (t < at) return t * 1000 / at;
    if (d->hold == DR_NOTE_ON || d->dec == DR_DEC_FULL) return 1000;   /* NOTE ON: full while held (R-631); FULL: no fade (R-632) */
    if (d->dfrom != DR_FROM_START) {            /* D-242, END: full, then the fade ends where the sound ends (as the engine) */
        if (de > len - at) de = len - at;
        if (de < 1) return t >= len ? 0 : 1000;
        t -= len - de;
        return t < 0 ? 1000 : t >= de ? 0 : 1000 - t * 1000 / de;
    }
    t -= at;
    return t >= de ? 0 : 1000 - t * 1000 / de;
}
static int de_heard(int ms, const dr_pad_t *d)  /* a slice's ms as heard at its TUNE and snap: ms / 2^(cents / 1200) */
{
    static const uint16_t DN[13] = { 65535, 61858, 58386, 55109, 52016, 49097, 46341, 43740, 41285, 38968, 36781, 34716, 32768 };   /* 2^(-k/12), Q16 */
    int c = d->tune * 100 + d->fine, o = 0, k;
    uint32_t m;
    while (c < 0) { c += 1200; o--; }
    while (c >= 1200) { c -= 1200; o++; }
    k = c / 100;
    m = DN[k] - (uint32_t)(DN[k] - DN[k + 1]) * (uint32_t)(c % 100) / 100u;
    m = (uint32_t)ms * (m >> 4) >> 12;
    return (int)(o >= 0 ? m >> o : m << -o);
}
/* EQ's gain at oct (octaves above 50 Hz, x 256), in 1/256 dB: LOW's shelf at 100 Hz, MID's bell (Q 1), HIGH's shelf at
 * 8 kHz, as sample_edit.c plays them; a cut is its boost upside down (D-473). With W = (f / f0)^2 each is a power of
 * (T + 10^(dB/10)) / (T + 1): T is W for LOW, 1 / W for HIGH and W + 1 / W - 2 for MID. Integers: the apps have no float. */
static int sed_log2_q8(uint32_t x);
static uint32_t sed_exp2_q16(int oct_q8);
static int de_eq(const kit_sample_edit_t *a, int oct)
{
    static const uint16_t UP[13] = { 1024, 1289, 1623, 2043, 2572, 3238, 4077, 5132, 6461, 8134, 10240, 12891, 16230 };   /* 10^(dB/10), x 1024 */
    const int g[3] = { a->low, a->mid, a->high };
    int i, v, db = 0;
    for (i = 0; i < 3; i++) {
        int w = 2 * (oct - (i == 0 ? 256 : i == 1 ? 512 + a->freq * 6812 / 100 : 1874));
        uint32_t t;
        if (!g[i]) continue;
        if (w > 3584) w = 3584;
        if (w < -3584) w = -3584;
        t = sed_exp2_q16(i == 2 ? -w : w) >> 6;
        if (i == 1) { t += sed_exp2_q16(-w) >> 6; t = t > 2048 ? t - 2048 : 0; }
        v = (sed_log2_q8(t + UP[g[i] < 0 ? -g[i] : g[i]]) - sed_log2_q8(t + 1024)) * 3;   /* 10 log10 = 3.01 log2 */
        db += g[i] < 0 ? -v : v;
    }
    return db;
}
static int de_nat(int t, int len)               /* the sound's own fall: 80 dB over len ms, 0..1000 */
{
    int e = len > 0 ? t * 1329 / len : 0, v = 1000 >> (e / 100);
    return v - (v / 2) * (e % 100) / 100;
}
/* the sound over win ms: a bar a column, as tall as it sounds (its fall, times the pad's shape when shape) */
static void de_sec(char *v, int32_t n)          /* samples at 22050 Hz as "1.25 s" */
{
    int32_t c = n * 100 / KIT_SMP_RATE;
    char *q = cat_int(v, (int)(c / 100));
    q = cat(q, ".");
    if (c % 100 < 10) q = cat(q, "0");
    cat(cat_int(q, (int)(c % 100)), " s");
}
static void de_wave(int y, int h, int win, int len, const dr_pad_t *d, int shape, kit_color_t col)
{
    int x, mid = y + h / 2, rev = d && d->rev && dr_is_sample(d);   /* REVERSE: drawn back to front, as it plays (#292) */
    uint32_t r = 0x9E3779B9u;
    for (x = 0; x < 220; x++) {
        int t = x * win / 220, a = de_nat(t, len), v;
        if (shape) a = a * de_env(t, len, d) / 1000;
        r = r * 1664525u + 1013904223u;
        v = a * (60 + (int)(r >> 28) * 40 / 15) / 100 * (h / 2) / 1000;
        if (v < 1) v = a ? 1 : 0;
        if (v) kit_rect(rev ? 229 - x : 10 + x, mid - v, 1, v * 2, col);
    }
}
static void de_strip(int x0, int y, int h)      /* the drum map: a key each, its group's colour, the key played last */
{
    int k, wi = 0, ww = 13, last = dr_last[track];
    for (k = 0; k < KIT_NKEYS; k++) {
        int n = KIT_DRUM_LO + k, g = kit_drum_group(dr_src_kit(track, k), dr_pads[track][k].src);
        if (!kit_is_white(n)) continue;
        kit_rect(x0 + wi * ww, y, ww - 1, h, k == last ? DR_GROUP_COL[g] : DE_GRID);
        kit_rect(x0 + wi * ww + 1, y + h - 4, ww - 3, 3, DR_GROUP_COL[g]);
        wi++;
    }
    wi = 0;
    for (k = 0; k < KIT_NKEYS; k++) {
        int n = KIT_DRUM_LO + k, g = kit_drum_group(dr_src_kit(track, k), dr_pads[track][k].src), x, bh = h * 58 / 100;
        if (kit_is_white(n)) { wi++; continue; }
        x = x0 + wi * ww - 4;
        kit_rect(x, y, 8, bh, k == last ? DR_GROUP_COL[g] : DE_BG);
        kit_rect(x + 1, y + bh - 3, 6, 2, DR_GROUP_COL[g]);
    }
}
static void draw_drums_ask(void)                /* #117, D-205: a kit change on a track with notes, as the sampler asks */
{
    kit_color_t col = KIT_RGB(255, 158, 203);
    kit_round_rect(15, 60, 210, 106, 9, col);
    kit_round_rect(16, 61, 208, 104, 8, KIT_RGB(10, 13, 19));
    kit_text(120, 72, dr_kit_name_of(dr_ask), KIT_FONT_XSMALL, KIT_ALIGN_CENTER, col);
    kit_text(120, 94, "Change the kit?", KIT_FONT_SMALL, KIT_ALIGN_CENTER, DE_INK);
    kit_text(120, 118, "The notes keep their feel", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
    kit_text(120, 140, "PLAY: yes, HOME: no", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
}
static void draw_drums_save(void)               /* the save panel (R-388): MY KIT 1-3, K1 picks; as the lab draws it */
{
    int i;
    char v[4];
    kit_clear(DE_BG);
    kit_text(6, 4, "SAVE THE KIT", KIT_FONT_SMALL, KIT_ALIGN_LEFT, DE_INK);
    kit_text(234, 7, "SAVE", KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, DE_PAGE_COL[DE_PADFX]);
    kit_rect_outline(4, 34, 232, 120, 1, DE_GRID);
    for (i = 0; i < DR_NMY; i++) {
        int y = 40 + i * 34, on = dr_save_to == i + 1;
        static const char *const MY[DR_NMY] = { "MY KIT 1", "MY KIT 2" };
        kit_round_rect(10, y, 220, 30, 5, on ? KIT_RGB(74, 42, 68) : DE_GRID);
        kit_text(18, y + 8, MY[i], KIT_FONT_XSMALL, KIT_ALIGN_LEFT, on ? DE_INK : DE_DIM);
        kit_text(222, y + 10, dr_mykit[i].used ? "saved" : "empty", KIT_FONT_TINY, KIT_ALIGN_RIGHT, on ? DE_INK : DE_DIM);
    }
    kit_text(120, 142, "SAVE: keep it here   HOME: cancel", KIT_FONT_TINY, KIT_ALIGN_CENTER, DE_DIM);
    v[0] = (char)('0' + dr_save_to); v[1] = 0;
    fx_dial(30, "MY KIT", v, (dr_save_to - 1) * 100, DE_KNOB_COL[0]);
}
static void draw_drums_edit(void)
{
    if (dr_save_to) { draw_drums_save(); return; }
    {
    static const char *const LAB[DE_N][4] = {
        { "LEVEL", "VELOCITY", "", "" }, { "TUNE", "GAIN", "REVERSE", "PLAY" },
        { "START", "END", "ATTACK", "DECAY" }, { "FROM", "TO", "FADE", "PAUSE" }, { "MODE", "START", "END", "FADE" },
        { "TYPE", "CUTOFF", "RESO", "ENV" },
        { "LOW", "MID", "HIGH", "MID FREQ" }, { "WIDTH", "DELAY", "DETUNE", "MIX" },
        { "PUNCH", "COLOR", "DELAY", "REVERB" } };   /* #121 (R-628, R-629) */
    int p = dr_last[track], i, k = dr_src_kit(track, p), pct[4] = {0}, on[4] = {1, 1, 1, 1};
    int len = kit_drum_len_ms(k, dr_pads[track][p].src) * DR_DECAYS[dr_pads[track][p].decay] / 64;
    dr_pad_t *d = &dr_pads[track][p];
    kit_color_t col = DE_PAGE_COL[dr_ed];
    int smp = dr_is_sample(d);
    char val[4][16], s[48], *q;
    int note = KIT_DRUM_LO + p;
    kit_clear(DE_BG);
    q = cat_int(cat(s, kit_note_name(note, KIT_NAMES_LETTERS)), kit_octave(note));
    cat(cat(q, "  "), dr_title(track, p));
    kit_text(6, 4, dr_ed == DE_PADFX && dr_all ? "ALL KEYS" : s, KIT_FONT_SMALL, KIT_ALIGN_LEFT, DE_INK);   /* R-809 */
    kit_text(234, 7, DR_ED[dr_ed], KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, col);
    int count = smp ? DE_N : 4, page = !smp && dr_ed == DE_PADFX ? 3 : dr_ed;
    if (smp && d->hold != DR_NOTE_ON) {
        count--;
        if (page > DE_LOOP) page--;
    }
    if (smp && !FM1_FEAT_SILENCE) {             /* Learn: no SILENCE tab (D-320) */
        count--;
        if (page > DE_SILENCE) page--;
    }
    for (i = 0; i < count; i++) {
        int a = 6 + 228 * i / count, b = 6 + 228 * (i + 1) / count;
        kit_rect(a, 25, b - a - 4, 3, i == page ? col : DE_GRID);
    }
    kit_rect_outline(4, 34, 232, 120, 1, DE_GRID);
    for (i = 0; i < 4; i++) val[i][0] = 0;
    if (len < 20) len = 20;
    if (dr_ed == DE_KIT) {
        int n = 0;
        while (kit_drum_kit_name(n)[0] != '?') n++;
        q = cat(s, dr_name(track, p)); cat(cat(q, "  "), kit_drum_kit_name(k));
        kit_text(10, 38, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, DE_DIM);
        de_wave(50, 56, len * 3 / 5, len, d, 0, DR_GROUP_COL[kit_drum_group(k, d->src)]);
        de_strip(12, 112, 38);
        dr_level_text(val[0], d); pct[0] = dr_lv(d);
        if (dr_am(d->vel)) cat_int(val[1], dr_am(d->vel)); else cat(val[1], "fixed");
        pct[1] = dr_am(d->vel);
        (void)n;
    } else if (dr_ed == DE_SOUND) {             /* #121 (R-629): TUNE, and a sample's GAIN and REVERSE (R-635), PLAY; SELECT the MUTE GROUP (R-633) */
        int mx = smp ? dr_trim_max(d) : 0, gdb = dr_gain_db(d->gq);
        q = cat(s, "MUTE GROUP ");
        if (d->grp) { char g[2] = { (char)('A' + d->grp - 1), 0 }; q = cat(q, g); } else q = cat(q, "OFF");
        cat(q, " (SELECT)");
        kit_text(10, 38, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, d->grp ? DE_INK : DE_DIM);
        de_wave(54, 80, len * 3 / 5, len, d, 0, smp ? col : KIT_RGB(111, 122, 140));
        kit_text(10, 138, "keys of one group cut each other", KIT_FONT_TINY, KIT_ALIGN_LEFT, DE_DIM);
        dr_tune_text(val[0], k, d);
        pct[0] = (d->tune + DR_TUNE_MAX) * 100 / (2 * DR_TUNE_MAX);
        if (!smp) { cat(val[1], "-"); cat(val[2], "-"); on[1] = on[2] = 0; }
        else {
            if (d->gq >= mx && mx > 256) cat(val[1], "MAX");
            else { q = val[1]; if (gdb > 0) q = cat(q, "+"); cat(cat_int(q, gdb), " dB"); }
            pct[1] = gdb * 100 / 24;
            cat(val[2], d->rev ? "on" : "off"); pct[2] = d->rev ? 100 : 0;
        }
        cat(val[3], d->hold == DR_NOTE_ON ? "NOTE ON" : "ONE SHOT"); pct[3] = d->hold == DR_NOTE_ON ? 100 : 0;
#if FM1_FEAT_SILENCE
    } else if (dr_ed == DE_SILENCE && smp) {  /* #315 (R-88x), as silence-lab v2 draws it: the part, its fades, the pauses */
        static struct { int32_t v0, lo; int ok, t, p, gen; uint8_t pk[220]; } zc KIT_BIG;   /* in the pool: RAM is full */
        int32_t span = d->hi - d->lo, n0, vn, f = si_fade_n();
        int zoom = si.zoom != 0 && span > SI_W, x, x0, x1, fw, np;
        const uint8_t *pk;
        si_open(d);
        de_wave_read(d);
        np = si_pauses(d, 0, 0, 0);
        if (zoom) {                             /* half a second round the edge that moves, read when it moves */
            int32_t c = si.edge ? si.to : si.from;
            n0 = c - (SI_W >> 1);
            if (n0 > d->hi - SI_W) n0 = d->hi - SI_W;
            if (n0 < d->lo) n0 = d->lo;
            vn = SI_W;
            if (!zc.ok || zc.v0 != n0 || zc.t != track || zc.p != p || zc.gen != si_gen || zc.lo != d->lo) {
                kit_ima_t st;
                st.pred = d->lpred; st.idx = d->lidx;
                kit_smp_advance(d->sslot, (int)d->lo, (int)n0, &st);
                kit_smp_scan(d->sslot, (int)n0, (int)(n0 + SI_W), &st, zc.pk, 220);
                zc.ok = 1; zc.v0 = n0; zc.t = track; zc.p = p; zc.gen = si_gen; zc.lo = d->lo;
            }
            pk = zc.pk;
        } else { n0 = d->lo; vn = span > 0 ? span : 1; pk = de_wc.pk; }
        x0 = 8 + (int)((si.from - n0) * 22 / (vn / 10 > 0 ? vn / 10 : 1));
        x1 = 8 + (int)((si.to - n0) * 22 / (vn / 10 > 0 ? vn / 10 : 1));
        if (x0 < 8) x0 = 8;
        if (x0 > 228) x0 = 228;
        if (x1 < 8) x1 = 8;
        if (x1 > 228) x1 = 228;
        if (si.pause >= 0) { q = cat(cat_int(cat(s, "PAUSE "), si.pause + 1), " of "); cat_int(q, np); }
        else if (np) cat(cat_int(s, np), np > 1 ? " pauses found (K4)" : " pause found (K4)");
        else cat(s, "no pause found");
        kit_text(10, 38, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, DE_DIM);
        kit_text(230, 38, zoom ? (si.edge ? "ZOOM: TO" : "ZOOM: FROM") : "SELECT: silence it", KIT_FONT_TINY, KIT_ALIGN_RIGHT, DE_DIM);
        kit_rect(x0, 48, x1 - x0 > 1 ? x1 - x0 : 1, 102, KIT_RGB(58, 31, 39));
        for (x = 0; x < 220; x++) {
            int in = 8 + x >= x0 && 8 + x < x1, v = pk[x] * 46 / 255;
            if (v > 48) v = 48;
            if (v < 1) v = 1;
            kit_rect(8 + x, 99 - v, 1, v * 2, in ? KIT_RGB(255, 143, 143) : KIT_RGB(217, 221, 230));
        }
        fw = (int)(f * 220 * (zoom ? 1 : 8) / vn);   /* the fades: slopes at the edges, eight times wider unzoomed so they show */
        kit_line(x0 - fw, 52, x0, 146, DE_INK);
        kit_line(x0, 146, x1, 146, DE_INK);
        kit_line(x1, 146, x1 + fw, 52, DE_INK);
        kit_rect(x0, 48, 1, 102, DE_KNOB_COL[0]); kit_rect(x0 - 2, 48, 5, 5, DE_KNOB_COL[0]);
        kit_rect(x1 - 1, 48, 1, 102, DE_KNOB_COL[1]); kit_rect(x1 - 3, 48, 5, 5, DE_KNOB_COL[1]);
        de_sec(val[0], si.from - d->lo); pct[0] = span ? (int)((si.from - d->lo) * 100 / span) : 0;
        de_sec(val[1], si.to - d->lo); pct[1] = span ? (int)((si.to - d->lo) * 100 / span) : 0;
        cat(cat_int(val[2], SI_FADES[si.fade]), " ms"); pct[2] = si.fade * 33;
        if (si.pause >= 0) cat_int(cat(cat_int(val[3], si.pause + 1), "/"), np); else cat(val[3], "-");
        pct[3] = np ? (si.pause + 1) * 100 / np : 0;
#endif
    } else if ((dr_ed == DE_TRIM || dr_ed == DE_LOOP) && dr_is_sample(d)) {   /* R-425..R-427: the part it may reach, the part it plays */
        int32_t span = d->hi - d->lo, a0 = d->sstart, a1 = d->sstart + d->slen;
        int x0 = 8 + (int)((a0 - d->lo) * 22 / (span / 10 > 0 ? span / 10 : 1)), x1 = 8 + (int)((a1 - d->lo) * 22 / (span / 10 > 0 ? span / 10 : 1));
        int x, last = 0, ms = (int)(d->slen * 10 / (KIT_SMP_RATE / 100));   /* the part that plays, in ms */
        de_wave_read(d);                        /* the waveform, read once */
        int hm = de_heard(ms, d);                /* the part as heard (TUNE), for DECAY FROM END */
        if (x1 > 228) x1 = 228;
        if (x0 >= x1) x0 = x1 - 1;
        kit_rect(x0, 48, x1 - x0 > 1 ? x1 - x0 : 1, 102, KIT_RGB(52, 34, 50));
        for (x = 0; x < 220; x++) {
            int in = 8 + x >= x0 && 8 + x < x1, v = de_wc.pk[x] * (in ? d->gq : 256) / 256;
            v = v * 46 / 255;
            if (v > 48) v = 48;
            if (v < 1) v = 1;
            kit_rect(8 + x, 99 - v, 1, v * 2, in ? col : KIT_RGB(91, 74, 99));
        }
        kit_rect(x0, 48, 1, 102, DE_INK);
        kit_rect(x1 - 1, 48, 1, 102, DE_INK);
        if (dr_ed == DE_LOOP) {
            static const char *const modes[] = { "Off", "Auto", "Fwd", "Ping" };
            kit_sample_loop_t *l = &d->loop;
            int mode = kit_drum_pad_loop_mode(track,p);
            kit_text(10, 37, d->rev ? "TURN REVERSE OFF" : !l->mode ? "HOLD A SAMPLE" :
                     !mode ? "UNAVAILABLE" :
                     mode == KIT_LOOP_PING ? "PING-PONG" : "FORWARD", KIT_FONT_TINY, KIT_ALIGN_LEFT, DE_INK);
            cat(val[0], modes[l->mode]); pct[0] = l->mode*100/3;
            if (l->mode) {
                pct[1] = l->start; pct[2] = l->end; pct[3] = l->fade;
                for (i = 1; i <= 2; i++) {
                    x = x0 + (x1-x0-1)*pct[i]/100;
                    kit_rect(x,49,1,100,DE_KNOB_COL[i]);
                    kit_rect(x-2,49,5,5,DE_KNOB_COL[i]);
                    cat(cat_int(val[i],pct[i]),"%");
                }
                if (mode != KIT_LOOP_PING) cat(cat_int(val[3],l->fade),"ms");
                else on[3] = 0;
            } else on[1] = on[2] = on[3] = 0;
        } else {
            last = 148;                             /* from the bottom left (as the lab) */
            for (x = x0; x < x1 && x1 > x0 + 1; x++) {   /* ATTACK and DECAY, straight lines over the part that plays (as the lab) */
                int y = 148 - de_env((x - x0) * hm / (x1 - x0), hm, d) * 98 / 1000;
                kit_line(x > x0 ? x - 1 : x, last, x, y, DE_INK);
                last = y;
            }
            de_sec(val[0], a0 - d->lo); pct[0] = span ? (int)((a0 - d->lo) * 100 / span) : 0;
            de_sec(val[1], a1 - d->lo); pct[1] = span ? (int)((a1 - d->lo) * 100 / span) : 100;
        }
    } else if (dr_ed == DE_TRIM) {              /* a kit sound: its shape over its fall; START and END not used (R-635) */
        int x, last = 0, win = len * 3 / 5;
        if (d->hold != DR_NOTE_ON && d->dec != DR_DEC_FULL && DR_ATTS[d->att] + DR_DECS[d->dec] > win) win = DR_ATTS[d->att] + DR_DECS[d->dec];
        if (d->hold != DR_NOTE_ON && d->dec != DR_DEC_FULL && d->dfrom != DR_FROM_START) win = len;   /* END: the whole sound */
        de_wave(52, 96, win, len, d, 1, KIT_RGB(70, 78, 96));
        last = 146;                             /* from the bottom left (as the lab) */
        for (x = 0; x <= 220; x++) {
            int y = 146 - de_env(x * win / 220, len, d) * 92 / 1000;
            kit_line(x ? 9 + x : 10, last, 10 + x, y, col);
            last = y;
        }
        cat(val[0], "-"); cat(val[1], "-"); on[0] = on[1] = 0;
    } else if (dr_ed == DE_FILTER) {
        static const char *const types[] = { "Off", "Low", "High", "Band" };
        const kit_sample_edit_t *a = &d->edit;
        int x, last = 0, cut = 12 + a->cutoff * 7;
        cat(val[0], types[a->type]); cat(cat_int(val[1], kit_cut_hz[a->cutoff]), "Hz");
        cat(cat_int(val[2], a->resonance), "%"); cat(cat_int(val[3], a->env), "%");
        pct[0] = a->type * 100 / 3; pct[1] = a->cutoff * 100 / 30; pct[2] = a->resonance; pct[3] = (a->env + 100) / 2;
        kit_text(12, 40, a->type ? "20 Hz" : "FILTER OFF", KIT_FONT_TINY, KIT_ALIGN_LEFT, DE_DIM);
        if (a->type) kit_text(222, 40, "20 kHz", KIT_FONT_TINY, KIT_ALIGN_RIGHT, DE_DIM);
        kit_line(cut, 55, cut, 145, DE_GRID);
        for (x = 12; x <= 222; x++) {
            int dx = x - cut, r = dx < 0 ? -dx : dx;
            int roll = a->type == 3 ? r : a->type == 1 ? dx : -dx;
            int y = 81 + (roll > 60 ? 60 : roll < 0 ? 0 : roll) - (r < 16 ? (16-r)*a->resonance/80 : 0);
            if (!a->type) y = 81;
            if (x > 12) kit_line(x-1, last, x, y, a->type ? col : DE_DIM);
            last = y;
        }
    } else if (dr_ed == DE_EQ) {
        const kit_sample_edit_t *a = &d->edit;
        int gains[3] = { a->low, a->mid, a->high };
        int x, y, last = 0, center = 63 + a->freq * 137 / 20;   /* 50 Hz .. 16 kHz (log) on x 12..226: the curve as it sounds (D-473) */
        for (i = 0; i < 3; i++) {
            cat(cat_int(cat(val[i], gains[i] > 0 ? "+" : ""), gains[i]), "dB");
            pct[i] = (gains[i] + 12) * 100 / 24;
        }
        cat(cat_int(val[3], kit_mid_hz[a->freq]), "Hz"); pct[3] = a->freq * 5;
        kit_text(38, 40, "100 Hz", KIT_FONT_TINY, KIT_ALIGN_CENTER, DE_DIM);
        kit_text(200, 40, "8 kHz", KIT_FONT_TINY, KIT_ALIGN_CENTER, DE_DIM);
        kit_line(center, 55, center, 145, DE_GRID);
        for (x = 12; x <= 226; x++) {
            y = 100 - de_eq(a, (x - 12) * 9955 / 1000) / 128;       /* 2 px a dB */
            if (y < 55) y = 55;
            if (y > 145) y = 145;
            kit_line(x, 100, x, y, KIT_RGB(48, 39, 64));
            if (x > 12) { kit_line(x-1, last, x, y, col); kit_line(x-1, last+1, x, y+1, col); }
            if (x == center) i = y;
            last = y;
        }
        kit_line(12, 100, 226, 100, DE_GRID);
        kit_circle(center, i, 3, DE_KNOB_COL[1]);
    } else if (dr_ed == DE_STEREO) {
        const kit_sample_edit_t *a = &d->edit;
        int w = a->width * a->mix / 100;
        cat(cat_int(val[0], a->width), "%"); cat(cat_int(val[1], a->delay), "ms");
        cat(cat_int(val[2], a->detune), "c"); cat(cat_int(val[3], a->mix), "%");
        pct[0] = a->width; pct[1] = (a->delay-5)*100/30; pct[2] = a->detune*100/15; pct[3] = a->mix;
        kit_text(120, 45, w ? "DELAYED DOUBLE" : "MONO", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, col);
        kit_line(20, 100, 220, 100, DE_GRID);
        kit_line(120, 74, 120, 119, DE_GRID);
        kit_rect(116-w*9/10, 87, 8, 26, DE_KNOB_COL[0]);
        kit_rect(116+w*9/10, 87, 8, 26, col);
        kit_text(20, 127, "L", KIT_FONT_TINY, KIT_ALIGN_LEFT, DE_DIM);
        kit_text(220, 127, "R", KIT_FONT_TINY, KIT_ALIGN_RIGHT, DE_DIM);
    } else {                                    /* the key's sends (R-396); an effect off on FX says so (R-398) */
        int lo[4] = { dr_am(d->pp), dr_am(d->pc), dr_am(d->dly), dr_am(d->rvb) }, hi[4], j;
        for (i = 0; i < 4; i++) hi[i] = lo[i];
        for (j = 0; dr_all && j < KIT_DRUM_PADS; j++) {   /* the track's keys together: each send's lowest and highest (R-811) */
            const dr_pad_t *b = &dr_pads[track][j];
            const int sv[4] = { dr_am(b->pp), dr_am(b->pc), dr_am(b->dly), dr_am(b->rvb) };
            for (i = 0; i < 4; i++) { if (sv[i] < lo[i]) lo[i] = sv[i]; if (sv[i] > hi[i]) hi[i] = sv[i]; }
        }
        kit_text(120, 140, dr_all ? "every key moves by the same amount" : "this key's sends  SELECT: ALL KEYS", KIT_FONT_TINY, KIT_ALIGN_CENTER, DE_DIM);
        for (i = 0; i < 4; i++) {
            int y = 46 + i * 26, live = i == 0 ? dr_punch_on(track) : i == 1 ? dr_color_on(track) : 1;
            kit_text(10, y, LAB[DE_PADFX][i], KIT_FONT_XSMALL, KIT_ALIGN_LEFT, live ? DE_INK : DE_DIM);
            kit_rect(92, y + 7, 112, 5, DE_GRID);
            if (hi[i] > lo[i]) kit_rect(92, y + 7, hi[i] * 112 / 100, 5, live ? DE_FAINT : DE_DIMMER);   /* some keys: faint; sends 0..100 (D-374) */
            if (lo[i]) kit_rect(92, y + 7, lo[i] * 112 / 100, 5, live ? col : DE_DIM);
            q = cat_int(val[i], lo[i]);
            if (hi[i] > lo[i]) cat_int(cat(q, "-"), hi[i]);
            pct[i] = hi[i];                     /* 0..100 (D-374): the dial reads its table no further than 100 */
            on[i] = live;
            kit_text(230, y + 3, live ? val[i] : "off", KIT_FONT_TINY, KIT_ALIGN_RIGHT, live ? DE_INK : KIT_RGB(239, 91, 91));
        }
    }
    if (dr_ed == DE_TRIM) {                     /* R-628: ATTACK, DECAY of every sound; D-242: DECAY FROM on SELECT */
        cat(cat(cat(s, "DECAY FROM "), d->dfrom == DR_FROM_START ? "START" : "END"), " (SELECT)");
        kit_text(10, 38, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, d->hold != DR_NOTE_ON ? DE_INK : DE_DIM);
        if (DR_ATTS[d->att] >= 1000) cat(cat_int(val[2], DR_ATTS[d->att] / 1000), " s"); else cat(cat_int(val[2], DR_ATTS[d->att]), " ms");
        pct[2] = d->att * 100 / (DR_NATTS - 1);
        if (d->dec == DR_DEC_FULL) cat(val[3], "FULL"); else cat(cat_int(val[3], DR_DECS[d->dec]), " ms");
        pct[3] = dr_dec_pct(track, p);
    }
    for (i = 0; i < 4; i++)
        if (LAB[dr_ed][i][0]) fx_dial(30 + i * 60, LAB[dr_ed][i], val[i], pct[i], on[i] ? DE_KNOB_COL[i] : DE_DIM);
#if FM1_FEAT_SILENCE
    if (dr_ed == DE_SILENCE && si.ask) {        /* #315: asked first, as the sampler asks (#129) */
        int32_t c = (si.to - si.from) * 100 / KIT_SMP_RATE;
        q = cat_int(s, (int)(c / 100)); q = cat(q, "."); if (c % 100 < 10) q = cat(q, "0");
        q = cat(cat_int(q, (int)(c % 100)), " s from ");
        de_sec(q, si.from - d->lo);
        kit_round_rect(15, 39, 210, 98, 9, col);
        kit_round_rect(16, 40, 208, 96, 8, KIT_RGB(10, 13, 19));
        kit_text(120, 52, s, KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
        kit_text(120, 76, "Silence this part?", KIT_FONT_SMALL, KIT_ALIGN_CENTER, DE_INK);
        kit_text(120, 96, "It cannot be undone", KIT_FONT_TINY, KIT_ALIGN_CENTER, DE_DIM);
        kit_text(120, 116, "PLAY: yes, HOME: no", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
    }
    if (dr_ed == DE_SILENCE && si.msg) {        /* the note: a pill over the part */
        int w = kit_text_width(si.m, KIT_FONT_TINY) + 40;
        kit_round_rect(120 - w / 2, 136, w, 18, 9, col);
        kit_round_rect(121 - w / 2, 137, w - 2, 16, 8, DE_BG);
        kit_text(120, 140, si.m, KIT_FONT_TINY, KIT_ALIGN_CENTER, DE_INK);
    }
#endif
    }
    if (dl_key >= 0 && dr_ed == DE_KIT) dl_draw();   /* the drum sound list over the page (R-634) */
}

/* the kit's FX pages (ST-97), drawn as Sound Edit's (D-084): the kit and the page on top, the three pages as segments, the
 * effect's input to output (PUNCH, COLOR) or its repeats and tail (SPACE), the knobs as dials */
static int32_t de_tanh(int32_t x)               /* tanh, Q12, by a rational fit: x (27 + x^2) / (27 + 9 x^2) */
{
    int32_t x2 = x * x >> 12;
    if (x > 4 * 4096) return 4096;
    if (x < -4 * 4096) return -4096;
    return (int32_t)((x * ((27 * 4096 + x2) >> 6)) / ((27 * 4096 + 9 * x2) >> 6));
}
static int32_t de_steps(int32_t x, int q) { int32_t st = 4096 / q; return (x + st / 2) / st * st; }   /* x >= 0, Q12 */
static int32_t de_curve(const kit_drum_fx_t *f, int punch, int32_t x)   /* the effect's static curve, x and out Q12 */
{
    static const uint16_t THR[11] = { 4096, 2900, 2053, 1453, 1029, 728, 516, 365, 258, 183, 130 };
    static const uint16_t MAKE[11] = { 256, 301, 354, 416, 489, 575, 676, 794, 933, 1097, 1289 };
    int32_t u = x;
    if (punch) {
        if (f->comp) { if (u > THR[f->comp]) u = THR[f->comp] + (u - THR[f->comp]) * 10 / (20 + f->comp * 6); u = u * MAKE[f->comp] >> 8; }
        if (f->clip) { int32_t k = 4096 + f->clip * 2048; u = f->shape ? (u * k >> 12 > 4096 ? 4096 : u * k >> 12) * 9 / 10 : de_tanh(u * k >> 12) * 4096 / de_tanh(k); }
    } else {
        if (f->tape) u = de_tanh(u * (4096 + f->tape * 819) >> 12) * 85 / 100;
        if (f->lofi) u = de_steps(u, 40 - f->lofi * 3);
        if (f->drive) { int32_t k = 4096 + f->drive * 2458; u = de_tanh(u * k >> 12) * 4096 / de_tanh(k) * 9 / 10; }
        if (f->crush) { int q = 16 - f->crush * 13 / 10; u = de_steps(u, q < 2 ? 2 : q); }
    }
    return u > 4096 ? 4096 : u;
}
static void draw_drums_fx(void)
{
    static const kit_color_t PC[DF_N] = { KIT_RGB(255, 107, 107), KIT_RGB(255, 179, 71), KIT_RGB(83, 214, 232) };
    static const char *const LB[DF_N][4] = { { "COMP", "SPEED", "CLIP", "SHAPE" }, { "TAPE", "LOFI", "DRIVE", "CRUSH" }, { "DELAY", "FEEDBACK", "REVERB", "SIZE" } };
    const dr_kfx_t *k = &dr_kfx[track];
    kit_drum_fx_t fa = dr_kfx_amt(k), f10 = fa;   /* 0..100; the curve drawn in tenths */
    int fb = dr_am(k->dfb), rsz = dr_am(k->rsize);
    f10.comp = (uint8_t)((fa.comp + 5) / 10); f10.clip = (uint8_t)((fa.clip + 5) / 10); f10.tape = (uint8_t)((fa.tape + 5) / 10);
    f10.lofi = (uint8_t)((fa.lofi + 5) / 10); f10.drive = (uint8_t)((fa.drive + 5) / 10); f10.crush = (uint8_t)((fa.crush + 5) / 10);
    if (fa.comp && !f10.comp) f10.comp = 1;
    if (fa.clip && !f10.clip) f10.clip = 1;
    const kit_drum_fx_t *f = &fa;
    kit_color_t col = PC[dr_fxp];
    int i, x, last = 0, pct[4], on[4] = { 1, 1, 1, 1 };
    char val[4][12];
    kit_clear(DE_BG);
    kit_text(6, 4, dr_kit_title(track), KIT_FONT_SMALL, KIT_ALIGN_LEFT, DE_INK);
    kit_text(234, 7, DR_FXP[dr_fxp], KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, col);
    for (i = 0; i < DF_N; i++) { int a = 6 + 228 * i / DF_N, b = 6 + 228 * (i + 1) / DF_N; kit_rect(a, 25, b - a - 4, 3, i == dr_fxp ? col : DE_GRID); }
    kit_rect_outline(4, 34, 232, 120, 1, DE_GRID);
    for (i = 0; i < 4; i++) val[i][0] = 0;
    if (dr_fxp != DF_SPACE) {                   /* input to output, the plain line under it */
        int p = dr_fxp == DF_PUNCH, live = p ? dr_punch_on(track) : dr_color_on(track);
        kit_text(10, 38, "INPUT TO OUTPUT", KIT_FONT_TINY, KIT_ALIGN_LEFT, DE_DIM);
        kit_line(10, 148, 230, 52, DE_GRID);
        for (x = 0; x <= 220; x++) {
            int y = 148 - (live ? de_curve(&f10, p, x * 4096 / 220) : x * 4096 / 220) * 96 / 4096;
            if (x) kit_line(9 + x, last, 10 + x, y, live ? col : DE_DIM);
            last = y;
        }
        if (p) {
            if (f->comp) cat_int(val[0], f->comp); else cat(val[0], "off");
            cat(val[1], DR_SPEEDS[f->speed]);
            if (f->clip) cat_int(val[2], f->clip); else cat(val[2], "off");
            cat(val[3], DR_SHAPES[f->shape]);
            pct[0] = f->comp; pct[1] = f->speed * 50; pct[2] = f->clip; pct[3] = f->shape * 100;
            if (!f->comp) on[1] = 0;
            if (!f->clip) on[3] = 0;
        } else {
            const uint8_t a[4] = { f->tape, f->lofi, f->drive, f->crush };
            for (i = 0; i < 4; i++) { if (a[i]) cat_int(val[i], a[i]); else cat(val[i], "off"); pct[i] = a[i]; }
        }
    } else {                                    /* SPACE: the hit, its repeats at the delay's time, the reverb's tail behind */
        int step = DR_DLYB[k->dtime] * 220 / 16, h = 88, r, tail = 30 + (rsz + 10) / 10 * (k->rtype == 2 ? 17 : k->rtype == 1 ? 13 : 9);
        kit_text(10, 38, "EVERY TRACK'S DELAY AND REVERB", KIT_FONT_TINY, KIT_ALIGN_LEFT, DE_DIM);   /* shared (#61, D-314) */
        for (x = 0; x < tail && x < 220; x++) { int hh = 70 * (tail - x) / tail; kit_rect(10 + x, 148 - hh, 1, hh, KIT_RGB(38, 58, 72)); }
        for (r = 0, x = 0; x <= 220 && h > 2; r++, x += step) {
            kit_rect(10 + x, 148 - h, 3, h, r ? col : DE_INK);
            h = h * fb * 8 / 1000;
            if (!fb) break;
        }
        cat(val[0], DR_DLYN[k->dtime]); cat_int(val[1], fb); cat(val[2], DR_RVBN[k->rtype]); cat_int(val[3], rsz);
        pct[0] = k->dtime * 25; pct[1] = fb; pct[2] = k->rtype * 33; pct[3] = rsz;
    }
    for (i = 0; i < 4; i++)                     /* SPACE's knobs are the song's: grey, as Sound Edit's shared knobs (D-244) */
        fx_dial(30 + i * 60, LB[dr_fxp][i], val[i], pct[i], !on[i] ? DE_DIM : dr_fxp == DF_SPACE ? KIT_RGB(176, 184, 204) : DE_KNOB_COL[i]);
}

static void dr_ideas_lights(void);
static uint32_t dr_beat_keys(int style, int variant, int ghosts, uint32_t *lit);
static void drums_lights(void)
{
    int k;
    if (ev_page >= 0) { ev_lights(); return; }   /* ENV (ST-100) */
#if FM1_FEAT_ONESOUND
    if (os_on) { for (k = 0; k < KIT_NKEYS; k++) kit_key_light(k, k == os_cur ? KIT_LIGHT_BREATH : k < 12 || kit_key_held(k) ? KIT_LIGHT_ON : KIT_LIGHT_OFF); return; }
#endif
    if (drt[track].page == DR_IDEAS) { dr_ideas_lights(); return; }
    if (FM1_FEAT_SHUFFLE && drt[track].page == DR_SHUF) { sh_lights(); return; }
    if (drt[track].page == DR_AUTO) {           /* the beat's keys lit (R-1073); the other pads dim, held: breathing */
        dr_track_t *d = &drt[track];
        uint32_t lit, used = dr_beat_keys(d->astyle, dr_pad_var >= 0 ? ds_variant_at(dr_pad_var, d->fills, dr_bars) : DV_MAIN, d->ghosts, &lit);
        for (k = 0; k < KIT_NKEYS; k++) kit_key_light(k, used >> k & 1 ? KIT_LIGHT_ON : KIT_LIGHT_OFF);
        for (k = 0; k < DV_N; k++)
            if (!(used >> DR_VAR_KEY[k] & 1)) kit_key_light(DR_VAR_KEY[k], k == dr_pad_var ? KIT_LIGHT_BREATH : KIT_LIGHT_DIM);
        return;
    }
    for (k = 0; k < KIT_NKEYS; k++)
        kit_key_light(k, kit_key_held(k) ? KIT_LIGHT_ON : k == dr_last[track] ? KIT_LIGHT_BREATH : KIT_LIGHT_DIM);
}

/* the beat as the song plays: IDEAS (heard as HEAR says, not recorded) and AUTO (a pad held; REC records it) */
static void dr_play_hit(const ds_hit_t *h, int rec)
{
    int note = KIT_DRUM_LO + h->pad;
    if (rec) { kit_seq_note_on(track, note, h->vel); kit_seq_note_off(track, note); }
    else { kit_track_note_on(track, note, h->vel); kit_track_note_off(track, note); }
}
static void dr_beat_at(int tick)                /* the hits on this tick of the loop */
{
    dr_track_t *d = &drt[track];
    ds_hit_t h[96];
    int n, i, bt = tick % KIT_TICKS_PER_BAR, b = tick / KIT_TICKS_PER_BAR;
    if (d->page == DR_IDEAS) {
        int hear = d->hear == HEAR_ON || (d->hear == HEAR_LISTEN && dr_loops % 2 == 0);
        if (!hear) return;
        n = ds_hits(d->istyle, d->ivar, 1, h, 96);
        for (i = 0; i < n; i++) if (h[i].tick == bt) dr_play_hit(&h[i], 0);
    } else if (d->page == DR_AUTO && dr_pad_var >= 0) {
        (void)b;
        n = ds_hits(d->astyle, ds_variant_at(dr_pad_var, d->fills, dr_bars), d->ghosts, h, 96);
        for (i = 0; i < n; i++) if (h[i].tick == bt) dr_play_hit(&h[i], armed);
    }
}
static void dr_poll(void)
{
    int tick = kit_seq_playing() ? kit_seq_tick() : -1, i;
    if (drt[track].page >= DR_NPAGES) drt[track].page = DR_PLAY;   /* a song from a build with SHUFFLE */
    if (FM1_FEAT_SHUFFLE) sh_poll();
    if (!is_drums() || drt[track].page == DR_PLAY || tick < 0) {
        if (tick < 0) { dr_prev_tick = -1; dr_loops = 0; }
        return;
    }
    if (dr_prev_tick < 0) dr_prev_tick = tick - 1;
    if (tick < dr_prev_tick) {                  /* round the loop */
        int len = song.bars * KIT_TICKS_PER_BAR;
        for (i = dr_prev_tick + 1; i < len; i++) {
            if (i % KIT_TICKS_PER_BAR == 0 && i) dr_bars++;
            dr_beat_at(i);
        }
        dr_prev_tick = -1;
        dr_loops++;
        dr_bars++;
    }
    for (i = dr_prev_tick + 1; i <= tick; i++) {
        if (i % KIT_TICKS_PER_BAR == 0 && i > 0) dr_bars++;
        dr_beat_at(i);
    }
    if (tick / 6 != dr_prev_tick / 6) dirty = 1;
    dr_prev_tick = tick;
}

/* the feel, drawn (R-143): four rows (kick, snare, hats, the rest) over a bar; each hit where the track's FEEL puts
 * it, a line from its place on the grid */
static void dr_feel_graph(int y, int style, int variant, int ghosts)
{
    static const char *const ROW[4] = { "kick", "snare", "hats", "perc" };
    ds_hit_t h[96];
    int n = ds_hits(style, variant, ghosts, h, 96), i, r, x0 = 36, w = 196;
    for (r = 0; r < 4; r++) {
        kit_text(4, y + r * 12 + 1, ROW[r], KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
        kit_rect(x0, y + r * 12 + 5, w, 1, LINE);
    }
    for (i = 0; i <= 16; i += 4) kit_rect(x0 + i * w / 16, y, 1, 46, LINE);
    for (i = 0; i < n; i++) {
        int g = kit_drum_group(dr_src_kit(track, h[i].pad), dr_pads[track][h[i].pad].src);
        int fx = rl_feel_fine(track, g, h[i].tick), gx = x0 + h[i].tick * w / 96, x = x0 + fx * w / (96 * 16);
        int yy = y + g * 12 + 5;
        if (x != gx) kit_rect(gx < x ? gx : x, yy, (x > gx ? x - gx : gx - x) + 1, 1, MUTED);   /* from the grid */
        kit_rect(gx, yy - 3, 1, 7, MUTED);
        kit_round_rect(x - 2, yy - 3, 5, 7, 2, DR_GROUP_COL[g]);
    }
}

/* IDEAS and AUTO say which keys the beat plays (R-1069, R-1070; the owner: "putting light in the keys that we use") */
static const uint8_t DR_ROWS[12] = { 0, 2, 1, 3, 4, 5, 6, 8, 10, 7, 9, 11 };   /* kick, snare, hats, ... the toms last */
#define DR_MINE KIT_RGB(255, 122, 182)          /* a sound you recorded */
static kit_color_t dr_part_col(int p) { return DR_GROUP_COL[kit_drum_group(0, p)]; }
static void dr_key_text(int x, int y, int p)
{
    char v[6];
    int note = KIT_DRUM_LO + p;
    cat_int(cat(v, kit_note_name(note, KIT_NAMES_LETTERS)), kit_octave(note));
    kit_text(x, y, v, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, dr_part_col(p));
}
static uint32_t dr_beat_keys(int style, int variant, int ghosts, uint32_t *lit)   /* a bit a key; lit: those sounding now */
{
    ds_hit_t h[96];
    int n = ds_hits(style, variant, ghosts, h, 96), i, step = kit_seq_playing() ? kit_seq_tick() % KIT_TICKS_PER_BAR / 6 : -1;
    uint32_t used = 0;
    *lit = 0;
    for (i = 0; i < n; i++) {
        used |= 1u << h[i].pad;
        if (h[i].tick / 6 == step) *lit |= 1u << h[i].pad;
    }
    return used;
}
static void dr_beat_list(int y, uint32_t used)  /* the parts: key and name, a pink dot by a sound you recorded */
{
    int r, i = 0;
    for (r = 0; r < 12; r++) {
        int p = DR_ROWS[r], x = 8 + i % 2 * 118, yy = y + i / 2 * 18;
        if (!(used >> p & 1)) continue;
        dr_key_text(x, yy, p);
        kit_text(x + 30, yy, DR_ROLE[p], KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FG);
        if (dr_is_sample(&dr_pads[track][p])) kit_circle(x + 102, yy + 6, 3, DR_MINE);
        i++;
    }
}
static void dr_beat_keyboard(int y, int h, uint32_t used, uint32_t lit)   /* the beat's keys in colour, bright as they sound */
{
    int k, pass, wi, bh = h * 58 / 100;
    for (pass = 0; pass < 2; pass++)
        for (k = 0, wi = 0; k < KIT_NKEYS; k++) {
            int white = kit_is_white(KIT_DRUM_LO + k), x = white ? wi * 15 : wi * 15 - 5, on = used >> k & 1, w = white ? 14 : 9, kh = white ? h : bh;
            kit_color_t c = white ? KIT_RGB(120, 125, 137) : KEY_B;
            if (white) wi++;
            if (white == pass) continue;        /* the white keys first */
            if (on) c = FM1_FEAT_SHUFFLE && !os_on && drt[track].page == DR_SHUF ? sh_col(k) : dr_part_col(k);
            if (lit >> k & 1 || (drt[track].page == DR_IDEAS && kit_key_held(k))) c = FG;   /* (AUTO's keys are its pads) */
            kit_rect(x, y, w, kh, c);
            if (on && !os_on && drt[track].page != DR_SHUF && dr_is_sample(&dr_pads[track][k])) { kit_circle(x + w / 2, y + kh - 9, 4, BG); kit_circle(x + w / 2, y + kh - 9, 3, DR_MINE); }
        }
}

/* GLO held on IDEAS and AUTO: which key plays which part, for the kit to build (R-1071) */
static void dr_help_map(int y)
{
    int p;
    kit_rect(8, y, 224, 1, LINE);
    for (p = 0; p < 12; p++) {
        int x = 8 + p / 6 * 118, yy = y + 8 + p % 6 * 16;
        dr_key_text(x, yy, p);
        kit_text(x + 30, yy, DR_ROLE[p], KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FG);
    }
}

static void dr_falling(int y0, int y1, int style, int variant)   /* IDEAS: the next hits falling onto their keys */
{
    ds_hit_t h[96];
    int n = ds_hits(style, variant, 1, h, 96), i, tick = kit_seq_playing() ? kit_seq_tick() : -1, k;
    int span = KIT_TICKS_PER_BAR;               /* a bar ahead */
    if (tick < 0) return;
    for (k = 0; k < 2; k++)
        for (i = 0; i < n; i++) {
            int at = (tick / KIT_TICKS_PER_BAR + k) * KIT_TICKS_PER_BAR + h[i].tick, d = at - tick, key = h[i].pad, wi = 0, j, x, yy;
            if (d < 0 || d > span) continue;
            for (j = 0; j < key; j++) if (kit_is_white(KIT_DRUM_LO + j)) wi++;
            x = kit_is_white(KIT_DRUM_LO + key) ? wi * 15 + 3 : wi * 15 - 4;
            yy = y1 - (y1 - y0) * d / span - 6;
            kit_round_rect(x, yy, 8, 6, 2, DR_GROUP_COL[kit_drum_group(dr_src_kit(track, key), dr_pads[track][key].src)]);
        }
    kit_rect(0, y1, KIT_W, 1, MUTED);
}

static void draw_drums_ideas(void)
{
    dr_track_t *d = &drt[track];
    uint32_t used, lit;
    char v[12];
    kit_clear(BG);
    top("IDEAS");
    card(0, "STYLE", DS_STYLES[d->istyle].name, 0);
    card(1, "BEAT", DV_NAMES[d->ivar], d->ivar != 0);
    cat(cat_int(v, MEL_SPEEDS[d->speed]), " %");
    card(2, "SPEED", v, d->speed != MEL_NSPEEDS - 1);
    card(3, "HEAR", BASS_HEAR[d->hear], d->hear != HEAR_ON);
    kit_text(8, 68, kit_seq_playing() ? (d->hear == HEAR_LISTEN ? (dr_loops % 2 == 0 ? "Listen" : "Your turn") : d->hear == HEAR_ON ? "Play along" : "On your own") : "PLAY: the beat falls onto its keys",
             KIT_FONT_XSMALL, KIT_ALIGN_LEFT, kit_seq_playing() ? ACC : MUTED);
    used = dr_beat_keys(d->istyle, d->ivar, 1, &lit);
    if (kit_seq_playing()) dr_falling(94, 168, d->istyle, d->ivar);
    else dr_beat_list(92, used);
    dr_beat_keyboard(170, 70, used, lit);
}

static void draw_drums_auto(void)
{
    dr_track_t *d = &drt[track];
    int v, now = dr_pad_var >= 0 ? ds_variant_at(dr_pad_var, d->fills, dr_bars) : -1;
    uint32_t used, lit;
    kit_clear(BG);
    top("AUTO");
    card(0, "STYLE", DS_STYLES[d->astyle].name, 0);
    card(1, "FILLS", DR_FILLS[d->fills], d->fills != 0);
    card(2, "FEEL", rl_feel_word(track), rl_feel[track] != 0);
    card(3, "GHOSTS", DR_GHOSTS[d->ghosts], d->ghosts != 1);
    for (v = 0; v < DV_N; v++) {                /* the five pads, the one playing lit */
        int x = 4 + v * 47;
        kit_round_rect(x, 68, 44, 20, 5, v == now ? ACC : v == dr_pad_var ? ACC_D : CARD);
        ctext(x + 22, 78, DV_NAMES[v], KIT_FONT_TINY, v == now ? BG : FG);
    }
    dr_feel_graph(98, d->astyle, now >= 0 ? now : DV_MAIN, d->ghosts);
    kit_text(8, 152, dr_pad_var >= 0 ? "" : "hold  F3 main  G3 busy  A3 fill  B3 break  C4 drop", KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
    used = dr_beat_keys(d->astyle, now >= 0 ? now : DV_MAIN, d->ghosts, &lit);
    dr_beat_keyboard(170, 70, used, lit);
}

static void dr_ideas_lights(void)               /* IDEAS: the beat's keys lit (R-1073), the key of the next hit breathing until it lands */
{
    ds_hit_t h[96];
    int n, i, k, tick = kit_seq_playing() ? kit_seq_tick() : -1, best = 9999, next = -1;
    uint8_t lv[KIT_NKEYS];
    n = ds_hits(drt[track].istyle, drt[track].ivar, 1, h, 96);
    for (k = 0; k < KIT_NKEYS; k++) lv[k] = KIT_LIGHT_OFF;
    for (i = 0; i < n; i++) lv[h[i].pad] = KIT_LIGHT_ON;
    if (tick >= 0) {
        int landing = 0;
        for (i = 0; i < n; i++) {
            int d = (h[i].tick - tick % KIT_TICKS_PER_BAR + KIT_TICKS_PER_BAR) % KIT_TICKS_PER_BAR;
            if (d <= 2 || d >= KIT_TICKS_PER_BAR - 3) landing |= 1 << h[i].pad;   /* landing, and just landed */
            else if (d < best) { best = d; next = h[i].pad; }
        }
        if (next >= 0 && !(landing >> next & 1)) lv[next] = KIT_LIGHT_BREATH;
    }
    for (k = 0; k < KIT_NKEYS; k++) kit_key_light(k, kit_key_held(k) ? KIT_LIGHT_ON : lv[k]);
}

