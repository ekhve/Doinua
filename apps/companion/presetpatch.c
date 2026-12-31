/* SPDX-License-Identifier: GPL-3.0-only */
/* Payload v1: track effects, native controls for the base engine, then only
 * the edited oscillator/envelope fields. Shared song effects are never read. */
enum { PRESET_PATCH_VERSION = 1, PRESET_PATCH_MODULATION = 2, PRESET_TRACK_FX_BYTES = 7 };
enum { PRESET_PATCH_VOCODER = 0x40, PRESET_VOC_BYTES = 6, PRESET_PATCH_WORDS = 0x20, PRESET_WORD_BYTES = 3 };   /* (D-376: words 2..4 after the vocoder's bytes, with 0x20) */   /* #355, D-360: a vocoder sound: the version byte's flag, its 6 bytes last
                                                 * (a firmware before it knows no such version and leaves the sound out) */
typedef struct {
    const uint8_t *voc;                         /* #355: the vocoder's 6 bytes, or 0 */
    const uint8_t *words;                       /* D-376: its words 2..4, or 0 */
    const uint8_t *fx, *filter, *voice, *lfo, *mod, *osc, *env, *bs2_glide, *obv_voice, *obv_panel, *native, *juno_glide, *juno_mode, *juno_panel, *juno_lfo, *bs2_levels, *bs2_osc, *bs2_voice, *cf_panel;
    unsigned osc_len, env_len;
} preset_patch_view_t;

static int preset_voice_supported(int engine)
{
    return engine >= 0 && engine <= KIT_ENGINE_FMINI && engine != KIT_ENGINE_DRUMS;
}

static int preset_has_filter_and_envelope(int engine)
{
    return engine == KIT_ENGINE_FMINI || engine == KIT_ENGINE_JUNO;
}

static unsigned preset_mask_bytes(unsigned mask)
{
    unsigned n = 0;
    for (; mask; mask >>= 1) n += mask & 1u;
    return n;
}

static const uint8_t *preset_patch_take(const uint8_t **at, const uint8_t *end, unsigned n)
{
    const uint8_t *part = *at;
    if ((unsigned)(end - part) < n) return 0;
    *at += n;
    return part;
}

static int preset_patch_range(const uint8_t *at, unsigned n, unsigned max)
{
    unsigned i;
    if (!at) return 0;
    for (i = 0; i < n; ++i) if (at[i] > max) return 0;
    return 1;
}

/* The Juno's DCO and SUB pages, BEND and BEND CUT (D-243): the switches in a byte (saw, pulse, PWM by hand, sub on,
 * chorus I, chorus II, then RANGE in bits 6..7), PWM, SUB, NOISE, HPF, BEND CUT, the bend range. */
enum { PRESET_JUNO_PANEL = 7 };
static const uint8_t preset_juno_switches[] = { KIT_JUNO_SAW, KIT_JUNO_PULSE, KIT_JUNO_PWM_MANUAL, KIT_JUNO_SUB_ON,
                                                KIT_JUNO_CHORUS_I, KIT_JUNO_CHORUS_II };
static const uint8_t preset_juno_levels[] = { KIT_JUNO_PWM, KIT_JUNO_SUB, KIT_JUNO_NOISE, KIT_JUNO_HPF, KIT_JUNO_BEND_CUT };

static int preset_juno_valid(const uint8_t *p)
{
    return p && (p[0] >> 6) <= 2 && preset_patch_range(p + 1, 5, 127) && p[4] <= 3 && p[6] >= 1 && p[6] <= 12;
}

static uint8_t *preset_juno_write(int t, uint8_t *p)
{
    unsigned i, bits = (unsigned)kit_track_juno_param_of(t, KIT_JUNO_RANGE) << 6;
    for (i = 0; i < sizeof preset_juno_switches; ++i)
        if (kit_track_juno_param_of(t, preset_juno_switches[i]) > 0) bits |= 1u << i;
    *p++ = (uint8_t)bits;
    for (i = 0; i < sizeof preset_juno_levels; ++i) *p++ = (uint8_t)kit_track_juno_param_of(t, preset_juno_levels[i]);
    *p++ = (uint8_t)kit_track_bend_range_of(t);
    return p;
}

