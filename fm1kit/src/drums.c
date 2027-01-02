/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit's drum kits (API 23, D-053), included by synth.c. Four kits of 27 sounds, one a key from F3, named as their
 * sound files will be (kick1, snare2, conga1); the recipes follow the drum lab's (scratchpad sim/drum-lab.html,
 * approved by the owner as ST-30). A drum voice has up to three layers, each with its own level and decay:
 *   tone   a sine, triangle or square falling from f0 to f1 (a kick, a tom), with an optional second oscillator at a
 *          ratio (a cowbell's two squares, a bell's partials);
 *   noise  white noise through a one-pole high-pass and low-pass (a band between them), retriggered in bursts for a
 *          clap or a shaker;
 *   metal  six square waves at the 808's ratios, high-passed (an 808 hat, a cymbal's shimmer).
 * A track's pads can each play any kit's sound, tuned in semitones and with a longer or shorter decay (My kit).
 * Integer only, no 64-bit multiply (rule 8); render is called per voice from kit__synth_render. */

enum { SL_KICK = 0, SL_RIM, SL_SNARE, SL_CLAP, SL_GHOST, SL_TOML, SL_HATC, SL_TOMM, SL_SHAKER, SL_TOMH, SL_HATO, SL_PERC,
       SL_CRASH, SL_VINYL, SL_N };
enum { W_NONE = 0, W_SINE, W_TRI, W_SQR };

typedef struct {                /* the 16-bit fields first: no padding, 22 B a row (D-508); RC() takes them in the order written */
    uint16_t f0, f1;            /* Hz, start and end */
    uint16_t tlen;              /* ms to silence */
    uint16_t hp, lp;            /* the noise layer's filters, Hz (0: none) */
    uint16_t nlen, mlen;
    uint8_t wave;               /* the tone layer: W_* */
    uint8_t fall;               /* ms to fall */
    uint8_t tlvl;               /* 0..255 */
    uint8_t ratio2;             /* a second oscillator at ratio2 / 64 of the first (0: none) */
    uint8_t nlvl;
    uint8_t bursts;             /* the noise retriggered this many more times, 11 ms apart */
    uint8_t mbase;              /* the metal layer: base Hz (0: none) */
    uint8_t mlvl;
} recipe_t;
#define RC(wave, f0, f1, fall, tlen, tlvl, ratio2, hp, lp, nlen, nlvl, bursts, mbase, mlen, mlvl) \
    { f0, f1, tlen, hp, lp, nlen, mlen, wave, fall, tlvl, ratio2, nlvl, bursts, mbase, mlvl }

