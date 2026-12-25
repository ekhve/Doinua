/* SPDX-License-Identifier: GPL-3.0-only */
/* motion.c: MOTION (#222, ST-88, D-280), as the Sequencer Lab v10 draws it (the owner's design, 2026-12-17). app.c includes
 * it last, after mixer.c.
 *
 * SCL on a track's sequence (TRACK) or on STEPS shows it, and SCL again hides it. K1..K4 are then four knobs of the track,
 * each holding one of eight things: CUTOFF, RESONANCE, DRIVE, REVERB, DELAY, VIBRATO, PAN, LEVEL (a drums track no
 * VIBRATO). Each knob's motion is a line in its colour over the notes, which are dimmed. EDIT + a knob picks what it holds
 * from a list, as presets and scales do (a green dot: it holds motion). With REC on while playing, turning records the
 * value at the 16th playing; turning again replaces it. EDIT tapped clears the knob turned last and frees its moves; SAVE
 * held undoes the take, EDIT + REC clears the track, its motion too. The sounds' own pages record as well (R-294):
 * FILTER's CUTOFF and RESONANCE, FX's sends, MIX's LEVEL and PAN.
 *
 * The song keeps MO_MAX moves (D-280): each the value of a knob on a 16th of a sequence, held until its next. A sound with
 * no filter of its own (the drums, the Basic sounds, the six Felucca engines) gets the track's mix filter (API 80).
 *
 * Modular (D-281, the owner's option A): a track's targets come from what provides them: the track's mix (LEVEL, PAN, the
 * sends, the mix filter: every sound has them), its engine (CUTOFF, RESONANCE, VIBRATO now; its own knobs later) and the
 * punch-in FX (later, #223). A target is named by what it means and stored in its own units (CUTOFF in Hz, on a scale of
 * 30 Hz .. 16 kHz), so a new preset keeps the motion and a new engine keeps what it also has: CUTOFF goes to its filter,
 * or to the mix filter. mo_sound_changed is where a target the new sound lacks will be asked about (a pop-up, with the
 * first engine-only knob); today only VIBRATO can be lacking, on a track made drums (its motion goes, said). */

#define MO_MAX 500
static const char *const MO_NAME[MO_NP] = { "CUTOFF", "RESONANCE", "DRIVE", "REVERB", "DELAY", "VIBRATO", "PAN", "LEVEL", "WORD" };
static const kit_color_t MO_COL[4] = { KIT_RGB(245, 215, 110), KIT_RGB(126, 224, 161), KIT_RGB(240, 240, 240), KIT_RGB(255, 138, 101) };

/* a move, packed: its value (7 bits), target (6, D-281: room for 64), track (2), sequence (4), 16th (7); then the take's
 * marks for SAVE held: NEW (recorded in the take tagged), GONE (replaced or cleared in it, kept until the undo step goes),
 * the tag (3) */
#define MO_T4 (1u << 31)                        /* the track's third bit: tracks 5 and 6 (#166, D-302) */
#define MO_BODY (0x3FFFFFFu | MO_T4)
#define MO_NEW (1u << 26)
#define MO_GONE (1u << 27)
#define MO_TAGSH 28
#define MO_TAG(m) ((int)((m) >> MO_TAGSH & 7u))
#define MO_ID(m) ((m) & (0x3FFFF80u | MO_T4))
#define MO_AT(m) ((int)((m) >> 19 & 127u))
#define MO_SEQ(m) ((int)((m) >> 15 & 15u))
#define MO_TRK(m) ((int)((m) >> 13 & 3u) | (int)((m) >> 29 & 4u))
#define MO_PAR(m) ((int)((m) >> 7 & 63u))
#define MO_VAL(m) ((int)((m) & 127u))
enum { MO_FROM_MIX, MO_FROM_ENGINE, MO_FROM_FX };   /* who provides a target (D-281) */
static const uint8_t MO_FROM[MO_NP] = { MO_FROM_ENGINE, MO_FROM_ENGINE, MO_FROM_MIX, MO_FROM_MIX, MO_FROM_MIX, MO_FROM_ENGINE, MO_FROM_MIX, MO_FROM_MIX, MO_FROM_ENGINE };
static uint32_t mo_mv[MO_MAX] KIT_BIG;          /* 2 KB in the RAM pool (D-280) */
static int mo_n;
#define MO_SYN { MO_CUT, MO_RES, MO_REV, MO_DLY }
#define MO_DRM { MO_CUT, MO_REV, MO_DLY, MO_DRV }
static const uint8_t MO_DEF[KIT_NTRACKS][4] = PER_TRACK(MO_SYN, MO_SYN, MO_SYN, MO_DRM, MO_SYN, MO_DRM);   /* the lab's defaults */
static uint8_t mo_slot[KIT_NTRACKS][4] = PER_TRACK(MO_SYN, MO_SYN, MO_SYN, MO_DRM, MO_SYN, MO_DRM);   /* what K1..K4 hold */
static int mo_pick = -1, mo_last, mo_edit_used;  /* the list's knob (EDIT + turn); the knob turned last */
static uint32_t mo_edit_at;
static uint8_t mo_vib[KIT_NTRACKS];
static uint32_t mo_turn_at[KIT_NTRACKS];        /* a knob being turned: the playback leaves it alone a moment */
static int8_t mo_turn_p[KIT_NTRACKS] = PER_TRACK(-1, -1, -1, -1, -1, -1);
static uint8_t mo_gen;                          /* the undo steps' tags, 1..7 */
static kit_song_t *mo_psong;
static int mo_p16 = -1;

