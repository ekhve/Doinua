/* SPDX-License-Identifier: GPL-3.0-only */
/* VOCODER (D-319; #355, D-360: a kind of sound, docs/labs/vocoder-scratch-lab.html). Studio only (FM1_FEAT_VOCODER). On a CHORDS,
 * BASS or MELODY track, PRESETS' VOCODER group: a factory sound (a synth and a TONE, singing the factory AHHH: no sample needed,
 * D-358; the owner, 2026-12-25: no "Your sound sings", K4 SYNTH changes the synth). EDIT then opens on two VOCODER pages before the synth's own:
 * VOICE (K1 VOICE: AHHH or a MY KIT key holding a slice, K2 START, K3 PLAY: ONCE, LOOP or NEXT (#313, D-324: a slice's
 * take only), K4 SYNTH: the synth that sings) and TONE (K1 FORMANT, K2 RELEASE, K3 AIR, K4 DRY VOICE). Any other sound on
 * the track turns it off; one track sings at a time. SAVE keeps it in a USER sound (6 bytes, presetpatch.c). fm1kit does the
 * sound (vocoder.c).
 * WORDS (D-376; the owner, 2026-12-25: "some slots in the vocoder selected from samples, and a knob or some keys select those
 * while i play the melody"): a third page, between VOICE and TONE, holds four word slots, each a MY KIT key (only which key:
 * no memory). K1..K4 there choose each slot's key (AHHH or a slice; slots 2..4 may be empty). On VOICE, K1 WORD picks the
 * slot that sings while the keys play the melody, and MOTION records it (MO_WORD). With two or more words, NEXT steps to the
 * next word after a pause; with one, it steps through the slices of its take as before (R-906). */
#define VP_ACC KIT_RGB(199, 155, 255)
#define VP_WAVE KIT_RGB(75, 61, 107)
#define VP_AIR KIT_RGB(255, 107, 154)
#define VP_COLS 106
typedef struct { const char *name, *synth; int8_t formant; uint8_t release, air, dry; } vp_preset_t;
static const vp_preset_t VP_PRESETS[] = {        /* the VOCODER group: the synth by its Sound Browser name; the owner's
                                                 * picks from the audition with their voice, 2026-12-25 (D-380) */
    { "Saw Chords", "SAW WALL", 0, 30, 20, 0 },
    { "Pulse Chords", "MELLOW PULSE", 0, 25, 20, 0 },
    { "Talking Bass", "MINI BASS", -5, 40, 20, 0 },
};
#define VP_NPRESETS ((int)(sizeof VP_PRESETS / sizeof VP_PRESETS[0]))
static const char *const VP_SYNTHS[] = { "HAZE", "Lead II", "CLOUD PAD 2", "MINI BASS", "SHIMMER", "FULL ORGAN", "Rolling Wah", "SAW WALL", "MELLOW PULSE" };   /* K4 */
#define VP_NSYNTHS 9
static int vp_track = -1, vp_m, vp_key = -1, vp_play = 1, vp_sang, vp_sound = -1;   /* vp_m 0: AHHH; PLAY: 0 ONCE, 1 LOOP, 2 NEXT;
                                                 * vp_sound: the VOCODER group's sound on vp_track (-1: a USER sound,
                                                 * VP_OWN: K4 chose another synth) */
#define VP_OWN (-2)
static kit_vocoder_t vp_set = { 1, 0, 40, 40, 0, 0 };
static uint8_t vp_peaks[VP_COLS];
#define VP_EMPTY 63                             /* a word slot with no key */
#define VP_WCOLS 55
static uint8_t vp_words[4] = { 0, VP_EMPTY, VP_EMPTY, VP_EMPTY }, vp_wpk[4][VP_WCOLS], vp_wpk_code[4] = { 255, 255, 255, 255 };
static int vp_word;                             /* the slot that sings (D-376) */
static struct { int8_t slot, track; uint8_t idx; int16_t pred; int32_t start, len; } vp_was = { -2, -1, 0, 0, 0, -1 };