static void preset_juno_restore(int t, const uint8_t *p)
{
    unsigned i;
    kit_track_juno_param(t, KIT_JUNO_RANGE, p[0] >> 6);
    for (i = 0; i < sizeof preset_juno_switches; ++i) kit_track_juno_param(t, preset_juno_switches[i], (p[0] >> i) & 1);
    for (i = 0; i < sizeof preset_juno_levels; ++i) kit_track_juno_param(t, preset_juno_levels[i], p[1 + i]);
    kit_track_bend_range(t, p[6]);
}

/* The Juno's own LFO (D-475), four bytes at the end of its record (records before end without them; an older firmware leaves
 * a sound with them out, alone). A Juno's longest record, a vocoder sound with its words, is then PRESET_DATA_MAX exactly */
enum { PRESET_JUNO_LFO = 4, PRESET_LFO_RATE_MAX = KIT_LFO_SYNC + KIT_LFO_NSYNC - 1 };
typedef char preset_juno_fits[1 + PRESET_TRACK_FX_BYTES + 8 + 4 + 5 + 3 + PRESET_JUNO_PANEL + PRESET_JUNO_LFO + PRESET_VOC_BYTES +
                              PRESET_WORD_BYTES <= PRESET_DATA_MAX ? 1 : -1];
static const uint8_t preset_juno_lfo[] = { KIT_JUNO_LFO_RATE, KIT_JUNO_LFO_PITCH, KIT_JUNO_LFO_CUT, KIT_JUNO_LFO_DELAY };
static int preset_lfo_valid(const uint8_t *p)
{
    return p && p[0] <= PRESET_LFO_RATE_MAX && p[1] <= 127 && p[2] < KIT_LFO_NTARGETS && p[3] < KIT_LFO_NWAVES;
}

/* OberVave's own pages (D-255), 14 bytes (a record holds 40): the two waves and SYNC in one byte (bits 0-1, 2-3, 4),
 * then the other controls of OSC 1, OSC 2, SYNC and ANALOG in page order */
enum { PRESET_OBV_PANEL = 14 };
static const uint8_t preset_obv_rest[] = { KIT_OBV_O1_PW, KIT_OBV_O1_LEVEL, KIT_OBV_NOISE, KIT_OBV_O2_PW, KIT_OBV_O2_LEVEL,
    KIT_OBV_O2_SEMI, KIT_OBV_XMOD, KIT_OBV_ENV_O2, KIT_OBV_O2_FINE, KIT_OBV_BEND, KIT_OBV_VINTAGE, KIT_OBV_SPREAD, KIT_OBV_DRIVE };
static int preset_obv_valid(const uint8_t *p)
{
    return p && p[0] < 32 && preset_patch_range(p + 1, 13, 127) && p[6] <= 48 && p[10] >= 1 && p[10] <= 12;
}
static uint8_t *preset_obv_write(int t, uint8_t *p)
{
    unsigned i;
    int bend = kit_track_obv_param_of(t, KIT_OBV_BEND);
    *p++ = (uint8_t)(kit_track_obv_param_of(t, KIT_OBV_O1_WAVE) | kit_track_obv_param_of(t, KIT_OBV_O2_WAVE) << 2 |
                     kit_track_obv_param_of(t, KIT_OBV_SYNC) << 4);
    for (i = 0; i < sizeof preset_obv_rest; ++i)
        *p++ = (uint8_t)(preset_obv_rest[i] == KIT_OBV_BEND ? (bend < 1 ? 1 : bend > 12 ? 12 : bend) : kit_track_obv_param_of(t, preset_obv_rest[i]));
    return p;
}
static void preset_obv_restore(int t, const uint8_t *p)
{
    unsigned i;
    kit_track_obv_param(t, KIT_OBV_O1_WAVE, p[0] & 3);
    kit_track_obv_param(t, KIT_OBV_O2_WAVE, p[0] >> 2 & 3);
    kit_track_obv_param(t, KIT_OBV_SYNC, p[0] >> 4 & 1);
    for (i = 0; i < sizeof preset_obv_rest; ++i) kit_track_obv_param(t, preset_obv_rest[i], p[1 + i]);
}

/* The CoralFlower VA's own pages (D-257). Its WAVE knob: 0..4 BASIC SAW, SQR, TRI, SIN, PWM; 5 MORPH; 6..8 NOISE WHITE,
 * BROWN, VINYL (BASIC's own NOISE wave reads as 6). 14 bytes after the VA's voice bytes (a record holds 40; a VA's
 * longest before them is 25): each oscillator in 24 bits, little end first (WAVE 4, PITCH + 24 6, SHAPE 7, LEVEL 7),
 * then MIX in 16 (DETUNE 7, SPREAD 7, SYNC 1, RING 1). Older records end before and still read. */
