/* SPDX-License-Identifier: GPL-3.0-only */
/* ST-92: the kit holds its lock while changing a track's mono synth. */
#include "kit_internal.h"
#include "bs2/control.h"
#include "bs2/bs2_bank.h"
#include "bs2_hooks.h"

/* C4 at velocity 100: match the kit Piano/Analog range while preserving patch dynamics. */
#define BS2_MIX_GAIN 49152.f

static bs2_track_t tracks[KIT_NTRACKS] KIT_BIG;
static uint8_t enabled[KIT_NTRACKS];
static uint8_t slide_legato[KIT_NTRACKS];   /* D-258: MONO with SLIDE LEGATO, which the engine's triggering has not */

/* The owner-approved Clean Punch audition (issue #7). */
static const patch_t clean_punch = {
    .wave1 = WAVE_TRI, .range1 = RANGE_4, .lvl1 = 18,
    .wave2 = WAVE_SINE, .range2 = RANGE_8, .lvl2 = 14,
    .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 114,
    .filter = FLT_LP24, .cutoff = 55, .drive = 5, .key_trk = 3,
    .amp_a = 9, .amp_d = 56, .amp_s = 69, .amp_r = 46, .vel_amp = 24,
    .glide = 46, .env_trig = { ENVT_AUTOGLIDE, ENVT_AUTOGLIDE },
};

/* #209 (D-288): r10.groove's SUB and BASS (FINGER) at their defaults, matched by measurement (harmonics 1..10 at the
 * attack, the body and late; the -10 and -30 dB times) on Bass Something 2. Sub Bass: the sub is the note, oscillator 1
 * a sine an octave up (-19 dB), oscillator 2 a sine a twelfth up (-24 dB), legato as r10's SUB. Bass Guitar: a narrow
 * pulse (17 %: the notch near the 6th harmonic a plucked string has) through a closing low-pass, a new pluck each note */
static const patch_t sub_bass = {
    .wave1 = WAVE_SINE, .range1 = RANGE_4, .lvl1 = 13,
    .wave2 = WAVE_SINE, .range2 = RANGE_4, .coarse2 = 7, .lvl2 = 6,
    .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 119,
    .filter = FLT_LP24, .cutoff = 98,
    .amp_a = 3, .amp_d = 40, .amp_s = 127, .amp_r = 48,   /* (attack 3: no click as the sine starts, the owner heard one at 0) */
    .env_trig = { ENVT_SINGLE, ENVT_SINGLE },
};

static const patch_t moog_bass = {      /* D-326: searched on this engine to the owner's Moog bass (E1, held), from Sync Punch */
    .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 112,
    .wave2 = WAVE_SAW, .range2 = RANGE_8, .fine2 = 15, .lvl2 = 127, .sync = 1, .ring = 48, .pw1 = 50, .pw2 = 50,
    .sub_wave = SUB_SQUARE, .sub_oct = 1,
    .filter = FLT_LP24, .cutoff = 60, .reso = 16, .drive = 40, .key_trk = 7, .dist = 8,
    .menv_a = 8, .menv_d = 80, .menv_r = 30, .menv_cut = 21, .menv_o2 = 38,
    .amp_a = 32, .amp_s = 120, .amp_r = 30, .vel_amp = 63,
    .lfo = {{.rate = 75}},
    .env_trig = { ENVT_MULTI, ENVT_MULTI },
};

static const patch_t trap_808 = {       /* D-328: the long 808 under a trap beat, its notes sliding into each other */
    .wave1 = WAVE_SINE, .range1 = RANGE_16, .lvl1 = 127, .sub_oct = 1,
    .filter = FLT_LP24, .cutoff = 127, .drive = 40, .dist = 30,
    .menv_d = 25, .menv_o1 = 40, .glide = 30,
    .amp_d = 100, .amp_s = 60, .amp_r = 40,
    .env_trig = { ENVT_MULTI, ENVT_MULTI },
};

/* D-344: our own Sub-37-style sounds, after AMBER37's (Marcus Padrini's FM-1 firmware; the owner, 2026-12-24: "make our
 * own"): set by ear on this engine, none of its preset data. Taurus Pedal: two saws a hair apart an octave down, the
 * sub, a ladder that thumps open and settles; Duo Lead: a saw and a pulse a few cents apart gliding between notes, a
 * vibrato that fades in; Tribe S&H: a resonant, driven mono whose cutoff jumps to a new place eight times a second */
