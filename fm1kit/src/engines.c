/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit engines: a host for the six Felucca-Engines (MIT: ANALOG, PHASE, LOFI, TRIO, WHEEL, NOISE), one part
 * per track, up to KIT_NTRACKS parts (D-029); the kit's allocator (synth.c) keeps the voices of all parts within
 * KIT_NVOICES. Its own translation unit: the engines' tables (SINE, FS, CTL, ...) stay out of the
 * rest of the kit. The host's side of the contract is felucca_engine.h's; tests/fe_host.c there is the model.
 * Each preset's A D S R (0..127) drive a block-rate envelope (kit_env_step / KIT_ENV_MUL, tools/gen_tables.py).
 * Tine uses the FPU. Otherwise integer only, no 64-bit multiplies (felucca-bsp docs/CPU.md). */
#include <stdint.h>
#include "kit_internal.h"
#ifdef __PI32V2__
void *memset(void *d, int c, unsigned n);       /* felucca-bsp chip/libc.c (no C library on the device) */
void *memcpy(void *d, const void *s, unsigned n);
#else
#include <string.h>
#endif

#define NVOICE 8                    /* a part (track) at most; the kit allocator keeps all parts within KIT_NVOICES */
#define NPART KIT_NTRACKS           /* every track of the kit (six, D-296) */
#define SINE FE_SINE_UNUSED         /* felucca-engines' SINE is the same 1025 values as KIT_SINE (D-202): */
#define TANH_Q15 FE_TANH_UNUSED     /* and its TANH_Q15 the same 257 as OberVave's kit__tanh_q15 (D-206) */
#include "fe_tables.h"              /* generated: felucca-engines tools/gen_engine_tables.py */
#undef SINE                        /* its copy is left unused and the engines read KIT_SINE */
extern const int16_t KIT_SINE[1025];
#define SINE KIT_SINE
#undef TANH_Q15
extern const int16_t kit__tanh_q15[257];
#define TANH_Q15 kit__tanh_q15
#include "felucca_engine.h"
int kit__track_pitch(int track);               /* synth.c: the track's bend and vibrato, 1/16 semitones */

enum { P_ATK, P_REL, P_FTYPE, P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7, P_FREL, P_COUNT };
/* A factory FMini contour uses its decay time for release until the release dial is edited. */
#define FM_ENV_FOLLOW_DECAY 255
typedef struct track {
    int16_t p[P_COUNT];
    voice_t v[NVOICE];
    int32_t lfo_val, lfo_fade, mw;  /* the part's LFO this block (Q15), its fade-in (Q15), the mod wheel (FMINI reads them) */
    uint32_t lfo_ph;
    int8_t mod_cutoff, mod_resonance, mod_rate;
} track_t;
static track_t trk[NPART];

#include "dsp.c"
/* ANALOG keeps a copy of its renderer for the low-pass and one for the other filters, PHASE one without FOLD and three
 * with; the copies take the same steps, bit for bit (their own comments). One copy of each, called, saves 3.4 KB of
 * flash for a test or two a sample (D-498) */
#define always_inline noinline
#include "eng_analog.c"
#include "eng_phase.c"
#undef always_inline
#include "eng_lofi.c"
/* one voice a track, far under the CPU budget: Trio's renderer built small (#475). Not FMini's: with the vocoder on, a
 * song of six tracks has no time for it (cpu_scenes.py, scene 2: 100.3 %) */
static KIT_SMALL void trio_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m);
#include "eng_trio.c"
#include "eng_wheel.c"
#include "eng_noise.c"

#include "kit_tables.h"             /* kit_env_step, KIT_ENV_MUL; FM_ENV_LIN, FM_ENV_EXP, FM_LFO_INC, FM_LEVEL_Q12 (FMINI) */
#define GQ 8                                    /* glide: pitch_cur's extra fraction bits */
#include "fmini/eng_fmini.c"                    /* fmini-1's Minimoog engine (GPL-3.0-only, D-086) */

#include "coralflower/eng_va.c"

#define ENV_ONE (1 << 24)

static const struct { const engine_t *e; const char *name; } ENGS[] = {
    { &ENG_ANALOG, "Analog" }, { &ENG_PHASE, "Phase" }, { &ENG_LOFI, "Lo-fi" },
    { &ENG_TRIO, "Trio" }, { &ENG_WHEEL, "Organ wheel" }, { &ENG_NOISE, "Noise" },
    { &ENG_FMINI, "FMini" },                    /* the kit's engine 8 (synth.c eng_of): API 32, D-086 */
};
#define ENG_I_FMINI 6
#define ENG_I_ANALOG 0                          /* ENGS order: Doinua's own sounds follow theirs (#383) */
#define ENG_I_LOFI 2
/* the Juno-106 (juno.c, D-090): host engine NENGS (the kit's 9), one FM-106 a track: these route to it */
#include "bs2_hooks.h"
#include "obervave_hooks.h"
#define ENG_I_TINE (NENGS + 5)
#define ENG_I_GRAIN (NENGS + 4)                 /* the kit's 13 (D-300) */
#define ENG_I_CF_VA (NENGS + 3)
#define ENG_I_OBV (NENGS + 2)
#define ENG_I_BS2 (NENGS + 1)
#define ENG_I_JUNO NENGS
int kit__juno_npresets(void);
const char *kit__juno_preset_name(int p);
int kit__juno_select(int t, int p);
int kit__juno_on(int t);
void kit__juno_note_on(int t, int note, int vel);
void kit__juno_note_glide(int t, int note, int vel, int from16);
void kit__juno_note_off(int t, int note);
void kit__juno_all_off(int t);
int kit__juno_nactive(int t);
int kit__juno_nreleasing(int t);
int kit__juno_has(int t, int note);
int kit__juno_steal(int t);
void kit__juno_render(int t, int32_t *mix, int n);
void kit__juno_sends(int t, uint8_t sends[4]);
int kit__fx_sends(int track);                    /* fxbus.c: the track sends to the bus (D-093) */
#define FM_KNEE 40000                           /* the mix's level the other engines' loudest presets reach (49000 at most) */
#define NENGS ((int)(sizeof(ENGS) / sizeof(ENGS[0])))

typedef struct {                    /* a part's sound: its engine, preset and envelope */
    const engine_t *cur;
    const preset_t *pre;
    uint32_t atk_step, dec_mul, rel_mul;
    int32_t sus_level;
    int32_t last_amp[NVOICE];
    uint8_t fmini_amp[4];
    uint8_t native_amp[4];          /* API 72 (D-263): the Felucca engines' A D S R as edited (the preset's at select) */
    kit_sound_lfo_t fmini_lfo;
} part_t;
static part_t part[NPART];

/* D-272: overlay state belongs to the track, not each voice. Factory
 * modulation continues to run inside each engine. */
typedef struct {
    uint32_t vib_phase;
    int32_t low, second;
    int32_t slow, ssecond;                      /* D-428: the side's own filter state */
    int16_t pitch;
    int8_t vibrato;
    uint8_t enabled;
} edit_motion_t;
static edit_motion_t edit_motion[NPART] KIT_BIG;

int kit__eng_edit_pitch(int pt)
{
    return edit_motion[pt].pitch;
}
static uint32_t vage;
/* FMINI's own host (fmini-1's voice.c, its FMini-only build, which the owner auditioned): its patch's extras (the LFO,
 * LFO -> pitch / amplitude, contour -> pitch, LEVEL, the keys' octave) and its amplitude envelope: the Minimoog's
 * capacitor attack, decay to the sustain, the release at the DECAY's time (a factory patch has no own), fmini-1's
 * times (1 ms .. 12 s). Velocity as the other engines (fmini-1's default is off; here it also carries the level) */
static const fmini_x_t *fmx[NPART];             /* the part's extras while it plays FMINI, else 0 */
static int okp(int pt) { return pt >= 0 && pt < NPART; }
#include "tine/eng_tine.c"
#include "grain/eng_grain.c"                     /* the Grain engine (D-300): needs part[] and okp */

/* A variant's engines that are off (D-251, D-252; variants/features.json "engines_off"): the dispatcher never reaches
 * them, so the linker's --gc-sections leaves their code and presets out of that build; their preset names stay (a song's
 * sound this build lacks is named, R-656). Studio has every engine. */
#ifndef FM1_ENGINE_OFF_MASK
#define FM1_ENGINE_OFF_MASK 0u
#endif
#if FM1_ENGINE_OFF_MASK
#include "kit_engine_names.h"                  /* the names alone, here: juno.c's and obervave.c's would keep their tables */
#endif
#if FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_JUNO)
static const char *jn_name(int p)               /* as juno.c names it: the bank's number and the spaces after it off */
{
    static char nm[16];
    const char *s;
    int k = 0;
    if (p == KIT__INIT_PRESET) return "Init Juno";
    if (p < 0 || p >= (int)(sizeof JUNO_NAMES / sizeof JUNO_NAMES[0])) return "?";
    s = JUNO_NAMES[p];
    if (s[0] && s[1] && s[2] && s[3] == ' ') s += 4;
    while (s[k] && k < 15) { nm[k] = s[k]; k++; }
    while (k > 0 && nm[k - 1] == ' ') k--;
    nm[k] = 0;
    return nm;
}
#define kit__juno_npresets() ((int)(sizeof JUNO_NAMES / sizeof JUNO_NAMES[0]))
#define kit__juno_preset_name(p) jn_name(p)
#define kit__juno_on(t) 0
#define kit__juno_select(t, p) ((void)(t), (void)(p), 1)
#endif
#if FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_OBERVAVE)
#define kit__obv_npresets() ((int)(sizeof OBV_NAMES / sizeof OBV_NAMES[0]))
#define kit__obv_preset_name(p) ((p) == KIT__INIT_PRESET ? "Init OberVave" \
                                 : (unsigned)(p) < sizeof OBV_NAMES / sizeof OBV_NAMES[0] ? OBV_NAMES[(p)] : "?")
