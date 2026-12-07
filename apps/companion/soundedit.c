/* SPDX-License-Identifier: GPL-3.0-only */
/* Sound Edit v3 (D-072): live sound controls in Producer. */
#include "presetenv.c"
#include "presetosc.c"

enum { SED_NATIVE1, SED_NATIVE2, SED_OSC, SED_FILTER, SED_FENV, SED_AENV, SED_VOICE, SED_LFO, SED_MOD, SED_BS2_LEVELS, SED_BS2_OSC1, SED_BS2_OSC2, SED_NPAGES };
enum { SED_VIBRATO, SED_CUTOFF, SED_RESO, SED_RATE, SED_DRIVE, SED_DELAY, SED_REVERB, SED_NMOD };
typedef struct { uint8_t target[2]; int8_t amount[2]; } sed_mod_t;
static const sed_mod_t sed_mod_default = {{SED_VIBRATO, SED_CUTOFF}, {127, 0}};
static sed_mod_t sed_mod[KIT_NTRACKS];
static uint8_t sed_env_edits[KIT_NTRACKS];
static uint8_t sed_osc_edits[KIT_NTRACKS];
static const char *const sed_mod_targets[] = { "VIBRATO", "CUTOFF", "RESO", "LFO RATE", "DRIVE", "DELAY", "REVERB" };
static int sed_page = -1, sed_press_track = -1;
static uint32_t sed_press_at;
static int sed_spectrum_track = -1;
static uint32_t sed_spectrum_at;
static uint8_t sed_spectrum[KIT_SPECTRUM_BANDS];
static kit_sound_motion_t sed_motion;
static int sed_motion_live, sed_motion_page = -1, sed_motion_track = -1;
static uint32_t sed_motion_at;
static const char *const sed_waves[] = { "TRI", "SHARK", "SAW", "SQR", "PLS W", "PLS N", "SIN" };
static const char *const sed_modes[] = { "POLY", "MONO", "LEGATO" };
static const char *const sed_lfo_waves[] = { "SIN", "TRI", "SAW", "SQR" };
static const char *const sed_lfo_targets[] = { "PITCH", "CUTOFF", "VOLUME" };
static const uint16_t sed_glide_times[] = {
    0, 5, 7, 10, 14, 20, 28, 40, 56, 80, 113, 160, 226, 320, 452, 640, 905, 1280, 1810, 2000
};

static int sed_voice_supported(void)
{
    int engine = kit_track_engine(track);
    return engine == KIT_ENGINE_CF_VA ||
           (engine >= 0 && engine <= KIT_ENGINE_FMINI && engine != KIT_ENGINE_DRUMS);
}

static unsigned sed_pages(void)
{
    switch (kit_track_engine(track)) {
    case KIT_ENGINE_FMINI: return ((1u << (SED_MOD + 1)) - 1u) & ~3u;
    case KIT_ENGINE_JUNO: return (1u << SED_FILTER) | (1u << SED_AENV) | (1u << SED_VOICE);
    case KIT_ENGINE_OBERVAVE: return (1u << SED_FILTER) | (1u << SED_FENV) | (1u << SED_AENV) | (1u << SED_VOICE);
    case KIT_ENGINE_CF_VA: return (1u << SED_FILTER) | (1u << SED_FENV) | (1u << SED_AENV) | (1u << SED_VOICE);
    case KIT_ENGINE_BS2: return (1u << SED_FILTER) | (1u << SED_FENV) | (1u << SED_AENV) |
                               (1u << SED_VOICE) | (1u << SED_BS2_LEVELS) |
                               (1u << SED_BS2_OSC1) | (1u << SED_BS2_OSC2);
    default:
        if (kit_native_page(kit_track_engine(track), 0))
            return (1u << SED_NATIVE1) | (1u << SED_NATIVE2) | (1u << SED_VOICE);
        return sed_voice_supported() ? 1u << SED_VOICE : 0;
    }
}

static int sed_step(unsigned pages, int page, int delta)
{
    int available[SED_NPAGES], count = 0, selected = 0;
    for (int i = 0; i < SED_NPAGES; i++) {
        if (pages & (1u << i)) {
            if (i == page) selected = count;
            available[count++] = i;
        }
    }
    if (!count) return -1;
    wrap(&selected, delta % count, count);
    return available[selected];
}

static int sed_glide_step(int ms)
{
    int i, last = (int)(sizeof sed_glide_times / sizeof sed_glide_times[0]) - 1;
    for (i = 0; i < last; i++)
        if (ms * 2 < sed_glide_times[i] + sed_glide_times[i + 1]) break;
    return i;
}

static int sound_edit_open(void) { return sed_page >= 0; }

static void sound_mod_apply(int t, int value)
{
    kit_sound_mod_t mod = {0};
    int vib = value;
    if (mode == MODE_PRODUCER && kit_track_engine(t) == KIT_ENGINE_FMINI) {
        int i, amount[SED_NMOD] = {0};
        for (i = 0; i < 2; i++)
            amount[sed_mod[t].target[i]] += sed_mod[t].amount[i] * value / 127;
        vib = amount[SED_VIBRATO];
        mod = (kit_sound_mod_t){amount[SED_CUTOFF] * 3 / 5, amount[SED_RESO] * 3 / 5,
                                amount[SED_RATE] / 2, amount[SED_DRIVE], amount[SED_DELAY], amount[SED_REVERB]};
    }
    kit_track_mod_shape(t, &mod);
    kit_track_mod(t, vib);
    if (t == track && sed_page == SED_MOD) dirty = 1;
}

