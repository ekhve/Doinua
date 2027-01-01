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


#define AG { ENVT_AUTOGLIDE, ENVT_AUTOGLIDE }
#define MU { ENVT_MULTI, ENVT_MULTI }
#define SI { ENVT_SINGLE, ENVT_SINGLE }

/* #383, the owner's audition (2026-12-26): a copy of their sample "Txistu", fitted on this engine (try 2, more breath) */
static const patch_t txistu = { .lvl1 = 115, .range1 = 1, .cutoff = 79, .amp_s = 40, .pw1 = 8, .pw2 = 13, .sub_oct = 1, .env_trig[0] = 2, .env_trig[1] = 2, .wave1 = 1, .wave2 = 2, .lvl2 = 69, .range2 = 2, .fine2 = 8, .filter = 0, .reso = 90, .noise = 16, .drive = 7, .dist = 31, .key_trk = 0, .lfo[0].rate = 50, .lfo[0].depth[0] = 1, .lfo_delay[0] = 45, .amp_a = 48, .amp_d = 104, .amp_r = 21 };

/* #383, the owner's audition (2026-12-26): a copy of their sample "Bassline", fitted on this engine (first try) */
static const patch_t bassline = { .lvl1 = 55, .range1 = 1, .cutoff = 29, .amp_s = 44, .pw1 = 50, .pw2 = 50, .sub_oct = 1, .filter = 0, .wave1 = 3, .wave2 = 2, .lvl2 = 16, .range2 = 1, .fine2 = 7, .lvl_sub = 48, .reso = 3, .drive = 74, .dist = 29, .menv_d = 80, .menv_cut = 63, .amp_a = 20, .amp_d = 86, .amp_r = 11, .glide = 6, .key_trk = 2 };

/* #383, the owner's audition (2026-12-26): a copy of their sample "Bass", fitted on this engine (with its 2nd and 3rd harmonics) */
static const patch_t round_bass = { .lvl1 = 74, .range1 = 1, .cutoff = 66, .amp_s = 67, .pw1 = 50, .pw2 = 50, .sub_oct = 1, .filter = 0, .env_trig[0] = 0, .env_trig[1] = 0, .sub_wave = 0, .wave1 = 2, .wave2 = 2, .range2 = 1, .coarse2 = 7, .lvl_sub = 40, .lvl2 = 65, .fine2 = -3, .drive = 8, .dist = 1, .menv_d = 22, .menv_o1 = 16, .amp_a = 14, .amp_d = 79, .amp_r = 21, .lim = 60 };

/* #383, the owner's audition (2026-12-26): a copy of their sample "Bass HipHop", fitted on this engine (with its 2nd harmonic, longer) */
static const patch_t hiphop_bass = { .lvl1 = 61, .range1 = 1, .cutoff = 73, .amp_s = 60, .pw1 = 50, .pw2 = 50, .sub_oct = 1, .filter = 0, .env_trig[0] = 0, .env_trig[1] = 0, .sub_wave = 0, .wave1 = 2, .wave2 = 2, .range2 = 1, .coarse2 = 7, .lvl_sub = 53, .lvl2 = 13, .fine2 = 3, .drive = 34, .dist = 0, .menv_d = 60, .menv_o1 = 16, .amp_a = 19, .amp_d = 80, .amp_r = 36, .lim = 43 };

/* #383, the owner's audition (2026-12-26): a copy of their sample "Subass HipHop", fitted on this engine (first try) */
static const patch_t hiphop_sub = { .lvl1 = 119, .range1 = 1, .cutoff = 33, .amp_s = 39, .pw1 = 50, .pw2 = 50, .sub_oct = 1, .filter = 0, .env_trig[0] = 0, .env_trig[1] = 0, .wave1 = 2, .lvl_sub = 119, .wave2 = 3, .lvl2 = 0, .range2 = 0, .drive = 10, .dist = 0, .reso = 19, .menv_d = 22, .menv_o1 = 41, .menv_cut = 10, .amp_a = 27, .amp_d = 37, .amp_r = 26, .lim = 24 };