static int vp_has(int m, int k)                 /* MY KIT m's key k holds a slice */
{
    return m >= 1 && m <= DR_NMY && k >= 0 && k < KIT_DRUM_PADS && dr_mykit[m - 1].used && dr_is_sample(&dr_mykit[m - 1].pads[k]);
}

static int vp_count(void)
{
    int m, k, n = 0;
    for (m = 1; m <= DR_NMY; m++) for (k = 0; k < KIT_DRUM_PADS; k++) n += vp_has(m, k);
    return n;
}



static int vp_next(void)                        /* NEXT: the following key holding a slice of the same take, wrapping */
{
    int m, k, n = 0, first = 0, after = 0, seen = 0, slot;
    if (!vp_has(vp_m, vp_key)) return 0;
    slot = dr_mykit[vp_m - 1].pads[vp_key].sslot;
    for (m = 1; m <= DR_NMY; m++)
        for (k = 0; k < KIT_DRUM_PADS; k++) {
            if (!vp_has(m, k)) continue;
            n++;
            if (dr_mykit[m - 1].pads[k].sslot != slot) continue;
            if (!first) first = n;
            if (seen && !after) after = n;
            if (m == vp_m && k == vp_key) seen = 1;
        }
    return after ? after : first;
}

static char *vp_key_name(char *s, int m, int k, int full)   /* "MY KIT 1 . G5" or "1 G5" */
{
    s = cat_int(cat(s, full ? "MY KIT " : ""), m);
    s = cat(s, full ? "  .  " : " ");
    return cat_int(cat(s, kit_note_name(KIT_DRUM_LO + k, KIT_NAMES_LETTERS)), kit_octave(KIT_DRUM_LO + k));
}

static int vp_voice_ok(void) { return vp_m == 0 || vp_has(vp_m, vp_key); }
static int vp_code(void) { return vp_m ? (vp_m - 1) * KIT_DRUM_PADS + vp_key + 1 : 0; }   /* 0: AHHH; else the key, from 1 */
static int vp_code_ok(int v) { return v == 0 || (v != VP_EMPTY && v <= DR_NMY * KIT_DRUM_PADS && vp_has((v - 1) / KIT_DRUM_PADS + 1, (v - 1) % KIT_DRUM_PADS)); }
static int vp_filled(void) { int i, n = 0; for (i = 0; i < 4; i++) n += vp_code_ok(vp_words[i]); return n; }
static void vp_use(int i)                       /* slot i sings (the caller syncs) */
{
    int v = vp_words[i];
    vp_word = i;
    vp_m = v ? (v - 1) / KIT_DRUM_PADS + 1 : 0;
    vp_key = v ? (v - 1) % KIT_DRUM_PADS : -1;
}
static int vp_word_step(int i, int d)           /* the filled slot d words on from i, stopping at the ends */
{
    int n = d < 0 ? -d : d, j;
    while (n-- > 0) {
        for (j = i + (d > 0 ? 1 : -1); j >= 0 && j < 4 && !vp_code_ok(vp_words[j]); j += d > 0 ? 1 : -1) {}
        if (j < 0 || j > 3) break;
        i = j;
    }
    return i;
}
static int vp_next_word(void) { int j, i; for (j = 1; j <= 4; j++) if (vp_code_ok(vp_words[i = (vp_word + j) & 3])) return i; return vp_word; }
static int vp_next_ok(void) { return vp_m || vp_filled() > 1; }   /* NEXT: words to step through, or a take's slices */
static int vp_index_of(int v)                   /* 0: AHHH; n: the n-th key holding a slice, MY KIT 1 first */
{
    int m, k, n = 0;
    if (!v || v == VP_EMPTY) return 0;
    for (m = 1; m <= DR_NMY; m++)
        for (k = 0; k < KIT_DRUM_PADS; k++)
            if (vp_has(m, k)) { n++; if ((m - 1) * KIT_DRUM_PADS + k + 1 == v) return n; }
    return 0;
}
static int vp_code_at(int i)                    /* the code of the i-th (vp_index_of's numbering) */
{
    int m, k, n = 0;
    for (m = 1; m <= DR_NMY && i; m++)
        for (k = 0; k < KIT_DRUM_PADS; k++)
            if (vp_has(m, k) && ++n == i) return (m - 1) * KIT_DRUM_PADS + k + 1;
    return 0;
}
static void vp_choose(int i)                    /* the singing slot's key: the i-th */
{
    vp_words[vp_word] = (uint8_t)vp_code_at(i);
    vp_use(vp_word);
}