#define kit__obv_on(t) 0
int kit_track_obv_voice_of(int t, kit_obv_voice_t *voice) { (void)t; (void)voice; return 0; }   /* obervave.c's, */
int kit_track_obv_voice(int t, const kit_obv_voice_t *voice) { (void)t; (void)voice; return 0; }   /* when it is */
int kit_obv_glide_ms(int dial) { (void)dial; return 0; }                                         /* left out */
int kit_track_obv_param_of(int t, int param) { (void)t; (void)param; return -1; }
int kit_track_obv_param(int t, int param, int value) { (void)t; (void)param; (void)value; return 0; }
#define kit__obv_preset_arp(p, a) ((void)(p), (void)(a), 0)
#define kit__obv_select(t, p) ((void)(t), (void)(p))
#endif

#include "fmini/spectrum.c"

/* API 111 (D-475): one phase of 16 beats, which every note length divides, so a length's own phase is that times a
 * whole number (32 bits, round and round). While the song plays it is pulled onto the song's place, counting the loops
 * so far; a jump (PLAY, another place) sets it at once. */
#define LC_CYCLE 6144                           /* 16 beats in fine places (24 ticks of 16) */
#define LC_FINE 699051u                         /* a fine place of phase: 2^32 / 6144 */
static uint32_t lc_ph, lc_at[KIT_RBLOCK / KIT_BLOCK];   /* D-478: the clock at each block of the pass */
uint8_t kit__lfo_k[KIT_NTRACKS];                 /* the block of the pass each track renders */
static int16_t lc_base, lc_was = -1;            /* the loops played before this one, in the cycle; the last place seen */
static uint8_t lc_bpm = 90;
static const uint8_t LC_MUL[KIT_LFO_NSYNC] = { 1, 2, 4, 8, 16, 32, 48, 64, 96 };

void kit_lfo_tempo(int bpm) { if (bpm > 0 && bpm < 256) lc_bpm = (uint8_t)bpm; }
static uint32_t lc_step(void) { return (uint32_t)lc_bpm * 25970u >> 8; }   /* a sample: 2^32 * bpm / (60 * 44100 * 16) */

void kit__lfo_clock(int f, int bpm, int L, int k)
{
    lc_ph += lc_step() * KIT_BLOCK;
    if (f < 0) { lc_was = -1; lc_at[k] = lc_ph; return; }         /* stopped: on from here */
    kit_lfo_tempo(bpm);
    if (lc_was < 0) lc_base = 0;
    else if (f < lc_was && L > 0) lc_base = (int16_t)((lc_base + L) % LC_CYCLE);
    {
        int32_t off = (int32_t)((uint32_t)((lc_base + f) % LC_CYCLE) * LC_FINE - lc_ph);
        if (lc_was < 0 || off > (int32_t)(12 * LC_FINE) || off < -(int32_t)(12 * LC_FINE)) lc_ph += (uint32_t)off;
        else lc_ph += (uint32_t)(off / 64);     /* the places come in whole ms: a slow pull, no steps to hear */
    }
    lc_was = (int16_t)f;
    lc_at[k] = lc_ph;
}

uint32_t kit__lfo_sync(int t, int rate, int mod, uint32_t *step)   /* mod: the wheel's LFO RATE, -127..127: up to 7 lengths */
{
    uint32_t mul = LC_MUL[clamp(rate - KIT_LFO_SYNC + mod / 16, 0, KIT_LFO_NSYNC - 1)];
    *step = lc_step() * mul;
    return lc_at[kit__lfo_k[t]] * mul;
}

int kit_track_motion_of(int pt, kit_sound_motion_t *motion)
{
    const voice_t *latest = 0;
    uint32_t lock, contour;
    int i;
    if (!okp(pt) || !motion) return 0;
    if (!fmx[pt]) {
        if (kit__juno_on(pt)) {
            int active = kit__juno_motion_of(pt, motion);
            if (!active) *motion = (kit_sound_motion_t){0};
            motion->lfo_phase = trk[pt].lfo_ph >> 24;
            return active || part[pt].fmini_lfo.depth;
        }
        if (!edit_motion[pt].enabled || !part[pt].fmini_lfo.depth) return 0;
        *motion = (kit_sound_motion_t){0, 0, 0, 0, trk[pt].lfo_ph >> 24};
        return 1;
    }
    lock = kit__lock();
    for (i = 0; i < NVOICE; i++) {
        const voice_t *v = &trk[pt].v[i];
        if (v->active && (!latest || (int32_t)(v->age - latest->age) > 0)) latest = v;
    }
    if (latest) {
        contour = (uint32_t)latest->s[7];
        *motion = (kit_sound_motion_t){latest->stage, clamp(latest->env >> 17, 0, 127),
                                       contour >> 24, clamp((contour & 0xffffff) >> 16, 0, 127),
                                       trk[pt].lfo_ph >> 24};
    }
    kit__unlock(lock);
    return latest != 0;
}

void kit_track_mod_shape(int pt, const kit_sound_mod_t *mod)
{
    uint32_t lock;
    if (!okp(pt) || !mod) return;
    lock = kit__lock();
    trk[pt].mod_cutoff = clamp(mod->cutoff, -127, 127);
    trk[pt].mod_resonance = clamp(mod->resonance, -127, 127);
    trk[pt].mod_rate = clamp(mod->rate, -127, 127);
    edit_motion[pt].vibrato = clamp(mod->vibrato, -127, 127);
    kit__fx_mod(pt, mod->drive, mod->delay, mod->reverb);
    kit__unlock(lock);
}

int kit_track_lfo_of(int pt, kit_sound_lfo_t *lfo)
{
    if (!okp(pt) || (!fmx[pt] && !edit_motion[pt].enabled) || !lfo) return 0;
    *lfo = part[pt].fmini_lfo;
    return 1;
}

int kit_track_lfo(int pt, const kit_sound_lfo_t *lfo)
{
    uint32_t lock;
    if (!okp(pt) || (!fmx[pt] && !edit_motion[pt].enabled) || !lfo) return 0;
    lock = kit__lock();
    part[pt].fmini_lfo = (kit_sound_lfo_t){clamp(lfo->rate, 0, KIT_LFO_SYNC + KIT_LFO_NSYNC - 1), clamp(lfo->depth, 0, 127),
                                          clamp(lfo->target, 0, KIT_LFO_NTARGETS - 1),
                                          clamp(lfo->wave, 0, KIT_LFO_NWAVES - 1)};
    kit__unlock(lock);
    return 1;
}

int kit_track_lfo_centihz(int pt, int dial)
{
    return okp(pt) && (fmx[pt] || edit_motion[pt].enabled) ? FM_LFO_CHZ[clamp(dial, 0, 127)] : 0;
}

/* the block-rate envelope's steps from the part's A D S R (0..127 each) */
static void native_amp_apply(part_t *P)
{
    P->atk_step = kit_env_step(P->native_amp[0] & 127u);
    P->dec_mul = KIT_ENV_MUL[P->native_amp[1] & 127u];
    P->sus_level = (int32_t)((P->native_amp[2] & 127u) * (uint32_t)(ENV_ONE / 127));
    P->rel_mul = KIT_ENV_MUL[P->native_amp[3] & 127u];
}

/* a Felucca engine's track (its native pages): not FMini, not the CoralFlower VA, nor the engines with their own code */
static int native_amp_on(int pt)
{
    return okp(pt) && part[pt].cur && !part[pt].cur->ownenv && !fmx[pt] && part[pt].cur != &ENG_CF_VA && !kit__juno_on(pt) && !kit__bs2_on(pt) &&
           !kit__obv_on(pt);
}

int kit_track_envelope_of(int pt, int kind, uint8_t values[4])
{
    if (kind != KIT_ENV_FILTER && kind != KIT_ENV_AMP) return 0;
    if (kit__juno_on(pt)) return kit__juno_envelope_of(pt, values);
    if (kit__bs2_on(pt)) return kit__bs2_envelope_of(pt, kind, values);
    if (kit__obv_on(pt)) return kit__obv_envelope_of(pt, kind, values);
    if (okp(pt) && values && part[pt].cur == &ENG_CF_VA) {
        const int8_t *env = kit_va[pt].patch + VA_ENV(kind == KIT_ENV_FILTER, 0);
        values[0] = env[VE_ATK]; values[1] = env[VE_DEC]; values[2] = env[VE_SUS]; values[3] = env[VE_REL];
        return 1;
    }
    if (kind == KIT_ENV_AMP && values && native_amp_on(pt)) { memcpy(values, part[pt].native_amp, 4); return 1; }
    if (!okp(pt) || !fmx[pt] || !values) return 0;
    if (kind == KIT_ENV_FILTER) {
        const int16_t *p = trk[pt].p;
        values[0] = p[P_E3]; values[1] = p[P_E4]; values[2] = p[P_E5]; values[3] = p[P_FREL];
    } else memcpy(values, part[pt].fmini_amp, 4);
    if (values[3] == FM_ENV_FOLLOW_DECAY) values[3] = values[1];
    return 1;
}