enum { PRESET_CF_PANEL = 14, PRESET_CF_NWAVES = 9 };
static int preset_cf_wave_of(int t, int k)
{
    int mode = kit_track_cf_param_of(t, KIT_CF_MODE0 + k), w = kit_track_cf_param_of(t, KIT_CF_OSC(k, KIT_CF_WAVE));
    if (mode < 0 || w < 0) return -1;
    return mode == KIT_CF_MORPH ? 5 : mode == KIT_CF_NOISE ? 6 + (w > 2 ? 2 : w) : w > 4 ? 6 : w;
}
static void preset_cf_wave(int t, int k, int cw)
{
    kit_track_cf_param(t, KIT_CF_OSC(k, KIT_CF_WAVE), cw >= 6 ? cw - 6 : cw == 5 ? 0 : cw);
    kit_track_cf_param(t, KIT_CF_MODE0 + k, cw == 5 ? KIT_CF_MORPH : cw >= 6 ? KIT_CF_NOISE : KIT_CF_BASIC);
}
static int preset_cf_valid(const uint8_t *p)
{
    int k;
    if (!p) return 0;
    for (k = 0; k < 4; ++k)
        if ((p[3 * k] & 15) >= PRESET_CF_NWAVES || ((p[3 * k] >> 4 | (p[3 * k + 1] & 3) << 4)) > 48) return 0;
    return 1;
}
static uint8_t *preset_cf_write(int t, uint8_t *p)
{
    int k;
    uint32_t v;
    for (k = 0; k < 4; ++k) {
        v = (uint32_t)preset_cf_wave_of(t, k) | (uint32_t)(kit_track_cf_param_of(t, KIT_CF_OSC(k, KIT_CF_COARSE)) + 24) << 4 |
            (uint32_t)kit_track_cf_param_of(t, KIT_CF_OSC(k, KIT_CF_SHAPE)) << 10 |
            (uint32_t)kit_track_cf_param_of(t, KIT_CF_OSC(k, KIT_CF_LEVEL)) << 17;
        *p++ = (uint8_t)v; *p++ = (uint8_t)(v >> 8); *p++ = (uint8_t)(v >> 16);
    }
    v = (uint32_t)kit_track_cf_param_of(t, KIT_CF_DETUNE) | (uint32_t)kit_track_cf_param_of(t, KIT_CF_SPREAD) << 7 |
        (uint32_t)kit_track_cf_param_of(t, KIT_CF_SYNC2) << 14 | (uint32_t)kit_track_cf_param_of(t, KIT_CF_RING4) << 15;
    *p++ = (uint8_t)v; *p++ = (uint8_t)(v >> 8);
    return p;
}
static void preset_cf_restore(int t, const uint8_t *p)
{
    int k;
    uint32_t v;
    for (k = 0; k < 4; ++k, p += 3) {
        v = p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16;
        preset_cf_wave(t, k, (int)(v & 15));
        kit_track_cf_param(t, KIT_CF_OSC(k, KIT_CF_COARSE), (int)(v >> 4 & 63) - 24);
        kit_track_cf_param(t, KIT_CF_OSC(k, KIT_CF_SHAPE), (int)(v >> 10 & 127));
        kit_track_cf_param(t, KIT_CF_OSC(k, KIT_CF_LEVEL), (int)(v >> 17 & 127));
    }
    v = p[0] | (uint32_t)p[1] << 8;
    kit_track_cf_param(t, KIT_CF_DETUNE, (int)(v & 127));
    kit_track_cf_param(t, KIT_CF_SPREAD, (int)(v >> 7 & 127));
    kit_track_cf_param(t, KIT_CF_SYNC2, (int)(v >> 14 & 1));
    kit_track_cf_param(t, KIT_CF_RING4, (int)(v >> 15 & 1));
}

static int preset_native_tail(int engine)
{
    return engine == KIT_ENGINE_CF_VA || engine == KIT_ENGINE_BS2 || engine == KIT_ENGINE_OBERVAVE;
}