static void preset_workflow_forget(int t);

static void sound_mod_reset(int t)
{
    preset_workflow_forget(t);
    sed_env_edits[t] = 0;
    sed_osc_edits[t] = 0;
    sed_mod[t] = sed_mod_default;
    sound_mod_apply(t, fx_mod[t]);
}

#include "presetpatch.c"

static int preset_workflow_available(const preset_record_t *item)
{
    preset_patch_view_t view;
    return preset_patch_open(item, &view);
}

#include "presetworkflow.c"
#include "presetpanel.c"

static void sound_edit_close(void)
{
    sed_press_track = -1;
    if (!sound_edit_open()) return;
    sed_page = -1;
    dirty = 1;
}

static void sed_update_motion(uint32_t now, int visible)
{
    int page = sed_page;
    kit_sound_motion_t next;
    int live, changed;
    if (!visible || (page != SED_FENV && page != SED_AENV && page != SED_LFO)) {
        sed_motion_page = -1;
        sed_motion_live = 0;
        return;
    }
    if (page == sed_motion_page && track == sed_motion_track && now - sed_motion_at < 48u) return;
    sed_motion_page = page;
    sed_motion_track = track;
    sed_motion_at = now;
    live = kit_track_motion_of(track, &next);
    changed = live != sed_motion_live;
    if (live) {
        if (page == SED_FENV) changed |= next.filter_stage != sed_motion.filter_stage || next.filter_level != sed_motion.filter_level;
        else if (page == SED_AENV) changed |= next.amp_stage != sed_motion.amp_stage || next.amp_level != sed_motion.amp_level;
        else changed |= next.lfo_phase != sed_motion.lfo_phase;
        sed_motion = next;
    }
    sed_motion_live = live;
    if (changed) dirty = 1;
}

static void sound_edit_frame(uint32_t now)
{
    int i, input, visible, engine;
    if (!sound_fx_available() && !help) sound_edit_close();   /* GLO's help over it: back to it after (#95) */
    if (sound_edit_open()) {
        unsigned pages = sed_pages();
        if (!(pages & (1u << sed_page))) {
            sed_page = sed_step(pages, -1, 0);
            dirty = 1;
        }
    }
    visible = !asleep && !sb_open;
    engine = kit_track_engine(track);
    sed_update_motion(now, visible && (engine == KIT_ENGINE_FMINI ||
                      (engine == KIT_ENGINE_JUNO && sed_page == SED_AENV)));
    input = visible && sed_page == SED_FILTER &&
            (engine == KIT_ENGINE_FMINI || engine == KIT_ENGINE_JUNO || engine == KIT_ENGINE_CF_VA) ? track : -1;
    if (input != sed_spectrum_track) {
        sed_spectrum_track = input;
        kit_track_spectrum(input);
        for (i = 0; i < KIT_SPECTRUM_BANDS; i++) sed_spectrum[i] = 0;
        sed_spectrum_at = now;
    }
    if (input >= 0 && now - sed_spectrum_at >= 80u) {
        uint8_t next[KIT_SPECTRUM_BANDS];
        sed_spectrum_at = now;
        if (kit_track_spectrum_read(next)) {
            for (i = 0; i < KIT_SPECTRUM_BANDS; i++) {
                if (next[i] != sed_spectrum[i]) dirty = 1;
                sed_spectrum[i] = next[i];
            }
        }
    }
}

static void sound_edit_press(void)
{
    sed_press_track = sound_fx_available() ? track : -1;
    sed_press_at = kit_ms();
}

static void sound_edit_release(void)
{
    if (sed_press_track != track || !sound_fx_available()) return;
    sed_press_track = -1;
    sound_fx_close();
    sb_open = 0;
    unsigned pages = sed_pages();
    if (kit_ms() - sed_press_at >= HOLD_MS || !sound_edit_open())
        sed_page = sed_step(pages, -1, 0);
    else
        sed_page = sed_step(pages, sed_page, 1);
    if (sed_page < 0) toast("No Sound Edit. Use FX.");
    dirty = 1;
}

static void sed_adjust_native(int knob, int delta)
{
    kit_native_control_t c;
    int control = sed_page * 4 + knob;
    if (!kit_track_native_of(track, control, &c)) return;
    if (c.format == KIT_NATIVE_ENUM) wrap(&c.value, delta, c.max + 1);
    else clampi(&c.value, delta * (c.max - c.min >= 100 ? 4 : 1), c.min, c.max);
    kit_track_native(track, control, c.value);
}

static void sed_adjust_bs2_osc(int knob, int delta)
{
    kit_bs2_osc_t osc;
    int oscillator = sed_page - SED_BS2_OSC1;
    if (!kit_track_bs2_osc_of(track, oscillator, &osc)) return;
    int value;
    switch (knob) {
    case 0:
        value = osc.wave; wrap(&value, delta, KIT_BS2_WAVE_COUNT); osc.wave = value;
        break;
    case 1:
        value = osc.footage; clampi(&value, delta, 0, 3); osc.footage = value;
        break;
    case 2:
        value = osc.semitones; clampi(&value, delta, -12, 12); osc.semitones = value;
        break;
    default:
        value = osc.cents; clampi(&value, delta * 5, -100, 100); osc.cents = value;
        break;
    }
    kit_track_bs2_osc(track, oscillator, &osc);
}

