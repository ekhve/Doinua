/* SPDX-License-Identifier: GPL-3.0-only */
/* OberVave a1f660c voice allocator and mono mix adapter for fm1kit. */
#include "kit_internal.h"
#include "obervave_hooks.h"
#include "obervave/voice.h"
#include "obervave/bank.h"
#include "obervave/bank_own.h"
#ifdef __PI32V2__
void *memset(void *dst, int value, unsigned bytes);
#else
#include <string.h>
#endif


#define OBV_VOICES 8
/* Drone Uni at eight unison voices reaches 81% in Hello's mixed-track sweep. */
#define OBV_UNISON_MAX 6
#define OBV_BANK (sizeof obervave_bank / sizeof obervave_bank[0])
#define OBV_PRESETS (OBV_BANK + sizeof obervave_own / sizeof obervave_own[0])   /* then Doinua's own (#383) */
static const uint8_t *obv_row(int preset)
{
    if ((unsigned)preset < OBV_BANK) return obervave_bank[preset].param;
    return (unsigned)preset < OBV_PRESETS ? obervave_own[preset - OBV_BANK].param : 0;
}
enum { OBV_POLY, OBV_DUAL, OBV_UNISON, OBV_MONO };

typedef struct {
    obv_voice_t voice;
    uint32_t age;
    uint8_t track;
} slot_t;

typedef struct {
    uint8_t params[NPARAM];
    uint8_t enabled;
    obv_part_t part;
    uint32_t random;
    uint8_t held[128], velocity[128], count;
    int32_t last_pitch;
    int32_t samples[OBV_CONTROL_FRAMES], sides[OBV_CONTROL_FRAMES];
    unsigned cursor;
    uint8_t quiet;                              /* #418: the last control frame had no voice: its samples are 0 */
} obv_track_t;

static slot_t voices[OBV_VOICES];
static obv_track_t tracks[KIT_NTRACKS];
static uint32_t next_age;

static const uint8_t obv_init[NPARAM] = {
    [P_O1_WAVE] = 1, [P_O1_LVL] = 90, [P_O1_PW] = 64, [P_O2_PW] = 64,
    [P_O2_SEMI] = 24, [P_O2_FINE] = 64, [P_ENV_O2] = 64,
    [P_CUTOFF] = 95, [P_FTYPE] = 4, [P_FENV_AMT] = 64, [P_FMORPH] = 0,
    [P_AA] = 2, [P_AD] = 64, [P_AS] = 100, [P_AR] = 35, [P_VOLUME] = 90,
    [P_MODE] = OBV_POLY, [P_UNI_N] = 4, [P_BEND] = 2
};

#ifndef FM1_ENGINE_OFF_MASK
#define FM1_ENGINE_OFF_MASK 0u
#endif
#define OBV_IN (!(FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_OBERVAVE)))   /* a variant without OberVave (D-252): every call
                                                                           below folds to "not on"; the linker leaves it out */
int kit__obv_npresets(void) { return (int)OBV_PRESETS; }
const char *kit__obv_preset_name(int preset)
{
    if (preset == KIT__INIT_PRESET) return "Init OberVave";
    if ((unsigned)preset < OBV_BANK) return obervave_bank[preset].name;
    return (unsigned)preset < OBV_PRESETS ? obervave_own[preset - OBV_BANK].name : "?";
}

static int alive(const slot_t *slot) { return slot->voice.ae.stage != E_IDLE; }
int kit__obv_on(int track)
{
    if (!OBV_IN) return 0;
    return (unsigned)track < KIT_NTRACKS && tracks[track].enabled;
}
#define kit__obv_on(t) (OBV_IN && kit__obv_on(t))

void kit__obv_select(int track, int preset)
{
    if ((unsigned)track >= KIT_NTRACKS) return;
    for (unsigned i = 0; i < OBV_VOICES; ++i)
        if (voices[i].track == track) memset(&voices[i], 0, sizeof voices[i]);
    obv_track_t *state = &tracks[track];
    memset(state, 0, sizeof *state);
    state->cursor = OBV_CONTROL_FRAMES;
    state->random = 0x9e3779b9u ^ (uint32_t)track;
    state->part.lfo_rnd_a = xorshift(&state->random);
    state->part.lfo_rnd_b = xorshift(&state->random);
    const uint8_t *params = preset == KIT__INIT_PRESET ? obv_init :
                            obv_row(preset);
    if (params) {
        for (int i = 0; i < NPARAM; ++i) state->params[i] = params[i];
        state->enabled = 1;
    }
}