static void vp_sync(void)                       /* the kit told of a new voice or track, once */
{
    int on = vp_track >= 0 && vp_voice_ok(), t = on ? vp_track : -1;
    if (on && !vp_m) {
        if (vp_was.slot != -1 || vp_was.len < 0) {   /* the factory AHHH (D-358) */
            kit_vocoder_voice(KIT_SCRATCH_AHHH, 0, 0, 0);
            kit_ahhh_peaks(vp_peaks, VP_COLS);
            vp_was.slot = -1; vp_was.len = 0;
            vp_sang = 0;
            dirty = 1;
        }
    } else if (on) {
        const dr_pad_t *d = &dr_mykit[vp_m - 1].pads[vp_key];
        if (vp_was.slot != d->sslot || vp_was.start != d->sstart || vp_was.len != d->slen || vp_was.pred != d->spred ||
            vp_was.idx != d->sidx) {
            kit_ima_t st;
            st.pred = d->spred;
            st.idx = d->sidx;
            kit_vocoder_voice(d->sslot, (int)d->sstart, (int)d->slen, &st);
            kit_smp_scan(d->sslot, (int)d->sstart, (int)(d->sstart + d->slen), &st, vp_peaks, VP_COLS);
            vp_was.slot = d->sslot; vp_was.start = d->sstart; vp_was.len = d->slen; vp_was.pred = d->spred; vp_was.idx = d->sidx;
            vp_sang = 0;
            dirty = 1;
        }
    } else if (vp_was.len >= 0) {
        kit_vocoder_voice(0, 0, 0, 0);
        vp_was.len = -1;
        vp_was.slot = -2;
    }
    if (vp_was.track != t) {
        kit_vocoder_track(t);
        vp_was.track = (int8_t)t;
        vp_sang = 0;
    }
}

static int vp_synth_sound(const char *name)     /* a Sound Browser sound's app sound index by its name; -1: not in this build */
{
    int i;
    for (i = 0; i < SB_NALL; i++) if (sb_eq(SB_ALL[i].name, name)) return sb_snd[i];
    return -1;
}
static int vp_usable(int k) { return k >= 0 && k < VP_NPRESETS && vp_synth_sound(VP_PRESETS[k].synth) >= 0; }

static void vp_start(int t, int k)              /* the VOCODER group's sound k on track t (sbrowse.c) */
{
    const vp_preset_t *p = &VP_PRESETS[k];
    snd[t] = vp_synth_sound(p->synth); pick_sound(t);
    vp_track = t; vp_sound = k; vp_m = 0; vp_key = -1; vp_play = 1;
    vp_words[0] = 0; vp_words[1] = vp_words[2] = vp_words[3] = VP_EMPTY; vp_word = 0;
    vp_set.loop = 1; vp_set.start = 0;
    vp_set.formant = p->formant; vp_set.release = p->release; vp_set.air = p->air; vp_set.dry = p->dry;
    kit_vocoder_set(&vp_set);
    vp_sync();
}
static void vp_stop(int t) { if (vp_track == t) { vp_track = -1; vp_sound = -1; vp_sync(); } }   /* another sound on t */
static int vp_on(int t) { return vp_track == t; }
static int vp_sound_of(void) { return vp_sound; }
static const char *vp_preset_name(int k) { return VP_PRESETS[k].name; }
static const char *vp_preset_synth(int k) { return VP_PRESETS[k].synth; }
typedef char vp_count_check[VP_NPRESETS == SB_NVOC ? 1 : -1];   /* (sbrowse.c counts them) */
static const char *vp_sound_name(int t) { return vp_track == t && vp_sound >= 0 ? VP_PRESETS[vp_sound].name : 0; }