static int preset_voice_read(const uint8_t **at, const uint8_t *end, preset_patch_view_t *view)
{
    const uint8_t *p = preset_patch_take(at, end, 4);
    view->voice = p;
    return p && (p[0] & 3) <= KIT_VMODE_LEGATO && p[0] <= 6 &&
           p[1] + 256 * p[2] <= 2000 && p[3] >= 1 && p[3] <= 12;
}

static uint8_t *preset_voice_write(int track, uint8_t *p)
{
    unsigned glide = kit_track_glide_ms(track);
    *p++ = kit_track_voice_mode(track) | (kit_track_slide(track) << 2);
    *p++ = (uint8_t)glide;
    *p++ = (uint8_t)(glide >> 8);
    *p++ = kit_track_bend_range_of(track);
    return p;
}

static int preset_patch_open(const preset_record_t *item, preset_patch_view_t *view)
{
    const uint8_t *p = item->data, *end;
    int engine = item->engine, version;
    if (!item->data_len || item->data_len > PRESET_DATA_MAX ||
        engine >= kit_engine_count() || engine == KIT_ENGINE_DRUMS ||
        (item->base >= kit_preset_count(engine) && item->base != kit_init_preset(engine))) return 0;
    version = *p++;
    end = item->data + item->data_len;
    *view = (preset_patch_view_t){0};
    if (version & PRESET_PATCH_VOCODER) {       /* #355: the vocoder's bytes come off the end first */
#if FM1_FEAT_VOCODER
        if (version & PRESET_PATCH_WORDS) {     /* D-376: the words come off the very end */
            if (item->data_len < 1 + PRESET_TRACK_FX_BYTES + PRESET_VOC_BYTES + PRESET_WORD_BYTES) return 0;
            end -= PRESET_WORD_BYTES;
            if (!vp_words_valid(end)) return 0;
            view->words = end;
            version &= ~PRESET_PATCH_WORDS;
        }
        if (item->data_len < 1 + PRESET_TRACK_FX_BYTES + PRESET_VOC_BYTES) return 0;
        end -= PRESET_VOC_BYTES;
        if (!vp_valid(end)) return 0;
        view->voc = end;
        version &= ~PRESET_PATCH_VOCODER;
#else
        return 0;                               /* (a build without the vocoder leaves it out) */
#endif
    }
    if (version != PRESET_PATCH_VERSION && (version != PRESET_PATCH_MODULATION ||
        engine == KIT_ENGINE_FMINI || !sed_mod_supported(engine))) return 0;
    view->fx = preset_patch_take(&p, end, PRESET_TRACK_FX_BYTES);
    if (!preset_patch_range(view->fx, PRESET_TRACK_FX_BYTES, 127)) return 0;
    if (version == PRESET_PATCH_MODULATION) {
        view->lfo = preset_patch_take(&p, end, 4);
        view->mod = preset_patch_take(&p, end, 4);
        if (!preset_lfo_valid(view->lfo) || !view->mod || view->mod[0] >= SED_NMOD ||
            view->mod[1] >= SED_NMOD || view->mod[2] == 255 || view->mod[3] == 255) return 0;
    }
    /* Older VA and BS2 records can leave native controls at factory settings. */
    if (preset_has_filter_and_envelope(engine) || (preset_native_tail(engine) && p != end)) {
        view->filter = preset_patch_take(&p, end, 4);
        if (!preset_patch_range(view->filter, 4, 127)) return 0;
    }
    if (preset_voice_supported(engine) && !preset_voice_read(&p, end, view)) return 0;
    if (engine == KIT_ENGINE_FMINI) {
        view->lfo = preset_patch_take(&p, end, 4);
        if (!preset_lfo_valid(view->lfo)) return 0;
        view->mod = preset_patch_take(&p, end, 4);
        if (!view->mod || view->mod[0] >= SED_NMOD || view->mod[1] >= SED_NMOD ||
            view->mod[2] == 255 || view->mod[3] == 255 || p == end) return 0;
        view->osc_len = 1 + preset_mask_bytes(*p & 15u) + preset_mask_bytes(*p & 12u);
        view->osc = preset_patch_take(&p, end, view->osc_len);
        if (!view->osc || !preset_osc_walk(-1, view->osc, view->osc_len)) return 0;
    }
    /* Earlier VA records may end after FX or filter. */
    if (preset_has_filter_and_envelope(engine) || (preset_native_tail(engine) && p != end)) {
        if (p == end) return 0;
        view->env_len = 1 + preset_mask_bytes(*p);
        view->env = preset_patch_take(&p, end, view->env_len);
        if (!view->env || !preset_env_validate(engine, view->env, view->env_len)) return 0;
    }
    if (engine == KIT_ENGINE_CF_VA && p != end && !preset_voice_read(&p, end, view)) return 0;
    if (engine == KIT_ENGINE_CF_VA && view->voice && p != end) {   /* (records before D-257 end here) */
        view->cf_panel = preset_patch_take(&p, end, PRESET_CF_PANEL);
        if (!preset_cf_valid(view->cf_panel)) return 0;
    }
    if (engine == KIT_ENGINE_BS2 && view->filter) {
        view->bs2_glide = preset_patch_take(&p, end, 1);
        if (!preset_patch_range(view->bs2_glide, 1, 127)) return 0;
        if (p != end) {
            view->bs2_levels = preset_patch_take(&p, end, 4);
            if (!preset_patch_range(view->bs2_levels, 4, 127)) return 0;
            if (p != end) {
                view->bs2_osc = preset_patch_take(&p, end, 8);
                if (!view->bs2_osc) return 0;
                for (int i = 0; i < 8; i += 4) {
                    const uint8_t *o = view->bs2_osc + i;
                    if (o[0] >= KIT_BS2_WAVE_COUNT || o[1] > 3 || o[2] > 24 || o[3] > 200) return 0;
                }
                if (p != end) {   /* D-258: MODE | SLIDE << 1 | BEND RANGE << 2 (records before end here) */
                    view->bs2_voice = preset_patch_take(&p, end, 1);
                    if (!view->bs2_voice || *view->bs2_voice >> 2 < 1 || *view->bs2_voice >> 2 > 12) return 0;
                }
            }
        }
    }
    if (engine == KIT_ENGINE_OBERVAVE && view->filter) {
        view->obv_voice = preset_patch_take(&p, end, 4);
        const uint8_t *v = view->obv_voice;
        if (!preset_patch_range(v, 4, 127) || v[0] > KIT_OBV_MONO || v[2] < 1 || v[2] > 6) return 0;
        if (p != end) {                         /* (records before D-255 end here) */
            view->obv_panel = preset_patch_take(&p, end, PRESET_OBV_PANEL);
            if (!preset_obv_valid(view->obv_panel)) return 0;
        }
    }
    if (kit_native_page(engine, 0) && p != end) {
        view->native = preset_patch_take(&p, end, 8);
        if (!view->native) return 0;
        for (int i = 0; i < 8; ++i)
            if (!kit_native_value_valid(engine, i, (int)view->native[i] - 24)) return 0;
        if (p != end) {                         /* D-263: an edited A.ENV (records before end here) */
            view->env_len = 1 + preset_mask_bytes(*p);
            view->env = preset_patch_take(&p, end, view->env_len);
            if (!view->env || !(*view->env) || !preset_env_validate(engine, view->env, view->env_len)) return 0;
        }
    }
    if (engine == KIT_ENGINE_JUNO && p != end) {
        view->juno_glide = preset_patch_take(&p, end, 2);
        if (!view->juno_glide || view->juno_glide[0] + 256 * view->juno_glide[1] > 2000) return 0;
        if (p != end) {
            view->juno_mode = preset_patch_take(&p, end, 1);
            if (!preset_patch_range(view->juno_mode, 1, KIT_JUNO_POLY_II)) return 0;
        }
        if (p != end) {
            view->juno_panel = preset_patch_take(&p, end, PRESET_JUNO_PANEL);
            if (!preset_juno_valid(view->juno_panel)) return 0;
        }
        if (p != end) {
            view->juno_lfo = preset_patch_take(&p, end, PRESET_JUNO_LFO);
            if (!view->juno_lfo || view->juno_lfo[0] > PRESET_LFO_RATE_MAX || !preset_patch_range(view->juno_lfo + 1, 3, 127)) return 0;
        }
    }
    return p == end;
}