static const patch_t taurus_pedal = {
    .wave1 = WAVE_SAW, .range1 = RANGE_16, .lvl1 = 110,
    .wave2 = WAVE_SAW, .range2 = RANGE_16, .fine2 = 9, .lvl2 = 100,
    .sub_wave = SUB_SQUARE, .sub_oct = 1, .lvl_sub = 60,
    .filter = FLT_LP24, .cutoff = 34, .reso = 14, .drive = 34, .key_trk = 4,
    .menv_d = 62, .menv_s = 10, .menv_r = 40, .menv_cut = 30,
    .amp_a = 2, .amp_d = 90, .amp_s = 112, .amp_r = 44, .vel_amp = 30,
    .glide = 18, .env_trig = { ENVT_AUTOGLIDE, ENVT_AUTOGLIDE },
};
static const patch_t duo_lead = {
    .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 108,
    .wave2 = WAVE_PULSE, .range2 = RANGE_8, .fine2 = 14, .lvl2 = 92, .pw1 = 50, .pw2 = 38,
    .filter = FLT_LP24, .cutoff = 66, .reso = 30, .drive = 28, .key_trk = 5,
    .menv_a = 6, .menv_d = 58, .menv_s = 30, .menv_r = 40, .menv_cut = 22,
    .amp_a = 4, .amp_d = 60, .amp_s = 118, .amp_r = 46, .vel_amp = 24,
    .lfo = { { .wave = LFO_TRI, .rate = 122, .depth = { 2, 2 } } }, .lfo_delay = { 70, 0 },
    .glide = 40, .env_trig = { ENVT_AUTOGLIDE, ENVT_AUTOGLIDE },
};
static const patch_t tribe_sh = {
    .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 112,
    .wave2 = WAVE_PULSE, .range2 = RANGE_8, .coarse2 = 12, .lvl2 = 70, .pw2 = 30,
    .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 50, .noise = 10,
    .filter = FLT_LP24, .cutoff = 40, .reso = 92, .drive = 62, .key_trk = 4,
    .menv_d = 44, .menv_r = 24, .menv_cut = 34,
    .amp_a = 1, .amp_d = 70, .amp_s = 50, .amp_r = 26, .vel_amp = 30,
    .lfo = { { 0 }, { .wave = LFO_SH, .rate = 136, .depth = { 24, 0 } } }, .lfo_slew = { 0, 20 },
    .glide = 12, .env_trig = { ENVT_MULTI, ENVT_MULTI },
};

static const patch_t bass_guitar = {
    .wave1 = WAVE_PULSE, .range1 = RANGE_8, .lvl1 = 121, .pw1 = 17,
    .sub_wave = SUB_SINE, .sub_oct = 1,
    .filter = FLT_LP24, .cutoff = 38, .reso = 11, .drive = 36, .key_trk = 3, .noise = 12,
    .menv_d = 101, .menv_r = 30, .menv_cut = 3,
    .amp_a = 2, .amp_d = 120, .amp_s = 0, .amp_r = 48,    /* (attack 2: the pluck without a click) */
    .env_trig = { ENVT_MULTI, ENVT_MULTI },
};

static const patch_t bs2_init = {
    .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 90,
    .filter = FLT_LP24, .cutoff = 100,
    .amp_d = 35, .amp_s = 100, .amp_r = 35,
    .env_trig = {ENVT_AUTOGLIDE, ENVT_AUTOGLIDE}
};

int kit__bs2_npresets(void) { return BS2_N + 8; }   /* the bank's, Clean Punch, Sub Bass, Bass Guitar, Moog Bass,
                                                     * Trap 808, Taurus Pedal, Duo Lead, Tribe S&H (D-344; appended: saved songs keep their numbers) */
static const patch_t *const XTRA[] = { &clean_punch, &sub_bass, &bass_guitar, &moog_bass, &trap_808, &taurus_pedal, &duo_lead, &tribe_sh };
static const char *const XTRA_NAME[] = { "Clean Punch", "Sub Bass", "Bass Guitar", "Moog Bass", "Trap 808", "Taurus Pedal", "Duo Lead", "Tribe S&H" };
const char *kit__bs2_preset_name(int p)
{
    if (p == KIT__INIT_PRESET) return "Init BS2";
    if (p >= BS2_N && p < BS2_N + 8) return XTRA_NAME[p - BS2_N];
    return p >= 0 && p < BS2_N ? BS2_NAMES[p] : "?";
}

void kit__bs2_select(int t, int p)
{
    patch_t patch = {0};
    char name[17];
    enabled[t] = 0;
    slide_legato[t] = 0;
    if (p == KIT__INIT_PRESET) {
        patch = bs2_init;
    } else if (p >= BS2_N && p < BS2_N + 8) {
        patch = *XTRA[p - BS2_N];
    } else {
        if (p < 0 || p >= BS2_N) return;
        if (!bsx_import(BS2_PATCHES[p], sizeof BS2_PATCHES[p], &patch, name)) return;
    }
    bs2_prepare(&tracks[t], &patch);
    enabled[t] = 1;
}