/* [recipe row][slot]: Dusty, 808, Live, Latin, TRAP (kit KIT_DRUM_TRAP, after USER: D-328) */
static const recipe_t RECIPES[5][SL_N] = {
    {   /* Dusty: soft and dark, a dusty sampler */
        RC(W_SINE, 92, 50, 70, 320, 240, 0, 0, 1800, 20, 30, 0, 0, 0, 0),          /* kick */
        RC(W_TRI, 1700, 1600, 10, 25, 220, 0, 0, 0, 0, 0, 0, 0, 0, 0),             /* rim */
        RC(W_TRI, 190, 160, 40, 80, 90, 0, 1100, 4200, 170, 140, 0, 0, 0, 0),      /* snare */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 800, 1600, 140, 120, 2, 0, 0, 0),             /* clap */
        RC(W_TRI, 190, 160, 40, 50, 30, 0, 1100, 2500, 100, 50, 0, 0, 0, 0),       /* ghost */
        RC(W_SINE, 133, 95, 40, 300, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0),              /* tom low */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 5000, 9000, 40, 90, 0, 0, 0, 0),              /* hat */
        RC(W_SINE, 196, 140, 40, 300, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0),             /* tom mid */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 4500, 8000, 60, 72, 0, 0, 0, 0),              /* shaker */
        RC(W_SINE, 266, 190, 40, 300, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0),             /* tom high */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 5500, 0, 420, 66, 0, 0, 0, 0),                /* open hat */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 7000, 0, 120, 64, 0, 70, 100, 15),            /* tambourine */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 4800, 0, 1600, 52, 0, 90, 1200, 13),          /* crash */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 2500, 6500, 8, 70, 5, 0, 0, 0),               /* vinyl */
    },
    {   /* 808: the drum machine */
        RC(W_SINE, 115, 46, 90, 1100, 240, 0, 0, 3000, 15, 26, 0, 0, 0, 0),
        RC(W_TRI, 1700, 1600, 10, 25, 220, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        RC(W_SINE, 238, 230, 50, 100, 100, 128, 1800, 0, 160, 100, 0, 0, 0, 0),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 800, 1600, 220, 120, 2, 0, 0, 0),
        RC(W_SINE, 238, 230, 50, 60, 35, 128, 1800, 6000, 100, 40, 0, 0, 0, 0),
        RC(W_SINE, 133, 95, 40, 300, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 40, 45, 190),
        RC(W_SINE, 196, 140, 40, 300, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 4500, 8000, 60, 72, 0, 0, 0, 0),              /* maracas */
        RC(W_SINE, 266, 190, 40, 300, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 40, 450, 160),
        RC(W_SQR, 540, 540, 1, 300, 50, 95, 0, 0, 0, 0, 0, 0, 0, 0),               /* cowbell: 540 and 800 Hz */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 4800, 0, 1600, 52, 0, 90, 1200, 13),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 2500, 6500, 8, 70, 5, 0, 0, 0),
    },
    {   /* Live: a drummer's kit */
        RC(W_SINE, 105, 54, 50, 280, 230, 0, 2400, 4200, 12, 64, 0, 0, 0, 0),
        RC(W_TRI, 1700, 1600, 10, 25, 220, 0, 0, 0, 0, 0, 0, 0, 0, 0),             /* cross stick */
        RC(W_TRI, 210, 180, 30, 70, 108, 0, 900, 9000, 240, 140, 0, 0, 0, 0),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 800, 1600, 140, 120, 2, 0, 0, 0),
        RC(W_TRI, 210, 180, 30, 45, 38, 0, 900, 5400, 145, 50, 0, 0, 0, 0),
        RC(W_SINE, 133, 95, 40, 300, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0),              /* floor tom */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 7500, 0, 45, 77, 0, 0, 0, 0),
        RC(W_SINE, 196, 140, 40, 300, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0),             /* rack tom */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 4500, 8000, 60, 72, 0, 0, 0, 0),
        RC(W_SINE, 266, 190, 40, 300, 180, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 6800, 0, 420, 66, 0, 0, 0, 0),
        RC(W_SINE, 2400, 2400, 1, 600, 52, 96, 0, 0, 0, 0, 0, 0, 0, 0),            /* ride bell: 2400 and 3600 Hz */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 4800, 0, 1600, 52, 0, 90, 1200, 13),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 2500, 6500, 8, 70, 5, 0, 0, 0),
    },
    {   /* Latin: congas, bongos, a clave, a timbal */
        RC(W_SINE, 150, 52, 60, 380, 230, 0, 1000, 2500, 12, 38, 0, 0, 0, 0),
        RC(W_SINE, 2500, 2500, 1, 30, 200, 0, 0, 0, 0, 0, 0, 0, 0, 0),             /* clave */
        RC(W_TRI, 260, 240, 20, 60, 90, 0, 2100, 4300, 120, 128, 0, 0, 0, 0),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 800, 1600, 140, 120, 2, 0, 0, 0),
        RC(W_TRI, 260, 240, 20, 40, 32, 0, 2100, 3000, 80, 45, 0, 0, 0, 0),
        RC(W_SINE, 279, 200, 40, 180, 180, 0, 1800, 3500, 15, 64, 0, 0, 0, 0),     /* conga low */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 7500, 0, 45, 77, 0, 0, 0, 0),
        RC(W_SINE, 412, 294, 40, 180, 180, 0, 1800, 3500, 15, 64, 0, 0, 0, 0),     /* conga */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 3000, 5800, 12, 64, 5, 0, 0, 0),              /* guiro */
        RC(W_SINE, 559, 399, 40, 180, 180, 0, 1800, 3500, 15, 64, 0, 0, 0, 0),     /* bongo */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 6800, 0, 420, 66, 0, 0, 0, 0),
        RC(W_SINE, 420, 400, 30, 150, 128, 0, 3000, 0, 30, 51, 0, 0, 0, 0),        /* timbal */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 4800, 0, 1600, 52, 0, 90, 1200, 13),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 2500, 6500, 8, 70, 5, 0, 0, 0),
    },
    {   /* TRAP (D-328): the trap kit, an 808 kick and a log drum on the toms */
        RC(W_SINE, 130, 46, 40, 1400, 250, 0, 1500, 6000, 8, 70, 0, 0, 0, 0),   /* 808 kick, long, a click on top */
        RC(W_TRI, 1700, 1600, 10, 25, 220, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        RC(W_SINE, 210, 190, 20, 90, 120, 0, 1800, 9000, 170, 150, 0, 0, 0, 0),   /* snare */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 900, 2500, 200, 150, 0, 0, 0, 0),   /* clap */
        RC(W_SINE, 210, 190, 20, 60, 40, 0, 1800, 9000, 100, 50, 0, 0, 0, 0),
        RC(W_SINE, 196, 49, 45, 850, 230, 192, 0, 500, 12, 80, 0, 0, 0, 0),   /* log drum: the note falling from two octaves up, a loud twelfth, a knock (G1) */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 7000, 0, 35, 90, 0, 0, 0, 0),   /* hat */
        RC(W_SINE, 233, 58, 45, 850, 230, 192, 0, 500, 12, 80, 0, 0, 0, 0),   /* log drum (A#1) */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 4500, 8000, 60, 72, 0, 0, 0, 0),
        RC(W_SINE, 294, 73, 45, 850, 230, 192, 0, 500, 12, 80, 0, 0, 0, 0),   /* log drum (D2) */
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 6500, 0, 300, 70, 0, 0, 0, 0),   /* open hat */
        RC(W_SQR, 540, 540, 1, 300, 50, 95, 0, 0, 0, 0, 0, 0, 0, 0),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 4800, 0, 1600, 52, 0, 90, 1200, 13),
        RC(W_NONE, 0, 0, 0, 0, 0, 0, 2500, 6500, 8, 70, 5, 0, 0, 0),
    },
};
static const char *const KIT_NAMES[KIT_DRUM_TRAP + 1] = { "Dusty", "808", "Live", "Latin", "Doinua", "TRAP" };
static int recipe_row(int kit) { return kit == KIT_DRUM_TRAP ? 4 : kit; }   /* TRAP is kit 5, its recipes row 4 */
static const kit_sample_t *user_pad[KIT_DRUM_PADS];   /* the user kit's sounds, by pad (D-056) */
static int user_n;
void kit_drum_user_kit(const kit_sample_t *s, int n)
{
    int i;
    for (i = 0; i < KIT_DRUM_PADS; i++) user_pad[i] = 0;
    user_n = 0;
    for (i = 0; i < n; i++)
        if (s[i].pad < KIT_DRUM_PADS && s[i].adp && s[i].len) { user_pad[s[i].pad] = &s[i]; user_n++; }
}
static int nkits(void) { return user_n > 0 ? KIT_DRUM_TRAP + 1 : KIT_DRUM_KITS; }   /* TRAP follows USER (D-328): a song's kit 4 stays USER */

