/* SPDX-License-Identifier: GPL-3.0-only */
/* VOCODER (D-319, docs/labs/vocoder-lab.html v4): the sixth FX page, Studio only (FM1_FEAT_VOCODER). The track's synth sings
 * a MY KIT slice. SELECT turns between two views: VOICE (K1 VOICE: OFF or a MY KIT key holding a slice, K2 START, K3 PLAY:
 * ONCE, LOOP or NEXT (#313, D-324: after each pause the next slice of the same take, lab v5), K4 STYLE: FORMANT, RELEASE, AIR and DRY VOICE together) and TONE (K1 FORMANT, K2 RELEASE, K3 AIR,
 * K4 DRY VOICE). One track sings at a time: a voice chosen on another track moves it there. The keys play the track, as on
 * the other FX pages. fm1kit does the sound (vocoder.c). */
#define VP_ACC KIT_RGB(199, 155, 255)
#define VP_WAVE KIT_RGB(75, 61, 107)
#define VP_AIR KIT_RGB(255, 107, 154)
#define VP_COLS 112
static const struct { const char *name; int8_t formant; uint8_t release, air, dry; } VP_STYLES[] = {
    { "CLASSIC", 0, 40, 40, 0 }, { "ROBOT", 0, 15, 10, 0 }, { "CHOIR", -3, 120, 30, 10 }, { "GIANT", -10, 60, 20, 0 },
    { "CHIPMUNK", 10, 25, 60, 0 }, { "BREATHY", 0, 40, 85, 15 }, { "BLEND", 0, 40, 50, 45 },
};
#define VP_NSTYLES 7
static int vp_view, vp_track = -1, vp_m, vp_key = -1, vp_style, vp_play = 1, vp_sang;   /* PLAY: 0 ONCE, 1 LOOP, 2 NEXT */
static kit_vocoder_t vp_set = { 1, 0, 40, 40, 0, 0 };
static uint8_t vp_peaks[VP_COLS];
static struct { int8_t slot, track; uint8_t idx; int16_t pred; int32_t start, len; } vp_was = { -1, -1, 0, 0, 0, -1 };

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

static int vp_index(void)                       /* 0: OFF; n: the n-th key holding a slice, MY KIT 1 first */
{
    int m, k, n = 0;
    if (vp_track != track || !vp_has(vp_m, vp_key)) return 0;
    for (m = 1; m <= DR_NMY; m++)
        for (k = 0; k < KIT_DRUM_PADS; k++)
            if (vp_has(m, k)) { n++; if (m == vp_m && k == vp_key) return n; }
    return 0;
}