static int mo_shown(void)
{
    return mo_open && mode == MODE_PRODUCER && (sq_view == SQV_TRACK || sq_view == SQV_STEPS) && !rl_open && !rl_ask && !song_page && !picker;
}
static int mo_drums(int t) { return (song.unpitched >> t) & 1; }
#if FM1_FEAT_VOCODER                            /* WORD (D-376): the slot singing, 0..3 as 0..127 */
static int mo_voc(int t) { return vp_track == t; }
static int mo_word(void) { return vp_word * 127 / 3; }
static void mo_word_set(int v) { vp_word_set((v * 3 + 63) / 127); }
static int mo_word_turn(int d) { return vp_word_step(vp_word, d) * 127 / 3; }
#else
static int mo_voc(int t) { (void)t; return 0; }
static int mo_word(void) { return 0; }
static void mo_word_set(int v) { (void)v; }
static int mo_word_turn(int d) { (void)d; return 0; }
#endif
static int mo_has(int t, int p)                 /* track t's sound provides target p (D-281) */
{
    if (p < 0 || p >= MO_NP) return 0;
    if (MO_FROM[p] == MO_FROM_MIX) return 1;    /* the track's mix: every sound */
    if (p == MO_VIB) return !mo_drums(t);       /* the drums neither bend nor wobble */
    if (p == MO_WORD) return mo_voc(t);         /* the vocoder's word slots (D-376) */
    return 1;                                   /* CUTOFF, RESONANCE: its own filter, else the mix filter */
}
static int mo_seq_of(const kit_song_t *s) { return s >= seqs && s < seqs + KIT_NSEQS ? (int)(s - seqs) : -1; }

/* CUTOFF in its own units (D-281): v 0..127 is 30 Hz .. 16 kHz on a log scale (Felucca's range), so it means the same on
 * any engine */
static const uint16_t MO_HZ[9] = { 30, 66, 144, 316, 693, 1519, 3329, 7299, 16000 };
static int mo_hz(int v) { int i = v * 8 / 127, f = v * 8 % 127; return f ? MO_HZ[i] + (MO_HZ[i + 1] - MO_HZ[i]) * f / 127 : MO_HZ[i]; }
static int mo_of_hz(int hz)
{
    int v = 0;
    while (v < 127 && mo_hz(v + 1) <= hz) v++;
    if (v < 127 && hz - mo_hz(v) > mo_hz(v + 1) - hz) v++;
    return v;
}
/* the engine provides a filter in one of three ways (D-281): its own (kit_track_filter: FMini, the Juno, BS2, OberVave,
 * CoralFlower), a native control (the Felucca engines' CUT and RES), or none: the track's mix filter (API 80) */