/* a pad: its name, the slot and the kit whose recipe it plays (-1: its own kit's), tune (x/64) and decay (x/64) */
typedef struct { const char *name; uint8_t slot; int8_t rk; uint8_t tf, df; } pad_t;
static const pad_t PADS_COMMON[22] = {
    { "kick1", SL_KICK, -1, 64, 64 }, { "kick2", SL_KICK, -1, 56, 90 }, { "kick3", SL_KICK, -1, 76, 45 }, { "kick4", SL_KICK, 1, 58, 102 },
    { "snare1", SL_SNARE, -1, 64, 64 }, { "snare2", SL_SNARE, -1, 72, 51 }, { "snare3", SL_SNARE, 2, 61, 77 },
    { "rim1", SL_RIM, -1, 64, 64 }, { "rim2", SL_RIM, -1, 80, 51 }, { "clap1", SL_CLAP, -1, 64, 64 }, { "clap2", SL_CLAP, 1, 70, 83 },
    { "ghost1", SL_GHOST, -1, 64, 64 }, { "hat1", SL_HATC, -1, 64, 64 }, { "hat2", SL_HATC, -1, 74, 45 }, { "pedal1", SL_HATC, -1, 54, 32 },
    { "open1", SL_HATO, -1, 64, 64 }, { "open2", SL_HATO, -1, 70, 38 }, { "shaker1", SL_SHAKER, -1, 64, 64 }, { "shaker2", SL_SHAKER, -1, 51, 90 },
    { "tom1", SL_TOML, -1, 64, 64 }, { "tom2", SL_TOMM, -1, 64, 64 }, { "tom3", SL_TOMH, -1, 64, 64 },
};
static const pad_t PADS_EXTRA[5][4] = {
    { { "tamb1", SL_PERC, 0, 64, 64 }, { "tamb2", SL_PERC, 0, 77, 38 }, { "perc1", SL_PERC, 2, 51, 45 }, { "vinyl1", SL_VINYL, 0, 64, 64 } },
    { { "cowbell1", SL_PERC, 1, 64, 64 }, { "clave1", SL_RIM, 3, 64, 64 }, { "maracas1", SL_SHAKER, 3, 64, 64 }, { "conga1", SL_TOMM, 3, 64, 64 } },
    { { "ride1", SL_PERC, 2, 64, 64 }, { "bell1", SL_PERC, 2, 90, 38 }, { "cowbell1", SL_PERC, 1, 64, 64 }, { "tamb1", SL_PERC, 0, 64, 64 } },
    { { "conga1", SL_TOML, 3, 64, 64 }, { "conga2", SL_TOMM, 3, 64, 64 }, { "bongo1", SL_TOMH, 3, 64, 64 }, { "timbal1", SL_PERC, 3, 64, 64 } },
    { { "cowbell1", SL_PERC, 1, 64, 64 }, { "clap3", SL_CLAP, 1, 70, 83 }, { "open3", SL_HATO, 1, 64, 64 }, { "vinyl1", SL_VINYL, 0, 64, 64 } },
};
static const pad_t PAD_CRASH = { "crash1", SL_CRASH, -1, 64, 64 };

/* The drum map v2 (D-121, D-122): the key each sound is on. The 12 sounds AUTO and IDEAS play on F3..E4, General MIDI's
 * way (F3 kick, F#3 hat, G3 snare, G#3 open hat, A3 clap, A#3 shaker, B3 rim, C4 tom 1, C#4 ghost, D4 tom 2, D#4 perc,
 * E4 tom 3); F4..G5 the others. A "sound" below is the index in PADS_COMMON / PADS_EXTRA / PAD_CRASH order. */
static const uint8_t KEY_SOUND[KIT_DRUM_PADS] = { 0, 12, 4, 15, 9, 17, 7, 19, 11, 20, 22, 21,
                                                  1, 13, 5, 16, 10, 14, 8, 2, 18, 6, 23, 3, 24, 25, 26 };
int kit_drum_key_of(int sound)
{
    int k;
    for (k = 0; k < KIT_DRUM_PADS; k++) if (KEY_SOUND[k] == sound) return k;
    return 0;
}
static pad_t pad_of(int kit, int key)
{
    pad_t p;
    int pad;
    if (kit == KIT_DRUM_USER) {                 /* the user kit: its sound's name (by key); a key without one is Dusty's */
        p = pad_of(0, key);
        if (user_pad[key]) p.name = user_pad[key]->name;
        return p;
    }
    pad = KEY_SOUND[key];
    if (pad < 22) p = PADS_COMMON[pad];
    else if (pad < 26) p = PADS_EXTRA[recipe_row(kit)][pad - 22];
    else p = PAD_CRASH;
    if (kit == 2 && p.slot == SL_RIM && pad < 22) p.name = pad == 7 ? "stick1" : "stick2";
    if (kit == 3 && pad < 22) {
        if (pad == 7) p.name = "clave2";
        if (pad == 17) p.name = "guiro1";
        if (pad == 18) p.name = "guiro2";
    }
    if (kit == KIT_DRUM_TRAP && pad >= 19 && pad < 22) p.name = pad == 19 ? "log1" : pad == 20 ? "log2" : "log3";
    if (p.rk < 0) p.rk = (int8_t)recipe_row(kit);
    return p;
}

int kit_drum_len_ms(int kit, int key)
{
    pad_t p;
    const recipe_t *r;
    uint32_t m;
    if (kit < 0 || kit >= nkits() || key < 0 || key >= KIT_DRUM_PADS) return 0;
    if (kit == KIT_DRUM_USER && user_pad[key]) return (int)(user_pad[key]->len * 1000u / 22050u);
    p = pad_of(kit, key);
    r = &RECIPES[p.rk][p.slot];
    m = r->tlen;
    if (r->nlen > m) m = r->nlen;
    if (r->mlen > m) m = r->mlen;
    return (int)(m * p.df / 64u);
}
const char *kit_drum_kit_name(int kit) { return kit >= 0 && kit < nkits() ? KIT_NAMES[kit] : "?"; }
const char *kit_drum_name(int kit, int pad)
{
    if (kit < 0 || kit >= nkits() || pad < 0 || pad >= KIT_DRUM_PADS) return "?";
    return pad_of(kit, pad).name;
}
int kit_drum_group(int kit, int pad)            /* 0 kick, 1 snare and claps, 2 hats and shakers, 3 toms and the rest */
{
    int s;
    if (kit < 0 || kit >= nkits() || pad < 0 || pad >= KIT_DRUM_PADS) return 3;
    s = pad_of(kit, pad).slot;
    return s == SL_KICK ? 0 : s == SL_SNARE || s == SL_CLAP || s == SL_GHOST || s == SL_RIM ? 1
         : s == SL_HATC || s == SL_HATO || s == SL_SHAKER || s == SL_CRASH ? 2 : 3;
}

/* 2^(s/12) for s = -12..12, Q16 */
static const uint32_t SEMI[25] = { 32768, 34716, 36781, 38968, 41285, 43740, 46341, 49097, 52016, 55109, 58386, 61858,
                                   65536, 69433, 73562, 77936, 82570, 87480, 92682, 98193, 104032, 110218, 116772, 123715, 131072 };