static void vp_choose(int i)
{
    int m, k, n = 0;
    if (!i) {
        if (vp_track == track) vp_track = -1;
        return;
    }
    for (m = 1; m <= DR_NMY; m++)
        for (k = 0; k < KIT_DRUM_PADS; k++)
            if (vp_has(m, k) && ++n == i) { vp_m = m; vp_key = k; vp_track = track; return; }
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

static void vp_sync(void)                       /* the kit told of a new voice or track, once */
{
    int on = vp_track >= 0 && vp_has(vp_m, vp_key);
    const dr_pad_t *d = on ? &dr_mykit[vp_m - 1].pads[vp_key] : 0;
    int t = on ? vp_track : -1;
    if (on && (vp_was.slot != d->sslot || vp_was.start != d->sstart || vp_was.len != d->slen || vp_was.pred != d->spred ||
               vp_was.idx != d->sidx)) {
        kit_ima_t st;
        st.pred = d->spred;
        st.idx = d->sidx;
        kit_vocoder_voice(d->sslot, (int)d->sstart, (int)d->slen, &st);
        kit_smp_scan(d->sslot, (int)d->sstart, (int)(d->sstart + d->slen), &st, vp_peaks, VP_COLS);
        vp_was.slot = d->sslot; vp_was.start = d->sstart; vp_was.len = d->slen; vp_was.pred = d->spred; vp_was.idx = d->sidx;
        vp_sang = 0;
        dirty = 1;
    } else if (!on && vp_was.len >= 0) {
        kit_vocoder_voice(0, 0, 0, 0);
        vp_was.len = -1;
        vp_was.slot = -1;
    }
    if (vp_was.track != t) {
        kit_vocoder_track(t);
        vp_was.track = (int8_t)t;
        vp_sang = 0;
    }
}

static void vp_knob(int knob, int d)
{
    int v;
    if (vp_view == 0) {
        if (knob == 0) {
            v = vp_index();
            clampi(&v, d, 0, vp_count());
            vp_choose(v);
            vp_sync();
            return;
        }
        if (knob == 1) { v = vp_set.start; clampi(&v, d * 2, 0, 100); vp_set.start = (uint8_t)v; vp_sang = 0; }
        else if (knob == 2) { vp_play = (vp_play + (d > 0 ? 1 : 2)) % 3; vp_set.loop = (uint8_t)(vp_play != 0); }
        else {
            clampi(&vp_style, d, 0, VP_NSTYLES - 1);
            vp_set.formant = VP_STYLES[vp_style].formant;
            vp_set.release = VP_STYLES[vp_style].release;
            vp_set.air = VP_STYLES[vp_style].air;
            vp_set.dry = VP_STYLES[vp_style].dry;
        }
    } else {
        if (knob == 0) { v = vp_set.formant; clampi(&v, d, -12, 12); vp_set.formant = (int8_t)v; }
        else if (knob == 1) { v = vp_set.release; clampi(&v, d * 5, 5, 200); vp_set.release = (uint8_t)v; }
        else if (knob == 2) { v = vp_set.air; clampi(&v, d * 5, 0, 100); vp_set.air = (uint8_t)v; }
        else { v = vp_set.dry; clampi(&v, d * 5, 0, 100); vp_set.dry = (uint8_t)v; }
    }
    kit_vocoder_set(&vp_set);
}

static int vp_event(const kit_event_t *e)
{
    if (e->type != KIT_EV_ENC) return 0;        /* the keys play the track */
    if (e->id == KIT_ENC_SELECT) { vp_view = !vp_view; dirty = 1; return 1; }
    if (e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) { vp_knob(e->id - KIT_ENC_KNOB1, e->delta); dirty = 1; return 1; }
    return 0;
}

static void vp_frame(void)
{
    static int was = -2;
    int at;
    uint8_t m[16];
    vp_sync();
    at = kit_vocoder_meter(m, 16);
    if (at >= 0) vp_sang = 1;
    else if (vp_sang && vp_play == 2 && vp_track >= 0) {   /* NEXT: the voice stopped after a pause, the next note sings on */
        vp_choose(vp_next());
        vp_sync();
        vp_sang = 0;
        dirty = 1;
    }
    if (fx_page != FXP_VOCODER) return;
    if (at >= 0 || at != was) dirty = 1;        /* the bands and the read line move while it sings */
    was = at;
}

static void vp_draw(void)
{
    const char *names[4], *vals[4];
    char a[16] = "", b[16] = "", c[16] = "", d[16] = "", line[40] = "";
    uint8_t lv[16];
    int i, here = vp_track == track && vp_has(vp_m, vp_key), at = here ? kit_vocoder_meter(lv, 16) : -1;
    if (!here) for (i = 0; i < 16; i++) lv[i] = 0;
    kit_clear(FX_BG);
    kit_text(8, 6, vp_view ? "FX  TONE" : "FX  VOICE", KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FX_DIM);
    kit_text(232, 6, "VOCODER", KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, FX_INK);
    kit_rect(8, 24, 224, 46, FX_GRID);
    if (here) {
        for (i = 0; i < VP_COLS; i++) {
            int h = vp_peaks[i] * 21 / 255;
            if (h < 1) h = 1;
            kit_rect(8 + i * 2, 47 - h, 2, h * 2, VP_WAVE);
        }
        kit_rect(8 + vp_set.start * 9 * 222 / 1000, 24, 2, 46, FX_INK);
        if (at >= 0) kit_rect(8 + at * 223 / 1000, 24, 1, 46, VP_ACC);
        vp_key_name(line, vp_m, vp_key, 1);
        kit_text(8, 76, line, KIT_FONT_SMALL, KIT_ALIGN_LEFT, FX_INK);
    } else kit_text(120, 40, vp_count() ? "K1: a MY KIT key" : "put a slice on MY KIT first", KIT_FONT_SMALL, KIT_ALIGN_CENTER, FX_DIM);
    line[0] = 0;
    cat(cat(line, kit_preset_name(kit_track_engine(track), kit_track_preset(track))), " SINGS");
    if (here && vp_play == 2) {                 /* NEXT: which slice the next note after a pause sings */
        int m2, k2, n = 0, want = vp_next();
        line[0] = 0;
        for (m2 = 1; m2 <= DR_NMY; m2++)
            for (k2 = 0; k2 < KIT_DRUM_PADS; k2++)
                if (vp_has(m2, k2) && ++n == want) {
                    char *e = cat(line, "NEXT  ");
                    e = cat(e, kit_note_name(KIT_DRUM_LO + k2, KIT_NAMES_LETTERS));
                    cat_int(e, kit_octave(KIT_DRUM_LO + k2));
                }
        kit_text(232, 78, line, KIT_FONT_TINY, KIT_ALIGN_RIGHT, VP_ACC);
    } else if (here) kit_text(232, 78, line, KIT_FONT_TINY, KIT_ALIGN_RIGHT, FX_DIM);
    for (i = 0; i < 16; i++) {
        int x = 8 + i * 14, h = lv[i] * 72 / 255;
        kit_rect(x, 96, 12, 72, FX_GRID);
        if (h) kit_rect(x, 168 - h, 12, h, i >= 13 ? VP_AIR : VP_ACC);
    }
    if (here && at < 0) kit_text(120, 176, "play the keys: the synth sings it", KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_DIM);
    if (vp_view == 0) {
        if (here) vp_key_name(a, vp_m, vp_key, 0); else cat(a, "OFF");
        cat(cat_int(b, vp_set.start), "%");
        names[0] = "VOICE"; names[1] = "START"; names[2] = "PLAY"; names[3] = "STYLE";
        vals[0] = a; vals[1] = b; vals[2] = vp_play == 2 ? "NEXT" : vp_play ? "LOOP" : "ONCE"; vals[3] = VP_STYLES[vp_style].name;
    } else {
        cat(cat_int(cat(a, vp_set.formant > 0 ? "+" : ""), vp_set.formant), " st");
        cat(cat_int(b, vp_set.release), " ms");
        cat(cat_int(c, vp_set.air), "%");
        cat(cat_int(d, vp_set.dry), "%");
        names[0] = "FORMANT"; names[1] = "RELEASE"; names[2] = "AIR"; names[3] = "DRY VOICE";
        vals[0] = a; vals[1] = b; vals[2] = c; vals[3] = d;
    }
    for (i = 0; i < 4; i++) {
        int x = i == 3 ? 232 : 8 + i * 52, al = i == 3 ? KIT_ALIGN_RIGHT : KIT_ALIGN_LEFT;   /* the last one to the edge */
        kit_text(x, 200, names[i], KIT_FONT_TINY, al, FX_DIM);
        kit_text(x, 212, vals[i], KIT_FONT_SMALL, al, FX_INK);
    }
}