/* #383, the owner's audition (2026-12-26): a copy of their sample "808 1", fitted on this engine (first try) */
static const patch_t c808_1 = { .lvl1 = 99, .range1 = 1, .cutoff = 75, .amp_s = 123, .pw1 = 50, .pw2 = 50, .sub_oct = 1, .filter = 0, .env_trig[0] = 0, .env_trig[1] = 0, .wave1 = 3, .lvl_sub = 75, .wave2 = 3, .lvl2 = 100, .range2 = 0, .drive = 59, .dist = 44, .reso = 60, .menv_d = 59, .menv_o1 = 46, .menv_cut = -30, .amp_a = 11, .amp_d = 122, .amp_r = 0, .lim = 33 };

/* #383, the owner's audition (2026-12-26): a copy of their sample "808 2", fitted on this engine (attack 0 for its first click, the owner: "Missing the first click.") */
static const patch_t c808_2 = { .lvl1 = 64, .range1 = 1, .cutoff = 70, .amp_s = 38, .pw1 = 50, .pw2 = 50, .sub_oct = 1, .filter = 0, .env_trig[0] = 0, .env_trig[1] = 0, .sub_wave = 0, .wave1 = 3, .lvl_sub = 110, .wave2 = 3, .lvl2 = 92, .range2 = 1, .drive = 1, .dist = 14, .reso = 0, .menv_d = 0, .menv_o1 = 45, .menv_cut = -29, .amp_a = 0, .amp_d = 10, .amp_r = 0, .lim = 37 };

/* #383, the owner's audition (2026-12-26): a copy of their sample "808 3", fitted on this engine (first try) */
static const patch_t c808_3 = { .lvl1 = 105, .range1 = 1, .cutoff = 69, .amp_s = 0, .pw1 = 50, .pw2 = 50, .sub_oct = 1, .filter = 0, .env_trig[0] = 0, .env_trig[1] = 0, .wave1 = 2, .lvl_sub = 41, .wave2 = 3, .lvl2 = 9, .range2 = 1, .drive = 15, .dist = 0, .reso = 2, .menv_d = 54, .menv_o1 = 54, .menv_cut = 63, .amp_a = 0, .amp_d = 127, .amp_r = 27, .lim = 35 };

/* #383, the owner's audition (2026-12-26): a copy of their sample "808 4", fitted on this engine (first try) */
static const patch_t c808_4 = { .lvl1 = 58, .range1 = 1, .cutoff = 44, .amp_s = 10, .pw1 = 50, .pw2 = 50, .sub_oct = 1, .filter = 0, .env_trig[0] = 0, .env_trig[1] = 0, .wave1 = 3, .lvl_sub = 0, .wave2 = 1, .lvl2 = 0, .range2 = 0, .drive = 100, .dist = 0, .reso = 0, .menv_d = 0, .menv_o1 = 0, .menv_cut = 42, .amp_a = 4, .amp_d = 127, .amp_r = 27, .lim = 4 };

