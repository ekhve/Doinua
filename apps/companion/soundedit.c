/* SPDX-License-Identifier: GPL-3.0-only */
/* Sound Edit v3 (D-072): live sound controls in Producer. */
#include "presetenv.c"
#include "presetosc.c"

/* the pages in the order they come (D-255: OberVave's OSC 1, OSC 2, SYNC before FILTER, ANALOG after VOICE, as the lab;
 * D-257: the CoralFlower VA's OSC 1..4 and MIX before FILTER; D-258: the Bass Something 2's OSC MIX, OSC 1, OSC 2 too; D-475: the Juno's own LFO before
 * the added one, LFO 2 there) */
enum { SED_NATIVE1, SED_NATIVE2, SED_GRAIN_SMP, SED_OSC, SED_JUNO_DCO, SED_JUNO_SUB, SED_OBV_OSC1, SED_OBV_OSC2, SED_OBV_SYNC,
       SED_CF_OSC1, SED_CF_OSC2, SED_CF_OSC3, SED_CF_OSC4, SED_CF_MIX, SED_BS2_LEVELS, SED_BS2_OSC1, SED_BS2_OSC2, SED_FILTER,
       SED_FENV, SED_AENV, SED_VOICE, SED_OBV_ANALOG, SED_OWN_LFO, SED_LFO, SED_MOD, SED_VOC_VOICE, SED_VOC_WORDS, SED_VOC_TONE, SED_NPAGES };
/* the pages in SELECT's order: VOCODER's two first (#355, D-360), then the rest as numbered */
static int sed_order(int k) { return k < 3 ? SED_VOC_VOICE + k : k - 3; }   /* VOCODER VOICE, WORDS, TONE first */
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
static uint32_t sed_grain_at;
static int sn_grain_live(void);                 /* sednative.c: the grains sounding read again */
static void sed_adjust_grain_smp(int knob, int delta);   /* sednative.c: Grain's SAMPLE (D-303) */
static void sn_draw_grain_smp(void);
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

static unsigned sed_base_pages(void)
{
    switch (kit_track_engine(track)) {
    case KIT_ENGINE_TINE: return (1u << SED_NATIVE1) | (1u << SED_NATIVE2);
    case KIT_ENGINE_FMINI: return (1u << SED_OSC) | (1u << SED_FILTER) | (1u << SED_FENV) | (1u << SED_AENV) | (1u << SED_VOICE) |
                                  (1u << SED_LFO) | (1u << SED_MOD);
    case KIT_ENGINE_JUNO: return (1u << SED_JUNO_DCO) | (1u << SED_JUNO_SUB) | (1u << SED_FILTER) | (1u << SED_AENV) |
                                 (1u << SED_VOICE) | (1u << SED_OWN_LFO);
    case KIT_ENGINE_OBERVAVE: return (1u << SED_OBV_OSC1) | (1u << SED_OBV_OSC2) | (1u << SED_OBV_SYNC) | (1u << SED_FILTER) |
                                     (1u << SED_FENV) | (1u << SED_AENV) | (1u << SED_VOICE) | (1u << SED_OBV_ANALOG);
    case KIT_ENGINE_CF_VA: return (1u << SED_CF_OSC1) | (1u << SED_CF_OSC2) | (1u << SED_CF_OSC3) | (1u << SED_CF_OSC4) |
                                  (1u << SED_CF_MIX) | (1u << SED_FILTER) | (1u << SED_FENV) | (1u << SED_AENV) | (1u << SED_VOICE);
    case KIT_ENGINE_BS2: return (1u << SED_FILTER) | (1u << SED_FENV) | (1u << SED_AENV) |
                               (1u << SED_VOICE) | (1u << SED_BS2_LEVELS) |
                               (1u << SED_BS2_OSC1) | (1u << SED_BS2_OSC2);
    default:
        if (kit_native_page(kit_track_engine(track), 0))
            return (1u << SED_NATIVE1) | (1u << SED_NATIVE2) | (1u << SED_AENV) | (1u << SED_VOICE) |   /* D-263: A.ENV */
                   (kit_track_engine(track) == KIT_ENGINE_GRAIN ? 1u << SED_GRAIN_SMP : 0);   /* D-303: Grain's SAMPLE */
        return sed_voice_supported() ? 1u << SED_VOICE : 0;
    }
}

static int sed_mod_supported(int engine)
{
    return engine == KIT_ENGINE_FMINI || engine == KIT_ENGINE_JUNO || engine == KIT_ENGINE_OBERVAVE ||
           engine == KIT_ENGINE_CF_VA || engine == KIT_ENGINE_BS2 || kit_native_page(engine, 0);
}

static unsigned sed_pages(void)
{
    unsigned pages = sed_base_pages();
#if FM1_FEAT_SCRATCH
    if (is_scratch()) return 1u << SED_VOICE;  /* SCRATCH: EDIT is its one page, FEEL (D-370) */
#endif
#if FM1_FEAT_VOCODER
    if (vp_track == track) pages |= (1u << SED_VOC_VOICE) | (1u << SED_VOC_WORDS) | (1u << SED_VOC_TONE);   /* a vocoder sound: VOCODER first (#355; WORDS, D-376) */
#endif
    if (sed_mod_supported(kit_track_engine(track))) pages |= (1u << SED_LFO) | (1u << SED_MOD);
    return pages;
}

