/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit's Juno-106: FM-106's engine (https://github.com/PatttF/fm-106 at 48ca1b6, GPL-3.0-only; fm1kit/src/juno/),
 * one instance a track that plays it, with the owner's 28 picks (juno/juno_bank.h) (ST-71b, D-090). FM-106 runs one
 * Juno on both cores with an effects chain; here each track's Juno renders its voices on the audio core, each voice
 * scaled by its velocity (the Juno has none; on the FM-1 the velocity also carries the track's level), then FM-106's
 * own HPF, VCA law and BBD chorus, its two sides summed to the mono mix. FM-106's arpeggiator, step sequencer and
 * insert effects are not used (ARP is the kit's, D-088; the effects bus is ST-69). Its own translation unit: the
 * engine's floats and names stay here. engines.c is the only caller (kit__juno_*), under the kit's lock. */
#include <stdint.h>
#include "kit_internal.h"

#define FM106_RAM_FUNC
#define FM106_NUM_VOICES 5u                     /* five a track (the owner: "at least 4 or 5", a Cm7 and its bass): a voice costs ~10 % of the CPU (D-090) */
#define FM106_LEAN                              /* no insert FX, Dimension, reverb, FM-106 audio ISR: the kit has its own bus (ST-69) */
#define JUNO_TRACKS KIT_NTRACKS
#define JUNO_KNEE 40000                         /* and above it 4:1, as FMini (engines.c FM_KNEE) */
#define JUNO_GAIN 12                            /* FM-106's output (its headroom is for six voices at 16 bits) to the kit's
                                                 * mix: one note as loud as the other engines' (D-090) */
static inline void fm1_irq_off(void) {}         /* (engines.c holds the kit's lock) */
static inline void fm1_irq_on(void) {}
static inline uint32_t fm1_ticks(void) { return 0; }
#include "juno/fm106_presets.h"
#include "juno/juno_bank.h"                     /* JUNO_N, JUNO_PICKS: tools/gen_juno.py */
#include "juno/fm106_engine.h"

/* Init Juno, issue #10: saw, open low-pass, shared ADSR and dry Poly I. */
static const fm106_preset_t jn_init = {
    .name = "Init Juno",
    .p = {
        [9] = 1,    /* neutral high-pass */
        [10] = 127, /* low-pass cutoff */
        [15] = 110, /* VCA level */
        [16] = 4, [17] = 42, [18] = 96, [19] = 20, /* ADSR */
        [24] = 1,   /* saw on */
        [29] = 1,   /* normal octave */
    },
};

/* D-296 (#166): the Juno's state (6.6 KB) for two tracks, not for each: a track that plays a Juno borrows a slot and gives it
 * back when it plays something else; with both slots taken, a third track's Juno stays silent (kit__juno_select: 0). */
#define JUNO_SLOTS 2
static fm106_engine_t jn_eng[JUNO_SLOTS] KIT_BIG;
static uint8_t jn_slot[JUNO_TRACKS];            /* the track's slot + 1; 0: none */
#define JS(t) jn_slot[t]
static uint8_t jn_on[JUNO_TRACKS];             /* the track plays a Juno */
static uint16_t jn_quiet[JUNO_TRACKS];         /* samples since its last voice ended (the chorus's tail done: no work) */
static uint8_t jn_preset[JUNO_TRACKS];          /* the preset it plays */
static int32_t jn_tmp[256];

static int okj(int t) { return t >= 0 && t < JUNO_TRACKS; }

#ifndef FM1_ENGINE_OFF_MASK
#define FM1_ENGINE_OFF_MASK 0u
#endif
#define JN_IN (!(FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_JUNO)))   /* a variant without the Juno (D-252): every call below
                                                                       folds to "not on", so the linker leaves it all out */
int kit__juno_npresets(void) { return JUNO_N; }
const char *kit__juno_preset_name(int p)
{
    static char nm[16];
    const char *s;
    int k = 0;
    if (p == KIT__INIT_PRESET) return jn_init.name;
    if (p < 0 || p >= JUNO_N) return "?";
    s = JUNO_PICKS[p].name;
    if (s[0] && s[1] && s[2] && s[3] == ' ') s += 4;   /* "A11 Brass": the bank's number off */
    while (s[k] && k < 15) { nm[k] = s[k]; k++; }
    while (k > 0 && nm[k - 1] == ' ') k--;      /* and the spaces after ("Orchestral ") */
    nm[k] = 0;
    return nm;
}

int kit__juno_select(int t, int p)              /* p < 0: the track plays no Juno; 0: no slot was free (D-296) */
{
    int k, u;
    if (!okj(t)) return 0;
    jn_on[t] = 0;
    if (p != KIT__INIT_PRESET && (p < 0 || p >= JUNO_N)) { jn_slot[t] = 0; return 1; }
    for (k = 1; !jn_slot[t] && k <= JUNO_SLOTS; k++) {   /* a slot no other track holds */
        for (u = 0; u < JUNO_TRACKS && (u == t || jn_slot[u] != k); u++) {}
        if (u == JUNO_TRACKS) jn_slot[t] = (uint8_t)k;
    }
    if (!jn_slot[t]) return 0;
    fm106_engine_init(&jn_eng[JS(t) - 1]);
    if (p == KIT__INIT_PRESET) fm106_load_patch(&jn_eng[JS(t) - 1], (uint32_t)p, &jn_init);
    else fm106_load_preset(&jn_eng[JS(t) - 1], (uint32_t)p);
    jn_eng[JS(t) - 1].bender_dco = 0;                   /* the kit bends the DCOs by its BEND range (jn_render); the bender moves VCF only */
    jn_preset[t] = (uint8_t)p;
    jn_on[t] = 1;
    return 1;
}

int kit__juno_on(int t) { return JN_IN && okj(t) && jn_on[t]; }
/* #351: the BBD chorus on (I, II or both): the voice guard counts the track's chorus only then (D-356) */
int kit__juno_chorus_on(int t) { return JN_IN && okj(t) && jn_on[t] && jn_eng[JS(t) - 1].chorus.mode != FM106_CHORUS_OFF; }
#define kit__juno_on(t) (JN_IN && kit__juno_on(t))

enum { JN_ENV_ATTACK = 16 };                   /* D, S and R follow in the native table */

int kit__juno_envelope_of(int t, uint8_t values[4])
{
    int i;
    if (!values || !kit__juno_on(t)) return 0;
    for (i = 0; i < 4; i++) values[i] = fm106_param_get(&jn_eng[JS(t) - 1], JN_ENV_ATTACK + i);
    return 1;
}

int kit__juno_envelope(int t, int control, int value)
{
    uint32_t lock;
    if (!kit__juno_on(t)) return 0;
    lock = kit__lock();
    fm106_param_set(&jn_eng[JS(t) - 1], JN_ENV_ATTACK + control, value);
    kit__unlock(lock);
    return 1;
}

int kit__juno_envelope_ms(int control, int dial)
{
    unsigned ticks = 0;
    if (control == KIT_ENV_ATTACK) {
        unsigned step = FM106_ENV_ATK[dial];
        if (step == FM106_ENV_MAX) return 0;    /* attack switches immediately to decay */
        ticks = (FM106_ENV_MAX + step - 1) / step;
    } else {
        unsigned level = FM106_ENV_MAX;
        /* Nominal time constant, measured with the native decay arithmetic. */
        while (level > 6027u) {
            level = fm106_adsr_calc_decay(level, FM106_ENV_DEC_REL[dial]);
            ticks++;
        }
    }
    return (ticks * 4234u + 500) / 1000;       /* firmware envelope tick, in microseconds */
}

int kit__juno_motion_of(int t, kit_sound_motion_t *motion)
{
    const fm106_voice_t *latest = 0;
    uint32_t lock;
    int i;
    if (!motion || !kit__juno_on(t)) return 0;
    lock = kit__lock();
    for (i = 0; i < FM106_NUM_VOICES; i++) {
        const fm106_voice_t *v = &jn_eng[JS(t) - 1].voice[i];
        if (v->adsr.stage != FM106_ENV_IDLE && (!latest || (int32_t)(v->age - latest->age) > 0)) latest = v;
    }
    if (latest) {
        uint8_t stage = latest->adsr.stage == FM106_ENV_RELEASE ? 3 :
                        latest->adsr.stage == FM106_ENV_ATTACK ? 1 : 2;
        uint8_t level = latest->adsr.env14 >> 7;
        *motion = (kit_sound_motion_t){stage, level, stage, level, 0};
    }
    kit__unlock(lock);
    return latest != 0;
}

/* Native FM-106 parameter IDs for EDIT FILTER. */
enum { JN_FILTER_CUTOFF = 10, JN_FILTER_RESONANCE = 11, JN_FILTER_ENV_AMOUNT = 12, JN_FILTER_KEY_TRACK = 14 };

int kit__juno_filter_of(int t, kit_sound_filter_t *filter)
{
    const fm106_engine_t *e;
    if (!kit__juno_on(t) || !filter) return 0;
    e = &jn_eng[JS(t) - 1];
    *filter = (kit_sound_filter_t){fm106_param_get(e, JN_FILTER_CUTOFF), fm106_param_get(e, JN_FILTER_RESONANCE),
                                   fm106_param_get(e, JN_FILTER_ENV_AMOUNT), fm106_param_get(e, JN_FILTER_KEY_TRACK)};
    return 1;
}

int kit__juno_filter(int t, const kit_sound_filter_t *filter)
{
    fm106_engine_t *e;
    uint32_t lock;
    if (!kit__juno_on(t) || !filter) return 0;
    lock = kit__lock();
    e = &jn_eng[JS(t) - 1];
    fm106_param_set(e, JN_FILTER_CUTOFF, filter->cutoff > 127 ? 127 : filter->cutoff);
    fm106_param_set(e, JN_FILTER_RESONANCE, filter->resonance > 127 ? 127 : filter->resonance);
    fm106_param_set(e, JN_FILTER_ENV_AMOUNT, filter->amount > 127 ? 127 : filter->amount);
    fm106_param_set(e, JN_FILTER_KEY_TRACK, filter->keytrack > 127 ? 127 : filter->keytrack);
    kit__unlock(lock);
    return 1;
}

unsigned kit__juno_cutoff_bin(int cutoff)
{
    unsigned g = fm106_vcf_g1((unsigned)(cutoff < 0 ? 0 : cutoff > 127 ? 127 : cutoff) * 32u);
    unsigned tangent, angle;
    if (g >= 9600) return 129u * 256;             /* at or above the spectrum's Nyquist frequency */
    /* Invert the ladder coefficient g = tan(w)/(1+tan(w)) for w <= pi/8. */
    tangent = g * 4096 / (32767 - g);
    angle = tangent * 4096 / (4096 + (tangent * tangent >> 12) * 28 / 100);
    return angle * 2608 >> 7;                    /* w in Q12 to spectrum bin in Q8 */
}

KIT_SMALL KIT_SMALL void kit__juno_note_on(int t, int note, int vel)
{
    if (!kit__juno_on(t) || note < 0 || note > 127) return;
    fm106_key_on(&jn_eng[JS(t) - 1], (uint32_t)note, (uint32_t)(vel < 1 ? 1 : vel));
}
int kit_track_juno_mode_of(int t)
{
    return kit__juno_on(t) ? jn_eng[JS(t) - 1].voice_mode : -1;
}

int kit_track_juno_mode(int t, int mode)
{
    if (!kit__juno_on(t) || (unsigned)mode >= KIT_JUNO_NMODES) return 0;
    uint32_t lock = kit__lock();
    fm106_set_voice_mode(&jn_eng[JS(t) - 1], (uint8_t)mode);
    kit__unlock(lock);
    return 1;
}

int kit_track_juno_glide(int t, int ms)
{
    if (!kit__juno_on(t)) return 0;
    uint32_t lock = kit__lock();
    if (ms < 0) ms = 0;
    if (ms > 2000) ms = 2000;
    /* Use the native DCO slew, with the time to cover about 99% of the transition. */
    jn_eng[JS(t) - 1].panel_glide_coef = ms ? 4605.0f / (ms * (float)KIT_FS + 2302.5f) : 0.0f;
    if (!ms)
        for (unsigned i = 0; i < FM106_NUM_VOICES; ++i) {
            jn_eng[JS(t) - 1].voice[i].gliding = 0;
            jn_eng[JS(t) - 1].voice[i].curr_inc = jn_eng[JS(t) - 1].voice[i].base_inc;
        }
    kit_track_voice(t, KIT_VMODE_POLY, ms, KIT_SLIDE_ALWAYS);
    kit__unlock(lock);
    return 1;
}

/* the panel's FM-106 parameters Sound Edit reaches (D-243): the index, its largest value */
static int jn_param_max(int param)
{
    switch (param) {
    case KIT_JUNO_LFO_RATE: return KIT_LFO_SYNC + KIT_LFO_NSYNC - 1;
    case KIT_JUNO_LFO_DELAY: case KIT_JUNO_LFO_PITCH: case KIT_JUNO_LFO_CUT:
    case KIT_JUNO_BEND_CUT: case KIT_JUNO_PWM: case KIT_JUNO_SUB: case KIT_JUNO_NOISE: return 127;
    case KIT_JUNO_HPF: return 3;
    case KIT_JUNO_RANGE: return 2;
    case KIT_JUNO_PULSE: case KIT_JUNO_SAW: case KIT_JUNO_SUB_ON: case KIT_JUNO_CHORUS_I: case KIT_JUNO_CHORUS_II:
    case KIT_JUNO_PWM_MANUAL: return 1;
    default: return -1;
    }
}

int kit_track_juno_param_of(int t, int param)
{
    if (!kit__juno_on(t) || jn_param_max(param) < 0) return -1;
    return fm106_param_get(&jn_eng[JS(t) - 1], (uint8_t)param);
}

int kit_track_juno_param(int t, int param, int value)
{
    int max = jn_param_max(param);
    uint32_t lock;
    if (!kit__juno_on(t) || max < 0) return 0;
    if (value < 0) value = 0;
    if (value > max) value = max;
    lock = kit__lock();
    fm106_param_set(&jn_eng[JS(t) - 1], (uint8_t)param, (uint8_t)value);
    kit__unlock(lock);
    return 1;
}

int kit_juno_lfo_phase(int t) { return kit__juno_on(t) ? (int)(jn_eng[JS(t) - 1].lfo_ph >> 24) : 0; }

KIT_SMALL void kit__juno_note_glide(int t, int note, int vel, int from16)
{
    fm106_engine_t *e;
    uint32_t before;
    int was_mono;
    if (!kit__juno_on(t)) return;
    e = &jn_eng[JS(t) - 1];
    before = e->age_counter;
    was_mono = e->voice_mode == FM106_MODE_MONO && e->mono_note >= 0;
    kit__juno_note_on(t, note, vel);
    if (!e->panel_glide_coef || from16 < 0 || was_mono) return;
    for (unsigned i = 0; i < FM106_NUM_VOICES; ++i) {
        fm106_voice_t *v = &e->voice[i];
        if (!v->gate || v->note != note || (int32_t)(v->age - before) <= 0) continue;
        v->curr_inc = e->voice_mode == FM106_MODE_MONO ?
                      fm106_calc_unison_inc((uint32_t)from16 / 16, 0, e->dco_range, i) :
                      fm106_calc_inc((uint32_t)from16 / 16, 0, e->dco_range);
        v->gliding = v->curr_inc != v->base_inc;
    }
}

void kit__juno_note_off(int t, int note)
{
    if (!kit__juno_on(t) || note < 0 || note > 127) return;
    fm106_key_off(&jn_eng[JS(t) - 1], (uint32_t)note);
}
void kit__juno_all_off(int t)
{
    uint32_t n;
    if (!kit__juno_on(t)) return;
    for (n = 0; n < 128u; n++) if (fm106_bit_get(jn_eng[JS(t) - 1].keys_down, n)) fm106_key_off(&jn_eng[JS(t) - 1], n);
    for (n = 0; n < FM106_NUM_VOICES; n++) if (jn_eng[JS(t) - 1].voice[n].gate) fm106_note_off(&jn_eng[JS(t) - 1], jn_eng[JS(t) - 1].voice[n].note);
}

static int jn_sounding(const fm106_voice_t *v) { return !(v->adsr.stage == FM106_ENV_IDLE && !v->gate && v->vca_slew <= 10); }

int kit__juno_nactive(int t)
{
    uint32_t i;
    int n = 0;
    if (!kit__juno_on(t)) return 0;
    for (i = 0; i < FM106_NUM_VOICES; i++) n += jn_sounding(&jn_eng[JS(t) - 1].voice[i]);
    return n;
}
int kit__juno_nreleasing(int t)
{
    uint32_t i;
    int n = 0;
    if (!kit__juno_on(t)) return 0;
    for (i = 0; i < FM106_NUM_VOICES; i++) n += jn_sounding(&jn_eng[JS(t) - 1].voice[i]) && !jn_eng[JS(t) - 1].voice[i].gate;
    return n;
}
int kit__juno_has(int t, int note)
{
    uint32_t i;
    if (!kit__juno_on(t)) return 0;
    for (i = 0; i < FM106_NUM_VOICES; i++) if (jn_eng[JS(t) - 1].voice[i].gate && jn_eng[JS(t) - 1].voice[i].note == note) return 1;
    return 0;
}
int kit__juno_steal(int t)                      /* silence one voice: a releasing one, else the oldest */
{
    fm106_voice_t *best = 0;
    uint32_t i;
    if (!kit__juno_on(t)) return 0;
    for (i = 0; i < FM106_NUM_VOICES; i++) {
        fm106_voice_t *v = &jn_eng[JS(t) - 1].voice[i];
        if (!jn_sounding(v)) continue;
        if (!best || (!v->gate && best->gate) || (v->gate == best->gate && v->age < best->age)) best = v;
    }
    if (!best) return 0;
    best->gate = 0;
    best->adsr.stage = FM106_ENV_IDLE;
    best->vca_slew = 0;
    return 1;
}

/* adds n samples (n <= 256) of track t's Juno into mix */
static inline int32_t jn_lfo_triangle(uint32_t phase)
{
    int32_t triangle = (int32_t)(phase >> 16) - 32768;
    if (triangle < 0) triangle = -triangle;
    return (int16_t)((triangle - 16384) * 2);
}

static void jn_lfo(int t, fm106_engine_t *e, uint32_t n)
{
    const uint32_t ramp_samples = 11025u;
    uint32_t i, vi, phase = e->lfo_ph, step = (uint32_t)e->lfo_rate * 12000u;
    uint32_t delay = (uint32_t)e->lfo_delay * 520u, timer = e->lfo_delay_timer;
    int keys = 0;
    if (e->lfo_rate >= KIT_LFO_SYNC) phase = kit__lfo_sync(t, e->lfo_rate, 0, &step);   /* a note length (D-475) */
    if (delay) {
        keys = (e->keys_down[0] | e->keys_down[1] | e->keys_down[2] | e->keys_down[3]) != 0;
        for (vi = 0; vi < FM106_NUM_VOICES && !keys; vi++) if (e->voice[vi].gate) keys = 1;
    }
    if (!delay) {
        for (i = 0; i < n; i++) {
            phase += step;
            g_lfo_buf[i] = (int16_t)jn_lfo_triangle(phase);
        }
    } else if (!keys) {
        phase += step * n;
        for (i = 0; i < n; i++) g_lfo_buf[i] = 0;
    } else if (timer >= delay + ramp_samples) {
        for (i = 0; i < n; i++) {
            phase += step;
            g_lfo_buf[i] = (int16_t)((jn_lfo_triangle(phase) * 32767) >> 15);
        }
        e->lfo_delay_timer = timer > UINT32_MAX - n ? UINT32_MAX : timer + n;
    } else {
        for (i = 0; i < n; i++, timer++) {
            int32_t amp = timer < delay ? 0 : timer < delay + ramp_samples
                ? (int32_t)(((timer - delay) * 194783u) >> 16) : 32767;
            phase += step;
            g_lfo_buf[i] = (int16_t)((jn_lfo_triangle(phase) * amp) >> 15);
        }
        e->lfo_delay_timer = timer;
    }
    e->lfo_ph = phase;
    e->lfo_val = g_lfo_buf[n - 1];
}

/* the track's pitch (1/16 semitones: the bend, the MOD wheel's vibrato, TUNE) as a factor: 2^(p/192), within 0.02 cent */
static float jn_pitch_mul(int p)
{
    int o = p >= 0 ? p / 192 : -((191 - p) / 192);
    float x = (float)(p - o * 192) * (1.0f / 192.0f);
    float m = 1.0f + x * (0.69293157f + x * (0.24170964f + x * (0.05166722f + x * 0.0136766f)));
    for (; o > 0; --o) m *= 2.0f;
    for (; o < 0; ++o) m *= 0.5f;
    return m;
}
/* the second core's share (D-247): the voices in jn_job.mask into jn_mix1, with their own scratch; it reads the
 * engine's settings and the LFO block (set before it is handed over) and writes only those voices */
static struct { fm106_engine_t *e; uint32_t mask, n; } jn_job;
static int32_t jn_tmp1[KIT_BLOCK], jn_mix1[KIT_BLOCK];   /* (the render calls a block at a time: the RAM is full) */
/* the voice render lives in RAM (FM106_VOICE_FUNC): out of reach of a direct call from flash, so through a pointer,
 * as the engine's own two-core build does (g_render_voice_fn) */
static void (*const volatile jn_voice)(fm106_engine_t *, uint32_t, int32_t *, uint32_t, int) = fm106_render_voice_ex;
static void jn_voices(uint32_t arg)
{
    fm106_engine_t *e = jn_job.e;
    uint32_t vi, i, n = jn_job.n, first = 1;
    (void)arg;
    for (vi = 0; vi < FM106_NUM_VOICES; vi++)
        if (jn_job.mask >> vi & 1u) {
            fm106_voice_t *v = &e->voice[vi];
            int32_t vel = v->vel ? v->vel : 100;
            jn_voice(e, vi, jn_tmp1, n, 0);
            if (first) for (i = 0; i < n; i++) jn_mix1[i] = (jn_tmp1[i] >> 7) * vel;
            else for (i = 0; i < n; i++) jn_mix1[i] += (jn_tmp1[i] >> 7) * vel;
            first = 0;
        }
}
static void jn_render(int t, int32_t *mix, int32_t *sd, int n)
{
    fm106_engine_t *e = &jn_eng[JS(t) - 1];             /* the caller checked kit__juno_on(t): the track holds a slot */
    uint32_t i, vi, any = 0;
    int capture = kit__spectrum_wants(t);
    float vca_scale;
    int pb = kit__track_pitch(t) + kit__eng_edit_pitch(t);
    e->pitch_bend_val = (int16_t)kit__track_bend_raw(t);   /* BEND CUT (p[1]) follows the wheel */
    e->pitch_mul = pb ? jn_pitch_mul(pb) : 0.0f;
    jn_lfo(t, e, (uint32_t)n);
    for (vi = 0; vi < FM106_NUM_VOICES && !any; vi++) any = jn_sounding(&e->voice[vi]);
    if (!any) {                                 /* silent: once the chorus's and HPF's tails are out (~0.1 s), nothing to do */
        if (jn_quiet[t] >= 4096u) {
            if (capture) kit__spectrum_capture(0, n);
            return;
        }
        jn_quiet[t] = (uint16_t)(jn_quiet[t] + (uint32_t)n);
    } else
        jn_quiet[t] = 0;
    {   /* the sounding voices: the second half of them on the second core (D-247), the rest here, each at its
         * velocity; the two sums are added (integers: the same samples as one core in any order) */
        uint32_t sounding = 0, k = 0, half, n2 = 0, handed;
        for (vi = 0; vi < FM106_NUM_VOICES; vi++) {
            if (jn_sounding(&e->voice[vi])) { sounding |= 1u << vi; k++; }
            else e->voice[vi].vca_slew = 0;
        }
        half = k >= 2u && n <= KIT_BLOCK && kit__core2_on() ? (k + 1u) / 2u : 0u;   /* (one voice: not worth the
                                                 * hand-over; one core: all here, as before) */
        jn_job.mask = 0;
        for (vi = FM106_NUM_VOICES; vi-- > 0 && n2 < half;)
            if (sounding >> vi & 1u) { jn_job.mask |= 1u << vi; n2++; }
        jn_job.e = e;
        jn_job.n = (uint32_t)n;
        handed = jn_job.mask && kit__core2_run(jn_voices, 0);
        any = 0;
        for (vi = 0; vi < FM106_NUM_VOICES; vi++)
            if ((sounding & ~jn_job.mask) >> vi & 1u) {
                fm106_voice_t *v = &e->voice[vi];
                int32_t vel = v->vel ? v->vel : 100;
                jn_voice(e, vi, jn_tmp, (uint32_t)n, 0);
                if (any) {
                    for (i = 0; i < (uint32_t)n; i++) g_mix0[i] += (jn_tmp[i] >> 7) * vel;
                } else {
                    /* The first voice initializes the mix. The post stage uses zero when no voice sounds. */
                    for (i = 0; i < (uint32_t)n; i++) g_mix0[i] = (jn_tmp[i] >> 7) * vel;
                }
                any = 1;
            }
        if (jn_job.mask) {
            if (!handed || kit__core2_wait() != 0)
                jn_voices(0);                   /* not handed over, or dropped (one core from now on): here */
            if (any)
                for (i = 0; i < (uint32_t)n; i++) g_mix0[i] += jn_mix1[i];
            else
                for (i = 0; i < (uint32_t)n; i++) g_mix0[i] = jn_mix1[i];
            any = 1;
        }
    }
    vca_scale = (float)FM106_VCA_LAW[e->vca_level > 127u ? 127u : e->vca_level] * (1.0f / 4096.0f);
    for (i = 0; i < (uint32_t)n; i++) {         /* FM-106's post: headroom, HPF, VCA, the BBD chorus (mono here) */
        int32_t sum = any ? (g_mix0[i] * 3) >> 6 : 0, h, a, sl, sr, o;
        h = fm106_hpf_process(&e->hpf, sum);
        a = (int32_t)((float)h * vca_scale);
        fm106_chorus_process(&e->chorus, a, &sl, &sr);
        o = ((sl >> 1) + (sr >> 1)) * JUNO_GAIN;
        if (sd) sd[i] += ((sl >> 1) - (sr >> 1)) * JUNO_GAIN;   /* D-420: the BBD chorus's two sides, as FM-106 has them */
        if (o > JUNO_KNEE) o = JUNO_KNEE + ((o - JUNO_KNEE) >> 2);           /* FMini's 4:1 knee (D-086) */
        else if (o < -JUNO_KNEE) o = -JUNO_KNEE + ((o + JUNO_KNEE) >> 2);
        mix[i] += o;
        if (capture) jn_tmp[i] = o;
    }
    if (capture) kit__spectrum_capture(jn_tmp, n);
}

/* adds n samples of track t's Juno into mix, in FM-106's blocks of at most 256 */
KIT_HOT void kit__juno_render(int t, int32_t *mix, int n)
{
    int32_t *sd = kit__side_dst[t];             /* D-420: the side, when the track has one (no FX on it) */
    if (!kit__juno_on(t)) return;
    if (sd) kit__side_got[t] = 1;
    for (; n > 0; n -= 256, mix += 256, sd = sd ? sd + 256 : 0) jn_render(t, mix, sd, n < 256 ? n : 256);
}

/* the Juno's sends to the kit's bus (D-093): FM-106's reverb, when the preset has it on (p[45]), as the reverb send at
 * its MIX (p[46]); its chorus is its own (above) */
void kit__juno_sends(int t, uint8_t sends[4])
{
    const fm106_preset_t *p;
    int i;
    for (i = 0; i < 4; i++) sends[i] = 0;
    if (!kit__juno_on(t) || jn_preset[t] >= JUNO_N) return;
    p = &JUNO_PICKS[jn_preset[t]];
    if (p->p[45]) sends[3] = (uint8_t)(p->p[46] > 127 ? 127 : p->p[46]);
}