/* #383, the owner's audition (2026-12-26): a copy of their sample "808 5", fitted on this engine (first try) */
static const patch_t c808_5 = { .lvl1 = 85, .range1 = 1, .cutoff = 117, .amp_s = 15, .pw1 = 50, .pw2 = 50, .sub_oct = 1, .filter = 0, .env_trig[0] = 0, .env_trig[1] = 0, .wave1 = 2, .lvl_sub = 0, .wave2 = 2, .lvl2 = 54, .range2 = 1, .drive = 30, .dist = 2, .reso = 60, .menv_d = 43, .menv_o1 = 63, .menv_cut = -29, .amp_a = 6, .amp_d = 111, .amp_r = 0, .lim = 40 };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t gfunk_bass = { .wave1 = WAVE_SINE, .range1 = RANGE_8, .lvl1 = 110, .wave2 = WAVE_TRI, .range2 = RANGE_8, .fine2 = 4, .lvl2 = 60,
   .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 70, .filter = FLT_LP24, .cutoff = 70, .reso = 5, .drive = 30, .key_trk = 2,
   .amp_a = 3, .amp_d = 60, .amp_s = 110, .amp_r = 40, .glide = 60, .env_trig = AG };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t gfunk_rubber = { .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 90, .wave2 = WAVE_SQUARE, .range2 = RANGE_8, .fine2 = 6, .lvl2 = 70,
   .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 100, .filter = FLT_LP24, .cutoff = 34, .reso = 30, .drive = 40, .key_trk = 3,
   .menv_a = 2, .menv_d = 55, .menv_s = 20, .menv_r = 30, .menv_cut = 22,
   .amp_a = 2, .amp_d = 60, .amp_s = 110, .amp_r = 35, .glide = 55, .env_trig = AG };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t gfunk_whine = { .wave1 = WAVE_SINE, .range1 = RANGE_8, .lvl1 = 120, .wave2 = WAVE_TRI, .range2 = RANGE_8, .fine2 = 6, .lvl2 = 45,
   .filter = FLT_LP24, .cutoff = 110, .drive = 15, .lfo = {{ .wave = LFO_TRI, .rate = 72, .depth = {2, 2} }}, .lfo_delay = {70, 0},
   .amp_a = 12, .amp_d = 60, .amp_s = 120, .amp_r = 50, .glide = 50, .env_trig = AG };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t funk_slap = { .wave1 = WAVE_PULSE, .range1 = RANGE_8, .lvl1 = 120, .pw1 = 30, .wave2 = WAVE_SAW, .range2 = RANGE_8, .lvl2 = 40,
   .sub_wave = SUB_SQUARE, .sub_oct = 1, .lvl_sub = 50, .filter = FLT_LP24, .cutoff = 32, .reso = 40, .drive = 30, .key_trk = 4,
   .menv_d = 45, .menv_r = 20, .menv_cut = 40, .vel_menv = 30,
   .amp_a = 1, .amp_d = 70, .amp_s = 40, .amp_r = 20, .env_trig = MU };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t boom_sub = { .wave1 = WAVE_SINE, .range1 = RANGE_16, .lvl1 = 127, .wave2 = WAVE_SINE, .range2 = RANGE_8, .lvl2 = 25,
   .filter = FLT_LP24, .cutoff = 127, .drive = 50, .amp_a = 3, .amp_d = 40, .amp_s = 127, .amp_r = 60, .glide = 20, .env_trig = SI };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t earthquake = { .wave1 = WAVE_SINE, .range1 = RANGE_16, .lvl1 = 127, .wave2 = WAVE_TRI, .range2 = RANGE_16, .lvl2 = 40,
   .filter = FLT_LP24, .cutoff = 80, .drive = 60, .dist = 50, .lim = 60, .menv_d = 20, .menv_o1 = 10,
   .amp_a = 2, .amp_d = 50, .amp_s = 127, .amp_r = 60, .glide = 20, .env_trig = SI };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t glide_808 = { .wave1 = WAVE_SINE, .range1 = RANGE_16, .lvl1 = 127, .sub_oct = 1, .filter = FLT_LP24, .cutoff = 127, .drive = 50, .dist = 45,
   .menv_d = 20, .menv_o1 = 40, .amp_d = 120, .amp_s = 85, .amp_r = 50, .glide = 65, .env_trig = AG };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t reese = { .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 110, .wave2 = WAVE_SAW, .range2 = RANGE_8, .fine2 = 14, .lvl2 = 110,
   .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 90, .filter = FLT_LP24, .cutoff = 45, .reso = 15, .drive = 50, .dist = 20,
   .lfo = {{0}, { .wave = LFO_TRI, .rate = 30, .depth = {10, 0} }}, .amp_a = 2, .amp_s = 127, .amp_r = 30, .glide = 15, .env_trig = AG };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t dnb_wobble = { .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 110, .wave2 = WAVE_SQUARE, .range2 = RANGE_8, .fine2 = 8, .lvl2 = 90,
   .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 100, .filter = FLT_LP24, .cutoff = 30, .reso = 30, .drive = 60, .dist = 30,
   .lfo = {{0}, { .wave = LFO_TRI, .rate = 60, .depth = {40, 0} }}, .amp_a = 2, .amp_s = 127, .amp_r = 25, .env_trig = AG };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t jungle_sub = { .wave1 = WAVE_SINE, .range1 = RANGE_8, .lvl1 = 127, .filter = FLT_LP24, .cutoff = 127, .drive = 30, .dist = 15,
   .menv_d = 25, .menv_o1 = 25, .amp_a = 1, .amp_d = 80, .amp_s = 70, .amp_r = 35, .glide = 25, .env_trig = MU };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t nasty_growl = { .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 110, .wave2 = WAVE_PULSE, .range2 = RANGE_8, .fine2 = 20, .lvl2 = 100, .pw2 = 30,
   .sub_wave = SUB_SQUARE, .sub_oct = 1, .lvl_sub = 70, .filter = FLT_ACID, .cutoff = 50, .reso = 90, .drive = 100, .dist = 100, .ofm = 60,
   .lfo = {{0}, { .wave = LFO_SH, .rate = 100, .depth = {20, 0} }}, .amp_a = 1, .amp_s = 127, .amp_r = 20, .env_trig = MU };