enum { MO_F_MIX, MO_F_OWN, MO_F_NATIVE };
static int mo_fkind(int t, int *cut, int *res)
{
    kit_sound_filter_t f;
    kit_native_control_t c;
    int i;
    *cut = *res = -1;
    if (kit_track_filter_of(t, &f)) return MO_F_OWN;
    for (i = 0; i < 8 && kit_track_engine(t) != KIT_ENGINE_DRUMS; i++) {   /* (the kits: no native filter) */
        if (!kit_track_native_of(t, i, &c)) break;
        if (c.format == KIT_NATIVE_CUTOFF && *cut < 0) *cut = i;
        else if (c.label && c.label[0] == 'R' && c.label[1] == 'E' && c.label[2] == 'S' && *res < 0) *res = i;
    }
    return *cut >= 0 ? MO_F_NATIVE : MO_F_MIX;
}
static int mo_dial_hz(int t, int kind, int d)   /* a filter dial in Hz (0: not known) */
{
    return kind == MO_F_OWN ? kit_track_cutoff_hz(t, d) : kind == MO_F_NATIVE ? kit_native_cutoff_hz(d) : kit_mix_filter_hz(d);
}
static int mo_cut_dial(int t, int v)            /* the Hz as the track's filter dial, the nearest */
{
    int cut, res, kind = mo_fkind(t, &cut, &res), hz = mo_hz(v), d, best = 0, bd = 0x7FFFFFFF, top = 127;
    if (kind == MO_F_MIX) {
        if (hz > kit_mix_filter_hz(KIT_MIX_FILTER_OPEN - 1)) return KIT_MIX_FILTER_OPEN;
        top = KIT_MIX_FILTER_OPEN - 1;
    }
    for (d = 0; d <= top; d++) {
        int h = mo_dial_hz(t, kind, d), e;
        if (!h) return v;                       /* an engine whose curve is not known: the dial itself */
        e = h - hz; if (e < 0) e = -e;
        if (e < bd) { bd = e; best = d; }
    }
    return best;
}
static int mo_dial_now(int t, int p)            /* the filter's CUTOFF or RESONANCE dial now, 0..127 */
{
    kit_sound_filter_t f;
    kit_native_control_t c;
    int cut, res, kind = mo_fkind(t, &cut, &res), k = p == MO_CUT ? cut : res;
    if (kind == MO_F_OWN) { kit_track_filter_of(t, &f); return p == MO_CUT ? f.cutoff : f.resonance; }
    if (kind == MO_F_NATIVE) {
        if (k < 0 || !kit_track_native_of(t, k, &c)) return 0;
        return c.max > c.min ? (c.value - c.min) * 127 / (c.max - c.min) : 0;
    }
    return kit_track_mix_filter_of(t, p == MO_RES);
}
static void mo_dial_set(int t, int p, int d)
{
    kit_sound_filter_t f;
    kit_native_control_t c;
    int cut, res, kind = mo_fkind(t, &cut, &res), k = p == MO_CUT ? cut : res;
    if (kind == MO_F_OWN) {
        kit_track_filter_of(t, &f);
        if (p == MO_CUT) f.cutoff = (uint8_t)d; else f.resonance = (uint8_t)d;
        kit_track_filter(t, &f);
    } else if (kind == MO_F_NATIVE) {
        if (k >= 0 && kit_track_native_of(t, k, &c)) kit_track_native(t, k, c.min + (d * (c.max - c.min) + 63) / 127);
    } else {
        kit_track_mix_filter(t, p == MO_CUT ? d : kit_track_mix_filter_of(t, 0), p == MO_RES ? d : kit_track_mix_filter_of(t, 1));
    }
}
static int16_t mo_cut_now[KIT_NTRACKS] = PER_TRACK(-1, -1, -1, -1, -1, -1);   /* the CUTOFF last set, while the filter is still there */
/* ---- the knobs' values, 0..127 each: the sound's filter, the sends, MIX's LEVEL and PAN */
static int mo_get(int t, int p)
{
    if (p == MO_CUT) {
        int cut, res, kind = mo_fkind(t, &cut, &res), d = mo_dial_now(t, MO_CUT), hz;
        if (mo_cut_now[t] >= 0 && mo_cut_dial(t, mo_cut_now[t]) == d) return mo_cut_now[t];
        if (kind == MO_F_MIX && d >= KIT_MIX_FILTER_OPEN) return 127;
        hz = mo_dial_hz(t, kind, d);
        return hz ? mo_of_hz(hz) : d;
    }
    if (p == MO_RES) return mo_dial_now(t, MO_RES);
    if (p == MO_DRV) return kit_track_send_of(t, KIT_SEND_DRIVE);
    if (p == MO_REV) return kit_track_send_of(t, KIT_SEND_REVERB);
    if (p == MO_DLY) return kit_track_send_of(t, KIT_SEND_DELAY);
    if (p == MO_VIB) return mo_vib[t];
    if (p == MO_WORD) return mo_word();
    if (p == MO_PAN) return ((mix_pan[t] + 50) * 127 + 50) / 100;
    return mix_vol[t] <= KIT_VOL_OFF ? 0 : 1 + ((mix_vol[t] + 40) * 126 + 23) / 46;   /* LEVEL: 0 off, 1..127 -40..+6 dB */
}
static int mo_db(int v) { return v ? -40 + ((v - 1) * 46 + 63) / 126 : KIT_VOL_OFF; }
static int mo_pan(int v) { return (v * 100 + 63) / 127 - 50; }

static void mo_set(int t, int p, int v)
{
    int s[4], i;
    v = v < 0 ? 0 : v > 127 ? 127 : v;
    if (p == MO_CUT || p == MO_RES) {
        if (p == MO_CUT) mo_cut_now[t] = (int16_t)v;
        mo_dial_set(t, p, p == MO_CUT ? mo_cut_dial(t, v) : v);
    } else if (p == MO_DRV || p == MO_REV || p == MO_DLY) {
        for (i = 0; i < 4; i++) s[i] = kit_track_send_of(t, i);
        s[p == MO_DRV ? KIT_SEND_DRIVE : p == MO_REV ? KIT_SEND_REVERB : KIT_SEND_DELAY] = v;
        kit_track_sends(t, s[0], s[1], s[2], s[3]);
    } else if (p == MO_WORD) {
        mo_word_set(v);
    } else if (p == MO_VIB) {
        mo_vib[t] = (uint8_t)v;
        kit_track_mod(t, v);
    } else if (p == MO_PAN) {
        mix_pan[t] = (int8_t)mo_pan(v);
        mix_apply();
    } else {
        mix_vol[t] = (int8_t)mo_db(v);
        mix_apply();
    }
}