int kit_track_envelope(int pt, int kind, int control, int value)
{
    static const uint8_t filter_controls[] = { P_E3, P_E4, P_E5, P_FREL };
    uint32_t lock;
    if ((unsigned)control > KIT_ENV_RELEASE || (kind != KIT_ENV_FILTER && kind != KIT_ENV_AMP)) return 0;
    if (kit__juno_on(pt)) return kit__juno_envelope(pt, control, clamp(value, 0, 127));
    if (kit__bs2_on(pt)) return kit__bs2_envelope(pt, kind, control, value);
    if (kit__obv_on(pt)) return kit__obv_envelope(pt, kind, control, value);
    if (okp(pt) && part[pt].cur == &ENG_CF_VA) {
        static const uint8_t va_controls[] = { VE_ATK, VE_DEC, VE_SUS, VE_REL };
        lock = kit__lock();
        kit_va[pt].patch[VA_ENV(kind == KIT_ENV_FILTER, va_controls[control])] = clamp(value, 0, 127);
        kit__unlock(lock);
        return 1;
    }
    if (kind == KIT_ENV_AMP && native_amp_on(pt)) {
        lock = kit__lock();
        part[pt].native_amp[control] = clamp(value, 0, 127);
        native_amp_apply(&part[pt]);
        kit__unlock(lock);
        return 1;
    }
    if (!okp(pt) || !fmx[pt]) return 0;
    lock = kit__lock();
    value = clamp(value, 0, 127);
    if (kind == KIT_ENV_FILTER) trk[pt].p[filter_controls[control]] = value;
    else part[pt].fmini_amp[control] = value;
    kit__unlock(lock);
    return 1;
}

int kit_track_envelope_ms(int pt, int time_dial)
{
    return okp(pt) && fmx[pt] ? FM_ENV_MS[clamp(time_dial, 0, 127)] : 0;
}

int kit_track_envelope_stage_ms(int pt, int control, int time_dial)
{
    if (control != KIT_ENV_ATTACK && control != KIT_ENV_DECAY && control != KIT_ENV_RELEASE) return 0;
    if (kit__juno_on(pt)) return kit__juno_envelope_ms(control, clamp(time_dial, 0, 127));
    if (kit__bs2_on(pt)) return kit__bs2_envelope_ms(control, clamp(time_dial, 0, 127));
    if (kit__obv_on(pt)) return kit__obv_envelope_ms(control, clamp(time_dial, 0, 127));
    if (okp(pt) && part[pt].cur == &ENG_CF_VA) {
        /* VA uses the same nominal time for a linear ramp and a 99% exponential transition. */
        uint32_t step = cf_va_env_lin[clamp(time_dial, 0, 127)];
        uint32_t ticks = ((1u << 24) + step - 1) / step;
        return (int)((ticks * CTL * 1000u + KIT_FS / 2) / KIT_FS);
    }
    if (native_amp_on(pt)) {                     /* tools/gen_tables.py env_time: 1 ms + 4 s x (dial / 127)^2 */
        uint32_t d = (uint32_t)clamp(time_dial, 0, 127);
        return (int)(1u + (4000u * d * d + 16129u / 2) / 16129u);
    }
    return kit_track_envelope_ms(pt, time_dial);
}

/* API 69 (D-257): the CoralFlower VA's own controls, by patch number (fm1kit.h's KIT_CF_* are the engine's) */
_Static_assert(KIT_CF_OSC(0, KIT_CF_WAVE) == VA_OSC(0, VO_WAVE) && KIT_CF_OSC(3, KIT_CF_SHAPE) == VA_OSC(3, VO_SHAPE) &&
               KIT_CF_OSC_N == VO_N && KIT_CF_SYNC2 == VA_SYNC2 && KIT_CF_RING4 == VA_RING4 && KIT_CF_DETUNE == VA_DETUNE &&
               KIT_CF_MODE0 == VA_OMODE0 && KIT_CF_SPREAD == VA_FSPREAD && KIT_CF_NOISE == VOM_NOISE, "fm1kit.h's CoralFlower numbers are the engine's");
static int cf_param_ok(int pt, int param)
{
    if (!okp(pt) || part[pt].cur != &ENG_CF_VA) return 0;
    return (param >= 0 && param < VA_SYNC2 && param % VO_N != VO_KTRK) || param == VA_SYNC2 || param == VA_RING4 ||
           param == VA_DETUNE || (param >= VA_OMODE0 && param < VA_OMODE0 + 4) || param == VA_FSPREAD;
}

int kit_track_cf_param_of(int pt, int param)
{
    return cf_param_ok(pt, param) ? kit_va[pt].patch[param] : -1;
}

KIT_SMALL int kit_track_cf_param(int pt, int param, int value)
{
    uint32_t k;
    if (!cf_param_ok(pt, param)) return 0;
    k = kit__lock();
    kit_va[pt].patch[param] = cf_va_clamp_value((uint32_t)param, value);
    kit__unlock(k);
    return 1;
}

int kit_track_filter_of(int pt, kit_sound_filter_t *filter)
{
    const int16_t *p;
    if (kit__juno_on(pt)) return kit__juno_filter_of(pt, filter);
    if (kit__bs2_on(pt)) return kit__bs2_filter_of(pt, filter);
    if (kit__obv_on(pt)) return kit__obv_filter_of(pt, filter);
    if (okp(pt) && filter && part[pt].cur == &ENG_CF_VA) {
        const int8_t *patch = kit_va[pt].patch;
        *filter = (kit_sound_filter_t){patch[VA_CUT], patch[VA_RES], patch[VA_FENV] + 64, patch[VA_FKTRK]};
        return 1;
    }
    if (!okp(pt) || !fmx[pt] || !filter) return 0;
    p = trk[pt].p;
    *filter = (kit_sound_filter_t){p[P_E0], p[P_E1], p[P_E2], fmini_patch[pt][FG_KBD]};
    return 1;
}

int kit_track_filter(int pt, const kit_sound_filter_t *filter)
{
    uint32_t k;
    int16_t *p;
    if (kit__juno_on(pt)) return kit__juno_filter(pt, filter);
    if (kit__bs2_on(pt)) return kit__bs2_filter(pt, filter);
    if (kit__obv_on(pt)) return kit__obv_filter(pt, filter);
    if (okp(pt) && filter && part[pt].cur == &ENG_CF_VA) {
        int8_t *patch = kit_va[pt].patch;
        k = kit__lock();
        patch[VA_CUT] = cf_va_clamp_value(VA_CUT, filter->cutoff);
        patch[VA_RES] = cf_va_clamp_value(VA_RES, filter->resonance);
        patch[VA_FENV] = cf_va_clamp_value(VA_FENV, (int)filter->amount - 64);
        patch[VA_FKTRK] = cf_va_clamp_value(VA_FKTRK, filter->keytrack);
        kit__unlock(k);
        return 1;
    }
    if (!okp(pt) || !fmx[pt] || !filter) return 0;
    k = kit__lock();
    p = trk[pt].p;
    p[P_E0] = clamp(filter->cutoff, 0, 127);
    p[P_E1] = clamp(filter->resonance, 0, 127);
    p[P_E2] = clamp(filter->amount, 0, 127);
    fmini_patch[pt][FG_KBD] = clamp(filter->keytrack, 0, 127);
    kit__unlock(k);
    return 1;
}

int kit_track_osc_of(int pt, kit_sound_osc_t *osc)
{
    const uint8_t *g;
    uint8_t levels[2];
    int total;
    if (!osc || !kit_track_osc_levels_of(pt, levels)) return 0;
    g = fmini_patch[pt];
    total = levels[0] + levels[1];
    *osc = (kit_sound_osc_t){g[FG_W1], g[FG_W2], total ? levels[1] * 127 / total : 0,
                            fmini_det(g, FG_DC2L)};
    return 1;
}

int kit_track_osc_levels_of(int pt, uint8_t levels[2])
{
    const uint8_t *g;
    if (!okp(pt) || !fmx[pt] || !levels) return 0;
    g = fmini_patch[pt];
    levels[0] = g[FG_SW1] & FS_O1 ? g[FG_L1] : 0;
    levels[1] = g[FG_SW1] & FS_O2 ? g[FG_L2] : 0;
    return 1;
}

/* Caller holds the synth lock. Preserve all switches outside the two oscillators. */
static void osc_levels(uint8_t *g, int level1, int level2)
{
    g[FG_L1] = level1;
    g[FG_L2] = level2;
    g[FG_SW1] = (g[FG_SW1] & ~(FS_O1 | FS_O2)) | (level1 ? FS_O1 : 0) | (level2 ? FS_O2 : 0);
}