int kit__obv_filter_of(int t, kit_sound_filter_t *filter)
{
    const uint8_t *p = tracks[t].params;
    if (!filter) return 0;
    *filter = (kit_sound_filter_t){p[P_CUTOFF], p[P_RESO], p[P_FENV_AMT], p[P_KEYTRK]};
    return 1;
}

int kit__obv_filter(int t, const kit_sound_filter_t *filter)
{
    uint8_t *p = tracks[t].params;
    uint32_t lock;
    if (!filter) return 0;
    lock = kit__lock();
    p[P_CUTOFF] = clampi(filter->cutoff, 0, 127);
    p[P_RESO] = clampi(filter->resonance, 0, 127);
    p[P_FENV_AMT] = clampi(filter->amount, 0, 127);
    p[P_KEYTRK] = clampi(filter->keytrack, 0, 127);
    kit__unlock(lock);
    return 1;
}

int kit__obv_envelope_of(int t, int kind, uint8_t values[4])
{
    const uint8_t *p = tracks[t].params + (kind == KIT_ENV_FILTER ? P_FA : P_AA);
    if (!values) return 0;
    for (int i = 0; i < 4; ++i) values[i] = p[i];
    return 1;
}

int kit__obv_envelope(int t, int kind, int control, int value)
{
    uint32_t lock = kit__lock();
    tracks[t].params[(kind == KIT_ENV_FILTER ? P_FA : P_AA) + control] = clampi(value, 0, 127);
    kit__unlock(lock);
    return 1;
}

/* Find the duration with powers of the native decay coefficient. The
 * editor can draw long envelopes without simulating each audio block. */
static int obv_transition_ms(int32_t distance, int32_t remaining, int32_t coefficient)
{
    int32_t factors[17];
    uint32_t ticks = 0;
    factors[0] = ENV_ONE - coefficient;
    for (int i = 1; i < 17; ++i)
        factors[i] = obv_env_scale(factors[i - 1], factors[i - 1]);
    for (int i = 16; i >= 0; --i) {
        int32_t next = obv_env_scale(distance, factors[i]);
        if (next > remaining) {
            distance = next;
            ticks += 1u << i;
        }
    }
    return ((ticks + 1) * OBV_CONTROL_FRAMES * 1000u + KIT_FS / 2) / KIT_FS;
}

int kit__obv_envelope_ms(int control, int dial)
{
    /* Attack ends at full level. Decay and release indicate 99% of their transition. */
    const int32_t overshoot = ENV_ONE * 3 >> 3;
    if (control == KIT_ENV_ATTACK)
        return obv_transition_ms(ENV_ONE + overshoot, overshoot, ENV_K_ATT[dial]);
    return obv_transition_ms(ENV_ONE, ENV_ONE / 100, ENV_K_DEC[dial]);
}

#if OBV_IN                                      /* a variant without OberVave: engines.c answers these (D-252) */
int kit_track_obv_voice_of(int t, kit_obv_voice_t *voice)
{
    const uint8_t *p;
    if (!kit__obv_on(t) || !voice) return 0;
    p = tracks[t].params;
    *voice = (kit_obv_voice_t){p[P_MODE], p[P_GLIDE], clampi(p[P_UNI_N], 1, OBV_UNISON_MAX), p[P_UNI_DET]};
    return 1;
}

int kit_track_obv_voice(int t, const kit_obv_voice_t *voice)
{
    uint8_t *p;
    uint32_t lock;
    if (!kit__obv_on(t) || !voice) return 0;
    lock = kit__lock();
    p = tracks[t].params;
    p[P_MODE] = clampi(voice->mode, KIT_OBV_POLY, KIT_OBV_MONO);
    p[P_GLIDE] = clampi(voice->glide, 0, 127);
    p[P_UNI_N] = clampi(voice->unison, 1, OBV_UNISON_MAX);
    p[P_UNI_DET] = clampi(voice->detune, 0, 127);
    kit__unlock(lock);
    return 1;
}