static void mo_fmt(char *d, int t, int p, int v)   /* in the knob's own units (R-295) */
{
    if (p == MO_CUT) {
        int cut, res, kind = mo_fkind(t, &cut, &res), dial = mo_cut_dial(t, v), hz;
        if (kind == MO_F_MIX && dial >= KIT_MIX_FILTER_OPEN) { cat(d, "open"); return; }
        hz = mo_dial_hz(t, kind, dial);         /* what the filter does: its own range */
        if (!hz) hz = mo_hz(v);
        if (hz >= 1000) cat(cat_int(cat(cat_int(d, hz / 1000), "."), hz % 1000 / 100), " kHz");
        else cat(cat_int(d, hz), " Hz");
    } else if (p == MO_PAN) {
        int pn = mo_pan(v);
        if (!pn) cat(d, "C"); else cat_int(cat(d, pn < 0 ? "L" : "R"), pn < 0 ? -pn : pn);
    } else if (p == MO_WORD) {
        cat_int(d, (v * 3 + 63) / 127 + 1);
    } else if (p == MO_LVL) {
        int db = mo_db(v);
        if (db <= KIT_VOL_OFF) cat(d, "off");
        else cat(cat_int(db > 0 ? cat(d, "+") : d, db), " dB");
    } else {
        cat(cat_int(d, (v * 100 + 63) / 127), "%");
    }
}

/* ---- the moves */
static int mo_find(uint32_t id)
{
    int i;
    for (i = 0; i < mo_n; i++) if (!(mo_mv[i] & MO_GONE) && MO_ID(mo_mv[i]) == id) return i;
    return -1;
}
static int mo_live(void) { int i, n = 0; for (i = 0; i < mo_n; i++) if (!(mo_mv[i] & MO_GONE)) n++; return n; }
static int mo_left(void) { return MO_MAX - mo_live(); }   /* R-779 */
static void mo_keep_if(int drop_gone_tag, int clear_new_tag)
{
    int i, j = 0;
    for (i = 0; i < mo_n; i++) {
        uint32_t m = mo_mv[i];
        if ((m & MO_GONE) && (drop_gone_tag < 0 || MO_TAG(m) == drop_gone_tag)) continue;
        if ((m & MO_NEW) && MO_TAG(m) == clear_new_tag) m &= MO_BODY;
        mo_mv[j++] = m;
    }
    mo_n = j;
}
static void mo_purge(void) { mo_keep_if(-1, -1); }   /* the replaced moves go (the oldest undo steps lose them) */

/* the undo steps (reclayer.c): each has a tag; a step undone takes its take's moves back, one that falls off keeps them */
static int mo_new_tag(void) { mo_gen = (uint8_t)(mo_gen % 7 + 1); return mo_gen; }
static void mo_undo(int tag)
{
    int i, j = 0;
    for (i = 0; i < mo_n; i++) {
        uint32_t m = mo_mv[i];
        if (tag && MO_TAG(m) == tag) {
            if (m & MO_NEW) continue;           /* recorded in the take: gone */
            if (m & MO_GONE) m &= MO_BODY;    /* replaced or cleared in it: back */
        }
        mo_mv[j++] = m;
    }
    mo_n = j;
    mo_psong = 0;
}
static void mo_keep(int tag) { if (tag) mo_keep_if(tag, tag); }
static int mo_tagged(int tag)
{
    int i;
    for (i = 0; tag && i < mo_n; i++) if (MO_TAG(mo_mv[i]) == tag && (mo_mv[i] & (MO_NEW | MO_GONE))) return 1;
    return 0;
}

static void mo_clear_track(int seq, int t, int tag)   /* EDIT + REC: the track's motion too, back with SAVE held */
{
    int i;
    for (i = 0; i < mo_n; i++)
        if (!(mo_mv[i] & MO_GONE) && MO_SEQ(mo_mv[i]) == seq && MO_TRK(mo_mv[i]) == t)
            mo_mv[i] = (mo_mv[i] & MO_BODY) | MO_GONE | (uint32_t)tag << MO_TAGSH;
    if (!tag) mo_purge();
}
static void mo_clear_seq(int seq)               /* a sequence deleted on SONG: its motion goes */
{
    int i, j = 0;
    for (i = 0; i < mo_n; i++) if (MO_SEQ(mo_mv[i]) != seq) mo_mv[j++] = mo_mv[i];
    mo_n = j;
}
/* #219 (Variations): a copied sequence takes its motion; returns 0 when not all of it fitted */
static int mo_copy_seq(int from, int to)
{
    int i, n, ok = 1;
    mo_clear_seq(to);
    mo_purge();                                 /* (the replaced moves go first: room, and the indexes stay put) */
    n = mo_n;
    for (i = 0; i < n; i++) {
        uint32_t m = mo_mv[i];
        if ((m & MO_GONE) || MO_SEQ(m) != from) continue;
        if (mo_n == MO_MAX || mo_left() <= 0) { ok = 0; break; }
        mo_mv[mo_n++] = ((m & MO_BODY) & ~(15u << 15)) | (uint32_t)to << 15;
    }
    mo_psong = 0;
    return ok;
}
/* #219 (D-282): LENGTH doubled: track t's moves of the first o 16ths repeated up to l 16ths, tagged for SAVE held.
 * Returns 0 when not all of them fitted. */