static void sed_adjust_bs2_levels(int knob, int delta)
{
    uint8_t levels[4];
    if (!kit_track_bs2_levels_of(track, levels)) return;
    int value = levels[knob];
    clampi(&value, delta * 4, 0, 127);
    levels[knob] = value;
    kit_track_bs2_levels(track, levels);
}

static void sed_adjust_filter(int knob, int delta)
{
    kit_sound_filter_t filter;
    int value;
    if (!kit_track_filter_of(track, &filter)) return;
    uint8_t *controls[] = { &filter.cutoff, &filter.resonance, &filter.amount, &filter.keytrack };
    value = *controls[knob];
    clampi(&value, delta * (knob == 3 && kit_track_engine(track) == KIT_ENGINE_BS2 ? 18 : 4), 0, 127);
    *controls[knob] = (uint8_t)value;
    kit_track_filter(track, &filter);
}

static void sed_adjust_osc(int knob, int delta)
{
    kit_sound_osc_t osc;
    int value;
    if (!kit_track_osc_of(track, &osc)) return;
    if (knob < 2) {
        value = knob ? osc.wave2 : osc.wave1;
        wrap(&value, delta, KIT_OSC_NWAVES);
    } else if (knob == 2) {
        value = osc.detune + delta * 5;
    } else {
        value = osc.mix + delta * 4;
    }
    if (kit_track_osc(track, knob, value)) sed_osc_edits[track] |= 1u << knob;
}

static void sed_adjust_env(int knob, int delta)
{
    uint8_t env[4];
    int kind = sed_page == SED_FENV ? KIT_ENV_FILTER : KIT_ENV_AMP;
    if (kit_track_envelope_of(track, kind, env) &&
        kit_track_envelope(track, kind, knob, env[knob] + delta * 4))
        sed_env_edits[track] |= preset_env_bit(kit_track_engine(track), kind, knob);
}

static void sed_adjust_voice(int knob, int delta)
{
    int voice_mode, glide, slide;
    int bs2_glide = kit_track_bs2_glide_of(track);
    if (bs2_glide >= 0) {
        if (knob == 1) kit_track_bs2_glide(track, bs2_glide + delta * 4);
        return;
    }
    if (kit_track_engine(track) == KIT_ENGINE_OBERVAVE) {
        kit_obv_voice_t voice;
        int value;
        if (!kit_track_obv_voice_of(track, &voice)) return;
        uint8_t *controls[] = {&voice.mode, &voice.glide, &voice.unison, &voice.detune};
        value = *controls[knob];
        if (knob == 0) {
            wrap(&value, delta, KIT_OBV_MONO + 1);
            if (value != voice.mode) kit_track_notes_off(track);
        } else if (knob == 2) {
            if (voice.mode != KIT_OBV_UNISON) return;
            clampi(&value, delta, 1, 6);
            if (value != voice.unison) kit_track_notes_off(track);
        } else {
            if (knob == 3 && voice.mode != KIT_OBV_UNISON && voice.mode != KIT_OBV_DUAL) return;
            clampi(&value, delta * 4, 0, 127);
        }
        *controls[knob] = value;
        kit_track_obv_voice(track, &voice);
        return;
    }
    if (kit_track_engine(track) == KIT_ENGINE_JUNO) {
        if (knob == 0) {
            int mode = kit_track_juno_mode_of(track);
            wrap(&mode, delta, KIT_JUNO_NMODES);
            kit_track_juno_mode(track, mode);
        } else if (knob == 1) {
            int step = sed_glide_step(kit_track_glide_ms(track));
            clampi(&step, delta, 0, (int)(sizeof sed_glide_times / sizeof sed_glide_times[0]) - 1);
            kit_track_juno_glide(track, sed_glide_times[step]);
        }
        return;
    }
    if (!sed_voice_supported()) return;
    voice_mode = kit_track_voice_mode(track);
    glide = kit_track_glide_ms(track);
    slide = kit_track_slide(track);
    if (knob == 0) {
        int before = voice_mode;
        wrap(&voice_mode, delta, KIT_VMODE_LEGATO + 1);
        if (voice_mode != before) kit_track_notes_off(track);
    } else if (knob == 1) {
        int step = sed_glide_step(glide);
        clampi(&step, delta, 0, (int)(sizeof sed_glide_times / sizeof sed_glide_times[0]) - 1);
        glide = sed_glide_times[step];
    } else if (knob == 2) {
        wrap(&slide, delta, 2);
    } else {
        kit_track_bend_range(track, kit_track_bend_range_of(track) + delta);
        return;
    }
    kit_track_voice(track, voice_mode, glide, slide);
}

static void sed_adjust_lfo(int knob, int delta)
{
    kit_sound_lfo_t lfo;
    int value;
    if (!kit_track_lfo_of(track, &lfo)) return;
    if (knob == 2) {
        value = lfo.target;
        wrap(&value, delta, KIT_LFO_NTARGETS);
        lfo.target = (uint8_t)value;
    } else if (knob == 3) {
        value = lfo.wave;
        wrap(&value, delta, KIT_LFO_NWAVES);
        lfo.wave = (uint8_t)value;
    } else {
        uint8_t *control = knob == 0 ? &lfo.rate : &lfo.depth;
        value = *control;
        clampi(&value, delta * 4, 0, 127);
        *control = (uint8_t)value;
    }
    kit_track_lfo(track, &lfo);
}