/* #383, the owner's audition (2026-12-26): kept, as drafted on this engine */
static const patch_t boogie_bass = { .wave1 = WAVE_SQUARE, .range1 = RANGE_8, .lvl1 = 110, .wave2 = WAVE_SAW, .range2 = RANGE_8, .fine2 = 7, .lvl2 = 80,
   .sub_wave = SUB_SQUARE, .sub_oct = 1, .lvl_sub = 70, .filter = FLT_LP24, .cutoff = 40, .reso = 25, .drive = 45, .key_trk = 4,
   .menv_d = 40, .menv_r = 20, .menv_cut = 30, .amp_a = 1, .amp_d = 60, .amp_s = 70, .amp_r = 18, .env_trig = MU };

/* The order the firmware numbers them in, after the bank's BS2_N (appended: saved songs keep their numbers); then
 * "Init BS2", the init sound (KIT__INIT_PRESET), last. */
/* #383, the owner's second audition (2026-12-26): a copy of their sample "Bassline 2", fitted on this engine (try 1) */
static const patch_t bassline_2 = { .lvl1 = 83, .range1 = 1, .cutoff = 98, .amp_s = 20, .pw1 = 50, .pw2 = 50, .sub_oct = 1, .filter = 0, .wave1 = 2, .wave2 = 2, .lvl2 = 43, .range2 = 1, .fine2 = -6, .lvl_sub = 125, .reso = 30, .drive = 62, .dist = 60, .menv_d = 80, .menv_cut = 54, .amp_a = 20, .amp_d = 87, .amp_r = 43, .glide = 39, .key_trk = 0 };

/* #383, second audition: NEURO's second version (darker, a slower filter wobble, less distortion) */
static const patch_t neuro_2 = { .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 110, .wave2 = WAVE_SQUARE, .range2 = RANGE_8, .coarse2 = 7, .lvl2 = 90, .sync = 1, .ring = 50,
   .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 80, .filter = FLT_ACID, .cutoff = 62, .reso = 45, .drive = 80, .dist = 40,
   .menv_d = 50, .menv_r = 30, .menv_o2 = 30, .lfo = {{0}, { .wave = LFO_TRI, .rate = 80, .depth = {35, 0} }},
   .amp_a = 2, .amp_s = 127, .amp_r = 25, .glide = 10, .env_trig = AG };

/* #383, second audition: CHROMEO BASS's second version (shorter, rounder, its filter opens with velocity) */
static const patch_t chromeo_bass = { .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 120, .wave2 = WAVE_SAW, .range2 = RANGE_16, .fine2 = 5, .lvl2 = 90,
   .sub_wave = SUB_SINE, .sub_oct = 1, .lvl_sub = 90, .filter = FLT_LP24, .cutoff = 40, .reso = 28, .drive = 60, .dist = 15, .key_trk = 4,
   .menv_d = 55, .menv_r = 25, .menv_cut = 42, .amp_a = 1, .amp_d = 55, .amp_s = 70, .amp_r = 22, .glide = 20, .env_trig = AG, .vel_menv = 25 };

/* The owner's recording of sounds to copy (2027-01-01; the recording is a reference only, never in the repo): measured
 * (harmonics at the attack and the body, the loudness envelope) and searched on Bass Something 2 against it. BRIGHT SAW
 * a plain saw at the note, open; BUZZ STAB two detuned oscillators, synced, the click then the swell; WHISTLE LEAD the
 * gliding sine lead (the owner's recording bends it an octave: BEND 12 on the VOICE page), WHISTLE GRIT the closest by
 * measurement, a grittier sine */
static const patch_t bright_saw = { .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 56, .filter = FLT_LP12, .cutoff = 127, .reso = 32,
   .drive = 8, .dist = 24, .noise = 8, .menv_a = 16, .menv_cut = -45, .amp_a = 16, .amp_s = 32, .amp_r = 40, .sub_oct = 1 };