static int mo_repeat(int seq, int t, int o, int l, int tag)
{
    int i, k, n = mo_n, ok = 1;
    for (i = 0; i < n; i++) {
        uint32_t m = mo_mv[i];
        if ((m & MO_GONE) || MO_SEQ(m) != seq || MO_TRK(m) != t || MO_AT(m) >= o) continue;
        for (k = o; k < l; k += o) {
            if (mo_n == MO_MAX || mo_left() <= 0) { ok = 0; break; }
            mo_mv[mo_n++] = (((m & MO_BODY) & ~(127u << 19)) | (uint32_t)(MO_AT(m) + k) << 19) | MO_NEW | (uint32_t)tag << MO_TAGSH;
        }
    }
    mo_psong = 0;
    return ok;
}
/* #253: STEPS' selection moved (copy 0) or copied (copy 1) by w 16ths: track t's moves in 16ths [a, b) go (or are copied)
 * to [a + w, b + w); what was there is replaced; tagged for SAVE held */
static void mo_block(int seq, int t, int a, int b, int w, int copy, int tag)
{
    int i, n;
    mo_purge();
    n = mo_n;
    for (i = 0; i < n; i++) {                   /* what the block lands on goes (kept for SAVE held) */
        uint32_t m = mo_mv[i];
        int at = MO_AT(m);
        if ((m & MO_GONE) || MO_SEQ(m) != seq || MO_TRK(m) != t) continue;
        if (at >= a + w && at < b + w && (copy || at < a || at >= b)) mo_mv[i] = (m & MO_BODY) | MO_GONE | (uint32_t)tag << MO_TAGSH;
    }
    for (i = 0; i < n; i++) {
        uint32_t m = mo_mv[i];
        int at = MO_AT(m);
        if ((m & MO_GONE) || MO_SEQ(m) != seq || MO_TRK(m) != t || at < a || at >= b || at + w < 0 || at + w > 127) continue;
        if (!copy) mo_mv[i] = (m & MO_BODY) | MO_GONE | (uint32_t)tag << MO_TAGSH;
        if (mo_n == MO_MAX || mo_left() <= 0) break;
        mo_mv[mo_n++] = (((m & MO_BODY) & ~(127u << 19)) | (uint32_t)(at + w) << 19) | MO_NEW | (uint32_t)tag << MO_TAGSH;
    }
    mo_psong = 0;
}
static int mo_track_from(int seq, int t, int o)  /* a move of track t at or past 16th o */
{
    int i;
    for (i = 0; i < mo_n; i++) if (!(mo_mv[i] & MO_GONE) && MO_SEQ(mo_mv[i]) == seq && MO_TRK(mo_mv[i]) == t && MO_AT(mo_mv[i]) >= o) return 1;
    return 0;
}
static void mo_clear_all(void)                  /* NEW SONG */
{
    int t;
    mo_n = 0;
    for (t = 0; t < KIT_NTRACKS; t++) kit_track_mix_filter(t, KIT_MIX_FILTER_OPEN, 0);
}

static int mo_take_tag(int t) { return rec_snap == t && nundo ? undo_tag[nundo - 1] : 0; }

static void mo_record(int t, int p, int v)      /* R-294: REC on while playing: the value at the 16th playing */
{
    int seq = mo_seq_of(kit_seq_song()), at = kit_seq_tick() / 6, i, tag = mo_take_tag(t);
    uint32_t id;
    if (!armed || !kit_seq_playing() || mode != MODE_PRODUCER || seq < 0 || at < 0 || at > 127) return;
    id = (uint32_t)at << 19 | (uint32_t)seq << 15 | (uint32_t)(t & 3) << 13 | (uint32_t)(t >> 2) << 31 | (uint32_t)p << 7;
    i = mo_find(id);
    if (i >= 0 && (!tag || ((mo_mv[i] & MO_NEW) && MO_TAG(mo_mv[i]) == tag))) {   /* turned again in this take: replaced */
        mo_mv[i] = (mo_mv[i] & ~127u) | (uint32_t)v;
        dirty = 1;
        return;
    }
    if (mo_n == MO_MAX) mo_purge();
    if (i < 0 && mo_left() <= 0) { sq_say("no moves left"); return; }   /* R-782: it sounds, unrecorded */
    if (mo_n == MO_MAX) { mo_mv[i] = (mo_mv[i] & ~(127u | MO_NEW | 7u << MO_TAGSH)) | (uint32_t)v; dirty = 1; return; }
    if (i >= 0) mo_mv[i] = (mo_mv[i] & MO_BODY) | MO_GONE | (uint32_t)tag << MO_TAGSH;   /* kept for SAVE held (R-781) */
    mo_mv[mo_n++] = id | (uint32_t)v | (tag ? MO_NEW | (uint32_t)tag << MO_TAGSH : 0);
    dirty = 1;
}