static uint32_t hz_q16(uint32_t hz, uint32_t f)  /* hz * f (Q16), as Hz */
{
    return (hz * (f >> 4)) >> 12;
}
/* ENV (API 52, D-137): a note of one pad at any pitch: the next drum_start* plays dr_pitch (Q16) times higher */
static uint32_t dr_pitch = 65536u;
static uint32_t cents_q16(int c)                /* 2^(c/1200), Q16; -4800..4800 cents (32-bit only) */
{
    int oct, s, f;
    uint32_t a, b, r;
    if (c < -4800) c = -4800;
    if (c > 4800) c = 4800;
    oct = c >= 0 ? c / 1200 : -((-c + 1199) / 1200);
    c -= oct * 1200;                            /* 0..1199 */
    s = c / 100; f = c % 100;
    a = SEMI[s + 12]; b = SEMI[s + 13];
    r = a + (b - a) * (uint32_t)f / 100u;
    return oct >= 0 ? r << oct : r >> -oct;
}
/* TUNE (D-265, API 75): -24..24 semitones; 2^(cents/1200) as Q16 (exactly 65536 at 0, so an untuned sound is unchanged) */
#define TUNE_MAX 24
static int tune_clamp(int t) { return t < -TUNE_MAX ? -TUNE_MAX : t > TUNE_MAX ? TUNE_MAX : t; }
static uint32_t semi_q16(int t) { return cents_q16(tune_clamp(t) * 100); }

int kit_drum_note(int kit, int pad, int tune)   /* the MIDI note a pitched sound (kick, tom, bell) sounds, or -1 */
{
    pad_t p;
    const recipe_t *r;
    uint32_t chz, inc;
    int n, best = -1;
    if (kit < 0 || kit >= nkits() || pad < 0 || pad >= KIT_DRUM_PADS) return -1;
    if (kit == KIT_DRUM_USER && user_pad[pad]) return -1;   /* a sample: its note is not known */
    p = pad_of(kit, pad);
    r = &RECIPES[p.rk][p.slot];
    if (r->wave == W_NONE || r->tlen < 100) return -1;   /* noise, a click: no note */
    chz = hz_q16(hz_q16((uint32_t)r->f1 * 100u, (uint32_t)p.tf << 10), semi_q16(tune));   /* centi-Hz */
    inc = chz * 974u;                           /* the oscillator's increment (2^32 / 44100 / 100 = 973.9) */
    for (n = 0; n < 127; n++)                   /* the nearest note: between two, the one it is closer to */
        if (KIT_NOTE_INC[n] <= inc && inc < KIT_NOTE_INC[n + 1]) {
            best = inc - KIT_NOTE_INC[n] < KIT_NOTE_INC[n + 1] - inc ? n : n + 1;
            break;
        }
    return best;
}

/* ---- the voice ---- */
typedef struct {
    uint32_t tinc, tinc1, tph, tph2;            /* tone: increment now and at the end, phases */
    uint16_t tfall, tdec, ndec, mdec, bdec;     /* per block, Q16 */
    int32_t tenv, nenv, menv;                   /* Q15 x level */
    uint16_t tlvl, nlvl, mlvl;
    uint8_t wave, ratio2, bursts, bgap, slot, choke;
    int32_t lpa, hpa, mhpa;                     /* one-pole coefficients, Q15 (0: off) */
    int32_t lps, hps, mlps;                     /* their states */
    uint32_t mph[6], minc;
    uint32_t pinc;                              /* how fast a sample plays (Q16) */
    int32_t penv;
    uint16_t pdec;
    /* the pad's shape (API 45): its level (Q15), the outer envelope in samples, its group, its reverb send (Q15) */
    int32_t oamp, rsend, olast, orelv;
    int32_t psend, csend, dsend;                /* API 47: its sends to PUNCH, COLOR and the DELAY (Q15) */
    const uint8_t *adp;                         /* API 49: a slice of a sample slot: its data, where, its end, the decoder */
    uint32_t apos, aend, afrac;
    kit_ima_t ast;
    uint32_t lpos, lend;                        /* API 50: a user sound's HOLD loop (55 % to 92 %; lend 0: none), */
    kit_ima_t lst;                              /* the decoder and the two samples at its start */
    int16_t la0, la1;
    int16_t a0, a1;
    int8_t rvi;                                 /* API 51: REVERSE: its buffer (-1: forwards), its table, the block in it */
    uint8_t rgen;
    uint16_t roff, gain;                        /* gain: the slice's GAIN, Q8 */
    int32_t rblk;
    uint32_t abase;
    uint32_t oatt, ohold, odec, opos, orel;     /* orel: where the release started (0: not yet) */
    uint32_t olen;                              /* API 64: how long it sounds, in samples at 44.1 kHz (DECAY FROM END) */
    uint8_t group, okey, ofull, rhalf;
} dvoice_t;
static dvoice_t dv[KIT_NVOICES];
/* A stereo double needs an independent cursor. Reuse pairs when voices end. */
enum { LP_PAIRS = 4 };
static kit__loop_voice_t lp_voice[LP_PAIRS][2] KIT_BIG;
static uint8_t lp_pair[KIT_NVOICES];   /* one based, zero for ordinary playback */
static const uint16_t METAL_R[6] = { 128, 192, 266, 348, 435, 525 };   /* 2, 3, 4.16, 5.43, 6.79, 8.21 x 64 */

static uint16_t decay_mul(uint32_t ms)          /* to -80 dB in ms: per block, Q16 (tau = ms / 9.2) */
{
    uint32_t tb = ms * (KIT_FS / KIT_BLOCK) / 9200u;   /* tau in blocks */
    uint32_t m;
    if (tb < 1) tb = 1;
    m = 65536u - 65536u / tb + 32768u / (tb * tb);
    return (uint16_t)(m > 65535u ? 65535u : m);
}
static int32_t onepole(uint32_t hz)             /* 1 - e^(-2 pi f / fs), Q15, by a rational fit */
{
    uint32_t x, den;
    if (!hz) return 0;
    if (hz > 20000u) hz = 20000u;               /* a tuned-up filter (D-265): x * 32768 stays inside 32 bits */
    x = hz * 4669u / 1000u;                     /* 2 pi f / fs, Q15 */
    den = 32768u + x / 2u + (x * (x >> 8)) / 3072u;
    return (int32_t)((x * 32768u / den) > 32767u ? 32767u : x * 32768u / den);
}
static uint32_t inc_hz(uint32_t hz) { return hz * 97391u; }   /* 2^32 / 44100 = 97391.5 */

