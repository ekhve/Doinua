/* SPDX-License-Identifier: GPL-3.0-only */
/* Doinua's own sounds on Felucca's engines (#383, kept from the owner's audition, 2026-12-26): each starts from one of
 * the engine's presets (named in its comment) with some controls, its envelope and its sends changed by ear. They come
 * after the engine's own list, so a song's sound numbers stay (engines.c engine_preset). */
static const preset_t ANALOG_OWN[] = {
    {"SUNSET PLUCK", {2, 10, 60, 0, 60, 20, 10, 64}, {0, 70, 10, 55}, 55, 0, FX(0, 60, 55, 50), PAT(3)},       /* PLUCK */
    {"TRAP ARP PLUCK", {0, 12, 64, 0, 55, 35, 20, 64}, {0, 45, 0, 35}, 55, 0, FX(10, 40, 70, 45), PAT(3)},     /* PLUCK */
    {"SUNSET PAD", {4, 10, 75, 0, 62, 25, 18, 48}, {75, 100, 120, 100}, 8, 0, FX(0, 115, 30, 95), PAT(5)},       /* PWM STR
                                                     (second audition: a slower swell, brighter, more chorus and reverb) */
    {"COOL DUCKY LEAD", {0, 12, 64, 0, 90, 30, 10, 64}, {4, 70, 100, 50}, 20, 1, FX(0, 10, 45, 30), PAT(4)},   /* SAW LEAD, as
                                                     Felucca's Rainbow mode plays it on its ANALOG engine (its chorus, delay, reverb) */
};
static const preset_t LOFI_OWN[] = {
    {"SHATTA LEAD", {0, 0, 32, 0, 0, 20, 0, 127}, {0, 60, 90, 30}, 0, 1, FX(15, 10, 65, 35), PAT(4)},          /* PULSE LD */
    /* 8-bit sounds (the owner, 2026-12-31: "I would like some 8 bit sounds too, we only have 2"; D-482), dry. The
     * controls: CHIP (4BIT 4B/2 8BIT 1BIT STEP), WAVE (PLS TRI SAW NOIS WRAM), DUTY (WRAM: the table x 8), CRSH (STEP:
     * the envelope), SWP, VIB, ARP, TONE */
    {"CHIP TRI BASS", {4, 1, 64, 0, 0, 0, 0, 127}, {0, 60, 127, 8}, 0, 1, FX(0, 0, 0, 0), PAT(2)},          /* WAVE BASS: the
                                                     4-bit staircase triangle at a constant step volume */
    {"CHIP PULSE BASS", {2, 0, 32, 0, 0, 0, 0, 100}, {0, 55, 100, 12}, 0, 1, FX(0, 0, 0, 0), PAT(2)},       /* PULSE LD: 25 % */
    {"1BIT BUZZ", {3, 0, 16, 0, 0, 22, 0, 110}, {0, 60, 110, 20}, 0, 1, FX(0, 0, 20, 0), PAT(4)},            /* PULSE LD: one
                                                     bit, a thin duty, some vibrato */
    {"CHIP VOICE", {0, 4, 100, 0, 0, 26, 0, 120}, {6, 60, 110, 30}, 0, 1, FX(0, 0, 25, 8), PAT(3)},          /* WAVE LEAD: the
                                                     wave RAM's "oh" (VOXO) */
    {"CHIP ORGAN", {1, 4, 76, 0, 0, 0, 0, 127}, {0, 40, 120, 18}, 0, 0, FX(0, 0, 0, 8), PAT(5)},             /* the wave RAM's
                                                     ORGN, four voices */
    {"COIN BLIP", {4, 0, 64, 12, 0, 0, 1, 127}, {0, 40, 0, 6}, 0, 0, FX(0, 0, 12, 0), PAT(13)},              /* STEP LEAD: a
                                                     fast decay (D2) with the octave arp, a game's coin */
    {"LASER ZAP", {2, 2, 64, 0, 96, 0, 0, 120}, {0, 28, 0, 6}, 0, 0, FX(0, 0, 0, 0), PAT(13)},               /* ARP 8BIT: the
                                                     saw swept down at once */
};
