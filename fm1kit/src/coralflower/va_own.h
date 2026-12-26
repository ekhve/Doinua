/* SPDX-License-Identifier: GPL-3.0-only */
/* Doinua's own VA sounds (#383, kept from the owner's second audition, 2026-12-26), after va_bank.h's (which is
 * generated from CoralFlower; this file is not), so a song's sound numbers stay. Each starts from a bank sound. */
static const uint8_t VAP_OWN_BRASS_STAB[] = {OSC(0, SAW, 72, 0, -4), OSC(1, SAW, 72, 0, 4), FLT(LP, 75, 20, 40),
    ENV1(0, 45, 55, 25), ENV2(0, 40, 60, 80), VA_VEL, 80, M_(0, VS_VEL, VD_CUT, 15), 0xFF};   /* SYNTH BRASS, shorter, a harder filter snap */
static const preset_t VA_OWN[] = {
    {"VA BRASS STAB", {75, 20, 40, 0, 64, 0, 0, 25}, {0, 45, 55, 25}, 0, 0, FX(30, 50, 20, 30), PAT(6)},
};
static const uint8_t *const VA_OWN_EDITS[] = {
    VAP_OWN_BRASS_STAB,
};
