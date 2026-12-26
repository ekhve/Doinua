/* SPDX-License-Identifier: GPL-3.0-only */
/* Doinua's own sounds on Felucca's engines (#383, kept from the owner's audition, 2026-12-26): each starts from one of
 * the engine's presets (named in its comment) with some controls, its envelope and its sends changed by ear. They come
 * after the engine's own list, so a song's sound numbers stay (engines.c engine_preset). */
static const preset_t ANALOG_OWN[] = {
    {"LEISURE PLUCK", {2, 10, 60, 0, 60, 20, 10, 64}, {0, 70, 10, 55}, 55, 0, FX(0, 60, 55, 50), PAT(3)},       /* PLUCK */
    {"TRAP ARP PLUCK", {0, 12, 64, 0, 55, 35, 20, 64}, {0, 45, 0, 35}, 55, 0, FX(10, 40, 70, 45), PAT(3)},     /* PLUCK */
    {"LEISURE PAD", {4, 10, 75, 0, 62, 25, 18, 48}, {75, 100, 120, 100}, 8, 0, FX(0, 115, 30, 95), PAT(5)},       /* PWM STR
                                                     (second audition: a slower swell, brighter, more chorus and reverb) */
    {"COOL DUCKY LEAD", {0, 12, 64, 0, 90, 30, 10, 64}, {4, 70, 100, 50}, 20, 1, FX(0, 10, 45, 30), PAT(4)},   /* SAW LEAD, as
                                                     Felucca's Rainbow mode plays it on its ANALOG engine (its chorus, delay, reverb) */
};
static const preset_t LOFI_OWN[] = {
    {"SHATTA LEAD", {0, 0, 32, 0, 0, 20, 0, 127}, {0, 60, 90, 30}, 0, 1, FX(15, 10, 65, 35), PAT(4)},          /* PULSE LD */
};