static inline int preset_patch_capture(int t, preset_record_t *item)
{
    uint8_t *p = item->data;
    kit_dirt_t dirt;
    preset_patch_view_t check;
    unsigned n;
    int engine = kit_track_engine(t), base = kit_track_preset(t), i;
    if (engine < 0 || engine == KIT_ENGINE_DRUMS || base < 0 || base > 255) return 0;
    item->engine = engine;
    item->base = base;
    int extra_modulation = engine != KIT_ENGINE_FMINI && sed_mod_supported(engine);
    *p++ = extra_modulation ? PRESET_PATCH_MODULATION : PRESET_PATCH_VERSION;
    for (i = 0; i < 4; ++i) *p++ = kit_track_send_of(t, i);
    kit_track_dirt_of(t, &dirt);
    *p++ = dirt.crush; *p++ = dirt.tone; *p++ = dirt.mix;
    if (extra_modulation) {
        kit_sound_lfo_t lfo;
        if (!kit_track_lfo_of(t, &lfo)) return 0;
        *p++ = lfo.rate; *p++ = lfo.depth; *p++ = lfo.target; *p++ = lfo.wave;
        *p++ = sed_mod[t].target[0]; *p++ = sed_mod[t].target[1];
        *p++ = sed_mod[t].amount[0] + 127; *p++ = sed_mod[t].amount[1] + 127;
    }
    if (preset_has_filter_and_envelope(engine) || preset_native_tail(engine)) {
        kit_sound_filter_t filter;
        if (!kit_track_filter_of(t, &filter)) return 0;
        *p++ = filter.cutoff; *p++ = filter.resonance; *p++ = filter.amount; *p++ = filter.keytrack;
    }
    if (preset_voice_supported(engine)) p = preset_voice_write(t, p);
    if (engine == KIT_ENGINE_FMINI) {
        kit_sound_lfo_t lfo;
        if (!kit_track_lfo_of(t, &lfo)) return 0;
        *p++ = lfo.rate; *p++ = lfo.depth; *p++ = lfo.target; *p++ = lfo.wave;
        *p++ = sed_mod[t].target[0]; *p++ = sed_mod[t].target[1];
        *p++ = sed_mod[t].amount[0] + 127; *p++ = sed_mod[t].amount[1] + 127;
        n = preset_osc_capture(t, sed_osc_edits[t], p);
        if (!n) return 0;
        p += n;
    }
    if (preset_has_filter_and_envelope(engine) || preset_native_tail(engine)) {
        n = preset_env_capture(t, sed_env_edits[t], p);
        if (!n) return 0;
        p += n;
    }
    if (engine == KIT_ENGINE_CF_VA) p = preset_cf_write(t, preset_voice_write(t, p));
    if (engine == KIT_ENGINE_BS2) {
        int glide = kit_track_bs2_glide_of(t);
        if (glide < 0) return 0;
        *p++ = glide;
        if (!kit_track_bs2_levels_of(t, p)) return 0;
        p += 4;
        for (i = 0; i < 2; ++i) {
            kit_bs2_osc_t osc;
            if (!kit_track_bs2_osc_of(t, i, &osc)) return 0;
            *p++ = osc.wave; *p++ = osc.footage;
            *p++ = osc.semitones + 12; *p++ = osc.cents + 100;
        }
        if (kit_track_bs2_mode_of(t) < 0) return 0;
        *p++ = (uint8_t)(kit_track_bs2_mode_of(t) | kit_track_bs2_slide_of(t) << 1 | kit_track_bend_range_of(t) << 2);
    }
    if (engine == KIT_ENGINE_OBERVAVE) {
        kit_obv_voice_t voice;
        if (!kit_track_obv_voice_of(t, &voice)) return 0;
        *p++ = voice.mode; *p++ = voice.glide; *p++ = voice.unison; *p++ = voice.detune;
        p = preset_obv_write(t, p);
    }
    if (kit_native_page(engine, 0)) {
        for (i = 0; i < 8; ++i) {
            kit_native_control_t control;
            if (!kit_track_native_of(t, i, &control)) return 0;
            *p++ = control.value + 24;
        }
        if (sed_env_edits[t]) {                 /* D-263: the A.ENV, when edited */
            n = preset_env_capture(t, sed_env_edits[t], p);
            if (!n) return 0;
            p += n;
        }
    }
    if (engine == KIT_ENGINE_JUNO) {
        unsigned glide = kit_track_glide_ms(t);
        *p++ = (uint8_t)glide; *p++ = (uint8_t)(glide >> 8);
        *p++ = kit_track_juno_mode_of(t);
        p = preset_juno_write(t, p);
        for (i = 0; i < PRESET_JUNO_LFO; ++i) *p++ = (uint8_t)kit_track_juno_param_of(t, preset_juno_lfo[i]);
    }
#if FM1_FEAT_VOCODER
    if (vp_track == t) {                        /* #355: a vocoder sound keeps its vocoder */
        if (p - item->data + PRESET_VOC_BYTES > PRESET_DATA_MAX) return 0;
        vp_write(t, p);
        p += PRESET_VOC_BYTES;
        item->data[0] |= PRESET_PATCH_VOCODER;
        if (vp_has_words()) {                   /* D-376 */
            if (p - item->data + PRESET_WORD_BYTES > PRESET_DATA_MAX) return 0;
            vp_write_words(p);
            p += PRESET_WORD_BYTES;
            item->data[0] |= PRESET_PATCH_WORDS;
        }
    }
#endif
    item->data_len = p - item->data;
    return preset_patch_open(item, &check);
}