static void sed_adjust_mod(int knob, int delta)
{
    int i = knob / 2, value;
    if (kit_track_engine(track) != KIT_ENGINE_FMINI) return;
    if (knob & 1) {
        value = sed_mod[track].amount[i];
        clampi(&value, delta * 4, -127, 127);
        sed_mod[track].amount[i] = (int8_t)value;
    } else {
        value = sed_mod[track].target[i];
        wrap(&value, delta, SED_NMOD);
        sed_mod[track].target[i] = (uint8_t)value;
    }
    sound_mod_apply(track, fx_mod[track]);
}

static int sound_edit_event(const kit_event_t *e)
{
    int knob;
    if (e->type == KIT_EV_BTN_DOWN && (e->id == KIT_BTN_ENV || e->id == KIT_BTN_LFO) && sound_fx_available()) {
        int target = SED_LFO;
        if (e->id == KIT_BTN_ENV)
            target = kit_track_engine(track) == KIT_ENGINE_JUNO || sed_page == SED_FENV ? SED_AENV : SED_FENV;
        if (!(sed_pages() & (1u << target))) return 0;
        sound_fx_close();
        sb_open = 0;
        sed_page = target;
        dirty = 1;
        return 1;
    }
    if (!sound_edit_open() || e->type != KIT_EV_ENC) return 0;
    if (help) return 0;                         /* kept under GLO's help (#95) */
    if (!sound_fx_available() || e->id == KIT_ENC_ALGORITHM) {
        sound_edit_close();
        return 0;
    }
    if (e->id == KIT_ENC_SELECT) sed_page = sed_step(sed_pages(), sed_page, e->delta);
    else if (e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) {
        knob = e->id - KIT_ENC_KNOB1;
        if (sed_page == SED_NATIVE1 || sed_page == SED_NATIVE2) sed_adjust_native(knob, e->delta);
        else if (sed_page == SED_FILTER) sed_adjust_filter(knob, e->delta);
        else if (sed_page == SED_OSC) sed_adjust_osc(knob, e->delta);
        else if (sed_page == SED_BS2_OSC1 || sed_page == SED_BS2_OSC2) sed_adjust_bs2_osc(knob, e->delta);
        else if (sed_page == SED_BS2_LEVELS) sed_adjust_bs2_levels(knob, e->delta);
        else if (sed_page == SED_VOICE) sed_adjust_voice(knob, e->delta);
        else if (sed_page == SED_LFO) sed_adjust_lfo(knob, e->delta);
        else if (sed_page == SED_MOD) sed_adjust_mod(knob, e->delta);
        else sed_adjust_env(knob, e->delta);
    } else return 0;
    dirty = 1;
    return 1;
}

static int sed_wave(int phase, int wave)
{
    int tri = phase < 50 ? 2 * phase : 2 * (100 - phase);
    switch (wave) {
    case KIT_OSC_TRI: return 2 * tri - 100;
    case KIT_OSC_SHARK: return phase < 75 ? 8 * phase / 3 - 100 : 700 - 8 * phase;
    case KIT_OSC_SAW: return 2 * phase - 100;
    case KIT_OSC_SQR: return phase < 50 ? 100 : -100;
    case KIT_OSC_WIDE: return phase < 70 ? 100 : -100;
    case KIT_OSC_NARROW: return phase < 20 ? 100 : -100;
    default: return (phase < 50 ? 1 : -1) * 4 * (phase % 50) * (50 - phase % 50) / 25;
    }
}

static void sed_draw_osc(const kit_sound_osc_t *osc)
{
    int x, voice;
    for (voice = 0; voice < 2; voice++) {
        int wave = voice ? osc->wave2 : osc->wave1;
        int level = voice ? osc->mix : 127 - osc->mix;
        int last = 94;
        kit_color_t color = voice ? KIT_RGB(199, 155, 255) : FX_CYAN;
        for (x = 0; x <= 220; x++) {
            int y = 94 - sed_wave(x * 200 / 220 % 100, wave) * (10 + level / 4) / 100;
            if (x) kit_line(9 + x, last, 10 + x, y, color);
            last = y;
        }
    }
}

/* The live sound is behind the nominal cutoff and resonance curve. */
static void sed_draw_filter(const kit_sound_filter_t *filter, kit_color_t color)
{
    int x, last = 80, cutoff = kit_track_spectrum_position(track, filter->cutoff) * 220 / 100;
    for (x = 0; x < KIT_SPECTRUM_BANDS; x++) {
        int left = 10 + x * 220 / KIT_SPECTRUM_BANDS;
        int right = 10 + (x + 1) * 220 / KIT_SPECTRUM_BANDS;
        int height = sed_spectrum[x] * 101 / 100;
        if (height) kit_rect(left, 150 - height, right - left - 1, height, KIT_RGB(52, 65, 88));
    }
    for (x = 0; x <= 220; x++) {
        int distance = x - cutoff;
        int y = 80 + (distance > 0 ? distance * 2 : 0);
        int peak = distance < 0 ? -distance : distance;
        if (peak < 16) y -= filter->resonance * (16 - peak) / 64;
        if (y > 150) y = 150;
        if (x) kit_line(9 + x, last, 10 + x, y, color);
        last = y;
    }
}