int kit_track_osc_levels(int pt, const uint8_t levels[2])
{
    uint32_t lock;
    if (!okp(pt) || !fmx[pt] || !levels || levels[0] > 127 || levels[1] > 127) return 0;
    lock = kit__lock();
    osc_levels(fmini_patch[pt], levels[0], levels[1]);
    kit__unlock(lock);
    return 1;
}

int kit_track_osc(int pt, int control, int value)
{
    uint8_t *g;
    uint32_t lock;
    if (!okp(pt) || !fmx[pt] || control < KIT_OSC_WAVE1 || control > KIT_OSC_MIX) return 0;
    lock = kit__lock();
    g = fmini_patch[pt];
    if (control == KIT_OSC_DETUNE) {
        int cents = clamp(value, -700, 700);
        int magnitude = cents < 0 ? -cents : cents;
        g[FG_DC2L] = magnitude & 127;
        g[FG_DC2H] = (magnitude >> 7) | (cents < 0 ? 8 : 0);
    } else if (control == KIT_OSC_MIX) {
        int mix = clamp(value, 0, 127);
        int total = (g[FG_SW1] & FS_O1 ? g[FG_L1] : 0) + (g[FG_SW1] & FS_O2 ? g[FG_L2] : 0);
        int larger = mix > 63 ? mix : 127 - mix;
        if (!total) total = 127;
        total = clamp(total, 1, 127 * 127 / larger);
        int level2 = (total * mix + 63) / 127;
        osc_levels(g, total - level2, level2);
    } else {
        g[control == KIT_OSC_WAVE1 ? FG_W1 : FG_W2] = clamp(value, 0, KIT_OSC_NWAVES - 1);
    }
    kit__unlock(lock);
    return 1;
}
static int32_t pitch_of(int pt, int note)          /* 1/16 semitones: FMINI's patch may move the keys an octave */
{
    int n = note + (fmx[pt] ? fmx[pt]->oct * 12 : 0);
    return (n < 0 ? 0 : n > 127 ? 127 : n) * 16;
}

int kit__eng_count(void) { return NENGS + 6; }   /* Juno-106, BS2, OberVave, CoralFlower VA, Grain and Tine */
int kit__eng_nactive(int pt)                        /* voices sounding (or releasing) on part pt */
{
    if (okp(pt) && kit__obv_on(pt)) return kit__obv_nactive(pt);
    if (okp(pt) && kit__bs2_on(pt)) return kit__bs2_nactive(pt);
    if (okp(pt) && kit__juno_on(pt)) return kit__juno_nactive(pt);
    uint32_t i;
    int n = 0;
    if (!okp(pt) || !part[pt].cur)
        return 0;
    for (i = 0; i < NVOICE; i++)
        n += trk[pt].v[i].active != 0;
    return n;
}
int kit__eng_active(void)
{
    int pt;
    for (pt = 0; pt < NPART; pt++)
        if (kit__eng_nactive(pt))
            return 1;
    return 0;
}
int kit__eng_has(int pt, int note)                  /* note sounding (gate on) on part pt */
{
    if (okp(pt) && kit__obv_on(pt)) return kit__obv_has(pt, note);
    if (okp(pt) && kit__bs2_on(pt)) return kit__bs2_has(pt, note);
    if (okp(pt) && kit__juno_on(pt)) return kit__juno_has(pt, note);
    uint32_t i;
    if (!okp(pt))
        return 0;
    for (i = 0; i < NVOICE; i++)
        if (trk[pt].v[i].active && trk[pt].v[i].gate && trk[pt].v[i].note == note)
            return 1;
    return 0;
}
int kit__eng_steal(int pt)                          /* silence one voice of part pt: a releasing one, else the oldest */
{
    if (okp(pt) && kit__obv_on(pt)) return kit__obv_steal(pt);
    if (okp(pt) && kit__bs2_on(pt)) return kit__bs2_steal(pt);
    if (okp(pt) && kit__juno_on(pt)) return kit__juno_steal(pt);
    voice_t *best = 0;
    uint32_t i;
    if (!okp(pt))
        return 0;
    for (i = 0; i < NVOICE; i++) {
        voice_t *v = &trk[pt].v[i];
        if (!v->active)
            continue;
        if (!best || (v->gate == 0 && best->gate != 0) || (v->gate == best->gate && v->age < best->age))
            best = v;
    }
    if (!best)
        return 0;
    best->active = 0;
    best->stage = 0;
    return 1;
}
int kit__eng_nreleasing(int pt)
{
    if (okp(pt) && kit__obv_on(pt)) return kit__obv_nreleasing(pt);
    if (okp(pt) && kit__bs2_on(pt)) return kit__bs2_nreleasing(pt);
    if (okp(pt) && kit__juno_on(pt)) return kit__juno_nreleasing(pt);
    uint32_t i;
    int n = 0;
    if (!okp(pt))
        return 0;
    for (i = 0; i < NVOICE; i++)
        n += trk[pt].v[i].active && !trk[pt].v[i].gate;
    return n;
}
static const engine_t *engine_of(int i)
{
#if !TINE_OFF
    if (i == ENG_I_TINE) return &ENG_TINE;
#endif
    if (i == ENG_I_CF_VA) return &ENG_CF_VA;
#if !GRAIN_OFF_PP
    if (i == ENG_I_GRAIN) return &ENG_GRAIN;
#else
    if (i == ENG_I_GRAIN) return 0;
#endif
    return i >= 0 && i < NENGS ? ENGS[i].e : 0;
}
static const engine_t *native_engine(int e)         /* the kit's engines with the two native pages */
{
    if (e == KIT_ENGINE_TINE) return engine_of(ENG_I_TINE);
    if (e == KIT_ENGINE_GRAIN) return engine_of(ENG_I_GRAIN);
    return e >= 1 && e <= ENG_I_FMINI ? ENGS[e - 1].e : 0;
}

const char *kit_native_page(int e, int page)
{
    const engine_t *engine = native_engine(e);
    if (!engine || (unsigned)page > 1) return 0;
    return engine->page_title[page];
}

int kit_native_value_valid(int e, int control, int value)
{
    if (!kit_native_page(e, 0) || (unsigned)control >= 8) return 0;
    const param_desc_t *d = &native_engine(e)->edit[control];
    return value >= d->min && value <= d->max;
}

int kit_track_native_of(int t, int control, kit_native_control_t *out)
{
    if (!okp(t) || !out || (unsigned)control >= 8) return 0;
    const engine_t *engine = part[t].cur;
    if (!engine || fmx[t] || engine == &ENG_CF_VA) return 0;
    const param_desc_t *d = engine->desc ? engine->desc(&trk[t], control) : 0;
    if (!d) d = &engine->edit[control];
    int format = d->fmt == F_ENUM ? KIT_NATIVE_ENUM : d->fmt == F_PCT ? KIT_NATIVE_PERCENT :
                 d->fmt == F_CUTOFF ? KIT_NATIVE_CUTOFF : KIT_NATIVE_INT;
    const char *unit = d->fmt == F_SEMI ? "st" : d->unit;
    *out = (kit_native_control_t){d->label, unit, d->names, trk[t].p[P_E0 + control], d->min, d->max, format};
    return 1;
}

int kit_track_native(int t, int control, int value)
{
    kit_native_control_t d;
    uint32_t lock;
    if (!kit_track_native_of(t, control, &d)) return 0;
    lock = kit__lock();
    trk[t].p[P_E0 + control] = clamp(value, d.min, d.max);
    kit__unlock(lock);
    return 1;
}

int kit_native_cutoff_hz(int dial)
{
    /* Felucca's nominal log cutoff range is 30 Hz to 16 kHz. */
    unsigned pitch = 358 + clamp(dial, 0, 127) * 1740 / 127;
    return ((pitch_inc(pitch - 192) >> 15) * KIT_FS + 32768u) >> 16;
}

/* Dry, single-layer starting sounds. Factory presets retain their existing IDs. */
static const preset_t legacy_init[] = {
    {"Init Analog", {3, 0, 0, 0, 127, 0, 0, 0}, {1, 64, 100, 30}, 0, 0, FX(0, 0, 0, 0)},
    {"Init Phase", {0, 0, 0, 30, 0, 0, 0, 0}, {1, 64, 100, 30}, 0, 0, FX(0, 0, 0, 0)},
    {"Init Lo-fi", {0, 0, 32, 0, 0, 0, 0, 100}, {1, 64, 100, 30}, 0, 0, FX(0, 0, 0, 0)},
    {"Init Trio", {0, 0, 0, 0, 0, 64, 0, 64}, {1, 64, 100, 30}, 0, 0, FX(0, 0, 0, 0)},
    {"Init Organ Wheel", {1, 0, 0, 0, 0, 0, 0, 0}, {1, 64, 100, 30}, 0, 0, FX(0, 0, 0, 0)},
    {"Init Noise", {NZ_ANLG, 64, 70, 0, 100, 0, 32, 0}, {1, 64, 100, 30}, 0, 0, FX(0, 0, 0, 0)},
};
_Static_assert(NELEM(legacy_init) == ENG_I_FMINI, "an INIT patch for each legacy engine");