static void mo_touch(int t, int p, int v) { mo_turn_p[t] = (int8_t)p; mo_turn_at[t] = kit_ms(); if (!mo_turn_at[t]) mo_turn_at[t] = 1; mo_record(t, p, v); }
static void mo_touched(int t, int p) { if (t >= 0 && t < KIT_NTRACKS && mo_has(t, p)) mo_touch(t, p, mo_get(t, p)); }
static int mo_of_send(int which) { return which == KIT_SEND_DRIVE ? MO_DRV : which == KIT_SEND_DELAY ? MO_DLY : which == KIT_SEND_REVERB ? MO_REV : -1; }

static void mo_turn(int t, int p, int d)        /* a knob of MOTION turned: the sound now, and recorded while REC plays */
{
    int v = mo_get(t, p);
    if (p == MO_LVL) {                          /* 1 dB a click, off below -40 (as MIX) */
        int db = mo_db(v);
        clampi(&db, d, KIT_VOL_OFF, KIT_VOL_MAX);
        v = db <= KIT_VOL_OFF ? 0 : 1 + ((db + 40) * 126 + 23) / 46;
    } else if (p == MO_PAN) {                   /* 2 a click (as MIX) */
        int pn = mo_pan(v);
        clampi(&pn, d * 2, KIT_PAN_MIN, KIT_PAN_MAX);
        v = ((pn + 50) * 127 + 50) / 100;
    } else if (p == MO_WORD) {                  /* a word a click */
        v = mo_word_turn(d);
    } else {
        clampi(&v, d * 4, 0, 127);
    }
    mo_set(t, p, v);
    mo_touch(t, p, v);
}

/* each frame while the song plays: the moves of the 16th playing (and of any a slow frame passed) set their knobs (R-780) */
static void mo_poll(uint32_t now)
{
    kit_song_t *s = kit_seq_song();
    int seq = mo_seq_of(s), at, a, i;
    if (!s || !kit_seq_playing() || seq < 0 || mode != MODE_PRODUCER) { mo_psong = 0; mo_p16 = -1; return; }
    at = kit_seq_tick() / 6;
    if (s == mo_psong && at == mo_p16) return;
    a = s == mo_psong && at > mo_p16 && at - mo_p16 <= 8 ? mo_p16 + 1 : at;
    mo_psong = s;
    mo_p16 = at;
    for (; a <= at; a++)
        for (i = 0; i < mo_n; i++) {
            uint32_t m = mo_mv[i];
            int t;
            if ((m & MO_GONE) || MO_AT(m) != a || MO_SEQ(m) != seq) continue;
            t = MO_TRK(m);
            if (!mo_has(t, MO_PAR(m)) || (mo_turn_p[t] == MO_PAR(m) && now - mo_turn_at[t] < 300)) continue;   /* the knob being turned wins */
            mo_set(t, MO_PAR(m), MO_VAL(m));
        }
}

/* ---- the page: K1..K4, EDIT */
static void mo_clear_last(void)                 /* EDIT tapped: the knob turned last, its moves freed (R-296) */
{
    int i, j = 0, p = mo_slot[track][mo_last], any = 0;
    for (i = 0; i < mo_n; i++) {
        uint32_t m = mo_mv[i];
        if (MO_SEQ(m) == cur_seq && MO_TRK(m) == track && MO_PAR(m) == p) { any |= !(m & MO_GONE); continue; }
        mo_mv[j++] = m;
    }
    mo_n = j;
    cat(cat(sq_msgbuf, MO_NAME[p]), any ? " cleared" : ": nothing recorded");
    sq_say(sq_msgbuf);
}

static void mo_knob(int i, int d)
{
    int t = track;
    sq_turned(KIT_ENC_KNOB1 + i);
    if (kit_btn_held(KIT_BTN_EDIT)) {           /* EDIT + turn: what it holds, from the list (the owner, 2026-12-17) */
        int p = mo_slot[t][i], n = d < 0 ? -d : d;
        mo_edit_used = 1;
        while (n-- > 0)
            do p = (p + (d > 0 ? 1 : MO_NP - 1)) % MO_NP; while (!mo_has(t, p));
        mo_slot[t][i] = (uint8_t)p;
        mo_pick = i;
        dirty = 1;
        return;
    }
    mo_last = i;
    mo_turn(t, mo_slot[t][i], d);
    dirty = 1;
}