static inline int preset_patch_recall(int t, const preset_record_t *item)
{
    preset_patch_view_t view;
    const uint8_t *p;
    if (t < 0 || t >= KIT_NTRACKS || !preset_patch_open(item, &view)) return 0;
    ar_load_preset(t, item->engine, item->base);   /* the base sound's factory ARP or none, as pick_sound (#358) */
    kit_track_sound_local(t, item->engine, item->base);
    sound_mod_reset(t);
    p = view.fx;
    kit_track_sends(t, p[0], p[1], p[2], p[3]);
    kit_track_dirt(t, &(kit_dirt_t){p[4], p[5], p[6]});
    if ((p = view.filter))
        kit_track_filter(t, &(kit_sound_filter_t){p[0], p[1], p[2], p[3]});
    if ((p = view.voice)) {
        kit_track_voice(t, p[0] & 3, p[1] + 256 * p[2], p[0] >> 2);
        kit_track_bend_range(t, p[3]);
    }
    if ((p = view.juno_glide)) kit_track_juno_glide(t, p[0] + 256 * p[1]);
    if (view.juno_mode) kit_track_juno_mode(t, *view.juno_mode);
    if (view.juno_panel) preset_juno_restore(t, view.juno_panel);
    if (view.juno_lfo)
        for (int i = 0; i < PRESET_JUNO_LFO; ++i) kit_track_juno_param(t, preset_juno_lfo[i], view.juno_lfo[i]);
    if (view.bs2_glide) kit_track_bs2_glide(t, *view.bs2_glide);
    if (view.bs2_levels) kit_track_bs2_levels(t, view.bs2_levels);
    if ((p = view.bs2_osc))
        for (int i = 0; i < 2; ++i, p += 4) {
            const kit_bs2_osc_t osc = {p[0], p[1], (int)p[2] - 12, (int)p[3] - 100};
            kit_track_bs2_osc(t, i, &osc);
        }
    if ((p = view.bs2_voice)) {
        kit_track_bs2_voice(t, p[0] & 1, p[0] >> 1 & 1);
        kit_track_bend_range(t, p[0] >> 2);
    }
    if ((p = view.obv_voice)) kit_track_obv_voice(t, &(kit_obv_voice_t){p[0], p[1], p[2], p[3]});
    if ((p = view.obv_panel)) preset_obv_restore(t, p);
    if ((p = view.cf_panel)) preset_cf_restore(t, p);
    if ((p = view.lfo)) kit_track_lfo(t, &(kit_sound_lfo_t){p[0], p[1], p[2], p[3]});
    if ((p = view.mod)) {
        sed_mod[t] = (sed_mod_t){{p[0], p[1]}, {(int)p[2] - 127, (int)p[3] - 127}};
        sound_mod_apply(t, fx_mod[t]);
    }
    if (view.native)
        for (int i = 0; i < 8; ++i) kit_track_native(t, i, (int)view.native[i] - 24);
    if (view.osc) {
        preset_osc_restore(t, view.osc, view.osc_len);
        sed_osc_edits[t] = view.osc[0];
    }
    if (view.env) {
        preset_env_restore(t, view.env, view.env_len);
        sed_env_edits[t] = view.env[0];
    }
#if FM1_FEAT_VOCODER
    if (view.voc) vp_restore(t, view.voc, view.words); else vp_stop(t);   /* #355: a vocoder sound sings again; another lets it go */
#endif
    return 1;
}