/* API 68 (D-255): the controls the OberVave's own pages set (fm1kit.h), each with its range; -1 for any other number */
_Static_assert((int)KIT_OBV_O1_WAVE == (int)P_O1_WAVE && (int)KIT_OBV_NOISE == (int)P_NOISE && (int)KIT_OBV_O2_SEMI == (int)P_O2_SEMI &&
               (int)KIT_OBV_O2_FINE == (int)P_O2_FINE && (int)KIT_OBV_DRIVE == (int)P_DRIVE && (int)KIT_OBV_VINTAGE == (int)P_VINTAGE &&
               (int)KIT_OBV_SPREAD == (int)P_SPREAD && (int)KIT_OBV_BEND == (int)P_BEND, "fm1kit.h's OberVave numbers are the engine's");
static int obv_param_max(int param)
{
    switch (param) {
    case P_O1_WAVE: case P_O2_WAVE: return 3;
    case P_SYNC: return 1;
    case P_O2_SEMI: return 48;
    case P_BEND: return 24;
    case P_O1_PW: case P_O1_LVL: case P_NOISE: case P_O2_PW: case P_O2_LVL: case P_XMOD: case P_ENV_O2:
    case P_O2_FINE: case P_DRIVE: case P_VINTAGE: case P_SPREAD: return 127;
    default: return -1;
    }
}

int kit_track_obv_param_of(int t, int param)
{
    if (!kit__obv_on(t) || obv_param_max(param) < 0) return -1;
    return tracks[t].params[param];
}

int kit_track_obv_param(int t, int param, int value)
{
    int max = obv_param_max(param);
    uint32_t lock;
    if (!kit__obv_on(t) || max < 0) return 0;
    lock = kit__lock();
    tracks[t].params[param] = (uint8_t)clampi(value, 0, max);
    kit__unlock(lock);
    return 1;
}

int kit_obv_glide_ms(int dial)
{
    if (!OBV_IN) return 0;
    return dial > 0 ? obv_transition_ms(ENV_ONE, ENV_ONE / 100,
                                        obv_glide_coefficient[clampi(dial, 1, 127)] << 8) : 0;
}
#endif

static slot_t *oldest(int track, uint32_t first_new_age)
{
    slot_t *best = 0;
    for (unsigned i = 0; i < OBV_VOICES; ++i) {
        slot_t *slot = &voices[i];
        if (track >= 0 && (slot->track != track || !alive(slot))) continue;
        if (!alive(slot)) return slot;
        if (slot->age >= first_new_age) continue;
        if (!best || slot->voice.gate < best->voice.gate ||
            (slot->voice.gate == best->voice.gate && slot->age < best->age)) best = slot;
    }
    return best;
}

int kit__obv_steal(int track)
{
    slot_t *slot = oldest(track, UINT32_MAX);
    if (!slot) return 0;
    memset(slot, 0, sizeof *slot);
    return 1;
}

__attribute__((weak)) uint8_t kit__obv_cap[KIT_NTRACKS];   /* #343 (synth.c sets it; weak: one copy whichever file links) */

KIT_SMALL static void trigger(int track, int note, int velocity)
{
    static const int8_t pan_card[OBV_VOICES] = {-40, 40, -24, 24, -56, 56, -10, 10};
    obv_track_t *state = &tracks[track];
    const uint8_t *p = state->params;
    unsigned mode = p[P_MODE];
    int count = mode == OBV_UNISON ? clampi(p[P_UNI_N], 1, OBV_UNISON_MAX) :
                mode == OBV_DUAL ? 2 : 1;
    if (kit__obv_cap[track] && count > kit__obv_cap[track]) count = kit__obv_cap[track];   /* #343: those that fit */
    kit__obv_cap[track] = 0;
    unsigned reused = 0;
    uint32_t first_new_age = next_age + 1;
    int spread = p[P_SPREAD], detune = (p[P_UNI_DET] * p[P_UNI_DET]) >> 6;
    int had_gate = 0;
    if (mode >= OBV_UNISON) {
        for (unsigned i = 0; i < OBV_VOICES; ++i) {
            slot_t *slot = &voices[i];
            if (slot->track != track || !slot->voice.gate) continue;
            obv_voice_legato(&slot->voice, p, (uint8_t)note, slot->voice.det8,
                             count > 1 ? ((128 * (int)reused / (count - 1) - 64) * spread) >> 7 : 0);
            ++reused;
        }
        had_gate = reused != 0;
    } else {
        for (unsigned i = 0; i < OBV_VOICES; ++i)
            had_gate |= voices[i].track == track && voices[i].voice.gate;
    }
    for (int i = (int)reused; i < count; ++i) {
        slot_t *slot = oldest(-1, first_new_age);
        if (!slot) break;
        int det = mode == OBV_DUAL ? (i ? detune / 2 : -detune / 2) :
                  count > 1 ? 2 * detune * i / (count - 1) - detune : 0;
        int pan = mode == OBV_DUAL ? (i ? 48 : -48) :
                  count > 1 ? 128 * i / (count - 1) - 64 :
                  mode == OBV_POLY ? pan_card[slot - voices] : 0;
        memset(slot, 0, sizeof *slot);
        slot->track = (uint8_t)track;
        slot->age = ++next_age;
        slot->voice.render.noise = xorshift(&state->random);
        obv_voice_start(&slot->voice, p, (uint8_t)note, (uint8_t)velocity, state->last_pitch,
                        det, (pan * spread) >> 7);
    }
    state->last_pitch = note << 16;
    if (!had_gate && p[P_LFO_PHASE] == LP_SYNC) state->part.lfo_ph = 0;
}