static int mo_event(const kit_event_t *e)       /* sq_event's, on TRACK and STEPS */
{
    if ((e->type == KIT_EV_BTN_DOWN || e->type == KIT_EV_BTN_UP) && e->id == KIT_BTN_SCL) {   /* R-774, R-775 */
        if (e->type == KIT_EV_BTN_DOWN) { mo_open = !mo_open; mo_pick = -1; dirty = 1; }
        return 1;
    }
    if (!mo_open) return 0;
    if (e->type == KIT_EV_ENC && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) { mo_knob(e->id - KIT_ENC_KNOB1, e->delta); return 1; }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_EDIT) {   /* (EDIT + key and EDIT + REC work as on the track) */
        mo_edit_at = kit_ms(); mo_edit_used = 0;
        edit_used = 0; erase_snap = 0; erase_from = -1; sq_edit_used = 0;
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_BTN_UP && e->id == KIT_BTN_EDIT) {
        if (!mo_edit_used && !edit_used && !sq_edit_used && kit_ms() - mo_edit_at < HOLD_MS) mo_clear_last();
        erase_keys = 0;
        mo_pick = -1;
        dirty = 1;
        return 1;
    }
    return 0;
}

/* ---- drawn as the lab v10 draws it */
static void mo_cards(void)                      /* each knob's card: its name in its colour, underlined, and its value */
{
    char v[20];
    int i;
    for (i = 0; i < 4; i++) {
        int p = mo_slot[track][i], x = 4 + i * 58, lit = sq_knob_i == i && sq_knob_until;
        v[0] = 0;
        mo_fmt(v, track, p, mo_get(track, p));
        exp_card(i, MO_NAME[p], v, 0);
        kit_round_rect(x, 22, 54, 28, 5, lit ? SQ_ACCD : SQ_CARD);
        ctext(x + 27, 30, MO_NAME[p], KIT_FONT_TINY, MO_COL[i]);
        kit_rect(x + 8, 47, 38, 2, MO_COL[i]);
        ctext(x + 27, 41, v, KIT_FONT_XSMALL, SQ_ACC);
    }
}

static int mo_holds(int t, int p)               /* p holds motion on track t of this sequence */
{
    int i;
    for (i = 0; i < mo_n; i++)
        if (!(mo_mv[i] & MO_GONE) && MO_SEQ(mo_mv[i]) == cur_seq && MO_TRK(mo_mv[i]) == t && MO_PAR(mo_mv[i]) == p) return 1;
    return 0;
}

/* over the notes (drawn dimmed): each knob's motion a line in its colour, the playhead, the moves left; EDIT + turn: the
 * list. The area: X0, top, XW wide, H high; it shows ticks ws .. ws + span of the sequence. */
static void mo_overlay(int X0, int top, int XW, int H, int ws, int span)
{
    static uint8_t val[4][128] KIT_BIG;          /* (in the RAM pool) */
    char v[24];
    int i, s, a, t = track;
    for (s = 0; s < 4; s++) for (a = 0; a < 128; a++) val[s][a] = 255;
    for (i = 0; i < mo_n; i++) {
        uint32_t m = mo_mv[i];
        if ((m & MO_GONE) || MO_SEQ(m) != cur_seq || MO_TRK(m) != t) continue;
        for (s = 0; s < 4; s++) if (mo_slot[t][s] == MO_PAR(m)) val[s][MO_AT(m)] = (uint8_t)MO_VAL(m);
    }
    for (s = 0; s < 4; s++) {                   /* a step a move, joined to the one before when it is the 16th before */
        int py = -1;
        for (a = 0; a < 128; a++) {
            int tk = a * 6, x0, x1, y;
            if (val[s][a] == 255 || tk < ws || tk >= ws + span) { py = -1; continue; }
            x0 = X0 + (tk - ws) * XW / span;
            x1 = X0 + (tk + 6 - ws) * XW / span;
            if (x1 > X0 + XW) x1 = X0 + XW;
            y = top + H - 4 - (H - 8) * val[s][a] / 127;
            if (py >= 0) kit_rect(x0, py < y ? py : y, 2, (py < y ? y - py : py - y) + 2, MO_COL[s]);
            kit_rect(x0, y, x1 - x0 > 2 ? x1 - x0 : 2, 2, MO_COL[s]);
            py = y;
        }
    }
    if (kit_seq_playing()) { int ph = kit_seq_tick() / 6 * 6; if (ph >= ws && ph < ws + span) kit_rect(X0 + (ph - ws) * XW / span, top, 2, H, armed ? KIT_RGB(239, 91, 91) : KIT_RGB(107, 120, 144)); }   /* grey, red while recording */
    cat(cat_int(v, mo_left()), " moves left");  /* R-779 */
    kit_round_rect(X0 + XW - 76, top + H - 16, 74, 13, 4, KIT_RGB(10, 13, 19));
    ctext(X0 + XW - 39, top + H - 10, v, KIT_FONT_TINY, SQ_MUTE);
    if (mo_pick >= 0 && kit_btn_held(KIT_BTN_EDIT)) {   /* EDIT + turn: the list, as presets and scales */
        int n = 0, j, y, cur = mo_slot[t][mo_pick];
        for (j = 0; j < MO_NP; j++) if (mo_has(t, j)) n++;
        kit_round_rect(60, top + 4, 120, 12 * n + 22, 6, KIT_RGB(10, 13, 19));
        kit_rect_outline(60, top + 4, 120, 12 * n + 22, 1, MO_COL[mo_pick]);
        cat_int(cat(v, "K"), mo_pick + 1);
        cat(v + 2, " holds");
        ctext(120, top + 14, v, KIT_FONT_TINY, MO_COL[mo_pick]);
        for (j = 0, y = top + 28; j < MO_NP; j++) {
            if (!mo_has(t, j)) continue;
            if (j == cur) kit_rect(64, y - 6, 112, 12, SQ_ACCD);
            kit_text(74, y - kit_font_height(KIT_FONT_TINY) / 2, MO_NAME[j], KIT_FONT_TINY, KIT_ALIGN_LEFT, j == cur ? FG : SQ_MUTE);
            if (mo_holds(t, j)) kit_circle(168, y, 2, KIT_RGB(60, 207, 122));   /* R-777: it holds motion */
            y += 12;
        }
    }
}