#include "eng_own.h"
static const preset_t *own_presets(int i, int *n)     /* Doinua's own after the engine's list (#383) */
{
    if (i == ENG_I_ANALOG) { *n = (int)NELEM(ANALOG_OWN); return ANALOG_OWN; }
    if (i == ENG_I_LOFI) { *n = (int)NELEM(LOFI_OWN); return LOFI_OWN; }
    if (i == ENG_I_CF_VA) { *n = (int)NELEM(VA_OWN); return VA_OWN; }
    *n = 0;
    return 0;
}

static const preset_t *engine_preset(int i, int p)
{
    if (p == KIT__INIT_PRESET && (unsigned)i < NELEM(legacy_init)) return &legacy_init[i];
    if (i == ENG_I_FMINI && (p == KIT__INIT_PRESET || ((unsigned)p < FMB_N && fmb_row(p) < 0))) return &fmini_init_preset;   /* a
                                                    dropped sound's slot plays Init (D-497) */
    if (i == ENG_I_CF_VA && p == KIT__INIT_PRESET) return &va_init_preset;
    if (i == ENG_I_TINE && p == KIT__INIT_PRESET) return &tine_init;
    if (i == ENG_I_GRAIN && p == KIT__INIT_PRESET) return &grain_init_preset;
    const engine_t *engine = engine_of(i);
    int nown;
    const preset_t *own = own_presets(i, &nown);
    if (!engine || p < 0) return 0;
    if (p < engine->npresets) return &engine->presets[p];
    return p - engine->npresets < nown ? &own[p - engine->npresets] : 0;
}

int kit__eng_preset_mono(int i, int p)
{
    const preset_t *preset = engine_preset(i, p);
    return preset ? preset->mono : 0;
}

const char *kit__eng_name(int i)
{
    if (i == ENG_I_CF_VA) return ENG_CF_VA.name;
    if (i == ENG_I_TINE) return "Tine";
    if (i == ENG_I_GRAIN) return "Grain";
    if (i == ENG_I_OBV) return "OberVave";
    if (i == ENG_I_BS2) return "Bass Something 2";
    if (i == ENG_I_JUNO) return "Juno-106";
    return i >= 0 && i < NENGS ? ENGS[i].name : "?";
}

int kit__eng_npresets(int i)
{
    if (i == ENG_I_OBV) return kit__obv_npresets();
    if (i == ENG_I_BS2) return kit__bs2_npresets();
    if (i == ENG_I_JUNO) return kit__juno_npresets();
    if (i == ENG_I_TINE && TINE_OFF) return (int)NELEM(TINE_PRESETS);
    if (i == ENG_I_GRAIN && GRAIN_OFF) return (int)NELEM(GRAIN_PRESETS);
    const engine_t *engine = engine_of(i);
    int nown;
    own_presets(i, &nown);
    return engine ? engine->npresets + nown : 0;
}

const char *kit__eng_preset_name(int i, int p)
{
    if (i == ENG_I_OBV) return kit__obv_preset_name(p);
    if (i == ENG_I_BS2) return kit__bs2_preset_name(p);
    if (i == ENG_I_JUNO) return kit__juno_preset_name(p);
    if (i == ENG_I_FMINI && (unsigned)p < FMB_N && fmb_row(p) < 0) return "";   /* a dropped sound's slot (D-497) */
    if (i == ENG_I_TINE && TINE_OFF) return p == KIT__INIT_PRESET ? tine_init.name : (unsigned)p < NELEM(TINE_PRESETS) ? TINE_PRESETS[p].name : "?";
    if (i == ENG_I_GRAIN && GRAIN_OFF) return p == KIT__INIT_PRESET ? grain_init_preset.name : p >= 0 && p < (int)NELEM(GRAIN_PRESETS) ? GRAIN_PRESETS[p].name : "?";
    const preset_t *preset = engine_preset(i, p);
    return preset ? preset->name : "?";
}

int kit_preset_arp(int engine, int preset, kit_preset_arp_t *arp)
{
    /* fmini-1 at 649a8bb: seq.c AM_* and fx.c div_samples(). */
    static const uint8_t modes[] = {255, KIT_PRESET_ARP_UP, KIT_PRESET_ARP_DOWN,
        KIT_PRESET_ARP_UP_DOWN, KIT_PRESET_ARP_RANDOM, KIT_PRESET_ARP_AS_PLAYED,
        KIT_PRESET_ARP_REPEAT, 255, KIT_PRESET_ARP_UP_OCTAVE, 255, KIT_PRESET_ARP_DIVERGE};
    static const uint8_t ticks[] = {24, 12, 6, 3, 8, 4, 48, 96, 192, 0, 32, 16};
    if (engine == KIT_ENGINE_OBERVAVE) return kit__obv_preset_arp(preset, arp);
    if (engine != KIT_ENGINE_FMINI || (unsigned)preset >= FMB_N || !arp) return 0;
    int row = fmb_row(preset);
    if (row < 0) return 0;
    const uint8_t *p = FMB_ARP[FMB_X[FMB_X_INDEX[row]].arp_i];
    if (!p[0] || p[1] >= sizeof modes || modes[p[1]] == 255 ||
        p[2] >= sizeof ticks || !ticks[p[2]] || !p[3] || p[3] > 4)
        return 0;
    *arp = (kit_preset_arp_t){modes[p[1]], ticks[p[2]], p[3], p[4], p[5], p[6]};
    return 1;
}

/* the caller holds the kit's lock */
KIT_SMALL void kit__eng_select(int pt, int i, int p)          /* i < 0: the part plays no engine */
{
    track_t *t;
    part_t *P;
    uint32_t k;
    if (!okp(pt))
        return;
    kit__fx_mod(pt, 0, 0, 0);
    if (pt == spectrum_track) spectrum_count = 0;
    kit__obv_select(pt, i == ENG_I_OBV ? p : -1);
    kit__bs2_select(pt, i == ENG_I_BS2 ? p : -1);
    kit__juno_select(pt, i == ENG_I_JUNO ? p : -1);   /* the Juno (or none) */
    t = &trk[pt];
    P = &part[pt];
    memset(t, 0, sizeof *t);
    memset(&drw_t[pt], 0, sizeof drw_t[pt]);       /* WHEEL's own state for this part: as from power-on */
    memset(drw_v[pt], 0, sizeof drw_v[pt]);
    memset(P, 0, sizeof *P);
    fmx[pt] = 0;
    edit_motion[pt] = (edit_motion_t){0};
    edit_motion[pt].enabled = i >= 0 && i != ENG_I_FMINI;
    P->fmini_lfo.rate = 54;
    P->pre = engine_preset(i, p);
    if (!P->pre) return;
    P->cur = engine_of(i);
    if (i == ENG_I_CF_VA) kit_va_select((unsigned)pt, (unsigned)p);
#if !GRAIN_OFF_PP
    if (P->cur == &ENG_GRAIN) kit__grain_preset(pt, p >= 0 && p < (int)NELEM(GRAIN_PRESET_SRC) ? GRAIN_PRESET_SRC[p] : -1);
#endif
    if (i == ENG_I_FMINI) {                         /* its patch and extras */
        int row = p == KIT__INIT_PRESET ? -1 : fmb_row(p), init = row < 0;
        memcpy(fmini_patch[pt], init ? fmini_init_patch : FMB_PATCH[row], FG_SIZE);
        memcpy(P->fmini_amp, P->pre->env, 3);
        P->fmini_amp[KIT_ENV_RELEASE] = FM_ENV_FOLLOW_DECAY;
        t->p[P_FREL] = FM_ENV_FOLLOW_DECAY;
        fmx[pt] = init ? &fmini_init_extras : &FMB_X[FMB_X_INDEX[row]];
        P->fmini_lfo.rate = fmx[pt]->lfo[0] & 127;
        P->fmini_lfo.wave = fmx[pt]->lfo[1] < KIT_LFO_NWAVES ? fmx[pt]->lfo[1] : KIT_LFO_SINE;
        t->lfo_fade = 32767;
    }
    for (k = 0; k < 8u; k++)
        t->p[P_E0 + k] = P->pre->e[k];
#if !TINE_OFF
    if (i == ENG_I_TINE) {
        ti_phase[pt] = 0;
        for (k = 0; k < 8; k++) ti_dial[pt][k] = P->pre->e[k] * .01f;
    }
#endif
    t->p[P_ATK] = P->pre->env[0];
    t->p[P_REL] = P->pre->env[3];
    t->p[P_FTYPE] = 0;
    memcpy(P->native_amp, P->pre->env, 4);
    native_amp_apply(P);
}