void kit__obv_note_on(int track, int note, int velocity)
{
    if (!kit__obv_on(track) || (unsigned)note >= 128) return;
    obv_track_t *state = &tracks[track];
    for (unsigned i = 0; i < state->count; ++i) {
        if (state->held[i] != note) continue;
        --state->count;
        for (; i < state->count; ++i) state->held[i] = state->held[i + 1];
        break;
    }
    state->held[state->count++] = (uint8_t)note;
    state->velocity[note] = (uint8_t)clampi(velocity, 1, 127);
    trigger(track, note, state->velocity[note]);
}

void kit__obv_note_off(int track, int note)
{
    if (!kit__obv_on(track) || (unsigned)note >= 128) return;
    obv_track_t *state = &tracks[track];
    unsigned last = state->count && state->held[state->count - 1] == note;
    for (unsigned i = 0; i < state->count; ++i) {
        if (state->held[i] != note) continue;
        --state->count;
        for (; i < state->count; ++i) state->held[i] = state->held[i + 1];
        break;
    }
    if (state->params[P_MODE] >= OBV_UNISON && last && state->count) {
        int next = state->held[state->count - 1];
        trigger(track, next, state->velocity[next]);
        return;
    }
    for (unsigned i = 0; i < OBV_VOICES; ++i)
        if (voices[i].track == track && voices[i].voice.note == note) voices[i].voice.gate = 0;
}

void kit__obv_all_off(int track)
{
    if (!kit__obv_on(track)) return;
    tracks[track].count = 0;
    for (unsigned i = 0; i < OBV_VOICES; ++i)
        if (voices[i].track == track) voices[i].voice.gate = 0;
}

static int count_voices(int track, int note, int releasing)
{
    int count = 0;
    for (unsigned i = 0; i < OBV_VOICES; ++i) {
        const slot_t *slot = &voices[i];
        count += slot->track == track && alive(slot) &&
                 (note < 0 || slot->voice.note == note) && (!releasing || !slot->voice.gate);
    }
    return count;
}

int kit__obv_nactive(int track) { return count_voices(track, -1, 0); }
int kit__obv_nreleasing(int track) { return count_voices(track, -1, 1); }
int kit__obv_has(int track, int note) { return count_voices(track, note, 0) != 0; }

/* #76 (as the FMini's D-254): a part's voices on both cores. The part's block tick is here first; then the later half
 * of the voices (each its block settings and its render: they write only their own voice and read the part) go to the
 * second core into obv_st1, the rest here, and the integer sums are added: the same samples as one core */
static struct { obv_track_t *state; uint32_t first, count; } obv_job;
static uint8_t obv_k[OBV_VOICES];
static int32_t obv_st1[2 * OBV_CONTROL_FRAMES];
static void obv_voices(uint32_t arg)
{
    uint32_t j, i;
    (void)arg;
    for (i = 0; i < 2 * OBV_CONTROL_FRAMES; i++) obv_st1[i] = 0;
    for (j = obv_job.first; j < obv_job.first + obv_job.count; j++) {
        slot_t *slot = &voices[obv_k[j]];
        obv_voice_block(&slot->voice, &obv_job.state->part, obv_job.state->params, obv_k[j], 0);
        obv_voice_render(&slot->voice.render, &obv_job.state->part.render, obv_st1);
    }
}