enum { VP_BYTES = 6, VP_WORD_BYTES = 3 };       /* a USER sound's vocoder (presetpatch.c); its words 2..4, when it has them */
static void vp_write(int t, uint8_t *p)         /* the voice and PLAY, START, the TONE */
{
    (void)t;
    p[0] = (uint8_t)(vp_words[0] | vp_play << 6);
    p[1] = vp_set.start; p[2] = (uint8_t)(vp_set.formant + 12); p[3] = vp_set.release; p[4] = vp_set.air; p[5] = vp_set.dry;
}
static int vp_has_words(void) { return vp_words[1] != VP_EMPTY || vp_words[2] != VP_EMPTY || vp_words[3] != VP_EMPTY; }
static void vp_write_words(uint8_t *p)          /* slots 2..4, 6 bits each; the slot singing in the top bits of the first two */
{
    int i;
    for (i = 0; i < 3; i++) p[i] = (uint8_t)(vp_words[i + 1] | (i < 2 ? ((vp_word >> i) & 1) << 6 : 0));
}
static int vp_words_valid(const uint8_t *p)
{
    int i;
    for (i = 0; i < 3; i++) if ((p[i] & 63) != VP_EMPTY && (p[i] & 63) > DR_NMY * KIT_DRUM_PADS) return 0;
    return !(p[2] >> 6) && !(p[0] >> 7) && !(p[1] >> 7);
}
static int vp_valid(const uint8_t *p)
{
    int v = p[0] & 63;
    return v <= DR_NMY * KIT_DRUM_PADS && (p[0] >> 6) <= 2 && p[1] <= 100 && p[2] <= 24 && p[3] >= 5 && p[3] <= 200 &&
           p[4] <= 100 && p[5] <= 100;
}
static void vp_restore(int t, const uint8_t *p, const uint8_t *w)   /* a USER sound with a vocoder (presetpatch.c: checked by
                                                 * vp_valid); w: its words 2..4 (vp_words_valid), or 0 */
{
    int i;
    vp_track = t; vp_sound = -1;
    vp_words[0] = (uint8_t)(p[0] & 63);
    for (i = 1; i < 4; i++) vp_words[i] = w ? (uint8_t)(w[i - 1] & 63) : VP_EMPTY;
    if (!vp_code_ok(vp_words[0])) vp_words[0] = 0;   /* the slice is gone: AHHH sings */
    i = w ? (w[0] >> 6 & 1) | (w[1] >> 6 & 1) << 1 : 0;
    vp_use(vp_code_ok(vp_words[i]) ? i : 0);
    vp_play = p[0] >> 6;
    if (!vp_next_ok() && vp_play == 2) vp_play = 1;
    vp_set.loop = (uint8_t)(vp_play != 0); vp_set.start = p[1]; vp_set.formant = (int8_t)(p[2] - 12);
    vp_set.release = p[3]; vp_set.air = p[4]; vp_set.dry = p[5];
    kit_vocoder_set(&vp_set);
    vp_sync();
}

static int vp_synth_at(void)                    /* the track's synth in K4's list, -1: its own (another) */
{
    int i;
    for (i = 0; i < VP_NSYNTHS; i++) if (vp_synth_sound(VP_SYNTHS[i]) == snd[track] && snd[track] >= 0) return i;
    return -1;
}