static int adp_nib(const dvoice_t *d, uint32_t at) { return (d->adp[at >> 1] >> ((at & 1u) * 4u)) & 15; }
/* REVERSE (API 51, D-135): a slice plays backwards a block of RV_BLK samples at a time, each block decoded forwards
 * from the decoder's state at its start (rv_pool, made in the main loop when a pad is set) into one of two buffers */
#define RV_BLK 1024u
#define RV_POOL 2048
/* Separate arrays avoid a padding byte per decoder checkpoint. */
static int16_t rv_pred[RV_POOL] KIT_BIG;
static uint8_t rv_idx[RV_POOL] KIT_BIG;
static int16_t rv_buf[2][RV_BLK] KIT_BIG;
static volatile uint8_t rv_gen;                 /* bumped around every new table: a voice of an older one stops */
static int16_t rv_get(dvoice_t *d, uint32_t k)
{
    /* A wide reverse voice shares its cache between the two cursors.
     * Each half can be filled from the same 1024-sample checkpoint. */
    unsigned size = d->rhalf ? RV_BLK/2 : RV_BLK;
    int16_t *buf = rv_buf[d->rvi] + (d->rhalf == 2 ? RV_BLK/2 : 0);
    int32_t b = (int32_t)(k / size);
    if (b != d->rblk) {
        uint32_t block = k / RV_BLK, skip = (uint32_t)b * size - block * RV_BLK;
        kit_ima_t st = { rv_pred[d->roff + block], rv_idx[d->roff + block] };
        uint32_t a = d->abase + block * RV_BLK, n = d->aend - block * RV_BLK, m;
        if (n > skip + size) n = skip + size;
        for (m = 0; m < skip; m++) kit__ima_decode(&st, adp_nib(d, a + m));
        for (; m < n; m++) buf[m-skip] = (int16_t)kit__ima_decode(&st, adp_nib(d, a + m));
        d->rblk = b;
    }
    return buf[k % size];
}
KIT_SMALL static void drum_start_common(dvoice_t *d, uint32_t len, int tune, int decay, int gain)
{
    d->afrac = 0;
    d->gain = (uint16_t)(gain < 1 ? 1 : gain > 65535 ? 65535 : gain);
    d->pinc = hz_q16(semi_q16(tune), dr_pitch) >> 1;   /* 22 050 Hz at 44 100: half a sample a sample; ENV's pitch */
    d->penv = 32767;
    d->pdec = decay < 64 ? decay_mul(len * 1000u / 22050u * (uint32_t)decay / 64u) : 65535;
    d->olen = (len << 8) / ((d->pinc >> 8) ? (d->pinc >> 8) : 1);   /* len 22 050 Hz samples at pinc (Q16 a 44.1 kHz sample), 32-bit only */
    d->tenv = d->nenv = d->menv = 0;
    d->bursts = 0;
    d->choke = 0;
}
static void drum_start_rev(int i, const uint8_t *data, uint32_t start, uint32_t len, int roff, int tune, int decay, int gain)
{
    dvoice_t *d = &dv[i];
    int k, j, b = -1;
    for (k = 0; k < 2 && b < 0; k++) {          /* a free buffer, or the first one taken from its voice */
        for (j = 0; j < KIT_NVOICES; j++) if (j != i && dv[j].adp && dv[j].rvi == k) break;
        if (j == KIT_NVOICES) b = k;
    }
    if (b < 0) { for (j = 0; j < KIT_NVOICES; j++) if (j != i && dv[j].adp && dv[j].rvi == 0) dv[j].adp = 0; b = 0; }
    d->adp = data;
    d->lend = 0;
    d->rvi = (int8_t)b;
    d->rhalf = 0;
    d->rgen = rv_gen;
    d->roff = (uint16_t)roff;
    d->rblk = -1;
    d->abase = start;
    d->aend = len;                              /* reversed: apos counts down from the end of the slice */
    d->apos = len - 1;
    d->a0 = rv_get(d, len - 1);
    d->a1 = len > 1 ? rv_get(d, len - 2) : d->a0;
    drum_start_common(d, len, tune, decay, gain);
}
static void drum_start_adpcm(int i, const uint8_t *data, uint32_t start, uint32_t len, const kit_ima_t *st, int tune, int decay, int gain)
{
    dvoice_t *d = &dv[i];
    d->adp = data;
    d->rvi = -1;
    d->lend = 0;
    d->ast = *st;
    d->apos = start;
    d->aend = start + len;
    d->a0 = (int16_t)kit__ima_decode(&d->ast, adp_nib(d, start));
    d->a1 = len > 1 ? (int16_t)kit__ima_decode(&d->ast, adp_nib(d, start + 1)) : d->a0;
    drum_start_common(d, len, tune, decay, gain);
}
KIT_SMALL static __attribute__((noinline)) void drum_start(int i, int kit, int pad, int tune, int decay)   /* decay: x/64 of the sound's */
{
    dvoice_t *d = &dv[i];
    d->adp = 0;
    pad_t p = pad_of(kit, pad);
    const recipe_t *r = &RECIPES[p.rk][p.slot];
    uint32_t tf = (uint32_t)p.tf << 10, df = (uint32_t)p.df * (uint32_t)decay;   /* tf Q16; df x/4096 */
    uint32_t take = (vs[i].age & 1u) ? 65536u : 63570u;   /* two takes, a little different (round robin) */
    uint32_t nf, lp;                            /* the noise layer's filters' tuning (Q16), its low-pass (Hz) */
    tune = tune_clamp(tune);
    if (kit == KIT_DRUM_USER && user_pad[pad]) {   /* a user sound (4-bit IMA, D-134): played as it is, tuned, faded by DECAY below 100 % */
        const kit_sample_t *u = user_pad[pad];
        static const kit_ima_t z = { 0, 0 };
        drum_start_adpcm(i, u->adp, 0, u->len, &z, tune, decay, 256);
        d->lpos = u->len * 55u / 100u;          /* HOLD key: 55 % to 92 % loops, as before */
        d->lend = u->len * 92u / 100u;
        if (d->lpos == 0) { d->lst = d->ast; d->la0 = d->a0; d->la1 = d->a1; }
        d->slot = p.slot;
        return;
    }
    /* TUNE as a drum machine's (D-265): the tone and the metal follow it fully; a sound with a tone has its noise
     * follow half as far (the snare's wires stay wires); a noise sound (hats, shaker, tamb) tuned down moves its whole
     * noise and darkens, tuned up its noise follows a quarter as far (further would leave only a thin hiss) and it gets shorter. Tuned down the sound rings a little longer, up a little shorter: 2^(-tune/24). */
    nf = hz_q16(hz_q16(tf, r->wave != W_NONE ? cents_q16(tune * 50) : tune < 0 ? semi_q16(tune) : cents_q16(tune * 25)), dr_pitch);
    tf = hz_q16(hz_q16(tf, semi_q16(tune)), dr_pitch);   /* (a Q16 x Q16 product, as Q16); ENV's pitch */
    if (tune) df = (df * (cents_q16(-tune * 50) >> 4)) >> 12;   /* df <= 26 010, the factor <= 2 (Q12): 32 bits */
    lp = r->lp ? hz_q16(r->lp, nf) : r->wave == W_NONE && tune < 0 ? hz_q16(16000u, semi_q16(tune)) : 0;
    d->wave = r->wave;
    d->ratio2 = r->ratio2;
    d->tinc = inc_hz(hz_q16(hz_q16(r->f0, tf), take));
    d->tinc1 = inc_hz(hz_q16(r->f1, tf));
    d->tph = d->tph2 = 0;
    d->tfall = decay_mul((uint32_t)r->fall * 3u);
    d->tdec = decay_mul(r->tlen * df / 4096u);
    d->tenv = r->wave ? 32767 : 0;
    d->tlvl = r->tlvl;
    d->hpa = onepole(hz_q16(r->hp, nf));
    d->lpa = onepole(lp);
    d->lps = d->hps = 0;
    d->ndec = decay_mul(r->nlen * df / 4096u);
    d->bdec = decay_mul(4);
    d->nenv = r->nlvl ? 32767 : 0;
    d->nlvl = r->nlvl;
    d->bursts = r->bursts;
    d->bgap = 15;                               /* 11 ms in blocks */
    d->menv = r->mbase ? 32767 : 0;
    d->mlvl = r->mlvl;
    d->mdec = decay_mul(r->mlen * df / 4096u);
    d->minc = inc_hz(hz_q16(r->mbase, tf));
    d->mhpa = onepole(3000);
    d->mlps = 0;
    {
        int k;
        for (k = 0; k < 6; k++) d->mph[k] = 0;
    }
    d->slot = p.slot;
    d->choke = p.slot == SL_HATO;
    {   /* API 64: where it has fallen 80 dB (kit_drum_len_ms at this DECAY), for DECAY FROM END */
        uint32_t m = r->tlen;
        if (r->nlen > m) m = r->nlen;
        if (r->mlen > m) m = r->mlen;
        d->olen = m * df / 4096u * (KIT_FS / 1000u);
    }
}