static int sed_step(unsigned pages, int page, int delta)
{
    int available[SED_NPAGES], count = 0, selected = 0;
    for (int k = 0; k < SED_NPAGES; k++) {
        int i = sed_order(k);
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
static int sed_mod_shown(void) { return sed_page == SED_MOD; }
static int vp_shown(void) { return sed_page >= SED_VOC_VOICE && sed_page <= SED_VOC_TONE; }

static void sound_mod_apply(int t, int value)
{
    kit_sound_mod_t mod = {0};
    int vib = value, engine = kit_track_engine(t);
    if (mode == MODE_PRODUCER && sed_mod_supported(engine)) {
        int i, amount[SED_NMOD] = {0};
        for (i = 0; i < 2; i++)
            amount[sed_mod[t].target[i]] += sed_mod[t].amount[i] * value / 127;
        vib = amount[SED_VIBRATO];
        mod = (kit_sound_mod_t){amount[SED_CUTOFF] * 3 / 5, amount[SED_RESO] * 3 / 5,
                                amount[SED_RATE] / 2, amount[SED_DRIVE], amount[SED_DELAY], amount[SED_REVERB], 0};
        if (engine != KIT_ENGINE_FMINI) { mod.vibrato = vib; vib = 0; }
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
    if (kit_track_engine(t) != KIT_ENGINE_FMINI) sed_mod[t].amount[0] = 0;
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
    if (!visible || (page != SED_FENV && page != SED_AENV && page != SED_LFO && page != SED_OWN_LFO)) {
        sed_motion_page = -1;
        sed_motion_live = 0;
        return;
    }
    if (page == sed_motion_page && track == sed_motion_track && now - sed_motion_at < 48u) return;
    sed_motion_page = page;
    sed_motion_track = track;
    sed_motion_at = now;
    live = kit_track_motion_of(track, &next);
    if (page == SED_OWN_LFO) next.lfo_phase = (uint8_t)kit_juno_lfo_phase(track);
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
    sed_update_motion(now, visible && (sed_page == SED_LFO || engine == KIT_ENGINE_FMINI ||
                      (engine == KIT_ENGINE_JUNO && (sed_page == SED_AENV || sed_page == SED_OWN_LFO))));
    if (!(FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_GRAIN)) && visible && engine == KIT_ENGINE_GRAIN &&
        (sed_page == SED_NATIVE1 || sed_page == SED_NATIVE2) &&
        now - sed_grain_at >= 40u) {           /* the grains move (D-300) */
        sed_grain_at = now;
        if (sn_grain_live()) dirty = 1;
    }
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
    if (c.format == KIT_NATIVE_CUTOFF) mo_touched(track, MO_CUT);   /* MOTION records it (R-294) */
    else if (c.label && c.label[0] == 'R' && c.label[1] == 'E' && c.label[2] == 'S') mo_touched(track, MO_RES);
}

/* The Juno's DCO and SUB pages (D-243), as the lab's JUNO_EDIT: a knob's value 0..max, some made of two switches */
enum { SJ_RANGE, SJ_WAVE, SJ_PWM, SJ_PWM_BY, SJ_SUB, SJ_NOISE, SJ_HPF, SJ_CHORUS };
static const char *const sed_juno_labels[] = { "RANGE", "WAVE", "PWM", "PWM BY", "SUB", "NOISE", "HPF", "CHORUS" };
static const char *const sed_juno_names[][4] = {
    { "16'", "8'", "4'" }, { "SAW", "PULSE", "SAW+PULSE" }, { 0 }, { "MANUAL", "LFO" },
    { 0 }, { 0 }, { "BASS +", "FLAT", "LOW CUT", "MORE CUT" }, { "OFF", "I", "II", "I+II" } };
static const uint8_t sed_juno_max[] = { 2, 2, 127, 1, 127, 127, 3, 3 };

static int sed_juno_get(int control)
{
    int t = track;
    switch (control) {
    case SJ_RANGE: return kit_track_juno_param_of(t, KIT_JUNO_RANGE);
    case SJ_WAVE: return kit_track_juno_param_of(t, KIT_JUNO_PULSE) > 0 ? 1 + (kit_track_juno_param_of(t, KIT_JUNO_SAW) > 0) : 0;
    case SJ_PWM: return kit_track_juno_param_of(t, KIT_JUNO_PWM);
    case SJ_PWM_BY: return kit_track_juno_param_of(t, KIT_JUNO_PWM_MANUAL) == 0;
    case SJ_SUB: return kit_track_juno_param_of(t, KIT_JUNO_SUB_ON) > 0 ? kit_track_juno_param_of(t, KIT_JUNO_SUB) : 0;
    case SJ_NOISE: return kit_track_juno_param_of(t, KIT_JUNO_NOISE);
    case SJ_HPF: return kit_track_juno_param_of(t, KIT_JUNO_HPF);
    default: return (kit_track_juno_param_of(t, KIT_JUNO_CHORUS_I) > 0) + 2 * (kit_track_juno_param_of(t, KIT_JUNO_CHORUS_II) > 0);
    }
}

static void sed_adjust_juno(int knob, int delta)
{
    int control = (sed_page - SED_JUNO_DCO) * 4 + knob, value = sed_juno_get(control), max = sed_juno_max[control];
    clampi(&value, max == 127 ? delta * 4 : delta, 0, max);
    switch (control) {
    case SJ_RANGE: kit_track_juno_param(track, KIT_JUNO_RANGE, value); break;
    case SJ_WAVE:
        kit_track_juno_param(track, KIT_JUNO_SAW, value != 1);
        kit_track_juno_param(track, KIT_JUNO_PULSE, value >= 1);
        break;
    case SJ_PWM: kit_track_juno_param(track, KIT_JUNO_PWM, value); break;
    case SJ_PWM_BY: kit_track_juno_param(track, KIT_JUNO_PWM_MANUAL, !value); break;
    case SJ_SUB:
        kit_track_juno_param(track, KIT_JUNO_SUB, value);
        kit_track_juno_param(track, KIT_JUNO_SUB_ON, value > 0);
        break;
    case SJ_NOISE: kit_track_juno_param(track, KIT_JUNO_NOISE, value); break;
    case SJ_HPF: kit_track_juno_param(track, KIT_JUNO_HPF, value); break;
    default:
        kit_track_juno_param(track, KIT_JUNO_CHORUS_I, value & 1);
        kit_track_juno_param(track, KIT_JUNO_CHORUS_II, value >> 1);
        break;
    }
}

/* OberVave's own pages (D-255), as the lab's OBV_EDIT: four of its controls a page (fm1kit.h API 68) */
static const uint8_t sed_obv_param[4][4] = {
    { KIT_OBV_O1_WAVE, KIT_OBV_O1_PW, KIT_OBV_O1_LEVEL, KIT_OBV_NOISE },
    { KIT_OBV_O2_WAVE, KIT_OBV_O2_PW, KIT_OBV_O2_LEVEL, KIT_OBV_O2_SEMI },
    { KIT_OBV_SYNC, KIT_OBV_XMOD, KIT_OBV_ENV_O2, KIT_OBV_O2_FINE },
    { KIT_OBV_BEND, KIT_OBV_VINTAGE, KIT_OBV_SPREAD, KIT_OBV_DRIVE } };
static const char *const sed_obv_labels[] = { "WAVE", "PW", "LEVEL", "NOISE", "WAVE", "PW", "LEVEL", "SEMI",
                                              "SYNC", "XMOD", "ENV>OSC2", "FINE", "BEND", "VINTAGE", "SPREAD", "DRIVE" };
static const char *const sed_obv_waves[] = { "OFF", "SAW", "PULSE", "SAW+PLS" };   /* ("SAW+PULSE" is wider than a knob) */
static int sed_obv_row(void) { return sed_page == SED_OBV_ANALOG ? 3 : sed_page - SED_OBV_OSC1; }
static int sed_obv(int param) { return kit_track_obv_param_of(track, param); }
static int sed_obv_max(int param, int *lo)     /* the knob's range: BEND 1..12 st, as the other engines' */
{
    *lo = param == KIT_OBV_BEND;
    return param == KIT_OBV_O1_WAVE || param == KIT_OBV_O2_WAVE ? 3 : param == KIT_OBV_SYNC ? 1 :
           param == KIT_OBV_O2_SEMI ? 48 : param == KIT_OBV_BEND ? 12 : 127;
}

static void sed_adjust_obv(int knob, int delta)
{
    int param = sed_obv_param[sed_obv_row()][knob], lo, hi = sed_obv_max(param, &lo), v = sed_obv(param);
    if (v < 0) return;
    clampi(&v, hi == 127 ? delta * 4 : delta, lo, hi);
    kit_track_obv_param(track, param, v);
}

/* The CoralFlower VA's own pages (D-257), as the lab's CF_EDIT: OSC k: WAVE (preset_cf_wave_of's 0..8), SHAPE (named for
 * what it does on that wave; none on TRI and white NOISE), LEVEL, PITCH (COARSE); MIX: SYNC 2>1, RING 4x3, DETUNE, SPREAD */
static const char *const sed_cf_waves[] = { "SAW", "SQR", "TRI", "SIN", "PWM", "MORPH", "NOISE", "BROWN", "VINYL" };
static const char *const sed_cf_shapes[] = { "SHAPE", "WIDTH", 0, "FOLD", "PWM", "MORPH", 0, "TONE", "CRACKLE" };
static const uint8_t sed_cf_mix[4] = { KIT_CF_SYNC2, KIT_CF_RING4, KIT_CF_DETUNE, KIT_CF_SPREAD };
static int sed_cf(int param) { return kit_track_cf_param_of(track, param); }
static void sed_adjust_cf(int knob, int delta)
{
    int k = sed_page - SED_CF_OSC1, v;
    if (k == 4) {
        int param = sed_cf_mix[knob];
        v = sed_cf(param);
        clampi(&v, knob < 2 ? delta : delta * 4, 0, knob < 2 ? 1 : 127);
        kit_track_cf_param(track, param, v);
        return;
    }
    if ((v = preset_cf_wave_of(track, k)) < 0) return;
    if (knob == 0) {
        clampi(&v, delta, 0, PRESET_CF_NWAVES - 1);
        preset_cf_wave(track, k, v);
    } else if (knob == 1) {
        if (!sed_cf_shapes[v]) return;
        v = sed_cf(KIT_CF_OSC(k, KIT_CF_SHAPE));
        clampi(&v, delta * 4, 0, 127);
        kit_track_cf_param(track, KIT_CF_OSC(k, KIT_CF_SHAPE), v);
    } else if (knob == 2) {
        v = sed_cf(KIT_CF_OSC(k, KIT_CF_LEVEL));
        clampi(&v, delta * 4, 0, 127);
        kit_track_cf_param(track, KIT_CF_OSC(k, KIT_CF_LEVEL), v);
    } else {
        v = sed_cf(KIT_CF_OSC(k, KIT_CF_COARSE));
        clampi(&v, delta, -24, 24);
        kit_track_cf_param(track, KIT_CF_OSC(k, KIT_CF_COARSE), v);
    }
}

static void sed_obv_text(char *value, int param, int v)   /* as the lab's: the PW's duty, FINE in cents, ENV>OSC2 around 64 */
{
    if (param == KIT_OBV_O1_WAVE || param == KIT_OBV_O2_WAVE) cat(value, sed_obv_waves[v & 3]);
    else if (param == KIT_OBV_SYNC) cat(value, v ? "ON" : "OFF");
    else if (param == KIT_OBV_O1_PW || param == KIT_OBV_O2_PW) cat(cat_int(value, (v * 200 + 228) / 256), "%");
    else if (param == KIT_OBV_O2_SEMI || param == KIT_OBV_O2_FINE || param == KIT_OBV_ENV_O2) {
        int x = param == KIT_OBV_O2_SEMI ? v - 24 : param == KIT_OBV_O2_FINE ? (v - 64) * 25 / 32 : (v - 64) * 100 / (v < 64 ? 64 : 63);
        cat(cat_int(x > 0 ? cat(value, "+") : value, x), param == KIT_OBV_O2_SEMI ? " st" : param == KIT_OBV_O2_FINE ? " ct" : "%");
    } else if (param == KIT_OBV_BEND) cat(cat_int(value, v), " st");
    else if (!v && param != KIT_OBV_SPREAD) cat(value, "OFF");
    else cat(cat_int(value, fx_percent(v, 127)), "%");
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
    if (knob < 2) mo_touched(track, knob ? MO_RES : MO_CUT);   /* REC while playing: MOTION records it (R-294) */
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
    if (bs2_glide >= 0) {   /* D-258: MODE, GLIDE, SLIDE, BEND RANGE, as the lab */
        int mode = kit_track_bs2_mode_of(track), bs2_slide = kit_track_bs2_slide_of(track);
        if (knob == 0) { clampi(&mode, delta, KIT_BS2_MONO, KIT_BS2_LEGATO); kit_track_bs2_voice(track, mode, bs2_slide); }
        else if (knob == 1) kit_track_bs2_glide(track, bs2_glide + delta * 4);
        else if (knob == 2) { clampi(&bs2_slide, delta, KIT_SLIDE_ALWAYS, KIT_SLIDE_LEGATO); kit_track_bs2_voice(track, mode, bs2_slide); }
        else kit_track_bend_range(track, kit_track_bend_range_of(track) + delta);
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
        } else if (knob == 2) {
            kit_track_bend_range(track, kit_track_bend_range_of(track) + delta);
        } else {
            int cut = kit_track_juno_param_of(track, KIT_JUNO_BEND_CUT);
            clampi(&cut, delta * 4, 0, 127);
            kit_track_juno_param(track, KIT_JUNO_BEND_CUT, cut);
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

/* RATE (D-475), as the lab's: the note lengths on the left of the dial, 4 bars first, then the speeds in Hz from lo up */
static const char *const sed_lengths[] = { "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T" };
static int sed_rate_turn(int rate, int delta, int lo)
{
    for (; delta; delta += delta < 0 ? 1 : -1) {   /* a click at a time: a length each, or four steps of Hz */
        if (rate >= KIT_LFO_SYNC) {
            rate += delta < 0 ? -1 : 1;
            if (rate < KIT_LFO_SYNC) rate = KIT_LFO_SYNC;
            if (rate >= KIT_LFO_SYNC + KIT_LFO_NSYNC) rate = lo;
        } else if (delta < 0 && rate <= lo) rate = KIT_LFO_SYNC + KIT_LFO_NSYNC - 1;
        else {
            rate += delta < 0 ? -4 : 4;
            rate = rate < lo ? lo : rate > 127 ? 127 : rate;
        }
    }
    return rate;
}
static int sed_rate_dial(int rate) { return rate >= KIT_LFO_SYNC ? (rate - KIT_LFO_SYNC) * 22 / (KIT_LFO_NSYNC - 1) : 25 + rate * 75 / 127; }
static void sed_rate_text(char *value, int rate, int centihz)
{
    char *out;
    if (rate >= KIT_LFO_SYNC) { cat(value, sed_lengths[rate - KIT_LFO_SYNC]); return; }
    out = cat(cat_int(value, centihz / 100), ".");
    if (centihz % 100 < 10) out = cat(out, "0");
    cat(cat_int(out, centihz % 100), " Hz");
}

/* The Juno's own LFO (D-475): RATE, PITCH, CUTOFF, DELAY */
#define sed_own_param preset_juno_lfo            /* (the knobs' order is the record's) */
static void sed_adjust_own_lfo(int knob, int delta)
{
    int v = kit_track_juno_param_of(track, sed_own_param[knob]);
    if (v < 0) return;
    if (!knob) v = sed_rate_turn(v, delta, 1);
    else clampi(&v, delta * 4, 0, 127);
    kit_track_juno_param(track, sed_own_param[knob], v);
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
    } else if (knob == 0) lfo.rate = (uint8_t)sed_rate_turn(lfo.rate, delta, 0);
    else {
        value = lfo.depth;
        clampi(&value, delta * 4, 0, 127);
        lfo.depth = (uint8_t)value;
    }
    kit_track_lfo(track, &lfo);
}

static void sed_adjust_mod(int knob, int delta)
{
    int i = knob / 2, value;
    if (!sed_mod_supported(kit_track_engine(track))) return;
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
        int target = kit_track_engine(track) == KIT_ENGINE_JUNO && sed_page != SED_OWN_LFO ? SED_OWN_LFO : SED_LFO;   /* the sound's own, then the added */
        if (e->id == KIT_BTN_ENV)
            target = kit_track_engine(track) == KIT_ENGINE_JUNO || sed_page == SED_FENV ? SED_AENV : SED_FENV;
        if (target == SED_FENV && !(sed_pages() & (1u << SED_FENV))) target = SED_AENV;   /* the Felucca engines: A.ENV only */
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
#if FM1_FEAT_SCRATCH
        if (is_scratch()) sp_feel_knob(knob, e->delta); else
#endif
#if FM1_FEAT_VOCODER
        if (vp_shown()) vp_knob(sed_page - SED_VOC_VOICE, knob, e->delta); else
#endif
        if (sed_page == SED_NATIVE1 || sed_page == SED_NATIVE2) sed_adjust_native(knob, e->delta);
        else if (sed_page == SED_GRAIN_SMP) sed_adjust_grain_smp(knob, e->delta);
        else if (sed_page == SED_FILTER) sed_adjust_filter(knob, e->delta);
        else if (sed_page == SED_OSC) sed_adjust_osc(knob, e->delta);
        else if (sed_page == SED_BS2_OSC1 || sed_page == SED_BS2_OSC2) sed_adjust_bs2_osc(knob, e->delta);
        else if (sed_page == SED_BS2_LEVELS) sed_adjust_bs2_levels(knob, e->delta);
        else if (sed_page == SED_JUNO_DCO || sed_page == SED_JUNO_SUB) sed_adjust_juno(knob, e->delta);
        else if ((sed_page >= SED_OBV_OSC1 && sed_page <= SED_OBV_SYNC) || sed_page == SED_OBV_ANALOG) sed_adjust_obv(knob, e->delta);
        else if (sed_page >= SED_CF_OSC1 && sed_page <= SED_CF_MIX) sed_adjust_cf(knob, e->delta);
        else if (sed_page == SED_VOICE) sed_adjust_voice(knob, e->delta);
        else if (sed_page == SED_OWN_LFO) sed_adjust_own_lfo(knob, e->delta);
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
    case KIT_OSC_SAW: return 100 - 2 * phase;      /* falling, as the lab's waveOf */
    case KIT_OSC_SQR: return phase < 50 ? 100 : -100;
    case KIT_OSC_WIDE: return phase < 70 ? 100 : -100;
    case KIT_OSC_NARROW: return phase < 20 ? 100 : -100;
    default: return (phase < 50 ? 1 : -1) * 4 * (phase % 50) * (50 - phase % 50) / 25;
    }
}

/* D-218: OSC and FILTER drawn as the Sound Lab draws them (docs/labs/sound-edit-lab.html: drawOsc, drawFilter), in
 * 32-bit integers (the FPU is the audio path's alone). */
static kit_color_t sed_blend(int r, int g, int b, int pct)   /* the colour at pct % over the page's background */
{
    return KIT_RGB((r * pct + 14 * (100 - pct)) / 100, (g * pct + 16 * (100 - pct)) / 100, (b * pct + 23 * (100 - pct)) / 100);
}

static int sed_log2_q8(uint32_t x)              /* log2(x) x 256, x >= 1 */
{
    static const uint16_t frac[17] = { 0, 22, 44, 63, 82, 100, 118, 134, 150, 165, 179, 193, 207, 220, 232, 244, 256 };
    int e = 31 - __builtin_clz(x | 1u), i, f;
    uint32_t m = e >= 8 ? x >> (e - 8) : x << (8 - e);   /* 256..511 */
    i = (int)(m - 256) >> 4; f = (int)(m - 256) & 15;
    return e * 256 + frac[i] + ((frac[i + 1] - frac[i]) * f >> 4);
}

static uint32_t sed_exp2_q16(int oct_q8)        /* 2^(oct_q8 / 256) x 65536, for -16..14 octaves */
{
    static const uint32_t S12[13] = { 65536, 69433, 73562, 77936, 82570, 87480, 92682, 98193, 104032, 110218, 116772, 123715, 131072 };
    int o = oct_q8 >> 8, f = (oct_q8 & 255) * 12, st = f >> 8;
    uint32_t r = S12[st] + ((S12[st + 1] - S12[st]) * (uint32_t)(f & 255) >> 8);
    return o >= 0 ? r << o : r >> -o;
}

static void sed_hz_text(char *value, int hz)    /* as the lab: 410 Hz, 15.9 kHz */
{
    if (hz < 1000) { cat(cat_int(value, hz), " Hz"); return; }
    hz = (hz + 50) / 100;
    cat(cat_int(cat(cat_int(value, hz / 10), "."), hz % 10), " kHz");
}

/* Two waves, the second at MIX and detuned, each fainter and smaller the less of it there is (the lab's drawOsc). */
static void sed_plot_waves(int wave1, int lvl1, int wave2, int lvl2, int detune_ct)   /* levels 0..127 */
{
    int i, voice;
    for (voice = 0; voice < 2; voice++) {
        int lvl = voice ? lvl2 : lvl1, last = 94;
        int amp = 54 * (32 + 3 * lvl * 32 / 127) / 128;   /* (h / 2 - 6) x (0.25 + 0.75 level) */
        int alpha = 35 + 65 * lvl / 127;
        kit_color_t c = voice ? sed_blend(191, 227, 255, alpha) : sed_blend(111, 183, 255, alpha);
        for (i = 0; i <= 200; i++) {
            int ph = i * 2 * (voice ? 10000 + detune_ct * 6 : 10000) / 200;   /* two cycles, x 10000 */
            int y = 94 - sed_wave(ph / 100 % 100, voice ? wave2 : wave1) * amp / 100;
            int x = 8 + 224 * i / 200;
            if (i) kit_line(8 + 224 * (i - 1) / 200, last, x, y, c);
            last = y;
        }
    }
}

static void sed_draw_osc(const kit_sound_osc_t *osc)
{
    sed_plot_waves(osc->wave1, 127 - osc->mix, osc->wave2, osc->mix, osc->detune);
}

/* The lab's filter is WebAudio's biquad at 44.1 kHz: the analog response at tan(pi f / fs) / tan(pi fc / fs). This
 * is log2 of that warp, Q8, without the constant: log2 f + log2(tan x / x), x = pi f / 44100, table from 2 kHz. */
static int sed_warp_q8(int l)
{
    static const uint16_t corr[29] = { 3, 3, 4, 4, 5, 6, 8, 9, 11, 13, 15, 18, 22, 26, 31, 38, 46, 55, 67, 82, 100, 124,
                                       156, 198, 257, 347, 502, 903, 1916 };
    int k, f;
    if (l < 11 * 256) return l;
    k = (l - 11 * 256) >> 5; f = (l - 11 * 256) & 31;
    if (k >= 28) return l + corr[28];
    return l + corr[k] + ((corr[k + 1] - corr[k]) * f >> 5);
}

/* A 12 dB low-pass at cutoff hz, Q = 0.6 + 22 x resonance dB, on 20 Hz .. 20 kHz (log), 0 dB at 35 % down, 60 dB the
 * box's height; the live sound's spectrum behind it (the lab's drawFilter). */
static void sed_draw_lowpass(int hz, int res127, kit_color_t color)
{
    int i, last = 76, lfc, q8 = (int)(sed_exp2_q16(26 + res127 * 935 / 127) >> 8);   /* WebAudio's lowpass Q is in dB: 10^(Q / 20) */
    uint32_t qq = (uint32_t)(q8 * q8) >> 10;
    if (hz > 21000) hz = 21000;
    lfc = sed_warp_q8(sed_log2_q8((uint32_t)(hz > 1 ? hz : 1)));
    if (sed_spectrum_track == track) {
        for (i = 0; i < KIT_SPECTRUM_BANDS; i++) {   /* bands of 11025 / 256 Hz bins: their edges on the same axis */
            static const uint8_t edges[KIT_SPECTRUM_BANDS + 1] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 17, 20, 24, 29, 34, 41, 49, 59, 70, 83, 99, 118, 129 };
            int l0 = sed_log2_q8(edges[i] * 11025u / 256), l1 = sed_log2_q8(edges[i + 1] * 11025u / 256);
            int x0 = 6 + 228 * (l0 - 1106) / 2552, x1 = 6 + 228 * (l1 - 1106) / 2552;
            int hgt = sed_spectrum[i] * 114 / 100;
            if (hgt > 114) hgt = 114;
            if (hgt && x1 > x0) kit_rect(x0, 152 - hgt, x1 - x0, hgt, KIT_RGB(44, 52, 74));
        }
    }
    for (i = 0; i <= 114; i++) {
        int lu = sed_warp_q8(1106 + 2552 * i / 114) - lfc, db, y;   /* octaves from the cutoff, Q8; log2(20) .. log2(20000) */
        if (lu <= -3 * 256) db = 0;
        else if (lu >= 3 * 256) db = -(lu * 3083 >> 8);    /* -12.04 dB an octave */
        else {
            int u2 = (int)(sed_exp2_q16(2 * lu) >> 8), a = 256 - u2;   /* (f / fc)^2, Q8 */
            uint32_t amag = (uint32_t)(a * a) + ((uint32_t)u2 << 14) / qq;   /* (1 - u2)^2 + u2 / Q^2, Q16 */
            db = -((sed_log2_q8(amag ? amag : 1) - 4096) * 771 >> 8);   /* -10 log10, Q8 dB */
        }
        y = 76 - db / 128;                         /* 120 px for 60 dB */
        if (y < 36) y = 36;
        if (y > 152) y = 152;
        if (i) { kit_line(6 + 228 * (i - 1) / 114, last, 6 + 228 * i / 114, y, color); kit_line(6 + 228 * (i - 1) / 114, last + 1, 6 + 228 * i / 114, y + 1, color); }
        last = y;
    }
}

static void sed_draw_filter(const kit_sound_filter_t *filter, kit_color_t color)
{
    sed_draw_lowpass(kit_track_cutoff_hz(track, filter->cutoff), filter->resonance, color);
}

/* The lab's drawEnv: a straight attack, decay and release falling as exp(-3 t / stage), sustain held 0.6 s, on a
 * log1p(6 t) time axis; the stage letters where each one ends. */
static void sed_draw_env(const uint8_t env[4], const int times[4], kit_color_t color)
{
    static const uint8_t fall[21] = { 255, 220, 189, 163, 140, 121, 104, 89, 77, 66, 57, 49, 42, 36, 31, 27, 23, 20, 17, 15, 13 };
    const int bottom = 150, height = 112;
    int A = times[KIT_ENV_ATTACK], D = times[KIT_ENV_DECAY], R = times[KIT_ENV_RELEASE], sus = env[KIT_ENV_SUSTAIN];
    int ends[4], i, x, y, lx = 0, ly = 0, total, l0 = sed_log2_q8(1000), lt;
    int stage_now = sed_page == SED_FENV ? sed_motion.filter_stage : sed_motion.amp_stage;
    int level_now = sed_page == SED_FENV ? sed_motion.filter_level : sed_motion.amp_level;
    ends[0] = A; ends[1] = A + D; ends[2] = A + D + 600; ends[3] = A + D + 600 + R;
    total = ends[3];
    lt = sed_log2_q8((uint32_t)(1000 + 6 * total)) - l0;
    if (lt < 1) lt = 1;
#define SED_ENV_X(ms) (8 + 224 * (sed_log2_q8((uint32_t)(1000 + 6 * (ms))) - l0) / lt)
#define SED_ENV_Y(l) (bottom - height * (l) / 127)
    for (i = 0; i <= 61; i++) {                     /* 20 steps a stage, 0..20 attack, 21..40 decay, 41 sustain, 42..61 release */
        int ms, lvl;
        if (i <= 20) { ms = A * i / 20; lvl = 127 * i / 20; }
        else if (i <= 40) { ms = A + D * (i - 20) / 20; lvl = sus + (127 - sus) * fall[i - 20] / 255; }
        else if (i == 41) { ms = ends[2]; lvl = sus; }
        else { ms = ends[2] + R * (i - 41) / 20; lvl = sus * fall[i - 41] / 255; }
        x = SED_ENV_X(ms); y = SED_ENV_Y(lvl);
        if (i) { kit_line(lx, ly, x, y, color); kit_line(lx, ly + 1, x, y + 1, color); }
        lx = x; ly = y;
    }
    if (sed_motion_live && stage_now && level_now > 0) {   /* where the sound is now */
        int ms = A * level_now / 127, j, best = 256;   /* attack; else the decay or release step nearest the level */
        if (stage_now == 2 && level_now <= sus + 2) ms = A + D + 300;
        else if (stage_now >= 2)
            for (j = 0; j <= 20; j++) {
                int lvl = stage_now == 3 ? sus * fall[j] / 255 : sus + (127 - sus) * fall[j] / 255;
                int diff = lvl > level_now ? lvl - level_now : level_now - lvl;
                if (diff < best) { best = diff; ms = (stage_now == 3 ? ends[2] + R * j / 20 : A + D * j / 20); }
            }
        kit_circle(SED_ENV_X(ms), SED_ENV_Y(level_now), 3, FX_INK);
    }
#undef SED_ENV_X
#undef SED_ENV_Y
}

static void sed_time_text(char *value, int ms);
static int sed_len(const char *a);
/* The lab's drawDco and drawSub (D-243): what the DCO sums, a cycle and a half at 8' (3 at 16', 0.75 at 4'); SUB adds the
 * sub an octave down and the noise over 3 cycles, and the HPF's curve under it, 20 Hz .. 20 kHz, +-12 dB. No words. */
static int sed_juno_wave(int ph, int pw, int parts, int sub, int noise, uint32_t *seed)   /* ph x 1000 a cycle; 1000ths */
{
    int p = ph % 1000, wave = sed_juno_get(SJ_WAVE), y = 0, n = 0;
    if (wave != 1) { y += 127 * (1000 - 2 * p); n += 127; }
    if (wave) { y += 127 * (p < pw ? 1000 : -1000); n += 127; }
    if (parts && sub >= 3) { y += sub * ((ph / 2) % 1000 < 500 ? 1000 : -1000); n += sub; }
    if (parts && noise >= 3) {
        *seed = *seed * 1103515245u + 12345u;
        y += noise * ((int)((*seed >> 16) % 2001u) - 1000); n += noise;
    }
    return n ? y / n : 0;
}

static void sed_draw_juno(int sub_page, kit_color_t color)
{
    static const uint16_t cycles[] = { 3000, 1500, 750 };
    int pw = 500 - sed_juno_get(SJ_PWM) * 450 / 127, sub = sed_juno_get(SJ_SUB), noise = sed_juno_get(SJ_NOISE);
    int i, last = 0, top = 40, half = sub_page ? 37 : 54, amp = sub_page ? 34 : 50;
    int span = sub_page ? 3000 : cycles[sed_juno_get(SJ_RANGE)];
    uint32_t seed = 1;
    for (i = 0; i <= 240; ++i) {
        int y = top + half - sed_juno_wave(i * span / 240, pw, sub_page, sub, noise, &seed) * amp / 1000;
        if (i) kit_line(8 + 224 * (i - 1) / 240, last, 8 + 224 * i / 240, y, color);
        last = y;
    }
    if (sub_page) {                             /* the HPF: 0 bass boost (+6 dB under 120 Hz), 1 flat, 2 and 3 cut at 240, 720 Hz */
        int hp = sed_juno_get(SJ_HPF), mid = 137;
        static const uint16_t fc[] = { 120, 1, 240, 720 };
        int lfc = sed_log2_q8(fc[hp]);
        for (i = 0; i <= 120; ++i) {
            int lf = sed_log2_q8(20) + i * 2551 / 120;   /* log2(1000) x 256 = 2551 */
            int lr = lf - lfc, db = 0, y;                /* db in 1/100 dB */
            if (hp == 0) {
                int o = 2 * lr > 14 * 256 ? 14 * 256 : 2 * lr;
                db = (int)(600u * 65536u / (65536u + sed_exp2_q16(o)));
            } else if (hp > 1) {
                if (-4 * lr > 13 * 256) db = -1200;
                else db = -(sed_log2_q8(65536u + sed_exp2_q16(-4 * lr)) - 16 * 256) * 301 / 256;
            }
            if (db < -1200) db = -1200;
            y = mid - db * 11 / 1200;
            if (i) kit_line(8 + 224 * (i - 1) / 120, last, 8 + 224 * i / 120, y, FX_DIM);
            last = y;
        }
    }
}

static int sed_sine(int phase);
/* OberVave's pages drawn as the lab draws them (drawObvOsc1, drawObvOsc2, drawObvSync, drawObvAnalog), in integers */
static int sed_obv_shape(int w, int pw, int p)  /* -1000..1000; p and pw per mille: SAW falls, PULSE high for pw, both: the mean */
{
    int y = 0, n = 0;
    p %= 1000;
    if (p < 0) p += 1000;
    if (w & 1) { y += 1000 - 2 * p; n++; }
    if (w & 2) { y += p < pw ? 1000 : -1000; n++; }
    return n ? y / n : 0;
}
static int sed_obv_pw(int param) { return (sed_obv(param) * 2 + 1) * 1000 / 256; }
static int sed_obv_level(int param) { int k = sed_obv(param); return k > 0 ? 250 + 750 * k / 127 : 0; }   /* per mille */
static int sed_pnoise(int i) { return (int)((((uint32_t)i * 1103515245u + 12345u) >> 16) & 255u) * 1000 / 128 - 1000; }

static void sed_draw_obv(kit_color_t color)
{
    int i, last = 94, w1 = sed_obv(KIT_OBV_O1_WAVE), w2 = sed_obv(KIT_OBV_O2_WAVE), pw1 = sed_obv_pw(KIT_OBV_O1_PW);
    int pw2 = sed_obv_pw(KIT_OBV_O2_PW), semi = sed_obv(KIT_OBV_O2_SEMI) - 24;
    if (sed_page == SED_OBV_OSC1) {             /* two cycles of OSC 1 at its PW, as tall as its LEVEL, its NOISE on it */
        int a = w1 ? sed_obv_level(KIT_OBV_O1_LEVEL) : 0, nz = sed_obv(KIT_OBV_NOISE);
        for (i = 0; i <= 200; i++) {
            int v = sed_obv_shape(w1, pw1, i * 10) * a / 1000 + sed_pnoise(i) * nz / 254, y;
            v = v > 1000 ? 1000 : v < -1000 ? -1000 : v;
            y = 94 - v * 54 / 1000;
            if (i) kit_line(8 + 224 * (i - 1) / 200, last, 8 + 224 * i / 200, y, color);
            last = y;
        }
    } else if (sed_page == SED_OBV_OSC2) {      /* OSC 1 faint, OSC 2 at its SEMI over the same time */
        uint32_t r = sed_exp2_q16(semi * 256 / 12);
        int pass, a;
        for (pass = 0; pass < 2; pass++) {
            if (!(pass ? w2 : w1)) continue;
            a = sed_obv_level(pass ? KIT_OBV_O2_LEVEL : KIT_OBV_O1_LEVEL);
            for (i = 0; i <= 200; i++) {
                int ph = pass ? (int)((uint32_t)(i * 10) * (r >> 4) >> 12) : i * 10;
                int y = 94 - sed_obv_shape(pass ? w2 : w1, pass ? pw2 : pw1, ph) * a / 1000 * 54 / 1000;
                if (i) kit_line(8 + 224 * (i - 1) / 200, last, 8 + 224 * i / 200, y, pass ? color : FX_DIM);
                last = y;
            }
        }
    } else if (sed_page == SED_OBV_SYNC) {      /* OSC 2 as it sounds: restarted by OSC 1 with SYNC (the ticks), swept by
                                                 * ENV>OSC2 from the note's start, its speed bent by OSC 1 with XMOD */
        int sync = sed_obv(KIT_OBV_SYNC), e = sed_obv(KIT_OBV_ENV_O2) - 64, xm = sed_obv(KIT_OBV_XMOD);
        int env100 = e * 2400 / (e < 0 ? 64 : 63), fine = (sed_obv(KIT_OBV_O2_FINE) - 64) * 25 / 32;
        int xm1000 = xm * xm * 1500 / 16129;    /* (XMOD / 127)^2 x 1.5 */
        uint32_t ph2 = 0, t, tl = 0;
        if (!w1) w1 = 1;
        if (!w2) w2 = 1;
        if (sync)
            for (i = 1; i < 3; i++) kit_line(8 + 224 * i / 3, 38, 8 + 224 * i / 3, 150, FX_GRID);
        for (i = 0; i <= 200; i++) {
            int s100 = semi * 100 + fine + env100 * (int)(sed_exp2_q16(-(i * 1108) / 200) >> 4) / 4096, y;
            uint32_t r = sed_exp2_q16(s100 * 256 / 1200), dt;
            t = (uint32_t)i * 3u * 65536u / 200u;
            dt = t - tl;
            ph2 += (uint32_t)((int)(dt * (r >> 8) >> 8) * (1000 + xm1000 * sed_obv_shape(w1, 500, (int)((t & 0xFFFFu) * 1000u >> 16)) / 1000) / 1000);
            if (sync && i && (t >> 16) != (tl >> 16)) ph2 = (t & 0xFFFFu) * (r >> 8) >> 8;
            tl = t;
            y = 94 - sed_obv_shape(w2, pw2, (int)((ph2 & 0xFFFFu) * 1000u >> 16)) * 54 / 1000;
            if (i) kit_line(8 + 224 * (i - 1) / 200, last, 8 + 224 * i / 200, y, color);
            last = y;
        }
    } else {                                    /* ANALOG: the voices a note plays apart by DETUNE and SPREAD, wandering by
                                                 * VINTAGE; at the right bent to the BEND range (faint: all of it; bright: the wheel) */
        kit_obv_voice_t v;
        int n, k, pass, rng = sed_obv(KIT_OBV_BEND), vint = sed_obv(KIT_OBV_VINTAGE), spread = sed_obv(KIT_OBV_SPREAD);
        if (!kit_track_obv_voice_of(track, &v)) return;
        n = v.mode == KIT_OBV_UNISON ? v.unison : v.mode == KIT_OBV_DUAL ? 2 : 1;
        for (pass = 0; pass < 2; pass++)
            for (k = 0; k < n; k++) {
                int d1000 = n > 1 ? 2000 * k / (n - 1) - 1000 : 0, bend = pass ? fx_bend[track] : 8192;
                int off = d1000 * (2000 + v.detune * 10000 / 127) / 1000 * (400 + spread * 1000 / 127) / 1000000;
                for (i = 0; i <= 120; i++) {
                    int wob = (sed_sine(i * 143 / 120 + k * 33) * 4 + sed_sine(i * 366 / 120 + k * 16) * 3 / 2) * vint / 127 / 100;
                    int b = i < 72 ? 0 : (i - 72 >= 30 ? 1000 : (i - 72) * 1000 / 30), y;
                    b = b * (bend / 8) / 1024 * rng / 12 * 52 / 1000;
                    y = 94 - off - wob - b;
                    if (i) kit_line(8 + 224 * (i - 1) / 120, last, 8 + 224 * i / 120, y, pass ? color : FX_GHOST);
                    last = y;
                }
            }
    }
}

/* no words: only knobs and sound (D-244). BEND RANGE (the owner, 2026-12-12, D-257): at the right each note bends up as
 * far as the wheel takes it (bright) and down (faint), 2 px a semitone; bend 0 draws none (the OberVave shows its BEND
 * on ANALOG; the BS2 has none here) */
static void sed_draw_voice(int n, int glide, int bend, kit_color_t color)
{
    static const uint8_t fall[] = { 100, 73, 51, 35, 23, 14, 7, 3, 0 };
    int i;
    int span = glide ? 10 + glide * 150 / (glide + 250) : 0;
    for (i = 0; i < n; i++) {
        int from = 138 - i * 19, rise = n == 1 ? 40 : i == 1 ? 7 : 15;
        int j, x = 65, y = from;
        kit_line(10, from, x, from, color);
        for (j = 1; j <= 8; j++) {
            int px = 65 + span * j / 8, py = from - rise * (100 - fall[j]) / 100;
            kit_line(x, y, px, py, color);
            x = px; y = py;
        }
        if (!bend) { kit_line(x, y, 230, y, color); continue; }
        kit_line(x, y, 186, y, color);
        kit_line(186, y, 216, y + bend * 2, FX_DIM);
        kit_line(216, y + bend * 2, 230, y + bend * 2, FX_DIM);
        kit_line(186, y, 216, y - bend * 2, color);
        kit_line(216, y - bend * 2, 230, y - bend * 2, color);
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

/* the Juno's own LFO (D-475), no words, as the lab's drawOwnLfo: its triangle from the key press, flat while DELAY waits, then
 * fading in; PITCH and CUTOFF in their knobs' colours, as tall as their depths, over RATE's in grey. The dot: where it is */
static int sed_own_at(int i, int wait, int fade, int d)   /* the curve's height i pixels in, for a depth of 0..127 */
{
    int p = ((i - wait) * 256 / 48 + 64) & 255, tri = p < 128 ? 2 * p - 128 : 384 - 2 * p;
    int amp = i < wait ? 0 : i < wait + fade ? i - wait : 26;
    return 94 - tri * amp / 26 * d * 52 / (128 * 127);
}
static void sed_draw_own_lfo(const int v[4], kit_color_t pitch, kit_color_t cutoff)
{
    int i, k, wait = 72 * v[3] / 127, fade = v[3] ? 26 : 0;
    for (k = 0; k < 3; k++) {
        int d = k ? v[k] : 127, last = 94;
        if (!d) continue;
        if (d < 6) d = 6;
        for (i = 0; i <= 224; i++) {
            int y = sed_own_at(i, wait, fade, d);
            if (i) {
                kit_line(7 + i, last, 8 + i, y, !k ? KIT_RGB(57, 65, 90) : k == 1 ? pitch : cutoff);
                if (k) kit_line(7 + i, last + 1, 8 + i, y + 1, k == 1 ? pitch : cutoff);
            }
            last = y;
        }
    }
    if (sed_motion_live) {
        i = wait + 60 + sed_motion.lfo_phase * 48 / 256;
        k = v[1] > v[2] ? v[1] : v[2];
        kit_circle(8 + i, sed_own_at(i, wait, fade, k ? k < 6 ? 6 : k : 127), 3, FX_INK);
    }
}

/* MOD (D-244): no words. Left, the mod wheel as on PERFORM; right, one picture a route of what it does at wheel x amount
 * (bright), over what it does with the wheel full (faint); a negative amount moves it the other way. As the lab's
 * modCurve: u 0..100 across, d -100..100, the answer -100..100 up. */
static int sed_sine(int phase) { phase %= 100; return (phase < 50 ? 1 : -1) * 4 * (phase % 50) * (50 - phase % 50) / 25; }

static int sed_mod_curve(int target, int u, int d)
{
    int c, x, k, y, l;
    switch (target) {
    case SED_VIBRATO: return sed_sine(u * 4) * d / 100;
    case SED_CUTOFF: c = 50 + d * 35 / 100; y = 40 - (u - c) * 4; return u <= c ? 40 : y < -90 ? -90 : y;
    case SED_RESO:
        y = u <= 60 ? 30 : 30 - (u - 60) * 4;
        k = 12 - (u < 60 ? 60 - u : u - 60);
        if (k > 0) y += d * k * 6 / 120;
        return y < -95 ? -95 : y > 95 ? 95 : y;
    case SED_RATE: return sed_sine(u * (300 + 2 * d) / 100) * 60 / 100;
    case SED_DRIVE:
        x = u * 2 - 100;
        if (d >= 0) { k = 4 * d; y = x * (100 + k) / (100 + k * (x < 0 ? -x : x) / 100); }
        else y = x * (100 + d * 6 / 10) / 100;
        return y * 80 / 100;
    case SED_DELAY:
        k = u - 6;
        if (k < 0 || k % 22 >= 3 || k / 22 >= 4) return -90;
        l = 50 + d / 2;
        for (c = 0; c < k / 22; c++) l = l * 6 / 10;
        return -90 + l * 18 / 10;
    default:
        if (u < 6) return -90;
        l = 50 + d / 2;
        x = 100 - u;
        return -90 + l * 18 * x * x * x / 10000000;
    }
}

static void sed_mod_picture(int target, int d, int y0, kit_color_t color, int thick)
{
    int u, prev = 0;
    for (u = 0; u <= 100; u++) {
        int y = y0 + 29 - sed_mod_curve(target, u, d) * 25 / 100, x = 67 + u * 164 / 100;
        if (u) {
            kit_line(67 + (u - 1) * 164 / 100, prev, x, y, color);
            if (thick) kit_line(67 + (u - 1) * 164 / 100, prev + 1, x, y + 1, color);
        }
        prev = y;
    }
}

static void sed_draw_mod(const sed_mod_t *mod, kit_color_t color)
{
    int i, level = fx_mod[track], f = level * 122 / 127;
    kit_rect(16, 34, 40, 122, FX_GRID);
    if (f) kit_rect(16, 156 - f, 40, f, KIT_RGB(255, 209, 102));
    for (i = 0; i < 2; i++) {
        int y0 = 34 + i * 63, amount = mod->amount[i];
        kit_rect_outline(64, y0, 170, 59, 1, FX_GRID);
        sed_mod_picture(mod->target[i], amount * 100 / 127, y0, KIT_RGB(70, 78, 104), 0);
        sed_mod_picture(mod->target[i], level * amount / 127 * 100 / 127, y0, color, 1);
    }
}

static int sed_len(const char *a) { int n = 0; while (a[n]) n++; return n; }
static int sed_eq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }

static const char *sed_native_label(const char *l)   /* the lab's knob names where they mean the same */
{
    /* D-263: the Sound Lab's full words for the six Felucca engines' knobs */
    static const char *const from[] = { "CUT", "RES", "DRV", "KTR", "DTN", "NOIS", "WAVE2", "DCW", "ENV", "CRSH", "SWP", "VIB",
                                         "INT2", "INT3", "REG", "ROTR", "COLR", "TRK", "DENS", "DRFT", "WAV#", "DCY", "LEN", "CLK" };
    static const char *const to[] = { "CUTOFF", "RESO", "DRIVE", "KEY TRK", "DETUNE", "NOISE", "WAVE 2", "SHAPE", "ENV AMT", "CRUSH",
                                      "SWEEP", "VIBRATO", "OSC 2", "OSC 3", "BARS", "ROTOR", "COLOR", "KEY TRK", "DENSITY", "DRIFT",
                                      "TABLE", "DECAY", "LENGTH", "CLOCK" };
    int i;
    for (i = 0; i < (int)(sizeof from / sizeof from[0]); i++) if (sed_eq(l, from[i])) return to[i];
    return l;
}

/* The CoralFlower VA's pages drawn as the lab draws them (cfShapeI, cfSampleI, drawCfOsc, drawCfMix): per mille, the
 * phase 0..999 a cycle, SHAPE 0..127, in 32-bit integers */
static int sed_m1k(int q) { return (q % 1000 + 1000) % 1000; }
static int sed_isaw(int q) { return 1000 - 2 * sed_m1k(q); }
static int sed_itri(int q) { q = sed_m1k(q); return q < 500 ? 4 * q - 1000 : 3000 - 4 * q; }
static int sed_isq(int q, int pw) { return sed_m1k(q) < pw ? 1000 : -1000; }
static int sed_isin(int q) { q = sed_m1k(q); return (q < 500 ? 1 : -1) * (4 * (q % 500) * (500 - q % 500) / 250); }
static int sed_cf_shape(int w, int sh, int p)
{
    switch (w) {
    case 0: return sed_isaw(p) + (sed_itri(p) - sed_isaw(p)) * sh / 127;
    case 1: return sed_isq(p, 500 - sh * 450 / 127);
    case 2: return sed_itri(p);
    case 3: {
        int x = sed_isin(p) * (127 + 3 * sh) / 127, m = ((x + 1000) % 4000 + 4000) % 4000;
        return m < 2000 ? m - 1000 : 3000 - m;
    }
    case 4: return sed_isq(p, 500 - 210 * sh / 127);
    case 5: {
        int W[5], i = sh / 24, f = sh % 24;
        if (sh >= 96) return sed_isq(p, 500 - (sh - 96) * 450 / 31);
        W[0] = sed_isin(p - 500); W[1] = sed_itri(p - 750); W[2] = sed_isaw(p); W[3] = -sed_isaw(p + 500); W[4] = sed_isq(p, 500);
        return W[i] + (W[i + 1] - W[i]) * f / 24;
    }
    default: return 0;
    }
}
static uint32_t sed_cf_ratio(int k) { return sed_exp2_q16(sed_cf(KIT_CF_OSC(k, KIT_CF_COARSE)) * 256 / 12); }
static int sed_cf_phase(int q, uint32_t r) { return (int)((uint32_t)(q * 2) * r >> 16); }
static int sed_cf_sample(int k, int q, int i)   /* oscillator k (0..3) at q (0..1000 across two cycles of the note) */
{
    int w = preset_cf_wave_of(track, k), sh = sed_cf(KIT_CF_OSC(k, KIT_CF_SHAPE)), lk = sed_cf(KIT_CF_OSC(k, KIT_CF_LEVEL)), lv, v;
    if (lk <= 0 || w < 0) return 0;
    lv = 250 + 750 * lk / 127;
    if (w == 6) v = sed_pnoise(i) * 4 / 5;
    else if (w == 7) {                          /* BROWN: smoothed to its TONE */
        int a = 40 + 400 * sh / 127, y = 0, j;
        for (j = i > 80 ? i - 80 : 0; j <= i; j++) y += (sed_pnoise(j) - y) * a / 1000;
        v = y * (2300 + 3000 * (440 - a) / 400) / 1000;
        v = v > 1000 ? 1000 : v < -1000 ? -1000 : v;
    } else if (w == 8) {                        /* VINYL: clicks as dense as its CRACKLE */
        int th = 254 - sh / 9, n = (int)((uint32_t)i * 2654435761u % 256u), m = sed_pnoise(i * 3);
        v = n > th ? (sed_pnoise(i * 7) > 0 ? 1 : -1) * (400 + 600 * (m < 0 ? -m : m) / 1000) : sed_pnoise(i) / 25;
    } else {
        uint32_t r = sed_cf_ratio(k);
        int p = sed_cf_phase(q, r);
        if (k == 1 && sed_cf(KIT_CF_SYNC2) > 0) {   /* OSC 2 starts again at each cycle of OSC 1 */
            uint32_t r1 = sed_cf_ratio(0);
            p = sed_cf_phase(q, r1) % 1000 * (int)(r >> 8) / (int)(r1 >> 8);
        }
        v = sed_cf_shape(w, sh, p);
        if (k == 3 && sed_cf(KIT_CF_RING4) > 0) {   /* OSC 4 x OSC 3 */
            int w3 = preset_cf_wave_of(track, 2);
            v = v * sed_cf_shape(w3 < 6 ? w3 : 9, sed_cf(KIT_CF_OSC(2, KIT_CF_SHAPE)), sed_cf_phase(q, sed_cf_ratio(2))) / 1000;
        }
    }
    return v * lv / 1000;
}
static int sed_cf_mix_at(int i, int later)
{
    static const int8_t spread[4] = { -3, 3, -1, 1 };
    int k, s = 0, det = sed_cf(KIT_CF_DETUNE);
    for (k = 0; k < 4; k++) s += sed_cf_sample(k, sed_m1k(i * 5 + (later ? spread[k] * det * 20 / 3 : 0)), i);
    s = s * 3 / 5;
    return s > 1000 ? 1000 : s < -1000 ? -1000 : s;
}
static void sed_cf_line(int k, int mix, kit_color_t color)   /* k: an oscillator, or mix 1 (now) / 2 (a moment later) */
{
    int i, last = 94;
    for (i = 0; i <= 200; i++) {
        int y = 94 - (mix ? sed_cf_mix_at(i, mix == 2) : sed_cf_sample(k, i * 5, i)) * 54 / 1000;
        if (i) kit_line(8 + 224 * (i - 1) / 200, last, 8 + 224 * i / 200, y, color);
        last = y;
    }
}
static void sed_draw_cf(kit_color_t color)
{
    int k = sed_page - SED_CF_OSC1, j;
    if (k == 4) {
        int sp = sed_cf(KIT_CF_SPREAD);
        if (sed_cf(KIT_CF_DETUNE) > 0) sed_cf_line(0, 2, sed_blend(108, 115, 134, 70));
        sed_cf_line(0, 1, color);
        kit_rect(119, 145, 3, 5, color);
        if (sp > 0) {
            int d = sp * 104 / 127;
            kit_rect(119 - d, 145, 3, 5, FX_INK);
            kit_rect(119 + d, 145, 3, 5, FX_INK);
            kit_line(120 - d, 147, 120 + d, 147, FX_DIM);
        }
        return;
    }
    if (k == 1 && sed_cf(KIT_CF_SYNC2) > 0) {   /* the ticks: each cycle of OSC 1 */
        uint32_t r1 = sed_cf_ratio(0);
        for (j = 1;; j++) {
            int x = 8 + (int)(224u * (uint32_t)j * 32768u / r1);
            if (x >= 232) break;
            kit_line(x, 38, x, 150, FX_GRID);
        }
    }
    for (j = 0; j < 4; j++)
        if (j != k && preset_cf_wave_of(track, j) < 6) sed_cf_line(j, 0, sed_blend(108, 115, 134, 45));
    sed_cf_line(k, 0, color);
}

#include "sednative.c"

static const char *sed_native_title(const char *t)   /* the lab's page names */
{
    static const char *const from[] = { "FLT", "PHS", "MOTN", "SRC" }, *const to[] = { "FILTER", "PHASE", "MOTION", "SOURCE" };
    int i;
    for (i = 0; t && i < 4; i++) if (sed_eq(t, from[i])) return to[i];
    return t;
}

static void sound_edit_draw(void)
{
    static const char *const names[] = { "", "", "SAMPLE", "OSC", "DCO", "SUB", "OSC 1", "OSC 2", "SYNC", "OSC 1", "OSC 2", "OSC 3", "OSC 4", "MIX", "OSC MIX", "OSC 1", "OSC 2", "FILTER", "F.ENV", "A.ENV", "VOICE", "ANALOG", "LFO", "LFO", "MOD", "VOCODER  VOICE", "VOCODER  WORDS", "VOCODER  TONE" };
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
    static const char *const own_lfo_labels[] = { "RATE", "PITCH", "CUTOFF", "DELAY" };
    static const char *const lfo_labels[] = { "RATE", "DEPTH", "TARGET", "WAVE" };
    static const char *const mod_labels[] = { "MOD > 1", "AMOUNT 1", "MOD > 2", "AMOUNT 2" };
    static const kit_color_t knob_colors[] = { KIT_RGB(255, 107, 107), KIT_RGB(255, 209, 102), FX_CYAN, KIT_RGB(199, 155, 255) };
    static const kit_color_t page_colors[] = { FX_CYAN, KIT_RGB(255, 179, 71), KIT_RGB(245, 215, 110), KIT_RGB(111, 183, 255), KIT_RGB(111, 183, 255), FX_ROOM,
        KIT_RGB(111, 183, 255), FX_ROOM, KIT_RGB(127, 227, 208), KIT_RGB(111, 183, 255), KIT_RGB(154, 208, 255), KIT_RGB(127, 227, 208),
        KIT_RGB(182, 240, 138), KIT_RGB(255, 158, 203), FX_CYAN, FX_CYAN, KIT_RGB(199, 155, 255), KIT_RGB(255, 179, 71),
        KIT_RGB(255, 209, 102), KIT_RGB(126, 224, 138), KIT_RGB(199, 155, 255), KIT_RGB(255, 158, 203), KIT_RGB(127, 227, 208), FX_CYAN, KIT_RGB(255, 158, 203),
        KIT_RGB(199, 155, 255), KIT_RGB(199, 155, 255), KIT_RGB(199, 155, 255) };
    kit_sound_osc_t osc;
    kit_sound_filter_t filter;
#if FM1_FEAT_SCRATCH
    if (is_scratch()) { sp_draw_feel(); return; }   /* SCRATCH: FEEL (D-370) */
#endif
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
    static const char *const *const page_labels[] = { 0, 0, 0, osc_labels, sed_juno_labels, sed_juno_labels + 4, sed_obv_labels, sed_obv_labels + 4,
        sed_obv_labels + 8, 0, 0, 0, 0, 0, bs2_labels, bs2_tune_labels, bs2_tune_labels, filter_labels, env_labels, env_labels, voice_labels,
        sed_obv_labels + 12, own_lfo_labels, lfo_labels, mod_labels, 0, 0, 0 };
    static const char *const juno_voice_labels[] = { "MODE", "GLIDE", "BEND", "BEND CUT" };
    const char *const *labels = obv_voice ? obv_labels : juno_voice ? juno_voice_labels : page_labels[sed_page];
    int native = sed_page == SED_NATIVE1 || sed_page == SED_NATIVE2;
    const char *page = native ? sed_native_title(kit_native_page(engine, sed_page)) :
                       sed_page == SED_AENV && engine == KIT_ENGINE_JUNO ? "ENV" :
                       sed_page == SED_LFO && engine == KIT_ENGINE_JUNO ? "LFO 2" : names[sed_page];
    kit_color_t color = native ? sn_page_color(engine, sed_page) : page_colors[sed_page];
    char user_name[PRESET_NAME_MAX + 1];
    const char *preset = preset_track_name(track, user_name);
    kit_clear(FX_BG);
    if (preset == user_name)
        sb_fit(title, preset, 220 - kit_text_width(page, KIT_FONT_XSMALL), KIT_FONT_SMALL);
    else
        sb_fit_factory(title, preset, 220 - kit_text_width(page, KIT_FONT_XSMALL), KIT_FONT_SMALL);
    kit_text(6, 4, title, KIT_FONT_SMALL, KIT_ALIGN_LEFT, FX_INK);
    kit_text(234, 7, page, KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, color);
    unsigned pages = sed_page == SED_LFO || sed_page == SED_MOD ? sed_pages() : sed_base_pages();
    pages |= sed_pages() & ((1u << SED_VOC_VOICE) | (1u << SED_VOC_WORDS) | (1u << SED_VOC_TONE));   /* VOCODER's bars too (#355) */
    int count = 0, index = 0;
    for (i = 0; i < SED_NPAGES; i++)
        if (pages & (1u << i)) count++;
    for (int k = 0; k < SED_NPAGES; k++) {
        i = sed_order(k);
        if (!(pages & (1u << i))) continue;
        int start = 6 + (228 * index) / count;
        int end = 6 + (228 * ++index) / count;
        kit_rect(start, 25, end - start - 4, 3, i == sed_page ? color : FX_GRID);
    }
#if FM1_FEAT_VOCODER
    if (vp_shown()) { vp_draw_edit(sed_page - SED_VOC_VOICE, color); return; }   /* #355 */
#endif
    kit_rect_outline(4, 34, 232, 120, 1, FX_GRID);
    if (sed_page == SED_GRAIN_SMP) { sn_draw_grain_smp(); return; }   /* D-303 */
    if (native) {                               /* D-263: the lab's pictures (sednative.c), then the knobs */
        sn_draw(engine, sed_page);
        for (i = 0; i < 4; ++i) {
            kit_native_control_t c;
            int n = 0;
            if (!kit_track_native_of(track, sed_page * 4 + i, &c)) continue;
            int dial = fx_percent(c.value - c.min, c.max - c.min);
            if (c.names && c.format != KIT_NATIVE_ENUM) while (c.names[n]) n++;   /* an engine's own ENUM names have no end mark */
            if (c.format == KIT_NATIVE_ENUM) sb_fit(value, sed_eq(c.names[c.value], "NOT") ? "NOTCH" : c.names[c.value], 56, KIT_FONT_TINY);
            else if (n) sb_fit(value, c.names[(c.value - c.min) * n / (c.max - c.min + 1)], 56, KIT_FONT_TINY);   /* TABLE, DECAY, LENGTH */
            else if (c.format == KIT_NATIVE_PERCENT) cat(cat_int(value, (c.value - c.min) * 100 / (c.max - c.min)), "%");
            else if (c.format == KIT_NATIVE_CUTOFF) sed_hz_text(value, kit_native_cutoff_hz(c.value));
            else {
                const char *u = c.unit ? c.unit : "";
                int v = c.value, sign = (sed_eq(u, "st") || sed_eq(u, "%/s")) && v > 0;   /* D-300: SCAN signed as the lab */
                char *out;
                if (u[0] == '*') { v *= u[1] - '0'; u += 2; }   /* "*2 ms": the value twice, then " ms" (Grain's SIZE) */
                out = cat_int(sign ? cat(value, "+") : value, v);
                if (u[0]) cat(u[0] == '%' || u[0] == '/' || u[0] == ' ' ? out : cat(out, " "), u);
            }
            fx_dial(30 + i * 60, sed_native_label(c.label), value, dial, knob_colors[i]);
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
        kit_bs2_osc_t o1, o2;
        if (!kit_track_bs2_levels_of(track, levels)) return;
        if (kit_track_bs2_osc_of(track, 0, &o1) && kit_track_bs2_osc_of(track, 1, &o2))   /* the two waves, as the lab's OSC */
            sed_plot_waves(bs2_plot_waves[o1.wave], levels[0], bs2_plot_waves[o2.wave], levels[1], o2.cents - o1.cents);
        for (i = 0; i < 4; ++i) {
            int dial = fx_percent(levels[i], 127);
            cat(cat_int(value, dial), "%");
            fx_dial(30 + i * 60, labels[i], value, dial, knob_colors[i]);
        }
        return;
    }
    if (sed_page == SED_OWN_LFO) {
        int v[4];
        for (i = 0; i < 4; ++i)
            if ((v[i] = kit_track_juno_param_of(track, sed_own_param[i])) < 0) return;
        sed_draw_own_lfo(v, knob_colors[1], knob_colors[2]);
        for (i = 0; i < 4; ++i) {
            if (!i) sed_rate_text(value, v[0], (v[0] * 12321 + 500) / 1000);   /* 12000 x 44100 / 2^32 Hz a step */
            else if (!v[i]) cat(value, "OFF");
            else if (i == 3) sed_time_text(value, v[3] * 5200 / 441);
            else cat(cat_int(value, fx_percent(v[i], 127)), "%");
            fx_dial(30 + i * 60, labels[i], value, i ? fx_percent(v[i], 127) : sed_rate_dial(v[0]), knob_colors[i]);
        }
        return;
    }
    if (sed_page == SED_JUNO_DCO || sed_page == SED_JUNO_SUB) {
        int base = (sed_page - SED_JUNO_DCO) * 4;
        if (kit_track_juno_mode_of(track) < 0) return;
        sed_draw_juno(sed_page == SED_JUNO_SUB, color);
        for (i = 0; i < 4; ++i) {
            int control = base + i, v = sed_juno_get(control), max = sed_juno_max[control];
            if (max != 127) cat(value, sed_juno_names[control][v]);
            else if (control != SJ_PWM && !v) cat(value, "OFF");
            else cat(cat_int(value, fx_percent(v, 127)), "%");
            fx_dial(30 + i * 60, labels[i], value, fx_percent(v, max), knob_colors[i]);
        }
        return;
    }
    if ((sed_page >= SED_OBV_OSC1 && sed_page <= SED_OBV_SYNC) || sed_page == SED_OBV_ANALOG) {
        const uint8_t *row = sed_obv_param[sed_obv_row()];
        if (sed_obv(row[0]) < 0) return;
        sed_draw_obv(color);
        for (i = 0; i < 4; ++i) {
            int lo, hi = sed_obv_max(row[i], &lo), v = sed_obv(row[i]);
            sed_obv_text(value, row[i], v);
            fx_dial(30 + i * 60, labels[i], value, fx_percent((v < lo ? lo : v) - lo, hi - lo), knob_colors[i]);
        }
        return;
    }
    if (sed_page >= SED_CF_OSC1 && sed_page <= SED_CF_MIX) {
        static const char *const mix_labels[] = { "SYNC 2>1", "RING 4x3", "DETUNE", "SPREAD" };
        int k = sed_page - SED_CF_OSC1, w = k < 4 ? preset_cf_wave_of(track, k) : 0;
        if (w < 0 || sed_cf(KIT_CF_DETUNE) < 0) return;
        sed_draw_cf(color);
        for (i = 0; i < 4; ++i) {
            const char *label;
            int v, pct;
            value[0] = 0;
            if (k == 4) {
                label = mix_labels[i];
                v = sed_cf(sed_cf_mix[i]);
                pct = fx_percent(v, i < 2 ? 1 : 127);
                if (i < 2) cat(value, v ? "ON" : "OFF");
                else if (!v) cat(value, "OFF");
                else if (i == 2) cat(cat_int(value, (v * 68 * 3 + 512) / 1024), " ct");
                else cat(cat_int(value, (v * 100 + 63) / 127), "%");
            } else if (i == 0) {
                label = "WAVE"; v = w; pct = fx_percent(w, PRESET_CF_NWAVES - 1); cat(value, sed_cf_waves[w]);
            } else if (i == 1) {
                if (!sed_cf_shapes[w]) continue;
                label = sed_cf_shapes[w]; v = sed_cf(KIT_CF_OSC(k, KIT_CF_SHAPE)); pct = fx_percent(v, 127);
                cat(cat_int(value, (v * 100 + 63) / 127), "%");
            } else if (i == 2) {
                label = "LEVEL"; v = sed_cf(KIT_CF_OSC(k, KIT_CF_LEVEL)); pct = fx_percent(v, 127);
                if (!v) cat(value, "OFF"); else cat(cat_int(value, (v * 100 + 63) / 127), "%");
            } else {
                label = "PITCH"; v = sed_cf(KIT_CF_OSC(k, KIT_CF_COARSE)); pct = fx_percent(v + 24, 48);
                cat(cat_int(v > 0 ? cat(value, "+") : value, v), " st");
            }
            fx_dial(30 + i * 60, label, value, pct, knob_colors[i]);
        }
        return;
    }
    if (sed_page == SED_MOD) {
        const sed_mod_t *mod = &sed_mod[track];
        supported = sed_mod_supported(kit_track_engine(track));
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
            values[0] = sed_rate_dial(lfo.rate);
            values[1] = fx_percent(lfo.depth, 127);
            values[2] = fx_percent(lfo.target, KIT_LFO_NTARGETS - 1);
            values[3] = fx_percent(lfo.wave, KIT_LFO_NWAVES - 1);
            sed_draw_lfo(&lfo, color);
        }
    } else if (bs2_voice) {
        int dial = kit_track_bs2_glide_of(track);
        supported = dial >= 0;
        voice_mode = kit_track_bs2_mode_of(track);
        slide = kit_track_bs2_slide_of(track);
        glide = kit_bs2_glide_ms(dial);
        bend = kit_track_bend_range_of(track);
        values[0] = voice_mode == KIT_BS2_LEGATO ? 100 : 0;
        values[1] = fx_percent(dial, 127);
        values[2] = slide == KIT_SLIDE_LEGATO ? 100 : 0;
        values[3] = fx_percent(bend - 1, 11);
        sed_draw_voice(1, glide, bend, color);
    } else if (juno_voice) {
        voice_mode = kit_track_juno_mode_of(track);
        supported = voice_mode >= 0;
        if (!supported) return;
        glide = kit_track_glide_ms(track);
        values[0] = fx_percent(voice_mode, KIT_JUNO_POLY_II);
        values[1] = fx_percent(sed_glide_step(glide), (int)(sizeof sed_glide_times / sizeof sed_glide_times[0]) - 1);
        bend = kit_track_bend_range_of(track);
        values[2] = fx_percent(bend - 1, 11);
        values[3] = fx_percent(kit_track_juno_param_of(track, KIT_JUNO_BEND_CUT), 127);
        sed_draw_voice(voice_mode == KIT_JUNO_MONO ? 1 : 3, glide, bend, color);
    } else if (obv_voice) {
        supported = kit_track_obv_voice_of(track, &obv);
        glide = kit_obv_glide_ms(obv.glide);
        values[0] = fx_percent(obv.mode, KIT_OBV_MONO);
        values[1] = fx_percent(obv.glide, 127);
        values[2] = fx_percent(obv.unison - 1, 5);
        values[3] = fx_percent(obv.detune, 127);
        sed_draw_voice(obv.mode == KIT_OBV_MONO ? 1 : 3, glide, 0, color);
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
            sed_draw_voice(voice_mode == KIT_VMODE_POLY ? 3 : 1, glide, bend, color);
        }
    } else if (envelope) {
        supported = kit_track_envelope_of(track, sed_page == SED_FENV ? KIT_ENV_FILTER : KIT_ENV_AMP, env);
        if (supported) {
            for (i = 0; i < 4; i++) {
                values[i] = fx_percent(env[i], 127);
                if (i != KIT_ENV_SUSTAIN) times[i] = kit_track_envelope_stage_ms(track, i, env[i]);
            }
            sed_draw_env(env, times, color);   /* the Juno's one ADSR: no words, as the lab (the owner, 2026-12-10) */
        }
    } else if (sed_page == SED_FILTER) {
        supported = kit_track_filter_of(track, &filter);
        if (supported) {
            values[0] = fx_percent(filter.cutoff, 127);
            values[1] = fx_percent(filter.resonance, 127);
            values[2] = fx_percent(filter.amount, 127);
            values[3] = fx_percent(filter.keytrack, 127);
            sed_draw_filter(&filter, color);   /* every engine, as the lab (D-218) */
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
        if (obv_voice && ((i == 2 && obv.mode != KIT_OBV_UNISON) ||
                          (i == 3 && obv.mode != KIT_OBV_UNISON && obv.mode != KIT_OBV_DUAL))) continue;
        if (!supported) cat(value, "--");
        else if (sed_page == SED_OSC && i < 2) cat(value, sed_waves[i ? osc.wave2 : osc.wave1]);
        else if (sed_page == SED_OSC && i == 2) cat(cat_int(value, osc.detune), " ct");
        else if (envelope && i != KIT_ENV_SUSTAIN) sed_time_text(value, times[i]);
        else if (sed_page == SED_FILTER && i == 0 && kit_track_cutoff_hz(track, filter.cutoff))
            sed_hz_text(value, kit_track_cutoff_hz(track, filter.cutoff));   /* CUTOFF in Hz, as the lab (D-218) */
        else if (sed_page == SED_FILTER && i == 2 && (engine == KIT_ENGINE_CF_VA || engine == KIT_ENGINE_BS2 || engine == KIT_ENGINE_OBERVAVE)) {
            int amount = (int)filter.amount - 64;
            int percent = amount * 100 / (amount < 0 ? 64 : 63);
            char *out = percent > 0 ? cat(value, "+") : value;
            cat(cat_int(out, percent), "%");
        }
        else if (sed_page == SED_LFO && i == 0) sed_rate_text(value, lfo.rate, kit_track_lfo_centihz(track, lfo.rate));
        else if (sed_page == SED_LFO && i == 2) cat(value, sed_lfo_targets[lfo.target]);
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
        else if (bs2_voice && i == 0) cat(value, voice_mode == KIT_BS2_LEGATO ? "LEGATO" : "MONO");
        else if (voice) {
            if (i == 0) cat(value, juno_voice ? juno_modes[voice_mode] : sed_modes[voice_mode]);
            else if (i == 1 && glide) sed_time_text(value, glide);
            else if (i == 1) cat(value, "OFF");
            else if (juno_voice && i == 3) cat(cat_int(value, values[3]), "%");
            else if (juno_voice) cat(cat_int(value, bend), " st");
            else if (i == 2) cat(value, slide == KIT_SLIDE_LEGATO ? "LEGATO" : "ALWAYS");
            else cat(cat_int(value, bend), " st");
        }
        else cat(cat_int(value, values[i]), "%");
        fx_dial(30 + i * 60, labels[i], value, values[i], supported ? knob_colors[i] : FX_DIM);
    }
}