void kit__eng_note_on(int pt, int note, int vel)
{
    if (okp(pt) && kit__obv_on(pt)) { kit__obv_note_on(pt, note, vel); return; }
    if (okp(pt) && kit__bs2_on(pt)) { kit__bs2_note_on(pt, note, vel); return; }
    if (okp(pt) && kit__juno_on(pt)) { kit__juno_note_on(pt, note, vel); return; }
    track_t *t;
    part_t *P;
    voice_t *v = 0;
    uint32_t i, ph0, ph1, ph2;
    int32_t s[8];
    int sounding;
    if (!okp(pt) || !part[pt].cur)
        return;
    t = &trk[pt];
    P = &part[pt];
    for (i = 0; i < NVOICE && !v; i++)              /* the same note again: retrigger it */
        if (t->v[i].active && t->v[i].note == note)
            v = &t->v[i];
    if (!v && P->cur->poly && kit__eng_nactive(pt) >= P->cur->poly)
        kit__eng_steal(pt);                         /* the engine's own cap (FMINI: 4, as Felucca's multi-engine build) */
    for (i = 0; i < NVOICE && !v; i++)
        if (!t->v[i].active)
            v = &t->v[i];
    if (!v) {                                       /* steal the oldest */
        v = &t->v[0];
        for (i = 1; i < NVOICE; i++)
            if (t->v[i].age < v->age)
                v = &t->v[i];
    }
    sounding = v->active && v->stage != 0 && v->note == note;
    ph0 = v->ph[0]; ph1 = v->ph[1]; ph2 = v->ph[2];
    memcpy(s, v->s, sizeof s);
    if (!sounding) {
        memset(v, 0, sizeof *v);
        P->last_amp[v - t->v] = 0;
    }
    v->note = (uint8_t)note;
    v->vel = (uint8_t)vel;
    v->mvel = (uint8_t)vel;
    v->gate = 1;
    v->active = 1;
    v->stage = 1;
    v->age = ++vage;
    v->pitch16 = pitch_of(pt, note);
    v->pitch_cur = v->pitch16 << GQ;
    v->fine = 0;
    if (fmx[pt] && !sounding && kit__eng_nactive(pt) <= 1)
        t->lfo_fade = fmx[pt]->lfo[2] ? 0 : 32767;   /* FMINI: the LFO fades in from the first note */
    P->cur->note_on(t, v);
#if !TINE_OFF
    if (P->cur == &ENG_TINE) return;               /* a fresh strike starts at the fitted sample phase */
#endif
    if (sounding) {                                 /* a retrigger keeps the phases and the keep slots */
        v->ph[0] = ph0; v->ph[1] = ph1; v->ph[2] = ph2;
        for (i = 0; i < 8u; i++)
            if (i != 2u && i != 3u && (P->cur->keep >> i & 1u))
                v->s[i] = s[i];
    }
}

/* glide (API 27, ST-46): here pitch_cur is in 1/16 semitone << GQ (the engines never read it) and moves to
 * pitch16 << GQ by gstep a CTL block, so the slide takes glide_ms whatever its size, even 2 s for a semitone
 * (44 samples a millisecond; no 64-bit multiply: |diff| < 2^19, CTL 32) */
static int32_t glide_step(int32_t diffq, int glide_ms)
{
    int32_t d = diffq < 0 ? -diffq : diffq, per = (int32_t)glide_ms * 44, s;
    if (glide_ms <= 0 || d == 0) return 0;
    s = (d * CTL + per - 1) / per;
    return s < 1 ? 1 : s;
}

static voice_t *mono_voice(track_t *t)          /* the part's sounding voice: gated first, then the newest */
{
    voice_t *v = 0;
    uint32_t i;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && (!v || (t->v[i].gate && !v->gate) || (t->v[i].gate == v->gate && t->v[i].age > v->age)))
            v = &t->v[i];
    return v;
}

int kit__eng_note_glide(int pt, int note, int vel, int from16, int glide_ms, int mono, int legato)
{
    if (okp(pt) && kit__obv_on(pt)) { kit__obv_note_on(pt, note, vel); return 1; }
    if (okp(pt) && kit__bs2_on(pt)) { kit__bs2_note_on(pt, note, vel); return 1; }
    if (okp(pt) && kit__juno_on(pt)) { kit__juno_note_glide(pt, note, vel, from16); return 1; }
    track_t *t;
    voice_t *v;
    uint32_t i;
    if (!okp(pt) || !part[pt].cur)
        return 0;
    t = &trk[pt];
    v = mono ? mono_voice(t) : 0;
    if (mono && v) {                               /* one voice: it takes the new note */
        int32_t cur = v->pitch_cur;
        for (i = 0; i < NVOICE; i++)               /* any other voice of the part lets go */
            if (&t->v[i] != v && t->v[i].active) { t->v[i].gate = 0; t->v[i].stage = 3; }
        v->note = (uint8_t)note;
        v->gate = 1;
        v->active = 1;
        v->age = ++vage;
        if (!legato) {                             /* MONO: a new attack on the same voice, its phases kept */
            part_t *P = &part[pt];
            uint32_t ph0 = v->ph[0], ph1 = v->ph[1], ph2 = v->ph[2];
            int32_t ks[8];
            memcpy(ks, v->s, sizeof ks);
            v->vel = (uint8_t)vel;
            v->mvel = (uint8_t)vel;
            v->stage = 1;
            v->pitch16 = pitch_of(pt, note);
            P->cur->note_on(t, v);
#if !TINE_OFF
            if (P->cur != &ENG_TINE)
#endif
            { v->ph[0] = ph0; v->ph[1] = ph1; v->ph[2] = ph2; }
            for (i = 0; i < 8u; i++)
                if (i != 2u && i != 3u && (P->cur->keep >> i & 1u))
                    v->s[i] = ks[i];
        }
        v->pitch16 = pitch_of(pt, note);
        v->pitch_cur = from16 >= 0 ? cur : v->pitch16 << GQ;
        v->gstep = glide_step((v->pitch16 << GQ) - v->pitch_cur, glide_ms);
        if (!v->gstep) v->pitch_cur = v->pitch16 << GQ;
        return 1;
    }
    kit__eng_note_on(pt, note, vel);
    for (i = 0; i < NVOICE; i++)                   /* the voice just started: glide it from the given pitch */
        if (t->v[i].active && t->v[i].gate && t->v[i].note == note && t->v[i].age == vage) {
            voice_t *w = &t->v[i];
            if (from16 >= 0 && glide_ms > 0) {
                w->pitch_cur = from16 << GQ;
                w->gstep = glide_step((w->pitch16 << GQ) - w->pitch_cur, glide_ms);
                if (!w->gstep) w->pitch_cur = w->pitch16 << GQ;
            }
            break;
        }
    return 1;
}

int kit__eng_retarget(int pt, int from_note, int note, int glide_ms)
{
    if (okp(pt) && kit__obv_on(pt)) return 0;
    if (okp(pt) && kit__bs2_on(pt)) return 0;
    if (okp(pt) && kit__juno_on(pt)) return 0;
    voice_t *v;
    if (!okp(pt) || !part[pt].cur)
        return 0;
    v = mono_voice(&trk[pt]);
    if (!v || !v->gate || v->note != from_note)
        return 0;
    v->note = (uint8_t)note;
    v->pitch16 = pitch_of(pt, note);
    v->gstep = glide_step((v->pitch16 << GQ) - v->pitch_cur, glide_ms);
    if (!v->gstep) v->pitch_cur = v->pitch16 << GQ;
    return 1;
}

void kit__eng_note_off(int pt, int note)
{
    if (okp(pt) && kit__obv_on(pt)) { kit__obv_note_off(pt, note); return; }
    if (okp(pt) && kit__bs2_on(pt)) { kit__bs2_note_off(pt, note); return; }
    if (okp(pt) && kit__juno_on(pt)) { kit__juno_note_off(pt, note); return; }
    uint32_t i;
    if (!okp(pt))
        return;
    for (i = 0; i < NVOICE; i++) {
        voice_t *v = &trk[pt].v[i];
        if (v->active && v->gate && v->note == note) {
            v->gate = 0;
            v->stage = 3;
        }
    }
}

void kit__eng_all_off(int pt)
{
    if (okp(pt) && kit__obv_on(pt)) { kit__obv_all_off(pt); return; }
    if (okp(pt) && kit__bs2_on(pt)) { kit__bs2_all_off(pt); return; }
    if (okp(pt) && kit__juno_on(pt)) { kit__juno_all_off(pt); return; }
    uint32_t i;
    if (!okp(pt))
        return;
    for (i = 0; i < NVOICE; i++) {
        voice_t *v = &trk[pt].v[i];
        if (v->active) {
            v->gate = 0;
            v->stage = 3;
        }
    }
}

static inline int32_t env_mul(int32_t x, uint32_t m)   /* x (Q24, >= 0) * m (Q16) */
{
    return (int32_t)((((uint32_t)x >> 8) * m) >> 8);
}

static int32_t env_tick_fmini(const part_t *P, voice_t *v)   /* FMINI's (fmini-1 voice.c, FMini-only build) */
{
    const uint8_t *e = P->fmini_amp;
    int32_t sus = (int32_t)(e[2] & 127) << 17;
    switch (v->stage) {
    case 1:
        {   /* the capacitor charges toward a level above full: a concave rise ending in a corner (no 64-bit multiply) */
            int32_t d = fm_charge(((5 << 22) - v->env) >> 1, (int32_t)(FM_ENV_LIN[e[0] & 127] >> 1)) << 1;
            v->env += d < 1 ? 1 : d;
        }
        if (v->env >= ENV_ONE) { v->env = ENV_ONE; v->stage = 2; }
        break;
    case 2:
        v->env += mulq16(sus - v->env, FM_ENV_EXP[e[1] & 127]);
        break;
    case 3:
        v->env -= mulq16(v->env, FM_ENV_EXP[e[3] == FM_ENV_FOLLOW_DECAY ? e[1] & 127 : e[3]]);
        if (v->env < (1 << 12)) { v->env = 0; v->stage = 0; v->active = 0; }
        break;
    default:
        break;
    }
    v->env_out = v->env >> 9;
    return v->env >> 9;
}