static void vp_word_set(int i)                  /* WORD: slot i sings, if it holds a voice (MOTION too) */
{
    if (i < 0 || i > 3 || !vp_code_ok(vp_words[i]) || i == vp_word) return;
    vp_use(i);
    vp_sync();
    dirty = 1;
}
static void vp_knob(int view, int knob, int d)  /* the EDIT pages VOCODER VOICE (view 0), WORDS (1) and TONE (2) */
{
    int v;
    if (vp_track != track) return;
    if (view == 1) {                            /* a slot's key: AHHH, the keys holding a slice; slots 2..4 also empty */
        v = vp_words[knob] == VP_EMPTY ? -1 : vp_index_of(vp_words[knob]);
        clampi(&v, d, knob ? -1 : 0, vp_count());
        vp_words[knob] = (uint8_t)(v < 0 ? VP_EMPTY : vp_code_at(v));
        if (knob == vp_word || !vp_code_ok(vp_words[vp_word])) vp_use(vp_code_ok(vp_words[knob]) ? knob : 0);
        if (!vp_next_ok() && vp_play == 2) { vp_play = 1; vp_set.loop = 1; }
        vp_sync();
        dirty = 1;
    } else if (!view) {
        if (knob == 0) {                        /* WORD: the next filled slot; MOTION records it (R-294) */
            vp_word_set(vp_word_step(vp_word, d));
            mo_touched(track, MO_WORD);
            return;
        } else if (knob == 1) { v = vp_set.start; clampi(&v, d * 2, 0, 100); vp_set.start = (uint8_t)v; vp_sang = 0; }
        else if (knob == 2) { vp_play = (vp_play + (d > 0 ? 1 : 2)) % (vp_next_ok() ? 3 : 2); vp_set.loop = (uint8_t)(vp_play != 0); }
        else {                                  /* SYNTH: the vocoder stays; the synth changes */
            int i = vp_synth_at(), n, s;
            for (n = 0; n < VP_NSYNTHS; n++) {
                i = i < 0 ? (d > 0 ? 0 : VP_NSYNTHS - 1) : (i + (d > 0 ? 1 : VP_NSYNTHS - 1)) % VP_NSYNTHS;
                if ((s = vp_synth_sound(VP_SYNTHS[i])) >= 0) break;
            }
            if (n < VP_NSYNTHS && s != snd[track]) { snd[track] = s; pick_sound(track); }
            if (vp_sound >= 0) vp_sound = VP_OWN;   /* (no longer the factory sound: the synth's name shows) */
            return;
        }
    } else {
        if (knob == 0) { v = vp_set.formant; clampi(&v, d, -12, 12); vp_set.formant = (int8_t)v; }
        else if (knob == 1) { v = vp_set.release; clampi(&v, d * 5, 5, 200); vp_set.release = (uint8_t)v; }
        else if (knob == 2) { v = vp_set.air; clampi(&v, d * 5, 0, 100); vp_set.air = (uint8_t)v; }
        else { v = vp_set.dry; clampi(&v, d * 5, 0, 100); vp_set.dry = (uint8_t)v; }
    }
    kit_vocoder_set(&vp_set);
}

static int vp_shown(void);                      /* soundedit.c: a VOCODER page shows */
static void vp_frame(void)
{
    static int was = -2;
    int at;
    uint8_t m[16];
    vp_sync();
    at = kit_vocoder_meter(m, 16);
    if (at >= 0) vp_sang = 1;
    else if (vp_sang && vp_play == 2 && vp_track >= 0 && vp_next_ok()) {   /* NEXT: the voice stopped after a pause, the next note
                                                 * sings on: the next word, or with one word the next slice of its take */
        if (vp_filled() > 1) vp_use(vp_next_word()); else vp_choose(vp_next());
        vp_sync();
        vp_sang = 0;
        dirty = 1;
    }
    if (!vp_shown()) return;
    if (at >= 0 || at != was) dirty = 1;        /* the bands and the read line move while it sings */
    was = at;
}