void kit__obv_render(int track, int32_t *mix, int count)
{
    if (!kit__obv_on(track)) return;
    obv_track_t *state = &tracks[track];
    int32_t *side = kit__side_dst[track];
    while (count > 0) {
        unsigned k;
        if (state->cursor == OBV_CONTROL_FRAMES) {
            int32_t stereo[2 * OBV_CONTROL_FRAMES] = {0};
            int bend = kit__track_bend_raw(track);
            int modulation = kit__eng_edit_pitch(track);
            if (modulation) {
                int range = state->params[P_BEND];
                bend += modulation * 512 / (range ? range : 1);
                if (bend < -8192) bend = -8192;
                if (bend > 8191) bend = 8191;
            }
            obv_part_tick(&state->part, state->params, &state->random, bend);
            uint32_t nr = 0, half = 0, handed = 0;
            for (unsigned i = 0; i < OBV_VOICES; ++i)
                if (voices[i].track == track && alive(&voices[i])) obv_k[nr++] = (uint8_t)i;
            if (nr >= 2u && kit__core2_on()) {
                half = nr / 2u;
                obv_job.state = state;
                obv_job.first = nr - half;
                obv_job.count = half;
                handed = (uint32_t)kit__core2_run(obv_voices, 0);
            }
            for (uint32_t j = 0; j < nr - half; ++j) {
                slot_t *slot = &voices[obv_k[j]];
                obv_voice_block(&slot->voice, &state->part, state->params, obv_k[j], 0);
                obv_voice_render(&slot->voice.render, &state->part.render, stereo);
            }
            if (half) {
                if (!handed || kit__core2_wait() != 0) obv_voices(0);   /* not handed over, or dropped: here */
                for (unsigned i = 0; i < 2 * OBV_CONTROL_FRAMES; ++i) stereo[i] += obv_st1[i];
            }
            for (unsigned i = 0; i < OBV_CONTROL_FRAMES; ++i) {
                /* Sum the stereo pair to match the kit's mono playback level; the difference is its stereo (D-408) */
                state->samples[i] = stereo[2 * i] + stereo[2 * i + 1];
                state->sides[i] = stereo[2 * i] - stereo[2 * i + 1];
            }
            state->cursor = 0;
            state->quiet = nr == 0;
        }
        k = OBV_CONTROL_FRAMES - state->cursor;
        if (k > (unsigned)count) k = (unsigned)count;
        count -= (int)k;
        if (state->quiet) {                     /* #418: no voice on the track: zeros, not added (the part still ticks) */
            mix += k;
            if (side) side += k;
            state->cursor += k;
            continue;
        }
        for (; k; k--) {
            if (side) { *side++ += state->sides[state->cursor]; kit__side_got[track] = 1; }
            *mix++ += state->samples[state->cursor++];
        }
    }
}


/* The filter stage already applies OberVave's drive. Feed its three wet
 * levels into Doinua's existing shared chorus, delay and reverb returns. */
void kit__obv_sends(int track, uint8_t sends[4])
{
    if (!kit__obv_on(track)) return;
    const uint8_t *params = tracks[track].params;
    sends[0] = 0;
    sends[1] = params[P_CHO_MIX];
    sends[2] = params[P_DLY_MIX];
    sends[3] = params[P_REV_MIX];
}

int kit__obv_preset_arp(int preset, kit_preset_arp_t *arp)
{
    static const uint8_t modes[] = {0, 0, 1, 2, 4, 3};
    static const uint8_t ticks[] = {24, 12, 8, 6, 4, 3, 2};
    if ((unsigned)preset >= OBV_PRESETS || !arp) return 0;
    const uint8_t *p = obv_row(preset);
    if (!p[P_ARP_MODE] || p[P_ARP_MODE] >= sizeof modes || p[P_ARP_DIV] >= sizeof ticks) return 0;
    *arp = (kit_preset_arp_t){modes[p[P_ARP_MODE]], ticks[p[P_ARP_DIV]], p[P_ARP_OCT],
                             (uint8_t)(p[P_ARP_GATE] + 1u), 0, 127};
    return 1;
}