static int32_t env_tick(const part_t *P, voice_t *v)  /* once a block; returns Q15 */
{
    switch (v->stage) {
    case 1:
        v->env += (int32_t)P->atk_step;
        if (v->env >= ENV_ONE) { v->env = ENV_ONE; v->stage = 2; }
        break;
    case 2:
        if (v->env > P->sus_level)
            v->env = P->sus_level + env_mul(v->env - P->sus_level, P->dec_mul);
        if (P->sus_level == 0 && v->env < ENV_ONE / 1000) { v->env = 0; v->stage = 0; v->active = 0; }
        break;
    case 3:
        v->env = env_mul(v->env, P->rel_mul);
        if (v->env < ENV_ONE / 1000) { v->env = 0; v->stage = 0; v->active = 0; }
        break;
    default:
        break;
    }
    v->env_out = v->env >> 9;
    return v->env >> 9;
}

/* D-254: an FMini part's voices on both cores, as the Juno's (D-247). The voices' block settings are made here first,
 * in order (each voice's drift too: fmini_drift); then the later half render on the second core into fm_out1, the
 * rest here into out, and the sums are added (integers: the same samples as one core) */
static struct { track_t *t; const engine_t *e; uint32_t first, count; int w; } fm_job;
static uint8_t eng_width[NPART];               /* D-416: WIDTH, 0..100 */
void kit_track_width(int pt, int w) { if (okp(pt)) eng_width[pt] = (uint8_t)clamp(w, 0, KIT_WIDTH_MAX); }
int kit_track_width_of(int pt) { return okp(pt) ? eng_width[pt] : 0; }
/* a voice into out and, with WIDTH (w), its share of the side by its note: middle C in the middle, +-24 at the edges */
static void voice_wide(track_t *t, const engine_t *e, voice_t *v, int32_t *out, int32_t *side, const vmod_t *m, int w)
{
    int32_t vo[CTL] = {0}, pan;
    uint32_t i;
    if (!side) { e->render(t, v, out, CTL, m); return; }
    e->render(t, v, vo, CTL, m);
    pan = clamp(((int32_t)v->note - 60) * w * 14, -32767, 32767);
    for (i = 0; i < CTL; i++) {
        out[i] += vo[i];
        side[i] += mulq15(vo[i], pan);
    }
}
static vmod_t fm_m[NVOICE];                   /* the block's voices, in order: their settings and indexes */
static uint8_t fm_k[NVOICE];
static int32_t fm_out1[CTL], fm_side1[CTL];   /* D-414: the second core's voices' L-R (CoralFlower) */
static void fm_voices(uint32_t arg)
{
    uint32_t j, i;
    (void)arg;
    for (i = 0; i < CTL; i++)
        fm_out1[i] = fm_side1[i] = 0;
    for (j = fm_job.first; j < fm_job.first + fm_job.count; j++)
        voice_wide(fm_job.t, fm_job.e, &fm_job.t->v[fm_k[j]], fm_out1, fm_job.w ? fm_side1 : 0, &fm_m[j], fm_job.w);
}

/* D-293 (SLOOP study E4): the engines whose voice render writes only its own voice and adds into out, so their voices
 * split across the cores as the FMini's: Organ (WHEEL), Analog, Trio, Lo-fi, Noise, and CoralFlower VA (its latest
 * voice also sets the part's PAN and LFO-rate offsets, which only the part's block tick reads, on this core, before the
 * voices). Not Phase: one scratch for its fold (pd_xa / pd_xb) shared by its voices */
static int splits(const engine_t *e)
{
#if !TINE_OFF
    if (e == &ENG_TINE) return 1;
#endif
    return e == &ENG_FMINI || e == &ENG_WHEEL || e == &ENG_ANALOG || e == &ENG_TRIO || e == &ENG_LOFI || e == &ENG_NOISE
        || e == &ENG_CF_VA;
}

/* adds n samples (n a multiple of CTL) of part pt into mix (Q15) */
static uint32_t lfo_next(const track_t *t, int rate, int b)   /* the track's LFO, b samples into the block: a note length's place, or on by a CTL */
{
    uint32_t step, ph;
    if (rate < KIT_LFO_SYNC) return t->lfo_ph + FM_LFO_INC[clamp(rate + t->mod_rate, 0, 127)];
    ph = kit__lfo_sync((int)(t - trk), rate, t->mod_rate, &step);
    return ph + step * (uint32_t)b;
}

static void render_part(int pt, int32_t *mix, int n)
{
    track_t *t = &trk[pt];
    part_t *P = &part[pt];
    const engine_t *cur = P->cur;
    int32_t out[CTL];
    int b, i, k, pb = kit__track_pitch(pt) + kit__eng_edit_pitch(pt);     /* the track's bend and vibrato (synth.c) */
    if (!cur)
        return;
    for (b = 0; b < n; b += CTL) {
        const fmini_x_t *x = fmx[pt];
        int32_t lfo = 0;
        int32_t lfo_pitch = 0, lfo_cutoff = 0, lfo_volume = 0;
        if (x) {                                    /* FMINI: the part's LFO, a block at a time (fmini-1 voice.c) */
            uint32_t ph;
            kit_sound_lfo_t setting = P->fmini_lfo;
            t->lfo_ph = ph = lfo_next(t, setting.rate, b);
            t->lfo_val = setting.wave == KIT_LFO_TRI ? osc_tri(ph) : setting.wave == KIT_LFO_SAW ? (int32_t)(ph >> 16) - 32768
                       : setting.wave == KIT_LFO_SQUARE ? (ph < 0x80000000u ? 32767 : -32767) : osc_sine(ph);
            if (t->lfo_fade < 32767) {
                int32_t st = (int32_t)(FM_ENV_LIN[x->lfo[2] & 127] >> 9);
                t->lfo_fade = x->lfo[2] ? clamp(t->lfo_fade + (st ? st : 1), 0, 32767) : 32767;
            }
            lfo = mulq15(t->lfo_val, t->lfo_fade);
            if (setting.depth) {
                int32_t depth = setting.depth * 258;
                /* The added route has its own depth. Preset fade still applies to factory paths. */
                if (setting.target == KIT_LFO_PITCH) lfo_pitch = mulq15(t->lfo_val, depth) * 13 / 32768;
                else if (setting.target == KIT_LFO_CUTOFF) lfo_cutoff = mulq15(mulq15(t->lfo_val, depth), 12000);
                else lfo_volume = mulq15((t->lfo_val + 32768) >> 1, depth);
            }
        }
        uint32_t nr = 0, j;
        int split = splits(cur) && kit__core2_on(), live = 0;
        int32_t *const sdb = cur == &ENG_CF_VA && kit__side_dst[pt] ? kit__side_dst[pt] + b : 0;   /* D-414 */
        const int w = cur != &ENG_CF_VA && kit__side_dst[pt] ? eng_width[pt] : 0;               /* D-416: WIDTH */
        int32_t *const wsd = w ? kit__side_dst[pt] + b : 0;
        if (w) kit__side_got[pt] = 1;
        if (cur->block)
            cur->block(t);
        memset(out, 0, sizeof out);
        for (k = 0; k < NVOICE; k++) {
            voice_t *v = &t->v[k];
            vmod_t m;
            int32_t a;
            if (!v->active)
                continue;
            if (cur->ownenv && cur->done && cur->done(t, v)) {
                v->active = 0;
                v->stage = 0;
                continue;
            }
            a = cur->ownenv ? 32767 : x ? env_tick_fmini(P, v) : env_tick(P, v);
            if (!cur->ownenv) a = (a * v->vel) / 127;                 /* (FMINI too: on the FM-1 the velocity also carries the track's level) */
            if (x && x->mod[1])                     /* LFO -> amplitude */
                a = mulq15(a, 32767 - mulq15((lfo + 32768) >> 1, x->mod[1] * 258));
            if (lfo_volume) a = mulq15(a, 32767 - lfo_volume);
            if (cur->amp)
                a = cur->amp(t, v, a);
            if (!v->active)
                continue;
            if (v->pitch_cur != v->pitch16 << GQ) {  /* gliding (API 27): a step a block towards the note */
                int32_t d = (v->pitch16 << GQ) - v->pitch_cur, s = v->gstep ? v->gstep : 2047 << GQ;
                v->pitch_cur = d > s ? v->pitch_cur + s : d < -s ? v->pitch_cur - s : v->pitch16 << GQ;
            }
            m.pitch16 = (v->pitch_cur >> GQ) + pb;
            if (x && (lfo_pitch || x->mod[0] || x->mod[2])) {    /* LFO -> pitch, contour -> pitch */
                m.pitch16 = clamp(m.pitch16 + lfo_pitch + ((lfo * x->mod[0] * 3) >> 15) + ((a * x->mod[2] * 3) >> 15), 0, 2047);
            }
            /* FMini derives each oscillator's increment from pitch16 and its own tuning. */
            m.inc = x ? 0 : pitch_inc((uint32_t)clamp(m.pitch16, 0, 2047));
            m.amp0 = P->last_amp[k];
            m.amp1 = a;
            m.envq15 = cur->ownenv ? 0 : a;
            m.cutoff = lfo_cutoff;
            m.shape = 64 << 8;
            m.fine = 0;
            P->last_amp[k] = a;
            if (cur == &ENG_FMINI)
                fmini_drift(t, v);
            live = 1;
            if (cur == &ENG_CF_VA)
                kit_va[pt].side[k] = sdb;
            if (split) {
                fm_m[nr] = m;
                fm_k[nr++] = (uint8_t)k;
            } else
                voice_wide(t, cur, v, out, wsd, &m, w);
        }
        if (!live && !cur->post && !kit__spectrum_wants(pt))   /* no voice rendered and no effect: out is zeros, adding them changes
                                                     * nothing (#76: a quiet track's part still costs its adds every block) */
            continue;
        if (nr) {                                   /* (split) */
            uint32_t half = nr >= 2u ? (nr + 1u) / 2u : 0u, handed;
            fm_job.t = t;
            fm_job.e = cur;
            fm_job.w = w;
            fm_job.first = nr - half;
            fm_job.count = half;
            if (sdb)                                /* the second core's voices: their own side, added below */
                for (j = nr - half; j < nr; j++)
                    kit_va[pt].side[fm_k[j]] = fm_side1;
            handed = half && kit__core2_run(fm_voices, 0);
            for (j = 0; j < nr - half; j++)
                voice_wide(t, cur, &t->v[fm_k[j]], out, wsd, &fm_m[j], w);
            if (half) {
                if (!handed || kit__core2_wait() != 0)
                    fm_voices(0);                   /* not handed over, or dropped (one core from now on): here */
                for (i = 0; i < CTL; i++) {
                    out[i] += fm_out1[i];
                    if (sdb || wsd) (sdb ? sdb : wsd)[i] += fm_side1[i];
                }
            }
        }
        if (cur->post)
            cur->post(t, out, CTL);
        if (x) {                                    /* FMINI: the patch's LEVEL (112 = 0 dB, half a dB a step), and its rare
                                                     * peaks above the other engines' (a few patches reach twice: MINI BASS)
                                                     * taken down 4:1 over FM_KNEE, so one note never clips the mix */
            int32_t lv = FM_LEVEL_Q12[x->level & 127];
            if (kit__spectrum_wants(pt)) kit__spectrum_capture(out, CTL);
            for (i = 0; i < CTL; i++) {
                int32_t o = ((out[i] >> 4) * lv) >> 8;
                if (o > FM_KNEE) o = FM_KNEE + ((o - FM_KNEE) >> 2);
                else if (o < -FM_KNEE) o = -FM_KNEE + ((o + FM_KNEE) >> 2);
                mix[b + i] += o;
            }
        } else if (cur == &ENG_CF_VA) {
            if (kit__spectrum_wants(pt)) kit__spectrum_capture(out, CTL);
            for (i = 0; i < CTL; i++) {
                int32_t value = out[i];
                if (value > FM_KNEE) value = FM_KNEE + ((value - FM_KNEE) >> 2);
                else if (value < -FM_KNEE) value = -FM_KNEE + ((value + FM_KNEE) >> 2);
                mix[b + i] += value;
            }
        } else
            for (i = 0; i < CTL; i++)
                mix[b + i] += out[i];
    }
}