static void sed_draw_env(const uint8_t env[4], const int times[4], kit_color_t color)
{
    static const char *const stage[] = { "A", "D", "S", "R" };
    static const uint8_t fall[] = { 127, 99, 77, 59, 46, 35, 27, 20, 15, 11, 8, 5, 3, 2, 1, 0 };
    const int bottom = 148, top = 59;
    int i, j, start = 11, width[4], total = 0, x = start, y = bottom, marker_x = -1;
    int levels[] = { 0, 127, env[KIT_ENV_SUSTAIN], env[KIT_ENV_SUSTAIN], 0 };
    int stage_now = sed_page == SED_FENV ? sed_motion.filter_stage : sed_motion.amp_stage;
    int level_now = sed_page == SED_FENV ? sed_motion.filter_level : sed_motion.amp_level;
    int segment = stage_now == 3 ? 3 : stage_now == 2 ? (level_now <= levels[2] + 2 ? 2 : 1) : 0;
    for (i = 0; i < 4; i++) {
        int ms = i == KIT_ENV_SUSTAIN ? 600 : times[i];
        width[i] = 20 + ms * 90 / (ms + 500);
        total += width[i];
    }
    for (i = 0; i < 4; i++) {
        int span = width[i] * 218 / total, from = x;
        int nearest = 128;
        kit_text(from + span - 1, 39, stage[i], KIT_FONT_TINY, KIT_ALIGN_RIGHT, FX_DIM);
        for (j = 0; j <= 15; j++) {
            int level = levels[i + 1] + (levels[i] - levels[i + 1]) * fall[j] / 127;
            int px = from + j * span / 15, py = bottom - level * (bottom - top) / 127;
            if (j) kit_line(x, y, px, py, color);
            if (sed_motion_live && stage_now && level_now > 0 && i == segment) {
                int diff = level_now - level;
                if (diff < 0) diff = -diff;
                if (diff < nearest) {
                    nearest = diff;
                    marker_x = i == 2 ? from + span / 2 : px;
                }
            }
            x = px; y = py;
        }
    }
    if (marker_x >= 0) kit_circle(marker_x, bottom - level_now * (bottom - top) / 127, 3, FX_INK);
}

static void sed_draw_voice(const char *mode, int n, int glide, int slide, int native_glide, kit_color_t color)
{
    static const uint8_t fall[] = { 100, 73, 51, 35, 23, 14, 7, 3, 0 };
    int i;
    int span = glide ? 10 + glide * 150 / (glide + 250) : 0;
    kit_text(10, 40, mode, KIT_FONT_SMALL, KIT_ALIGN_LEFT, color);
    kit_text(10, 57, !glide ? "No glide" : native_glide ? "Native glide" : slide == KIT_SLIDE_LEGATO ? "While held" : "Always",
             KIT_FONT_TINY, KIT_ALIGN_LEFT, FX_DIM);
    for (i = 0; i < n; i++) {
        int from = 138 - i * 19, rise = n == 1 ? 40 : i == 1 ? 7 : 15;
        int j, x = 65, y = from;
        kit_line(10, from, x, from, color);
        for (j = 1; j <= 8; j++) {
            int px = 65 + span * j / 8, py = from - rise * (100 - fall[j]) / 100;
            kit_line(x, y, px, py, color);
            x = px; y = py;
        }
        kit_line(x, y, 230, y, color);
    }
}

static void sed_time_text(char *value, int ms)
{
    if (ms < 1000) cat(cat_int(value, ms), " ms");
    else {
        int hundredths = (ms + 5) / 10 % 100;
        char *out = cat(cat_int(value, (ms + 5) / 1000), ".");
        if (hundredths < 10) out = cat(out, "0");
        cat(cat_int(out, hundredths), " s");
    }
}

static void sed_draw_lfo(const kit_sound_lfo_t *lfo, kit_color_t color)
{
    static const uint8_t wave[] = { KIT_OSC_SINE, KIT_OSC_TRI, KIT_OSC_SAW, KIT_OSC_SQR };
    int x, last = 98, span = 4 + lfo->depth * 44 / 127;
    kit_text(10, 39, sed_lfo_targets[lfo->target], KIT_FONT_TINY, KIT_ALIGN_LEFT, FX_DIM);
    kit_line(10, 98, 230, 98, FX_GRID);
    for (x = 0; x <= 220; x++) {
        int y = 98 - sed_wave(x * 300 / 220 % 100, wave[lfo->wave]) * span / 100;
        if (x) kit_line(9 + x, last, 10 + x, y, color);
        last = y;
    }
    if (sed_motion_live) {
        int phase = sed_motion.lfo_phase;
        int y = 98 - sed_wave(phase * 100 / 256, wave[lfo->wave]) * span / 100;
        kit_circle(10 + phase * 220 / (256 * 3), y, 3, FX_INK);
    }
}

static void sed_draw_mod(const sed_mod_t *mod, kit_color_t color)
{
    int i, level = fx_mod[track];
    kit_text(10, 39, "MOD WHEEL", KIT_FONT_TINY, KIT_ALIGN_LEFT, FX_DIM);
    kit_rect(10, 53, 220, 6, FX_GRID);
    if (level) kit_rect(10, 53, level * 220 / 127, 6, color);
    for (i = 0; i < 2; i++) {
        int y = 70 + i * 40, span = mod->amount[i] * 62 / 127;
        char value[12];
        kit_text(10, y, sed_mod_targets[mod->target[i]], KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FX_INK);
        kit_rect(91, y + 16, 124, 5, FX_GRID);
        if (span) kit_rect(span < 0 ? 153 + span : 153, y + 16, span < 0 ? -span : span, 5, color);
        kit_rect(152, y + 14, 2, 9, FX_INK);
        cat(cat_int(value, mod->amount[i] * level * 100 / (127 * 127)), "%");
        kit_text(230, y, value, KIT_FONT_TINY, KIT_ALIGN_RIGHT, FX_DIM);
    }
}