static int drum_is_hat(int key) { int s = pad_of(0, key).slot; return s == SL_HATC || s == SL_HATO; }
static uint32_t ms_smp(uint32_t ms) { return ms * (KIT_FS / 1000u); }
/* the pad's shape at its start: level and velocity (vel_sens 0..10), attack, hold (or FULL, KEY) and decay, group, send */
static __attribute__((noinline)) void drum_shape(int i, int gain, int vel_sens, int vel, int att, int hold, int dec, int group, int reverb, int ps, int cs, int ds)
{
    dvoice_t *d = &dv[i];
    d->psend = ps * 2621 / 10;                  /* 0..100 as 0..0.8 (the lab's); API 101 (D-374): was 0..10, the same at x10 */
    d->csend = cs * 2621 / 10;
    d->dsend = ds * 3276 / 10;
    int32_t follow = 100 * 127 - vel_sens * (127 - vel);   /* x/12700 of the level; vel_sens 0..100 (D-374) */
    d->oamp = (int32_t)((uint32_t)gain * 2u * (uint32_t)follow / 12700u);   /* gain Q14: unity (LEVEL 80) is 32768 at full velocity, as level 8 was (D-267) */
    d->oatt = ms_smp((uint32_t)att);
    d->ofull = hold == KIT_DRUM_HOLD_FULL;
    d->okey = hold == KIT_DRUM_HOLD_KEY;
    d->ohold = d->ofull || d->okey || hold == KIT_DRUM_HOLD_END ? 0 : ms_smp((uint32_t)hold);
    d->odec = ms_smp((uint32_t)dec);
    if (hold == KIT_DRUM_HOLD_END) {            /* API 64: full until the decay, which ends where the sound ends */
        uint32_t room = d->olen > d->oatt ? d->olen - d->oatt : 0;
        if (d->odec > room) d->odec = room;     /* shorter than ATTACK + DECAY: it fades from the end of ATTACK */
        d->ohold = room - d->odec;
    }
    if (d->odec < 1) d->odec = 1;
    d->opos = 0;
    d->orel = 0;
    d->olast = d->oatt ? 0 : 32767;
    d->group = (uint8_t)group;
    d->rsend = reverb * 258;
}
static void drum_cut(int i)                     /* a mute group stops it: a 5 ms fade from where it is */
{
    dvoice_t *d = &dv[i];
    d->ofull = d->okey = 0;
    d->orel = d->opos ? d->opos : 1;
    d->orelv = d->olast;
    d->odec = ms_smp(5);
}
/* the outer envelope at sample p, Q15 (0..32767); -1: it is over. 32-bit only (no 64-bit multiplies, CLAUDE.md rule 8) */
static int32_t drum_env(dvoice_t *d, uint32_t p, int gate)
{
    uint32_t r;
    if (d->orel) {                              /* released (HOLD key let go, or cut by its group): orelv down to 0 */
        r = p - d->orel;
        if (r >= d->odec) return -1;
        return d->orelv - (int32_t)((uint32_t)d->orelv * (r >> 4) / ((d->odec >> 4) + 1u));
    }
    if (p < d->oatt) return (int32_t)(p * 32767u / d->oatt);
    if (d->ofull) return 32767;
    if (d->okey) {
        if (gate) return 32767;
        d->orel = p ? p : 1;
        d->orelv = 32767;
        return 32767;
    }
    p -= d->oatt;
    if (p < d->ohold) return 32767;
    p -= d->ohold;
    if (p >= d->odec) return -1;
    return 32767 - (int32_t)(32767u * (p >> 4) / ((d->odec >> 4) + 1u));
}
static int drum_render(int i, dvoice_t *d, int32_t *mix, int32_t amp);
#include "sample_edit.c"
/* voice i: a block through its pad's level, envelope and reverb send, into dst and rev; 0 when it has gone silent */
static int drum_play(int i, int32_t *dst, int32_t *rev, int32_t *pin, int32_t *cin, int32_t *din)
{
    static int32_t tmp[KIT_BLOCK];
    dvoice_t *d = &dv[i];
    int j, alive, send_gain = 1024 << 9, send_step = 0;
    int wet = d->rsend || d->dsend;
    if (wet) kit__fx_pad_send_ramp(vs[i].track, &send_gain, &send_step);
    int32_t e0 = d->olast, e1, de, e;
    for (j = 0; j < KIT_BLOCK; j++) tmp[j] = 0;
    const uint8_t *source = d->adp;
    alive = drum_render(i, d, tmp, d->oamp > 32767 ? 32767 : d->oamp);
    e1 = drum_env(d, d->opos + KIT_BLOCK, vs[i].gate);
    if (e1 < 0) { e1 = 0; alive = 0; }
    d->olast = e1;
    de = (e1 - e0) / KIT_BLOCK;
    se_process(i, source, tmp, d->oamp > 32767 ? 32767 : d->oamp, e0, de);
    e = e0;
    {   /* the tests a sample made, made once a block (D-311): the same sums */
        int loud = d->oamp > 32768;
        int32_t ps = pin ? d->psend >> 1 : 0, cs = cin ? d->csend >> 1 : 0, rs = d->rsend >> 1, ds = d->dsend >> 1;
        for (j = 0; j < KIT_BLOCK; j++, e += de) {
            int32_t s = ((tmp[j] >> 1) * (e >> 1)) >> 13;
            if (loud) s += s >> 2;              /* levels 9 and 10: louder than the kit plays it */
            dst[j] += s;
            if (ps) pin[j] += ((s >> 1) * ps) >> 13;   /* the kit's effects (API 47) */
            if (cs) cin[j] += ((s >> 1) * cs) >> 13;
            if (wet) {
                /* The pad sends bypass the track buffer, so apply its fader here. */
                send_gain += send_step;
                int32_t wet_sample = (s * (send_gain >> 9)) >> 10;
                if (rs) rev[j] += ((wet_sample >> 1) * rs) >> 13;
                if (ds) din[j] += ((wet_sample >> 1) * ds) >> 13;
            }
        }
    }
    d->opos += KIT_BLOCK;
    return alive;
}