static const patch_t buzz_stab = { .wave1 = WAVE_SAW, .range1 = RANGE_8, .lvl1 = 32, .wave2 = WAVE_SAW, .range2 = RANGE_4, .coarse2 = 9,
   .fine2 = -15, .lvl2 = 120, .sync = 1, .menv_o2 = 34, .pw1 = 50, .pw2 = 50, .noise = 56, .sub_oct = 1, .filter = FLT_LP24,
   .cutoff = 88, .reso = 24, .dist = 88, .menv_a = 8, .menv_d = 32, .menv_s = 104, .menv_r = 60, .amp_a = 8, .amp_d = 72,
   .amp_s = 72, .amp_r = 56, .glide = 14, .vel_amp = 63, .vel_menv = 30,
   .lfo = { { .wave = LFO_SAW, .rate = 32, .depth = { 2, 0 } }, { .rate = 240, .depth = { 9, 0 } } } };
static const patch_t whistle_lead = { .wave1 = WAVE_SINE, .range1 = RANGE_8, .lvl1 = 80, .filter = FLT_LP24, .cutoff = 24,
   .menv_a = 88, .menv_d = 48, .menv_cut = -3, .amp_a = 24, .amp_d = 120, .amp_s = 104, .amp_r = 50, .sub_oct = 1,
   .glide = 60, .env_trig = { ENVT_AUTOGLIDE, ENVT_AUTOGLIDE } };
static const patch_t whistle_grit = { .wave1 = WAVE_SINE, .range1 = RANGE_8, .lvl1 = 104, .wave2 = WAVE_SAW, .range2 = RANGE_8,
   .coarse2 = -5, .fine2 = 30, .lvl2 = 16, .sync = 1, .ring = 16, .pw1 = 50, .pw2 = 50, .sub_wave = SUB_SQUARE, .sub_oct = 1,
   .filter = FLT_ACID, .cutoff = 116, .reso = 72, .drive = 8, .dist = 120, .key_trk = 1, .menv_a = 112, .menv_d = 88,
   .menv_s = 8, .menv_r = 50, .menv_cut = 9, .amp_a = 16, .amp_d = 80, .amp_s = 64, .amp_r = 30, .vel_amp = 63, .glide = 60,
   .env_trig = { ENVT_AUTOGLIDE, ENVT_AUTOGLIDE }, .lfo = { { .rate = 80 }, { .wave = LFO_SH, .rate = 96 } } };

#define BS2_OWN_LIST(X) \
    X(clean_punch, "Clean Punch") X(sub_bass, "Sub Bass") X(bass_guitar, "Bass Guitar") X(moog_bass, "Moog Bass") \
    X(trap_808, "Trap 808") X(punch_plus, "Punch Plus") X(sub_bass_plus, "Sub Bass Plus") \
    X(bass_guitar_plus, "Bass Guitar Plus") \
    X(txistu, "TXISTU") X(bassline, "BASSLINE") X(round_bass, "ROUND BASS") X(hiphop_bass, "HIPHOP BASS") X(hiphop_sub, "HIPHOP SUB") X(c808_1, "808 A") X(c808_2, "808 B") X(c808_3, "808 C") X(c808_4, "808 D") X(c808_5, "808 E") X(gfunk_bass, "G-FUNK BASS") X(gfunk_rubber, "RUBBER FUNK") X(gfunk_whine, "G-FUNK WHINE") X(funk_slap, "FUNK SLAP") X(boom_sub, "BOOM SUB") X(earthquake, "EARTHQUAKE") X(glide_808, "808 GLIDE") X(reese, "REESE") X(dnb_wobble, "DNB WOBBLE") X(jungle_sub, "JUNGLE SUB") X(nasty_growl, "NASTY GROWL") X(boogie_bass, "BOOGIE BASS") X(bassline_2, "BASSLINE 2") X(neuro_2, "NEURO") X(chromeo_bass, "DISCO BASS") \
    X(bright_saw, "BRIGHT SAW") X(buzz_stab, "BUZZ STAB") X(whistle_lead, "WHISTLE LEAD") X(whistle_grit, "WHISTLE GRIT") \
    X(bs2_init, "Init BS2")