/* ---- the song keeps them (songsave.c's SG_MOTION): what the knobs hold, then the moves, 4 bytes each */
/* ext 0: tracks 1-4, as older firmware reads them; ext 1: tracks 5 and 6 under SG_MOTION | SG_X, their moves' track
 * counted from 5 (D-302) */
static void mo_save(int ext)
{
    int c;
    int i, t, t0 = ext ? SG_T4 : 0, t1 = ext ? KIT_NTRACKS : SG_T4;
    if (!mo_live()) {
        int same = 1;
        for (t = t0; t < t1; t++) for (i = 0; i < 4; i++) if (mo_slot[t][i] != MO_DEF[t][i]) same = 0;
        if (same) return;
    }
    c = sg_open(ext ? SG_MOTION | SG_X : SG_MOTION);
    for (t = t0; t < t1; t++) for (i = 0; i < 4; i++) sg_u8(mo_slot[t][i]);
    for (i = 0; i < mo_n; i++) {
        uint32_t m = mo_mv[i];
        if ((m & MO_GONE) || (MO_TRK(m) >= SG_T4) != ext) continue;
        t = MO_TRK(m) - t0;
        sg_u8((int)(m & 0xFF)); sg_u8((int)((m >> 8 & 0x9F) | (uint32_t)(t & 3) << 5)); sg_u8((int)(m >> 16 & 0xFF)); sg_u8((int)(m >> 24 & 0x03));
    }
    sg_close(c);
}
static void mo_load(const uint8_t *d, int len, int ext)
{
    int i, t, t0 = ext ? SG_T4 : 0, t1 = ext ? KIT_NTRACKS : SG_T4, ns = (t1 - t0) * 4;
    if (t1 <= t0 || len < ns || (len - ns) % 4) return;
    for (t = t0; t < t1; t++) for (i = 0; i < 4; i++) { int p = *d++; mo_slot[t][i] = (uint8_t)(p < MO_NP ? p : MO_CUT); }
    if (!ext) mo_n = 0;                         /* (tracks 5 and 6's chunk follows, and adds to them) */
    for (i = 0; i < (len - ns) / 4 && mo_n < MO_MAX; i++, d += 4)
        if (((uint32_t)d[0] >> 7 | (uint32_t)(d[1] & 31) << 1) < MO_NP) {   /* (a target this firmware does not know: left out) */
            t = t0 + (d[1] >> 5 & 3);
            mo_mv[mo_n++] = (uint32_t)d[0] | (uint32_t)(d[1] & 0x9F) << 8 | (uint32_t)(t & 3) << 13 | (uint32_t)(t >> 2) << 31
                          | (uint32_t)d[2] << 16 | (uint32_t)(d[3] & 3) << 24;
        }
    mo_psong = 0;
}

/* a track's sound changed (pick_sound) or its template (roles_sync): what it no longer provides (D-281). Today only
 * VIBRATO, on a track made drums: its motion goes, said; an engine-only knob will ask first (a pop-up, option A). */
static void mo_sound_changed(int t)
{
    int i, j = 0, gone = 0;
    mo_cut_now[t] = -1;
    for (i = 0; i < mo_n; i++) {
        uint32_t m = mo_mv[i];
        if (MO_TRK(m) == t && !mo_has(t, MO_PAR(m))) { gone |= !(m & MO_GONE); continue; }
        mo_mv[j++] = m;
    }
    mo_n = j;
    for (i = 0; i < 4; i++) if (!mo_has(t, mo_slot[t][i])) mo_slot[t][i] = MO_DRV;
    if (gone) sq_say("VIBRATO motion gone");
}