/* one block of voice i into mix; returns 0 when it has gone silent */
KIT_HOT static int drum_render(int i, dvoice_t *d, int32_t *mix, int32_t amp)
{
    voice_t *v = &vs[i];
    uint32_t r = v->noise;
    int j;
    if (d->adp && lp_pair[i]) {
        kit__loop_voice_t *cursor = &lp_voice[lp_pair[i]-1][d != &dv[i]];
        int16_t pcm[KIT_BLOCK];
        int n = kit__loop_render(cursor, d->adp, d->okey && vs[i].gate, d->pinc, pcm, KIT_BLOCK);
        for (j = 0; j < n; j++) {
            int32_t s = (pcm[j] * (int32_t)d->gain) >> 8;
            if (s > 32767) s = 32767;
            if (s < -32767) s = -32767;
            mix[j] += (s * amp) >> 15;
        }
        if (n < KIT_BLOCK) d->adp = 0;
        return n == KIT_BLOCK;
    }
    if (d->adp && d->rvi >= 0) {                /* a slice backwards (API 51) */
        int32_t e0 = d->penv, e1 = d->pdec == 65535 ? e0 : (int32_t)(((uint32_t)e0 * d->pdec) >> 16), de = (e1 - e0) / KIT_BLOCK;
        if (d->rgen != rv_gen) { d->adp = 0; return 0; }   /* its table was made again: it stops */
        for (j = 0; j < KIT_BLOCK; j++) {
            int32_t s;
            while (d->afrac >= 65536u) {
                d->afrac -= 65536u;
                if (d->okey && vs[i].gate && d->apos <= 2) break;   /* HOLD key: hold the end */
                if (d->apos <= 1) { d->adp = 0; break; }
                d->apos--;
                d->a0 = d->a1;
                d->a1 = rv_get(d, d->apos - 1);
            }
            if (!d->adp) break;
            s = d->a0 + (((d->a1 - d->a0) * (int32_t)(d->afrac >> 1)) >> 15);
            s = (s * (int32_t)d->gain) >> 8;
            if (s > 32767) s = 32767;
            if (s < -32767) s = -32767;
            s = (s * (e0 >> 3)) >> 12;
            mix[j] += (s * amp) >> 15;
            d->afrac += d->pinc;
            e0 += de;
        }
        d->penv = e1;
        if (e1 < 8) d->adp = 0;
        return d->adp != 0;
    }
    if (d->adp) {                               /* a slice of a sample slot (API 49) */
        int32_t e0 = d->penv, e1 = d->pdec == 65535 ? e0 : (int32_t)(((uint32_t)e0 * d->pdec) >> 16), de = (e1 - e0) / KIT_BLOCK;
        for (j = 0; j < KIT_BLOCK; j++) {
            int32_t s;
            while (d->afrac >= 65536u) {        /* on to the next sample */
                d->afrac -= 65536u;
                d->apos++;
                if (d->lend && d->okey && vs[i].gate && d->apos + 1 >= d->lend) {   /* HOLD key on a user sound: its loop */
                    d->apos = d->lpos; d->ast = d->lst; d->a0 = d->la0; d->a1 = d->la1;
                    continue;
                }
                if (d->okey && vs[i].gate && d->apos + 2 >= d->aend) break;   /* HOLD key: hold the end */
                if (d->apos + 1 >= d->aend) { d->adp = 0; break; }
                d->a0 = d->a1;
                d->a1 = (int16_t)kit__ima_decode(&d->ast, adp_nib(d, d->apos + 1));
                if (d->lend && d->apos == d->lpos) { d->lst = d->ast; d->la0 = d->a0; d->la1 = d->a1; }
            }
            if (!d->adp) break;
            s = d->a0 + (((d->a1 - d->a0) * (int32_t)(d->afrac >> 1)) >> 15);
            if (d->gain != 256) {               /* TRIM's GAIN (API 51) */
                s = (s * (int32_t)d->gain) >> 8;
                if (s > 32767) s = 32767;
                if (s < -32767) s = -32767;
            }
            s = (s * (e0 >> 3)) >> 12;
            mix[j] += (s * amp) >> 15;
            d->afrac += d->pinc;
            e0 += de;
        }
        d->penv = e1;
        if (e1 < 8) d->adp = 0;
        return d->adp != 0;
    }
    int32_t t0 = d->tenv, n0 = d->nenv, m0 = d->menv, t1, n1, m1, dt, dn, dm;
    /* the envelopes for the block's end; bursts: the noise starts again every 11 ms */
    t1 = (int32_t)(((uint32_t)t0 * d->tdec) >> 16);
    if (d->bursts) {
        n1 = (int32_t)(((uint32_t)n0 * d->bdec) >> 16);
        if (--d->bgap == 0) { d->bursts--; d->bgap = 15; n1 = 32767; }
    } else {
        n1 = (int32_t)(((uint32_t)n0 * d->ndec) >> 16);
    }
    m1 = (int32_t)(((uint32_t)m0 * d->mdec) >> 16);
    if (t1 < 8) t1 = 0;
    if (n1 < 8 && !d->bursts) n1 = 0;
    if (m1 < 8) m1 = 0;
    dt = (t1 - t0) / KIT_BLOCK;
    dn = (n1 - n0) / KIT_BLOCK;
    dm = (m1 - m0) / KIT_BLOCK;
    /* One pass a layer into acc, its state in locals (#303's check, D-311): the same sums in the same integers as one
     * pass of all three, so the sound is bit for bit as before, at fewer loads and branches a sample. */
    int32_t acc[KIT_BLOCK];
    for (j = 0; j < KIT_BLOCK; j++) acc[j] = 0;
    if (t0 || dt) {
        uint32_t ph = d->tph, p2 = d->tph2, inc = d->tinc, inc2 = (d->tinc >> 6) * d->ratio2;
        int32_t lvl = d->tlvl, e = t0;
        int wave = d->wave, two = d->ratio2 != 0;
        for (j = 0; j < KIT_BLOCK; j++, e += dt) {
            int32_t o;
            if (!e) continue;
            o = wave == W_SINE ? sine(ph) : wave == W_SQR ? (ph < 0x80000000u ? 16000 : -16000)
              : (int32_t)((ph >> 16) < 32768u ? (ph >> 15) : 131071u - (ph >> 15)) - 32768;   /* triangle */
            if (two) {
                o = (o >> 1) + ((wave == W_SQR ? (p2 < 0x80000000u ? 16000 : -16000) : sine(p2)) >> 1);
                p2 += inc2;
            }
            ph += inc;
            acc[j] += ((o * (e >> 3)) >> 12) * lvl >> 8;
        }
        d->tph = ph;
        d->tph2 = p2;
    }
    if (n0 || dn) {
        int32_t hpa = d->hpa, lpa = d->lpa, hps = d->hps, lps = d->lps, lvl = d->nlvl, e = n0;
        for (j = 0; j < KIT_BLOCK; j++, e += dn) {
            int32_t nz, x;
            if (!e) continue;
            r ^= r << 13; r ^= r >> 17; r ^= r << 5;   /* xorshift noise */
            nz = ((int32_t)(r >> 16) - 32768) >> 1;   /* (half: the filters stay within 32 bits) */
            x = nz;
            if (hpa) { hps += ((x - hps) * hpa) >> 15; x = x - hps; }
            if (lpa) { lps += ((x - lps) * lpa) >> 15; x = lps; }
            acc[j] += ((x * (e >> 3)) >> 9) * lvl >> 8;    /* filtered noise is quieter than a tone: four times */
        }
        d->hps = hps;
        d->lps = lps;
    }
    if (m0 || dm) {
        uint32_t p0 = d->mph[0], p1 = d->mph[1], q2 = d->mph[2], p3 = d->mph[3], p4 = d->mph[4], p5 = d->mph[5];
        uint32_t st = d->minc >> 6;
        uint32_t s0 = st * METAL_R[0], s1 = st * METAL_R[1], s2 = st * METAL_R[2];
        uint32_t s3 = st * METAL_R[3], s4 = st * METAL_R[4], s5 = st * METAL_R[5];
        int32_t hpa = d->mhpa, lps = d->mlps, lvl = d->mlvl, e = m0;
        for (j = 0; j < KIT_BLOCK; j++, e += dm) {
            int32_t x;
            if (!e) continue;
            x = (p0 < 0x80000000u ? 2700 : -2700) + (p1 < 0x80000000u ? 2700 : -2700) + (q2 < 0x80000000u ? 2700 : -2700)
              + (p3 < 0x80000000u ? 2700 : -2700) + (p4 < 0x80000000u ? 2700 : -2700) + (p5 < 0x80000000u ? 2700 : -2700);
            p0 += s0; p1 += s1; q2 += s2; p3 += s3; p4 += s4; p5 += s5;
            lps += ((x - lps) * hpa) >> 15;          /* high-passed: the metal's top */
            x -= lps;
            acc[j] += ((x * (e >> 3)) >> 9) * lvl >> 8;     /* the metal's top is small: eight times */
        }
        d->mph[0] = p0; d->mph[1] = p1; d->mph[2] = q2; d->mph[3] = p3; d->mph[4] = p4; d->mph[5] = p5;
        d->mlps = lps;
    }
    for (j = 0; j < KIT_BLOCK; j++) {
        int32_t s = acc[j];
        if (s > 65535) s = 65535;                   /* three layers: kept within 32 bits in the product */
        if (s < -65535) s = -65535;
        mix[j] += (((s >> 1) * amp) >> 14) * 3 >> 2;   /* three quarters: the loudest hits stay below the clip */
    }
    d->tenv = t1;
    d->nenv = n1;
    d->menv = m1;
    if (d->tinc > d->tinc1)                     /* the tone falls towards its end */
        d->tinc = d->tinc1 + ((d->tinc - d->tinc1) >> 12) * (uint32_t)(d->tfall >> 4);   /* (within 32 bits) */
    v->noise = r;
    return t1 || n1 || m1 || d->bursts;
}