static __attribute__((noinline)) void render_engine(int pt, int32_t *buf, int n)
{
    if (kit__obv_on(pt)) kit__obv_render(pt, buf, n);
    else if (kit__bs2_on(pt)) kit__bs2_render(pt, buf, n);
    else if (kit__juno_on(pt)) kit__juno_render(pt, buf, n);       /* D-090 */
    else render_part(pt, buf, n);
}

static void render_edited_part(int pt, int32_t *buf, int n)
{
    track_t *t = &trk[pt];
    edit_motion_t *m = &edit_motion[pt];
    const kit_sound_lfo_t setting = part[pt].fmini_lfo;
    int b, j;
    for (b = 0; b < n; b += CTL) {
        int32_t wet[CTL] = {0};
        int cutoff = t->mod_cutoff, resonance = t->mod_resonance;
        int gain = 32767, signal = 0, pitch = 0;
        if (setting.depth) {
            uint32_t ph = t->lfo_ph = lfo_next(t, setting.rate, b);
            int wave = setting.wave == KIT_LFO_TRI ? osc_tri(ph)
                     : setting.wave == KIT_LFO_SAW ? (int32_t)(ph >> 16) - 32768
                     : setting.wave == KIT_LFO_SQUARE ? (ph < 0x80000000u ? 32767 : -32767) : osc_sine(ph);
            signal = mulq15(wave, setting.depth * 258);
            if (setting.target == KIT_LFO_PITCH) pitch = signal * 13 / 32768;
            else if (setting.target == KIT_LFO_CUTOFF) cutoff += signal / 512;
            else gain -= mulq15((wave + 32768) >> 1, setting.depth * 258);
        }
        if (m->vibrato) {
            m->vib_phase += 17140961u;      /* 5.5 Hz at 44.1 kHz, 32 frames */
            pitch += osc_tri(m->vib_phase) * m->vibrato * 8 / (32768 * 127);
        }
        m->pitch = pitch;
        /* Pitch alone can render directly into the caller's mix. */
        int filter = cutoff || resonance || (setting.depth && setting.target == KIT_LFO_CUTOFF);
        if (!filter && gain == 32767) {
            render_engine(pt, buf + b, CTL);
            continue;
        }
        /* D-428 (was D-408's mono): filtered or scaled here, the sound's side goes through the same filter and gain */
        int32_t *const sd = kit__side_dst[pt], side[CTL] = {0};
        if (sd) kit__side_dst[pt] = side;
        render_engine(pt, wet, CTL);
        if (sd) kit__side_dst[pt] = sd;
        if (filter) {
            int pole = clamp(64 + cutoff, 5, 125);
            int alpha = 128 + pole * pole;
            for (j = 0; j < CTL; j++) {
                int sample = clamp(wet[j], -32767, 32767);
                int32_t low = m->low + mulq15(sample - m->low, alpha);
                m->second += mulq15(low - m->second, alpha);
                m->low = low;
                wet[j] = m->second + (low - m->second) * (resonance + 64) / 64;
            }
            if (sd) for (j = 0; j < CTL; j++) {
                int sample = clamp(side[j], -32767, 32767);
                int32_t low = m->slow + mulq15(sample - m->slow, alpha);
                m->ssecond += mulq15(low - m->ssecond, alpha);
                m->slow = low;
                side[j] = m->ssecond + (low - m->ssecond) * (resonance + 64) / 64;
            }
        }
        for (j = 0; j < CTL; j++)
            buf[b + j] += gain == 32767 ? wet[j] : mulq15(wet[j], gain);
        if (sd) for (j = 0; j < CTL; j++)
            sd[b + j] += gain == 32767 ? side[j] : mulq15(side[j], gain);
    }
}

KIT_HOT void kit__eng_render_part(int pt, int32_t *buf, int n)
{
    if (!okp(pt)) return;
    if (edit_motion[pt].enabled && (part[pt].fmini_lfo.depth || edit_motion[pt].vibrato ||
        trk[pt].mod_cutoff || trk[pt].mod_resonance)) {
        render_edited_part(pt, buf, n);
    } else {
        if (edit_motion[pt].pitch) edit_motion[pt].pitch = 0;
        render_engine(pt, buf, n);
    }
}

void kit__eng_render(int32_t *mix, int n)        /* the parts without sends (synth.c takes the others, D-093) */
{
    int pt;
    for (pt = 0; pt < NPART; pt++)
        if (!kit__fx_sends(pt)) kit__eng_render_part(pt, mix, n);
}

/* the part's preset's sends (DRIVE CHORUS DELAY REVERB; stored + 1, 0 the default: fmini-1's FX_DEF) and, for an
 * FMini patch, its twelve bus settings (D-093). The Juno: its reverb on (preset p[45]) sends its MIX (p[46]) */
int kit__eng_fx(int pt, uint8_t sends[4], uint8_t bus12[12])
{
    static const uint8_t FX_DEF[4] = { 0, 24, 28, 36 };
    int k;
    for (k = 0; k < 4; k++) sends[k] = 0;
    if (!okp(pt)) return 0;
    if (kit__obv_on(pt)) { kit__obv_sends(pt, sends); return 0; }
    if (kit__juno_on(pt)) { kit__juno_sends(pt, sends); return 0; }
    if (!part[pt].pre) return 0;                 /* every engine's sound plays its preset's sends (the owner, D-094) */
    for (k = 0; k < 4; k++) sends[k] = part[pt].pre->fx[k] ? (uint8_t)(part[pt].pre->fx[k] - 1u) : FX_DEF[k];
    if (!fmx[pt] || part[pt].pre == &fmini_init_preset) return 0;
    for (k = 0; k < 12; k++) bus12[k] = fmx[pt]->fx[k];
    return 1;
}