int kit__bs2_on(int t) { return (unsigned)t < KIT_NTRACKS && enabled[t]; }

static int dial7(int value)
{
    return value < 0 ? 0 : value > 127 ? 127 : value;
}

int kit_track_bs2_glide_of(int t)
{
    return kit__bs2_on(t) ? tracks[t].patch.glide : -1;
}

int kit_track_bs2_glide(int t, int dial)
{
    uint32_t lock;
    if (!kit__bs2_on(t)) return 0;
    lock = kit__lock();
    tracks[t].patch.glide = dial7(dial);
    kit__unlock(lock);
    return 1;
}

int kit_bs2_glide_ms(int dial)
{
    return (int)(glide_time(dial7(dial)) * 1000.f + 0.5f);
}

/* D-258: MODE and SLIDE on the engine's envelope triggering (ENVT_MULTI starts them again at each note, ENVT_SINGLE not
 * while legato, ENVT_AUTOGLIDE neither and glides only while legato); MONO with SLIDE LEGATO keeps ENVT_MULTI and jumps
 * the pitch here (kit__bs2_note_on) */
int kit_track_bs2_mode_of(int t)
{
    if (!kit__bs2_on(t)) return -1;
    return tracks[t].patch.env_trig[0] == ENVT_MULTI ? KIT_BS2_MONO : KIT_BS2_LEGATO;
}

int kit_track_bs2_slide_of(int t)
{
    const patch_t *p;
    if (!kit__bs2_on(t)) return -1;
    p = &tracks[t].patch;
    return slide_legato[t] || p->env_trig[0] == ENVT_AUTOGLIDE || p->env_trig[1] == ENVT_AUTOGLIDE ? KIT_SLIDE_LEGATO
                                                                                                     : KIT_SLIDE_ALWAYS;
}

int kit_track_bs2_voice(int t, int mode, int slide)
{
    uint32_t lock;
    int trig;
    if (!kit__bs2_on(t)) return 0;
    mode = mode == KIT_BS2_LEGATO;
    slide = slide == KIT_SLIDE_LEGATO;
    trig = mode && slide ? ENVT_AUTOGLIDE : mode ? ENVT_SINGLE : ENVT_MULTI;
    lock = kit__lock();
    tracks[t].patch.env_trig[0] = tracks[t].patch.env_trig[1] = (uint8_t)trig;
    slide_legato[t] = (uint8_t)(slide && !mode);
    kit__unlock(lock);
    return 1;
}

int kit_track_bs2_osc_of(int t, int oscillator, kit_bs2_osc_t *osc)
{
    if (!kit__bs2_on(t) || !osc || (unsigned)oscillator >= 2) return 0;
    const patch_t *p = &tracks[t].patch;
    *osc = oscillator ? (kit_bs2_osc_t){p->wave2, p->range2, p->coarse2, p->fine2} :
                        (kit_bs2_osc_t){p->wave1, p->range1, p->coarse1, p->fine1};
    return 1;
}

int kit_track_bs2_osc(int t, int oscillator, const kit_bs2_osc_t *osc)
{
    if (!kit__bs2_on(t) || !osc || (unsigned)oscillator >= 2) return 0;
    uint32_t lock = kit__lock();
    bs2_track_t *state = &tracks[t];
    patch_t *p = &state->patch;
    int wave = bs2_clamp(osc->wave, 0, NWAVES - 1);
    int range = bs2_clamp(osc->footage, 0, NRANGE - 1);
    int coarse = bs2_clamp(osc->semitones, -12, 12);
    int fine = bs2_clamp(osc->cents, -100, 100);
    if (oscillator) {
        p->wave2 = state->step.wave2 = wave;
        p->range2 = range; p->coarse2 = coarse; p->fine2 = fine;
    } else {
        p->wave1 = state->step.wave = wave;
        p->range1 = range; p->coarse1 = coarse; p->fine1 = fine;
    }
    state->remaining = 0;
    kit__unlock(lock);
    return 1;
}

int kit_track_bs2_levels_of(int t, uint8_t levels[4])
{
    if (!kit__bs2_on(t) || !levels) return 0;
    const patch_t *p = &tracks[t].patch;
    levels[0] = p->lvl1; levels[1] = p->lvl2;
    levels[2] = p->lvl_sub; levels[3] = p->noise;
    return 1;
}