static char *vp_short(char *s, int v)            /* a slot's key as on its chip and dial: "A4", "AHHH", "-" */
{
    if (v == VP_EMPTY || !vp_code_ok(v)) return cat(s, "-");
    if (!v) return cat(s, "AHHH");
    v--;
    return cat_int(cat(s, kit_note_name(KIT_DRUM_LO + v % KIT_DRUM_PADS, KIT_NAMES_LETTERS)), kit_octave(KIT_DRUM_LO + v % KIT_DRUM_PADS));
}
static const uint8_t *vp_slot_peaks(int i)      /* a slot's outline, drawn once when its key changes (VP_WCOLS) */
{
    int v = vp_words[i];
    if (vp_wpk_code[i] != v) {
        if (!v) kit_ahhh_peaks(vp_wpk[i], VP_WCOLS);
        else {
            const dr_pad_t *d = &dr_mykit[(v - 1) / KIT_DRUM_PADS].pads[(v - 1) % KIT_DRUM_PADS];
            kit_ima_t st;
            st.pred = d->spred; st.idx = d->sidx;
            kit_smp_scan(d->sslot, (int)d->sstart, (int)(d->sstart + d->slen), &st, vp_wpk[i], VP_WCOLS);
        }
        vp_wpk_code[i] = (uint8_t)v;
    }
    return vp_wpk[i];
}
static void vp_draw_edit(int view, kit_color_t color)   /* under EDIT's top (soundedit.c), as the lab's vocEdit */
{
    static const kit_color_t knob_col[] = { KIT_RGB(255, 107, 107), KIT_RGB(255, 209, 102), FX_CYAN, KIT_RGB(199, 155, 255) };
    char v[4][16], line[40];
    uint8_t lv[16];
    int i, at = kit_vocoder_meter(lv, 16), syn = vp_synth_at(), th = kit_font_height(KIT_FONT_TINY);
    const char *synth = kit_preset_name(kit_track_engine(track), kit_track_preset(track));
    for (i = 0; i < 4; i++) v[i][0] = 0;
    if (at < 0) for (i = 0; i < 16; i++) lv[i] = 0;
    if (view == 1) {                            /* WORDS: the four slots, the singing one lit (D-376) */
        for (i = 0; i < 4; i++) {
            int y = 38 + i * 26, w = vp_words[i], on = i == vp_word, c;
            kit_round_rect(10, y, 220, 22, 5, on ? KIT_RGB(34, 28, 51) : KIT_RGB(21, 26, 38));
            line[0] = 0; cat_int(line, i + 1);
            kit_text(20, y + 11 - kit_font_height(KIT_FONT_XSMALL) / 2, line, KIT_FONT_XSMALL, KIT_ALIGN_CENTER, on ? color : FX_DIM);
            if (!vp_code_ok(w)) { kit_text(34, y + 11 - th / 2, "empty", KIT_FONT_TINY, KIT_ALIGN_LEFT, KIT_RGB(58, 66, 86)); continue; }
            {
                const uint8_t *pk = vp_slot_peaks(i);
                for (c = 0; c < VP_WCOLS; c++) {
                    int h = pk[c] * 8 / 255;
                    if (h < 1) h = 1;
                    kit_rect(34 + c * 2, y + 11 - h, 2, h * 2, on ? color : KIT_RGB(107, 90, 148));
                }
            }
            line[0] = 0;
            if (w) vp_key_name(line, (w - 1) / KIT_DRUM_PADS + 1, (w - 1) % KIT_DRUM_PADS, 1); else cat(line, "AHHH");
            kit_text(224, y + 11 - th / 2, line, KIT_FONT_TINY, KIT_ALIGN_RIGHT, FX_INK);
        }
        kit_text(120, 142, "SELECT: TONE", KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_DIM);
        for (i = 0; i < 4; i++) {
            int w = vp_words[i];
            static const char *const lab[] = { "WORD 1", "WORD 2", "WORD 3", "WORD 4" };
            vp_short(v[i], w);
            fx_dial(30 + i * 60, lab[i], v[i], !vp_code_ok(w) ? 0 : vp_count() ? (vp_index_of(w) + 1) * 100 / (vp_count() + 1) : 100,
                    knob_col[i]);
        }
    } else if (!view) {                         /* the word singing by name; the synth once, on K4 (the owner, 2026-12-25) */
        {
            char *e = cat(cat_int(cat(line, "Word "), vp_word + 1), ": ");
            if (vp_m) vp_key_name(e, vp_m, vp_key, 1); else cat(e, "AHHH");
        }
        kit_text(14, 56, line, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, color);
        kit_round_rect(10, 79, 220, 42, 6, KIT_RGB(21, 26, 38));
        for (i = 0; i < VP_COLS; i++) {
            int h = vp_peaks[i] * 17 / 255, x = 14 + i * 2;
            if (h < 1) h = 1;
            kit_rect(x, 100 - h, 2, h * 2, i * 100 / VP_COLS >= vp_set.start * 9 / 10 ? color : VP_WAVE);
        }
        kit_rect(14 + vp_set.start * 9 * 212 / 1000, 81, 2, 38, FX_INK);
        if (at >= 0) kit_rect(14 + at * 212 / 1000, 81, 1, 38, FX_INK);
        for (i = 0; i < 4; i++) {               /* the slots: the one singing lit, NEXT's ringed, the empty ones dim */
            int x = 18 + i * 52, on = i == vp_word, nx = vp_play == 2 && vp_filled() > 1 && i == vp_next_word() && !on, ok = vp_code_ok(vp_words[i]);
            kit_round_rect(x, 124, 46, 14, 4, on ? color : KIT_RGB(21, 26, 38));
            if (nx) kit_rect_outline(x, 124, 46, 14, 1, color);
            line[0] = 0;
            vp_short(cat(cat_int(line, i + 1), "  "), vp_words[i]);
            kit_text(x + 23, 131 - th / 2, line, KIT_FONT_TINY, KIT_ALIGN_CENTER, on ? FX_INK : ok ? FX_INK : KIT_RGB(58, 66, 86));
        }
        line[0] = 0;
        if (vp_m && vp_play == 2 && vp_filled() <= 1) {   /* NEXT with one word: which slice of its take the next note after a pause sings (R-908) */
            int m2, k2, n = 0, want = vp_next();
            char *e = cat(line, "NEXT ");
            for (m2 = 1; m2 <= DR_NMY; m2++)
                for (k2 = 0; k2 < KIT_DRUM_PADS; k2++)
                    if (vp_has(m2, k2) && ++n == want) { e = cat(e, kit_note_name(KIT_DRUM_LO + k2, KIT_NAMES_LETTERS)); cat_int(e, kit_octave(KIT_DRUM_LO + k2)); }
        } else cat(line, "SELECT: WORDS");
        kit_text(120, 146, line, KIT_FONT_TINY, KIT_ALIGN_CENTER, vp_play == 2 && vp_m && vp_filled() <= 1 ? color : FX_DIM);
        cat_int(v[0], vp_word + 1);
        cat(cat_int(v[1], vp_set.start), "%");
        cat(v[2], vp_play == 2 ? "NEXT" : vp_play ? "LOOP" : "ONCE");
        {   /* the synth's first word, as the lab (SAW, MELLOW, CLOUD), in the dial's own font */
            int c = 0;
            while (synth[c] && synth[c] != ' ' && c < 15) { v[3][c] = synth[c]; c++; }
            v[3][c] = 0;
            sb_fit(v[3], v[3], 56, KIT_FONT_XSMALL);
        }
        fx_dial(30, "WORD", v[0], vp_word * 100 / 3, knob_col[0]);
        fx_dial(90, "START", v[1], vp_set.start, knob_col[1]);
        fx_dial(150, "PLAY", v[2], vp_play * 50, knob_col[2]);
        fx_dial(210, "SYNTH", v[3], syn < 0 ? 0 : syn * 100 / (VP_NSYNTHS - 1), knob_col[3]);
    } else {
        for (i = 0; i < 16; i++) {
            int x = 12 + i * 27 / 2, h = 6 + lv[i] * 84 / 255;
            kit_rect(x, 40, 10, 90, FX_GRID);
            kit_rect(x, 130 - h, 10, h, i > 12 ? KIT_RGB(255, 209, 102) : color);
        }
        line[0] = 0;
        cat(cat(line, "the voice's shape on "), synth);
        sb_fit(v[0], line, 224, KIT_FONT_TINY);
        kit_text(120, 142, v[0], KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_DIM);
        v[0][0] = 0;
        cat(cat_int(cat(v[0], vp_set.formant > 0 ? "+" : ""), vp_set.formant), " st");
        cat(cat_int(v[1], vp_set.release), " ms");
        cat(cat_int(v[2], vp_set.air), "%");
        cat(cat_int(v[3], vp_set.dry), "%");
        fx_dial(30, "FORMANT", v[0], (vp_set.formant + 12) * 100 / 24, knob_col[0]);
        fx_dial(90, "RELEASE", v[1], (vp_set.release - 5) * 100 / 195, knob_col[1]);
        fx_dial(150, "AIR", v[2], vp_set.air, knob_col[2]);
        fx_dial(210, "DRY VOICE", v[3], vp_set.dry, knob_col[3]);
    }
}