static void sound_edit_draw(void)
{
    static const char *const names[] = { "", "", "OSC", "FILTER", "F.ENV", "A.ENV", "VOICE", "LFO", "MOD", "OSC MIX", "OSC 1", "OSC 2" };
    static const char *const bs2_tune_labels[] = { "WAVE", "RANGE", "TUNE", "FINE" };
    static const char *const bs2_waves[] = { "SAW", "SQR", "SIN", "TRI", "PULSE" };
    static const char *const bs2_ranges[] = { "16'", "8'", "4'", "2'" };
    static const uint8_t bs2_plot_waves[] = { KIT_OSC_SAW, KIT_OSC_SQR, KIT_OSC_SINE, KIT_OSC_TRI, KIT_OSC_WIDE };
    static const char *const bs2_labels[] = { "OSC 1", "OSC 2", "SUB", "NOISE" };
    static const char *const osc_labels[] = { "WAVE 1", "WAVE 2", "DETUNE", "MIX" };
    static const char *const filter_labels[] = { "CUTOFF", "RESO", "ENV AMT", "KEY TRK" };
    static const char *const env_labels[] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
    static const char *const juno_modes[] = { "MONO", "POLY I", "POLY II" };
    static const char *const obv_modes[] = { "POLY", "DUAL", "UNISON", "MONO" };
    static const char *const obv_labels[] = { "MODE", "GLIDE", "UNISON", "DETUNE" };
    static const char *const voice_labels[] = { "MODE", "GLIDE", "SLIDE", "BEND RANGE" };
    static const char *const lfo_labels[] = { "RATE", "DEPTH", "TARGET", "WAVE" };
    static const char *const mod_labels[] = { "MOD > 1", "AMOUNT 1", "MOD > 2", "AMOUNT 2" };
    static const kit_color_t knob_colors[] = { KIT_RGB(255, 107, 107), KIT_RGB(255, 209, 102), FX_CYAN, KIT_RGB(199, 155, 255) };
    static const kit_color_t page_colors[] = { FX_CYAN, KIT_RGB(255, 179, 71), KIT_RGB(111, 183, 255), KIT_RGB(255, 179, 71), KIT_RGB(255, 209, 102), KIT_RGB(126, 224, 138), KIT_RGB(199, 155, 255), FX_CYAN, KIT_RGB(255, 158, 203), FX_CYAN, FX_CYAN, KIT_RGB(199, 155, 255) };
    kit_sound_osc_t osc;
    kit_sound_filter_t filter;
    kit_sound_lfo_t lfo;
    uint8_t env[4];
    int i, values[4] = {0}, times[4] = {0}, supported;
    int engine = kit_track_engine(track), bs2_voice = sed_page == SED_VOICE && engine == KIT_ENGINE_BS2;
    int envelope = sed_page == SED_FENV || sed_page == SED_AENV;
    int voice = sed_page == SED_VOICE, voice_mode = 0, glide = 0, slide = 0, bend = 2;
    kit_obv_voice_t obv = {0};
    int obv_voice = voice && engine == KIT_ENGINE_OBERVAVE;
    int juno_voice = voice && engine == KIT_ENGINE_JUNO;
    char title[32], value[16];
    static const char *const *const page_labels[] = { 0, 0, osc_labels, filter_labels, env_labels, env_labels, voice_labels, lfo_labels, mod_labels, bs2_labels, bs2_tune_labels, bs2_tune_labels };
    const char *const *labels = obv_voice ? obv_labels : page_labels[sed_page];
    int native = sed_page == SED_NATIVE1 || sed_page == SED_NATIVE2;
    const char *page = native ? kit_native_page(engine, sed_page) :
                       sed_page == SED_AENV && engine == KIT_ENGINE_JUNO ? "ENV" : names[sed_page];
    kit_color_t color = page_colors[sed_page];
    char user_name[PRESET_NAME_MAX + 1];
    const char *preset = preset_track_name(track, user_name);
    kit_clear(FX_BG);
    if (preset == user_name)
        sb_fit(title, preset, 220 - kit_text_width(page, KIT_FONT_XSMALL), KIT_FONT_SMALL);
    else
        sb_fit_factory(title, preset, 220 - kit_text_width(page, KIT_FONT_XSMALL), KIT_FONT_SMALL);
    kit_text(6, 4, title, KIT_FONT_SMALL, KIT_ALIGN_LEFT, FX_INK);
    kit_text(234, 7, page, KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, color);
    unsigned pages = sed_pages();
    int count = 0, index = 0;
    for (i = 0; i < SED_NPAGES; i++)
        if (pages & (1u << i)) count++;
    for (i = 0; i < SED_NPAGES; i++) {
        if (!(pages & (1u << i))) continue;
        int start = 6 + (228 * index) / count;
        int end = 6 + (228 * ++index) / count;
        kit_rect(start, 25, end - start - 4, 3, i == sed_page ? color : FX_GRID);
    }
    kit_rect_outline(4, 34, 232, 120, 1, FX_GRID);
    if (native) {
        for (i = 0; i < 4; ++i) {
            kit_native_control_t c;
            if (!kit_track_native_of(track, sed_page * 4 + i, &c)) continue;
            int dial = fx_percent(c.value - c.min, c.max - c.min);
            if (c.format == KIT_NATIVE_ENUM) sb_fit(value, c.names[c.value], 56, KIT_FONT_TINY);
            else if (c.format == KIT_NATIVE_PERCENT) cat(cat_int(value, dial), "%");
            else if (c.format == KIT_NATIVE_CUTOFF) cat(cat_int(value, kit_native_cutoff_hz(c.value)), " Hz");
            else {
                char *out = cat_int(value, c.value);
                if (c.unit) cat(cat(out, " "), c.unit);
            }
            int height = dial * 95 / 100;
            kit_rect(13 + i * 60, 49, 34, 96, FX_GRID);
            if (height) kit_rect(13 + i * 60, 145 - height, 34, height, knob_colors[i]);
            fx_dial(30 + i * 60, c.label, value, dial, knob_colors[i]);
        }
        return;
    }
    if (sed_page == SED_BS2_OSC1 || sed_page == SED_BS2_OSC2) {
        kit_bs2_osc_t native_osc;
        if (!kit_track_bs2_osc_of(track, sed_page - SED_BS2_OSC1, &native_osc)) return;
        int previous = 98;
        for (i = 0; i <= 220; ++i) {
            int y = 98 - sed_wave(i * 200 / 220 % 100, bs2_plot_waves[native_osc.wave]) * 42 / 100;
            if (i) kit_line(9 + i, previous, 10 + i, y, color);
            previous = y;
        }
        fx_dial(30, labels[0], bs2_waves[native_osc.wave], fx_percent(native_osc.wave, KIT_BS2_WAVE_COUNT - 1), knob_colors[0]);
        fx_dial(90, labels[1], bs2_ranges[native_osc.footage], fx_percent(native_osc.footage, 3), knob_colors[1]);
        cat(cat_int(value, native_osc.semitones), " st");
        fx_dial(150, labels[2], value, fx_percent(native_osc.semitones + 12, 24), knob_colors[2]);
        cat(cat_int(value, native_osc.cents), " ct");
        fx_dial(210, labels[3], value, fx_percent(native_osc.cents + 100, 200), knob_colors[3]);
        return;
    }
    if (sed_page == SED_BS2_LEVELS) {
        uint8_t levels[4];
        if (!kit_track_bs2_levels_of(track, levels)) return;
        for (i = 0; i < 4; ++i) {
            int dial = fx_percent(levels[i], 127);
            int height = dial * 95 / 100;
            kit_rect(13 + i * 60, 49, 34, 96, FX_GRID);
            if (height) kit_rect(13 + i * 60, 145 - height, 34, height, knob_colors[i]);
            cat(cat_int(value, dial), "%");
            fx_dial(30 + i * 60, labels[i], value, dial, knob_colors[i]);
        }
        return;
    }
    if (sed_page == SED_MOD) {
        const sed_mod_t *mod = &sed_mod[track];
        supported = kit_track_engine(track) == KIT_ENGINE_FMINI;
        if (supported) {
            for (i = 0; i < 2; i++) {
                values[i * 2] = fx_percent(mod->target[i], SED_NMOD - 1);
                values[i * 2 + 1] = fx_percent(mod->amount[i] + 127, 254);
            }
            sed_draw_mod(mod, color);
        }
    } else if (sed_page == SED_LFO) {
        supported = kit_track_lfo_of(track, &lfo);
        if (supported) {
            values[0] = fx_percent(lfo.rate, 127);
            values[1] = fx_percent(lfo.depth, 127);
            values[2] = fx_percent(lfo.target, KIT_LFO_NTARGETS - 1);
            values[3] = fx_percent(lfo.wave, KIT_LFO_NWAVES - 1);
            sed_draw_lfo(&lfo, color);
        }
    } else if (bs2_voice) {
        int dial = kit_track_bs2_glide_of(track);
        supported = dial >= 0;
        glide = kit_bs2_glide_ms(dial);
        values[1] = fx_percent(dial, 127);
        sed_draw_voice(sed_modes[KIT_VMODE_MONO], 1, glide, 0, 1, color);
    } else if (juno_voice) {
        voice_mode = kit_track_juno_mode_of(track);
        supported = voice_mode >= 0;
        if (!supported) return;
        glide = kit_track_glide_ms(track);
        values[0] = fx_percent(voice_mode, KIT_JUNO_POLY_II);
        values[1] = fx_percent(sed_glide_step(glide), (int)(sizeof sed_glide_times / sizeof sed_glide_times[0]) - 1);
        sed_draw_voice(juno_modes[voice_mode], voice_mode == KIT_JUNO_MONO ? 1 : 3, glide, 0, 1, color);
    } else if (obv_voice) {
        supported = kit_track_obv_voice_of(track, &obv);
        glide = kit_obv_glide_ms(obv.glide);
        values[0] = fx_percent(obv.mode, KIT_OBV_MONO);
        values[1] = fx_percent(obv.glide, 127);
        values[2] = fx_percent(obv.unison - 1, 5);
        values[3] = fx_percent(obv.detune, 127);
        sed_draw_voice(obv_modes[obv.mode], obv.mode == KIT_OBV_MONO ? 1 : 3, glide, 0, 1, color);
    } else if (voice) {
        supported = sed_voice_supported();
        if (supported) {
            voice_mode = kit_track_voice_mode(track);
            glide = kit_track_glide_ms(track);
            slide = kit_track_slide(track);
            bend = kit_track_bend_range_of(track);
            values[0] = fx_percent(voice_mode, KIT_VMODE_LEGATO);
            values[1] = fx_percent(sed_glide_step(glide), (int)(sizeof sed_glide_times / sizeof sed_glide_times[0]) - 1);
            values[2] = slide == KIT_SLIDE_LEGATO ? 100 : 0;
            values[3] = fx_percent(bend - 1, 11);
            sed_draw_voice(sed_modes[voice_mode], voice_mode == KIT_VMODE_POLY ? 3 : 1, glide, slide, 0, color);
        }
    } else if (envelope) {
        supported = kit_track_envelope_of(track, sed_page == SED_FENV ? KIT_ENV_FILTER : KIT_ENV_AMP, env);
        if (supported) {
            for (i = 0; i < 4; i++) {
                values[i] = fx_percent(env[i], 127);
                if (i != KIT_ENV_SUSTAIN) times[i] = kit_track_envelope_stage_ms(track, i, env[i]);
            }
            sed_draw_env(env, times, color);
            if (kit_track_engine(track) == KIT_ENGINE_JUNO)
                kit_text(120, 50, "SHARED ADSR", KIT_FONT_TINY, KIT_ALIGN_CENTER, FX_DIM);
        }
    } else if (sed_page == SED_FILTER) {
        supported = kit_track_filter_of(track, &filter);
        if (supported) {
            values[0] = fx_percent(filter.cutoff, 127);
            values[1] = fx_percent(filter.resonance, 127);
            values[2] = fx_percent(filter.amount, 127);
            values[3] = fx_percent(filter.keytrack, 127);
            if (engine == KIT_ENGINE_BS2 || engine == KIT_ENGINE_OBERVAVE) {
                int position = 10 + filter.cutoff * 220 / 127;
                kit_text(120, 55, "FILTER CUTOFF", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, FX_DIM);
                kit_line(10, 106, 230, 106, FX_GRID);
                kit_line(10, 106, position, 106, color);
                kit_circle(position, 106, 4, FX_INK);
            } else sed_draw_filter(&filter, color);
        }
    } else {
        supported = kit_track_osc_of(track, &osc);
        if (supported) {
            values[0] = fx_percent(osc.wave1, KIT_OSC_NWAVES - 1);
            values[1] = fx_percent(osc.wave2, KIT_OSC_NWAVES - 1);
            values[2] = fx_percent(osc.detune + 700, 1400);
            values[3] = fx_percent(osc.mix, 127);
            sed_draw_osc(&osc);
        }
    }
    for (i = 0; i < 4; i++) {
        if (bs2_voice && i != 1) continue;
        if (juno_voice && i > 1) continue;
        if (obv_voice && ((i == 2 && obv.mode != KIT_OBV_UNISON) ||
                          (i == 3 && obv.mode != KIT_OBV_UNISON && obv.mode != KIT_OBV_DUAL))) continue;
        if (!supported) cat(value, "--");
        else if (sed_page == SED_OSC && i < 2) cat(value, sed_waves[i ? osc.wave2 : osc.wave1]);
        else if (sed_page == SED_OSC && i == 2) cat(cat_int(value, osc.detune), " ct");
        else if (envelope && i != KIT_ENV_SUSTAIN) sed_time_text(value, times[i]);
        else if (sed_page == SED_FILTER && i == 2 && (engine == KIT_ENGINE_CF_VA || engine == KIT_ENGINE_BS2 || engine == KIT_ENGINE_OBERVAVE)) {
            int amount = (int)filter.amount - 64;
            int percent = amount * 100 / (amount < 0 ? 64 : 63);
            char *out = percent > 0 ? cat(value, "+") : value;
            cat(cat_int(out, percent), "%");
        }
        else if (sed_page == SED_LFO && i == 0) {
            int hz = kit_track_lfo_centihz(track, lfo.rate);
            char *out = cat(cat_int(value, hz / 100), ".");
            if (hz % 100 < 10) out = cat(out, "0");
            cat(cat_int(out, hz % 100), " Hz");
        } else if (sed_page == SED_LFO && i == 2) cat(value, sed_lfo_targets[lfo.target]);
        else if (sed_page == SED_LFO && i == 3) cat(value, sed_lfo_waves[lfo.wave]);
        else if (sed_page == SED_MOD) {
            const sed_mod_t *mod = &sed_mod[track];
            if (!(i & 1)) cat(value, sed_mod_targets[mod->target[i / 2]]);
            else {
                int amount = mod->amount[i / 2] * 100 / 127;
                char *out = amount > 0 ? cat(value, "+") : value;
                cat(cat_int(out, amount), "%");
            }
        }
        else if (obv_voice) {
            if (i == 0) cat(value, obv_modes[obv.mode]);
            else if (i == 1 && glide) sed_time_text(value, glide);
            else if (i == 1) cat(value, "OFF");
            else if (i == 2) cat_int(value, obv.unison);
            else cat(cat_int(value, values[i]), "%");
        }
        else if (voice) {
            if (i == 0) cat(value, juno_voice ? juno_modes[voice_mode] : sed_modes[voice_mode]);
            else if (i == 1 && glide) sed_time_text(value, glide);
            else if (i == 1) cat(value, "OFF");
            else if (i == 2) cat(value, slide == KIT_SLIDE_LEGATO ? "LEGATO" : "ALWAYS");
            else cat(cat_int(value, bend), " st");
        }
        else cat(cat_int(value, values[i]), "%");
        fx_dial(30 + i * 60, labels[i], value, values[i], supported ? knob_colors[i] : FX_DIM);
    }
}