int kit_track_bs2_levels(int t, const uint8_t levels[4])
{
    if (!kit__bs2_on(t) || !levels) return 0;
    uint32_t lock = kit__lock();
    patch_t *p = &tracks[t].patch;
    p->lvl1 = dial7(levels[0]); p->lvl2 = dial7(levels[1]);
    p->lvl_sub = dial7(levels[2]); p->noise = dial7(levels[3]);
    bs2_update_levels(&tracks[t]);
    kit__unlock(lock);
    return 1;
}

int kit__bs2_filter_of(int t, kit_sound_filter_t *filter)
{
    const patch_t *p = &tracks[t].patch;
    if (!filter) return 0;
    *filter = (kit_sound_filter_t){p->cutoff, p->reso, p->menv_cut + 64, (p->key_trk * 127 + 3) / 7};
    return 1;
}

int kit__bs2_filter(int t, const kit_sound_filter_t *filter)
{
    patch_t *p = &tracks[t].patch;
    uint32_t lock;
    if (!filter) return 0;
    lock = kit__lock();
    p->cutoff = dial7(filter->cutoff);
    p->reso = dial7(filter->resonance);
    p->menv_cut = dial7(filter->amount ? filter->amount : 1) - 64;
    p->key_trk = (dial7(filter->keytrack) * 7 + 63) / 127;
    kit__unlock(lock);
    return 1;
}

static uint8_t *bs2_envelope_control(patch_t *p, int kind, int control)
{
    uint8_t *amp[] = {&p->amp_a, &p->amp_d, &p->amp_s, &p->amp_r};
    uint8_t *mod[] = {&p->menv_a, &p->menv_d, &p->menv_s, &p->menv_r};
    return kind == KIT_ENV_AMP ? amp[control] : mod[control];
}

int kit__bs2_envelope_of(int t, int kind, uint8_t values[4])
{
    if (!values) return 0;
    for (int i = 0; i < 4; ++i)
        values[i] = *bs2_envelope_control(&tracks[t].patch, kind, i);
    return 1;
}

int kit__bs2_envelope(int t, int kind, int control, int value)
{
    uint32_t lock = kit__lock();
    *bs2_envelope_control(&tracks[t].patch, kind, control) = dial7(value);
    bs2_update_envelopes(&tracks[t]);
    kit__unlock(lock);
    return 1;
}

int kit__bs2_envelope_ms(int control, int dial)
{
    float secs = control == KIT_ENV_ATTACK ? att_time(dial) :
                 control == KIT_ENV_DECAY ? dec_time(dial) : rel_time(dial);
    return (int)(secs * 1000.f + 0.5f);
}

void kit__bs2_note_on(int t, int note, int vel)
{
    int legato = tracks[t].held >= 0;
    bs2_key_down(&tracks[t], note, vel);
    if (slide_legato[t] && !legato) tracks[t].voice.pitch = (float)note;   /* MONO, SLIDE LEGATO: no glide from a let-go note */
}
void kit__bs2_note_off(int t, int note) { bs2_key_up(&tracks[t], note); }
void kit__bs2_all_off(int t) { bs2_key_up(&tracks[t], tracks[t].held); }
int kit__bs2_has(int t, int note) { return tracks[t].held == note; }
int kit__bs2_nactive(int t) { return tracks[t].voice.amp.stage != ENV_IDLE; }
int kit__bs2_nreleasing(int t) { return tracks[t].voice.amp.stage == ENV_RELEASE; }
int kit__bs2_steal(int t)
{
    if (!kit__bs2_nactive(t)) return 0;
    tracks[t].held = -1;
    tracks[t].voice.amp = (env_t){0};
    tracks[t].voice.menv = (env_t){0};
    return 1;
}

void kit__bs2_render(int t, int32_t *mix, int n)
{
    float block[CTRL_N];
    if (!kit__bs2_nactive(t)) return;
    tracks[t].bend = (float)(kit__track_pitch(t) + kit__eng_edit_pitch(t)) * (1.f / 16.f);   /* D-258: the wheel (and vibrato), in semitones */
    while (n > 0) {
        int count = n < (int)CTRL_N ? n : (int)CTRL_N;
        bs2_samples(&tracks[t], block, (unsigned)count, 120.f);
        for (int i = 0; i < count; ++i) {
            int32_t sample = (int32_t)(block[i] * BS2_MIX_GAIN);
            if (sample > 40000) sample = 40000 + (sample - 40000) / 4;
            if (sample < -40000) sample = -40000 + (sample + 40000) / 4;
            *mix++ += sample;
        }
        n -= count;
    }
}
