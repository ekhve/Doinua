/* SPDX-License-Identifier: GPL-3.0-only */
/* Doinua's own Bass Something 2 sounds, as written (D-402). Not built into the firmware: tools/gen_bs2_sounds.py turns them
 * into fm1kit/src/bs2/bs2_sounds.h with the bank's (bs2_bank.h, as imported), each only its bytes that are not 0, and test_engines_bs2 checks that
 * every one decodes to these exactly. Add a sound here, at the end (saved songs keep their numbers), then run the tool. */
#pragma once
#include "bs2/patch.h"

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

static const patch_t bass_guitar = {
    .wave1 = WAVE_PULSE, .range1 = RANGE_8, .lvl1 = 121, .pw1 = 17,
    .sub_wave = SUB_SINE, .sub_oct = 1,
    .filter = FLT_LP24, .cutoff = 38, .reso = 11, .drive = 36, .key_trk = 3, .noise = 12,
    .menv_d = 101, .menv_r = 30, .menv_cut = 3,
    .amp_a = 2, .amp_d = 120, .amp_s = 0, .amp_r = 48,    /* (attack 2: the pluck without a click) */
    .env_trig = { ENVT_MULTI, ENVT_MULTI },
};

/* D-348: the owner's "make our presets bigger": Clean Punch, Sub Bass and Bass Guitar with the fullness FMini's basses have
 * (about ten harmonics against three to five, a little beating), searched on this engine from each original, which
 * stays: drive and distortion add the harmonics, a second oscillator 10 cents off the beating */
static const patch_t punch_plus = {
    .wave1 = WAVE_TRI, .range1 = RANGE_4, .lvl1 = 18,
    .wave2 = WAVE_SAW, .range2 = RANGE_8, .fine2 = 10, .lvl2 = 63,
    .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 87,
    .filter = FLT_LP24, .cutoff = 53, .reso = 9, .drive = 85, .key_trk = 3, .dist = 30,
    .amp_a = 9, .amp_d = 56, .amp_s = 69, .amp_r = 46, .vel_amp = 24,
    .glide = 46, .env_trig = { ENVT_AUTOGLIDE, ENVT_AUTOGLIDE },
};

static const patch_t sub_bass_plus = {
    .wave1 = WAVE_SINE, .range1 = RANGE_4, .lvl1 = 13,
    .wave2 = WAVE_SINE, .range2 = RANGE_4, .coarse2 = 7, .fine2 = 10, .lvl2 = 6,
    .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 94,
    .filter = FLT_LP24, .cutoff = 90, .reso = 1, .drive = 67, .dist = 20, .menv_cut = 60,
    .amp_a = 3, .amp_d = 40, .amp_s = 127, .amp_r = 48,
    .env_trig = { ENVT_SINGLE, ENVT_SINGLE },
};

static const patch_t bass_guitar_plus = {
    .wave1 = WAVE_PULSE, .range1 = RANGE_8, .lvl1 = 121, .pw1 = 17,
    .sub_wave = SUB_SINE, .sub_oct = 1,
    .filter = FLT_LP24, .cutoff = 40, .reso = 11, .drive = 23, .key_trk = 3, .noise = 12, .dist = 40,
    .menv_d = 101, .menv_r = 30, .menv_cut = 3,
    .amp_a = 2, .amp_d = 120, .amp_s = 0, .amp_r = 48,
    .env_trig = { ENVT_MULTI, ENVT_MULTI },
};

static const patch_t bs2_init = {
    .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 90,
    .filter = FLT_LP24, .cutoff = 100,
    .amp_d = 35, .amp_s = 100, .amp_r = 35,
    .env_trig = {ENVT_AUTOGLIDE, ENVT_AUTOGLIDE}
};


/* The order the firmware numbers them in, after the bank's BS2_N (appended: saved songs keep their numbers); then
 * "Init BS2", the init sound (KIT__INIT_PRESET), last. */
#define BS2_OWN_LIST(X) \
    X(clean_punch, "Clean Punch") X(sub_bass, "Sub Bass") X(bass_guitar, "Bass Guitar") X(moog_bass, "Moog Bass") \
    X(trap_808, "Trap 808") X(punch_plus, "Punch Plus") X(sub_bass_plus, "Sub Bass Plus") \
    X(bass_guitar_plus, "Bass Guitar Plus") X(bs2_init, "Init BS2")
