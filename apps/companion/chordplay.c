/* SPDX-License-Identifier: GPL-3.0-only */
/* chordplay.c: the chords' PLAY page, HELP in steps (ST-79, D-075, R-246..R-253), as the owner tried it in the Chord Lab
 * (v1..v5, 2026-11-19). app.c includes it before draw_play.
 *
 *   Free     the keys play notes and the FM-1 names the chord; K2 TRANSPOSE
 *   Key      the key's notes dim, its tonic half; hold a note: the rest of a chord of the key with it lights full
 *            (K3 COLOUR colours it, SELECT the next chord that holds the notes held); the key's seven chords on a row,
 *            the chord held lit; K2 TRANSPOSE
 *   Shapes   the progression's chord full, its next chord half; SELECT moves on; K2 PROGRESSION, K3 COLOUR, K4 VOICING
 *   Pads     the white keys play the key's chords by letter (C = I), the black keys held a colour, F5 NEXT, F#5 LOCK,
 *            G5 AGAIN; the keyboard drawn with what it plays; K2 PROGRESSION, K3 VOICING, K4 FEEL (ST-80): Tight,
 *            Pianist, Laid back, Rolled, Strum up, Strum down, Sloppy (feel.c, ST-81)
 * PROGRESSION (Shapes, Pads) opens a numbered menu while it turns: None, Mine, Follow bass, Follow melody, then the
 * styles' progressions and Sketchpad's sets (R-257, R-259).
 *
 * TRANSPOSE whites shifts the keys so that the white keys play the song's key: a major key on C's white keys, a minor
 * key on A's (R-251). The chords here are the lab's: thirds stacked on the key's own scale, so a colour stays in the key
 * (the key's own seventh: G7, Dm7, Cmaj7), maj7 always a major seventh, dim the diminished seventh. */

enum { CC_NONE = 0, CC_SUS2, CC_SUS4, CC_6, CC_7, CC_MAJ7, CC_9, CC_ADD9, CC_11, CC_13, CC_DIM, CC_N };
static const char *const CC_NAMES[CC_N] = { "none", "sus2", "sus4", "6", "7", "maj7", "9", "add9", "11", "13", "dim" };
enum { PH_SMOOTH = KIT_NVOICINGS };

static uint8_t ph_rich[KIT_NTRACKS];
static const int8_t PH_NEXT[7][3] = { { 3, 4, 5 }, { 4, -1, -1 }, { 5, 3, -1 }, { 4, 0, 1 }, { 0, 5, -1 }, { 3, 1, 4 }, { 0, -1, -1 } };

static int play_trans[KIT_NTRACKS];             /* K2 TRANSPOSE on Free and Key: 0 off, 1 whites */
static int play_colour[KIT_NTRACKS];            /* K3 COLOUR on Key and Shapes: CC_* */
static int play_cand[KIT_NTRACKS];              /* Key: which of the chords that hold the notes held (SELECT) */
static int play_step[KIT_NTRACKS];              /* Shapes: the progression's chord now (SELECT) */
static int play_last_deg[KIT_NTRACKS] = PER_TRACK(-1, -1, -1, -1, -1, -1);   /* Key: the key's chord played last, for the next ones */

static int pmod(int a, int n) { return ((a % n) + n) % n; }

/* the semitones the keys move while TRANSPOSE is whites: the key's tonic onto C (major) or A (minor), -5..+6 */
static int play_shift(void)
{
    int s;
    if (!is_play() || play_helps[track] > PH_KEY || !play_trans[track]) return 0;
    s = pmod(pads[track].tonic - (pads[track].minor ? 9 : 0), 12);
    return s > 6 ? s - 12 : s;
}

/* the key's scale note i steps above degree d's root, as semitones above the tonic (may pass 12) */
static int ph_scale(int d, int i)
{
    const kit_scale_t *sc = &KIT_SCALES[pads[track].minor ? 1 : 0];
    int j = d + i;
    return pads[track].tonic + sc->iv[j % 7] + 12 * (j / 7);
}

/* degree d's chord with a colour: pitch classes as semitones, root first (the lab's degChord) */
static int ph_deg_notes(int d, int colour, int *out)
{
    int n = 0, r = ph_scale(d, 0);
    out[n++] = r;
    switch (colour) {
    case CC_SUS2: out[n++] = ph_scale(d, 1); out[n++] = ph_scale(d, 4); break;
    case CC_SUS4: out[n++] = ph_scale(d, 3); out[n++] = ph_scale(d, 4); break;
    case CC_DIM: out[n++] = r + 3; out[n++] = r + 6; out[n++] = r + 9; break;
    default:
        out[n++] = ph_scale(d, 2); out[n++] = ph_scale(d, 4);
        if (colour == CC_6) out[n++] = ph_scale(d, 5);
        if (colour == CC_7 || colour == CC_9 || colour == CC_11 || colour == CC_13) out[n++] = ph_scale(d, 6);
        if (colour == CC_MAJ7) out[n++] = r + 11;
        if (colour == CC_9 || colour == CC_ADD9 || colour == CC_11 || colour == CC_13) out[n++] = ph_scale(d, 8);
        if (colour == CC_11) out[n++] = ph_scale(d, 10);
        if (colour == CC_13) out[n++] = ph_scale(d, 12);
    }
    return n;
}

static uint16_t ph_mask(const int *pcs, int n)
{
    uint16_t m = 0;
    int i;
    for (i = 0; i < n; i++) m |= (uint16_t)(1u << pmod(pcs[i], 12));
    return m;
}

/* Stack the chord above the chosen root and apply its voicing. Shapes fit the panel's range.
 * Pads keep their register and fold down only notes above the MIDI range. */
static int ph_voice_from(const int *pcs, int n, int voicing, int root, int fit, uint8_t *out)
{
    int v[KIT_CHORD_MAX + 1], i, j, m = 0;
    if (n > KIT_CHORD_MAX) n = KIT_CHORD_MAX;
    v[m++] = root;
    for (i = 1; i < n; i++) {
        int x = v[0] + pmod(pcs[i] - pcs[0], 12);
        while (x <= v[m - 1]) x += 12;
        v[m++] = x;
    }
    if (voicing == KIT_VOICE_INV1 && m > 2) { int r = v[0]; for (i = 1; i < m; i++) v[i - 1] = v[i]; v[m - 1] = r + 12; }
    if (voicing == KIT_VOICE_INV2 && m > 2) {
        for (j = 0; j < 2; j++) { int r = v[0]; for (i = 1; i < m; i++) v[i - 1] = v[i]; v[m - 1] = r + 12; }
    }
    if (voicing == KIT_VOICE_OPEN && m > 2) v[0] -= 12;
    if (voicing == KIT_VOICE_WIDE) { v[0] -= 12; for (i = 2; i < m; i++) v[i] += 12; }
    if (fit) {
        int lo = kb_low(), hi = lo + KIT_NKEYS - 1;
        for (i = 0; i < m; i++) for (j = i + 1; j < m; j++) if (v[j] < v[i]) { int t = v[i]; v[i] = v[j]; v[j] = t; }
        while (v[m - 1] > hi && v[0] - 12 >= lo) for (i = 0; i < m; i++) v[i] -= 12;
        while (v[0] < lo) for (i = 0; i < m; i++) v[i] += 12;
        for (i = 0; i < m; i++) while (v[i] > hi) v[i] -= 12;
    } else {
        for (i = 0; i < m; i++) while (v[i] > 127) v[i] -= 12;
    }
    for (i = 0; i < m; i++) for (j = i + 1; j < m; j++) if (v[j] < v[i]) { int t = v[i]; v[i] = v[j]; v[j] = t; }
    for (i = 0, j = 0; i < m; i++) if (!j || v[i] != out[j - 1]) out[j++] = (uint8_t)v[i];
    return j;
}

static int ph_voice(const int *pcs, int n, int voicing, uint8_t *out)
{
    return ph_voice_from(pcs, n, voicing, 57 + pmod(pcs[0] - 57, 12), 1, out);
}

/* the progressions on Shapes and Pads (ST-80, R-257, R-259): None, Mine, Follow bass and Follow melody, then our styles'
 * (pad.c's, and Rock) and Sketchpad's 14 chord sets (core/chordsets.mjs), as in the Chord Lab. A step is a degree of
 * the key with a colour, or a root (semitones above the progression's home) with its intervals: Sketchpad's sets are
 * written for a mode, and one in the other mode sits on the relative key. */
/* One byte per step. The first 7*CC_N values encode a scale degree
 * and colour, the remaining values encode a shape and root offset. */
/* D-509: the first 13 styles are the IDEAS indices, in saved order. */
enum {
    PH_STYLE_POP, PH_STYLE_NEO_SOUL, PH_STYLE_HIP_HOP, PH_STYLE_WEST_COAST,
    PH_STYLE_FUNK, PH_STYLE_ELECTRONIC, PH_STYLE_JAZZ, PH_STYLE_REGGAE,
    PH_STYLE_AFROBEATS, PH_STYLE_SHATTA, PH_STYLE_REGGAETON, PH_STYLE_DRUM_BASS,
    PH_STYLE_ROCK, PH_STYLE_SKETCHPAD, PH_STYLE_BOOM_BAP, PH_STYLE_TRAP,
    PH_STYLE_SOUL, PH_STYLE_DISCO, PH_STYLE_HOUSE, PH_STYLE_LATIN,
    PH_STYLE_DUB, PH_STYLE_INDIE, PH_STYLE_BALLAD, PH_STYLE_JAZZ_TURNS,
    PH_STYLE_GOSPEL, PH_STYLE_AMBIENT, PH_STYLE_SOURCE,
};
static const char *const PH_STYLE_NAMES[] = {
    [PH_STYLE_POP] = "Pop",
    [PH_STYLE_NEO_SOUL] = "Neo soul",
    [PH_STYLE_HIP_HOP] = "Hip hop",
    [PH_STYLE_WEST_COAST] = "West coast",
    [PH_STYLE_FUNK] = "Funk",
    [PH_STYLE_ELECTRONIC] = "Electronic",
    [PH_STYLE_JAZZ] = "Jazz",
    [PH_STYLE_REGGAE] = "Reggae",
    [PH_STYLE_AFROBEATS] = "Afrobeats",
    [PH_STYLE_SHATTA] = "Shatta",
    [PH_STYLE_REGGAETON] = "Reggaeton",
    [PH_STYLE_DRUM_BASS] = "Drum & bass",
    [PH_STYLE_ROCK] = "Rock",
    [PH_STYLE_SKETCHPAD] = "Sketchpad",
    [PH_STYLE_BOOM_BAP] = "Boom bap",
    [PH_STYLE_TRAP] = "Trap",
    [PH_STYLE_SOUL] = "Soul",
    [PH_STYLE_DISCO] = "Disco",
    [PH_STYLE_HOUSE] = "House",
    [PH_STYLE_LATIN] = "Latin",
    [PH_STYLE_DUB] = "Dub",
    [PH_STYLE_INDIE] = "Indie",
    [PH_STYLE_BALLAD] = "Ballad",
    [PH_STYLE_JAZZ_TURNS] = "Jazz turns",
    [PH_STYLE_GOSPEL] = "Gospel",
    [PH_STYLE_AMBIENT] = "Ambient",
    [PH_STYLE_SOURCE] = "",
};
typedef struct { const char *name; uint8_t style, mode, n, s[8]; } ph_prog_t;
#define D_(d,c) ((d)*CC_N+(c))
#define R_(o,shape) (7*CC_N+(shape)*12+(o))
#define IV_(a, b, c, d, e, f) (uint16_t)((1u << (a)) | (1u << (b)) | (1u << (c)) | (1u << (d)) | (1u << (e)) | (1u << (f)))
enum { PH_MAJ, PH_M9, PH_MAJ7, PH_MAJ9, PH_DOM7, PH_M7, PH_MIN, PH_DOM9, PH_SUS4, PH_MAJ13, PH_MAJ7S11, PH_M11, PH_SUS49, PH_M13 };
static const struct { const char *sym; uint16_t iv; } PH_ROOTS[] = {
    [PH_M9] = { "m9", IV_(0, 2, 3, 7, 10, 10) },
    [PH_M7] = { "m7", IV_(0, 3, 7, 10, 10, 10) },
    [PH_MAJ7] = { "maj7", IV_(0, 4, 7, 11, 11, 11) },
    [PH_DOM7] = { "7", IV_(0, 4, 7, 10, 10, 10) },
    [PH_MAJ9] = { "maj9", IV_(0, 2, 4, 7, 11, 11) },
    [PH_MIN] = { "m", IV_(0, 3, 7, 7, 7, 7) },
    [PH_MAJ] = { "", IV_(0, 4, 7, 7, 7, 7) },
    [PH_SUS4] = { "sus4", IV_(0, 5, 7, 7, 7, 7) },
    [PH_MAJ13] = { "maj13", IV_(0, 2, 4, 7, 9, 11) },
    [PH_MAJ7S11] = { "maj7#11", IV_(0, 4, 6, 7, 11, 11) },
    [PH_M11] = { "m11", IV_(0, 2, 3, 5, 7, 10) },
    [PH_SUS49] = { "sus4(9)", IV_(0, 2, 5, 7, 7, 7) },
    [PH_M13] = { "m13", IV_(0, 2, 3, 7, 9, 10) },
    [PH_DOM9] = { "9", IV_(0, 2, 4, 7, 10, 10) },
};
static const ph_prog_t PH_PROGS[] = {
    { "None", PH_STYLE_SOURCE, 0, 0, { D_(0, CC_NONE) } }, { "Mine", PH_STYLE_SOURCE, 0, 0, { D_(0, CC_NONE) } },
    { "Follow bass", PH_STYLE_SOURCE, 0, 0, { D_(0, CC_NONE) } }, { "Follow melody", PH_STYLE_SOURCE, 0, 0, { D_(0, CC_NONE) } },
    { "I-V-vi-IV", PH_STYLE_POP, 0, 4, { D_(0, CC_NONE), D_(4, CC_NONE), D_(5, CC_NONE), D_(3, CC_NONE) } },
    { "I-vi-IV-V", PH_STYLE_POP, 0, 4, { D_(0, CC_NONE), D_(5, CC_NONE), D_(3, CC_NONE), D_(4, CC_NONE) } },
    { "vi-IV-I-V", PH_STYLE_POP, 0, 4, { D_(5, CC_NONE), D_(3, CC_ADD9), D_(0, CC_NONE), D_(4, CC_SUS4) } },
    { "ii-V-I", PH_STYLE_NEO_SOUL, 0, 3, { D_(1, CC_9), D_(4, CC_13), D_(0, CC_MAJ7) } },
    { "IV-iii-ii-I", PH_STYLE_NEO_SOUL, 0, 4, { D_(3, CC_MAJ7), D_(2, CC_7), D_(1, CC_9), D_(0, CC_MAJ7) } },
    { "IV-V-iii-vi", PH_STYLE_NEO_SOUL, 0, 4, { D_(3, CC_MAJ7), D_(4, CC_9), D_(2, CC_7), D_(5, CC_9) } },
    { "vi-IV", PH_STYLE_HIP_HOP, 0, 2, { D_(5, CC_7), D_(3, CC_MAJ7) } },
    { "vi-iii-IV", PH_STYLE_HIP_HOP, 0, 3, { D_(5, CC_9), D_(2, CC_7), D_(3, CC_MAJ7) } },
    { "ii-V", PH_STYLE_HIP_HOP, 0, 2, { D_(1, CC_9), D_(4, CC_13) } },
    { "vi-ii", PH_STYLE_WEST_COAST, 0, 2, { D_(5, CC_9), D_(1, CC_9) } },
    { "vi-IV-V", PH_STYLE_WEST_COAST, 0, 3, { D_(5, CC_7), D_(3, CC_MAJ7), D_(4, CC_7) } },
    { "iii-vi", PH_STYLE_WEST_COAST, 0, 2, { D_(2, CC_7), D_(5, CC_9) } },
    { "I vamp", PH_STYLE_FUNK, 0, 1, { D_(0, CC_9) } },
    { "I-IV", PH_STYLE_FUNK, 0, 2, { D_(0, CC_9), D_(3, CC_9) } },
    { "ii-V", PH_STYLE_FUNK, 0, 2, { D_(1, CC_7), D_(4, CC_9) } },
    { "vi-IV-I-V", PH_STYLE_ELECTRONIC, 0, 4, { D_(5, CC_ADD9), D_(3, CC_ADD9), D_(0, CC_SUS2), D_(4, CC_SUS4) } },
    { "I-V-vi-IV", PH_STYLE_ELECTRONIC, 0, 4, { D_(0, CC_ADD9), D_(4, CC_NONE), D_(5, CC_ADD9), D_(3, CC_ADD9) } },
    { "IV-V-vi", PH_STYLE_ELECTRONIC, 0, 3, { D_(3, CC_ADD9), D_(4, CC_SUS4), D_(5, CC_NONE) } },
    { "ii-V-I", PH_STYLE_JAZZ, 0, 3, { D_(1, CC_7), D_(4, CC_7), D_(0, CC_MAJ7) } },
    { "I-vi-ii-V", PH_STYLE_JAZZ, 0, 4, { D_(0, CC_MAJ7), D_(5, CC_7), D_(1, CC_7), D_(4, CC_7) } },
    { "iii-vi-ii-V", PH_STYLE_JAZZ, 0, 4, { D_(2, CC_7), D_(5, CC_7), D_(1, CC_7), D_(4, CC_13) } },
    { "I-IV", PH_STYLE_REGGAE, 0, 2, { D_(0, CC_NONE), D_(3, CC_NONE) } },
    { "vi-ii", PH_STYLE_REGGAE, 0, 2, { D_(5, CC_NONE), D_(1, CC_NONE) } },
    { "I-IV-V", PH_STYLE_REGGAE, 0, 3, { D_(0, CC_NONE), D_(3, CC_NONE), D_(4, CC_NONE) } },
    { "IV-V-vi", PH_STYLE_AFROBEATS, 0, 3, { D_(3, CC_MAJ7), D_(4, CC_NONE), D_(5, CC_7) } },
    { "ii-iii-IV", PH_STYLE_AFROBEATS, 0, 3, { D_(1, CC_7), D_(2, CC_7), D_(3, CC_MAJ7) } },
    { "vi-IV-I-V", PH_STYLE_AFROBEATS, 0, 4, { D_(5, CC_7), D_(3, CC_ADD9), D_(0, CC_ADD9), D_(4, CC_NONE) } },
    { "vi-V", PH_STYLE_SHATTA, 0, 2, { D_(5, CC_NONE), D_(4, CC_NONE) } },
    { "vi-IV-V", PH_STYLE_SHATTA, 0, 3, { D_(5, CC_NONE), D_(3, CC_NONE), D_(4, CC_NONE) } },
    { "vi-IV-I-V", PH_STYLE_REGGAETON, 0, 4, { D_(5, CC_NONE), D_(3, CC_NONE), D_(0, CC_NONE), D_(4, CC_NONE) } },
    { "vi-V-IV-V", PH_STYLE_REGGAETON, 0, 4, { D_(5, CC_NONE), D_(4, CC_NONE), D_(3, CC_NONE), D_(4, CC_NONE) } },
    { "vi-IV-V-iii", PH_STYLE_DRUM_BASS, 0, 4, { D_(5, CC_9), D_(3, CC_MAJ7), D_(4, CC_9), D_(2, CC_7) } },
    { "ii-V-I", PH_STYLE_DRUM_BASS, 0, 3, { D_(1, CC_9), D_(4, CC_9), D_(0, CC_MAJ7) } },
    { "I-bVII-IV", PH_STYLE_ROCK, 0, 4, { D_(0, CC_NONE), R_(10, PH_MAJ), D_(3, CC_NONE), D_(0, CC_NONE) } },
    /* Sketchpad's sets (core/chordsets.mjs): the slots its progression plays, in order */
    { "Neo-soul keys", PH_STYLE_SKETCHPAD, 2, 4, { R_(0, PH_M9), R_(8, PH_MAJ7), R_(3, PH_MAJ9), R_(10, PH_DOM7) } },
    { "Lo-fi loop", PH_STYLE_SKETCHPAD, 2, 4, { R_(0, PH_M7), R_(3, PH_MAJ7), R_(5, PH_M7), R_(10, PH_MAJ7) } },
    { "House stabs", PH_STYLE_SKETCHPAD, 2, 4, { R_(0, PH_M7), R_(5, PH_M7), R_(3, PH_MAJ7), R_(10, PH_DOM7) } },
    { "Soul changes", PH_STYLE_SKETCHPAD, 1, 4, { R_(0, PH_MAJ7), R_(9, PH_M7), R_(2, PH_M7), R_(7, PH_DOM7) } },
    { "ii - V - I", PH_STYLE_SKETCHPAD, 1, 4, { R_(2, PH_M7), R_(7, PH_DOM7), R_(0, PH_MAJ7), R_(0, PH_MAJ7) } },
    { "West coast", PH_STYLE_SKETCHPAD, 2, 4, { R_(0, PH_M9), R_(10, PH_MAJ7), R_(5, PH_M9), R_(0, PH_M7) } },
    { "Dark loop", PH_STYLE_SKETCHPAD, 2, 4, { R_(0, PH_MIN), R_(1, PH_MAJ7), R_(0, PH_MIN), R_(8, PH_MAJ7) } },
    { "Gospel turns", PH_STYLE_SKETCHPAD, 1, 4, { R_(0, PH_MAJ7), R_(4, PH_M7), R_(2, PH_M7), R_(7, PH_DOM7) } },
    { "Bossa", PH_STYLE_SKETCHPAD, 1, 4, { R_(2, PH_M7), R_(7, PH_DOM9), R_(0, PH_MAJ9), R_(0, PH_MAJ9) } },
    { "Boom bap", PH_STYLE_SKETCHPAD, 2, 4, { R_(0, PH_M7), R_(8, PH_MAJ9), R_(10, PH_DOM7), R_(0, PH_M7) } },
    { "Ambient major", PH_STYLE_SKETCHPAD, 1, 4, { R_(0, PH_MAJ9), R_(5, PH_MAJ7), R_(9, PH_M9), R_(7, PH_SUS4) } },
    { "Storybook", PH_STYLE_SKETCHPAD, 1, 4, { R_(0, PH_MAJ13), R_(5, PH_MAJ7S11), R_(9, PH_M11), R_(7, PH_SUS49) } },
    { "Wandering minor", PH_STYLE_SKETCHPAD, 2, 4, { R_(0, PH_M11), R_(8, PH_MAJ13), R_(5, PH_M13), R_(3, PH_MAJ7S11) } },
    { "Cinematic minor", PH_STYLE_SKETCHPAD, 2, 4, { R_(0, PH_MIN), R_(8, PH_MAJ7), R_(10, PH_MAJ), R_(3, PH_MAJ7) } },
    /* #263: append only. The first 52 selections keep their saved IDs. */
    { "Stoop", PH_STYLE_BOOM_BAP, 0, 4, { D_(0, CC_9), D_(3, CC_7), D_(0, CC_9), D_(4, CC_7) } },
    { "Crate", PH_STYLE_BOOM_BAP, 0, 4, { D_(5, CC_9), D_(1, CC_7), D_(2, CC_7), D_(5, CC_7) } },
    { "Corner", PH_STYLE_BOOM_BAP, 0, 4, { D_(0, CC_7), D_(2, CC_7), D_(3, CC_9), D_(3, CC_7) } },
    { "Backbeat", PH_STYLE_BOOM_BAP, 0, 4, { D_(1, CC_9), D_(2, CC_7), D_(5, CC_7), D_(4, CC_7) } },
    { "Dust", PH_STYLE_BOOM_BAP, 0, 4, { D_(0, CC_7), D_(5, CC_7), D_(3, CC_7), D_(4, CC_7) } },
    { "After hours", PH_STYLE_BOOM_BAP, 0, 4, { D_(3, CC_9), D_(2, CC_7), D_(5, CC_9), D_(1, CC_7) } },
    { "Low light", PH_STYLE_TRAP, 0, 2, { D_(0, CC_NONE), D_(5, CC_NONE) } },
    { "Tunnel", PH_STYLE_TRAP, 0, 4, { D_(0, CC_NONE), D_(0, CC_NONE), D_(3, CC_NONE), D_(2, CC_NONE) } },
    { "Half time", PH_STYLE_TRAP, 0, 4, { D_(0, CC_NONE), D_(4, CC_NONE), D_(5, CC_NONE), D_(2, CC_NONE) } },
    { "Static", PH_STYLE_TRAP, 0, 4, { D_(0, CC_NONE), D_(2, CC_NONE), D_(5, CC_NONE), D_(4, CC_NONE) } },
    { "Noir", PH_STYLE_TRAP, 0, 4, { D_(0, CC_ADD9), D_(3, CC_NONE), D_(5, CC_NONE), D_(3, CC_NONE) } },
    { "Pulse", PH_STYLE_TRAP, 0, 4, { D_(0, CC_NONE), D_(0, CC_SUS4), D_(0, CC_NONE), D_(4, CC_NONE) } },
    { "Sunday", PH_STYLE_SOUL, 0, 8, { D_(3, CC_7), D_(4, CC_7), D_(2, CC_7), D_(5, CC_7), D_(1, CC_7), D_(4, CC_7), D_(0, CC_9), D_(0, CC_7) } },
    { "Porch", PH_STYLE_SOUL, 0, 4, { D_(0, CC_7), D_(2, CC_7), D_(3, CC_7), D_(4, CC_7) } },
    { "Honey", PH_STYLE_SOUL, 0, 4, { D_(0, CC_9), D_(5, CC_7), D_(1, CC_9), D_(4, CC_7) } },
    { "Letter", PH_STYLE_SOUL, 0, 4, { D_(2, CC_7), D_(3, CC_7), D_(1, CC_7), D_(4, CC_7) } },
    { "Home", PH_STYLE_SOUL, 0, 3, { D_(3, CC_9), D_(4, CC_7), D_(0, CC_7) } },
    { "Answer", PH_STYLE_SOUL, 0, 4, { D_(1, CC_7), D_(3, CC_7), D_(0, CC_9), D_(5, CC_7) } },
    { "Roller", PH_STYLE_DISCO, 0, 4, { D_(1, CC_7), D_(2, CC_7), D_(3, CC_7), D_(4, CC_7) } },
    { "Glitter", PH_STYLE_DISCO, 0, 4, { D_(5, CC_7), D_(4, CC_NONE), D_(3, CC_7), D_(4, CC_NONE) } },
    { "Mirror", PH_STYLE_DISCO, 0, 4, { D_(0, CC_7), D_(3, CC_9), D_(2, CC_7), D_(1, CC_7) } },
    { "Velvet", PH_STYLE_DISCO, 0, 4, { D_(3, CC_7), D_(4, CC_7), D_(5, CC_7), D_(5, CC_9) } },
    { "Boogie", PH_STYLE_DISCO, 0, 4, { D_(0, CC_9), D_(0, CC_7), D_(3, CC_9), D_(4, CC_7) } },
    { "Uptown", PH_STYLE_DISCO, 0, 4, { D_(5, CC_9), D_(3, CC_7), D_(4, CC_7), D_(2, CC_7) } },
    { "Warehouse", PH_STYLE_HOUSE, 0, 4, { D_(0, CC_7), D_(3, CC_7), D_(5, CC_7), D_(4, CC_7) } },
    { "Pool", PH_STYLE_HOUSE, 0, 4, { D_(3, CC_ADD9), D_(0, CC_NONE), D_(4, CC_NONE), D_(5, CC_7) } },
    { "Lift", PH_STYLE_HOUSE, 0, 4, { D_(3, CC_NONE), D_(4, CC_NONE), D_(0, CC_ADD9), D_(5, CC_7) } },
    { "Deep", PH_STYLE_HOUSE, 0, 4, { D_(1, CC_9), D_(3, CC_7), D_(5, CC_7), D_(4, CC_7) } },
    { "Strobe", PH_STYLE_HOUSE, 0, 4, { D_(0, CC_7), D_(2, CC_7), D_(4, CC_7), D_(3, CC_7) } },
    { "Dawn", PH_STYLE_HOUSE, 0, 4, { D_(0, CC_SUS2), D_(3, CC_ADD9), D_(5, CC_NONE), D_(4, CC_SUS4) } },
    { "Patio", PH_STYLE_LATIN, 0, 4, { D_(0, CC_NONE), D_(3, CC_NONE), D_(4, CC_NONE), D_(3, CC_NONE) } },
    { "Bolero", PH_STYLE_LATIN, 0, 4, { D_(0, CC_NONE), D_(5, CC_NONE), D_(1, CC_NONE), D_(4, CC_NONE) } },
    { "Calle", PH_STYLE_LATIN, 0, 4, { D_(0, CC_NONE), D_(4, CC_NONE), D_(3, CC_NONE), D_(4, CC_NONE) } },
    { "Rumba", PH_STYLE_LATIN, 0, 4, { D_(0, CC_NONE), D_(3, CC_NONE), D_(0, CC_NONE), D_(4, CC_NONE) } },
    { "Bossa walk", PH_STYLE_LATIN, 0, 8, { D_(0, CC_7), D_(3, CC_7), D_(2, CC_7), D_(5, CC_7), D_(1, CC_9), D_(4, CC_7), D_(0, CC_7), D_(4, CC_7) } },
    { "Olas", PH_STYLE_LATIN, 0, 4, { D_(5, CC_NONE), D_(1, CC_NONE), D_(4, CC_NONE), D_(0, CC_NONE) } },
    { "Echo", PH_STYLE_DUB, 0, 4, { D_(0, CC_NONE), D_(3, CC_NONE), D_(5, CC_NONE), D_(3, CC_NONE) } },
    { "Island", PH_STYLE_DUB, 0, 4, { D_(0, CC_NONE), D_(4, CC_NONE), D_(0, CC_NONE), D_(3, CC_NONE) } },
    { "Offbeat", PH_STYLE_DUB, 0, 2, { D_(0, CC_7), D_(4, CC_7) } },
    { "Reef", PH_STYLE_DUB, 0, 4, { D_(3, CC_NONE), D_(2, CC_NONE), D_(1, CC_NONE), D_(2, CC_NONE) } },
    { "Smoke", PH_STYLE_DUB, 0, 4, { D_(0, CC_7), D_(3, CC_7), D_(0, CC_7), D_(2, CC_7) } },
    { "Tide", PH_STYLE_DUB, 0, 4, { D_(5, CC_7), D_(3, CC_NONE), D_(0, CC_NONE), D_(4, CC_7) } },
    { "North", PH_STYLE_INDIE, 0, 4, { D_(0, CC_NONE), D_(2, CC_NONE), D_(3, CC_NONE), D_(3, CC_NONE) } },
    { "Coast", PH_STYLE_INDIE, 0, 4, { D_(3, CC_NONE), D_(0, CC_NONE), D_(4, CC_NONE), D_(4, CC_NONE) } },
    { "Basement", PH_STYLE_INDIE, 0, 4, { D_(0, CC_NONE), D_(3, CC_NONE), D_(1, CC_NONE), D_(3, CC_NONE) } },
    { "Open sky", PH_STYLE_INDIE, 0, 4, { D_(0, CC_ADD9), D_(2, CC_NONE), D_(5, CC_NONE), D_(3, CC_NONE) } },
    { "Window", PH_STYLE_INDIE, 0, 4, { D_(3, CC_NONE), D_(0, CC_NONE), D_(2, CC_NONE), D_(5, CC_NONE) } },
    { "Long way", PH_STYLE_INDIE, 0, 8, { D_(0, CC_NONE), D_(4, CC_NONE), D_(3, CC_NONE), D_(0, CC_NONE), D_(5, CC_NONE), D_(4, CC_NONE), D_(3, CC_NONE), D_(3, CC_NONE) } },
    { "Slow dance", PH_STYLE_BALLAD, 0, 4, { D_(0, CC_NONE), D_(2, CC_NONE), D_(5, CC_NONE), D_(3, CC_NONE) } },
    { "Memory", PH_STYLE_BALLAD, 0, 8, { D_(0, CC_NONE), D_(4, CC_NONE), D_(5, CC_NONE), D_(2, CC_NONE), D_(3, CC_NONE), D_(0, CC_NONE), D_(3, CC_NONE), D_(4, CC_NONE) } },
    { "Old radio", PH_STYLE_BALLAD, 0, 4, { D_(0, CC_NONE), D_(5, CC_NONE), D_(1, CC_7), D_(4, CC_7) } },
    { "Waltz", PH_STYLE_BALLAD, 0, 8, { D_(0, CC_NONE), D_(4, CC_NONE), D_(0, CC_NONE), D_(0, CC_NONE), D_(3, CC_NONE), D_(4, CC_NONE), D_(0, CC_NONE), D_(4, CC_NONE) } },
    { "Two hearts", PH_STYLE_BALLAD, 0, 4, { D_(5, CC_NONE), D_(2, CC_NONE), D_(3, CC_NONE), D_(0, CC_NONE) } },
    { "Reunion", PH_STYLE_BALLAD, 0, 4, { D_(0, CC_NONE), D_(3, CC_NONE), D_(4, CC_SUS4), D_(4, CC_NONE) } },
    { "Cadence", PH_STYLE_JAZZ_TURNS, 0, 4, { D_(1, CC_7), D_(4, CC_9), D_(0, CC_7), D_(5, CC_7) } },
    { "Late set", PH_STYLE_JAZZ_TURNS, 0, 4, { D_(2, CC_7), D_(5, CC_7), D_(1, CC_9), D_(4, CC_7) } },
    { "Circle", PH_STYLE_JAZZ_TURNS, 0, 8, { D_(3, CC_7), D_(6, CC_7), D_(2, CC_7), D_(5, CC_7), D_(1, CC_7), D_(4, CC_7), D_(0, CC_7), D_(0, CC_9) } },
    { "Rain", PH_STYLE_JAZZ_TURNS, 0, 4, { D_(0, CC_7), D_(1, CC_7), D_(2, CC_7), D_(1, CC_7) } },
    { "Tag", PH_STYLE_JAZZ_TURNS, 0, 4, { D_(1, CC_9), D_(4, CC_7), D_(2, CC_7), D_(5, CC_9) } },
    { "Blue room", PH_STYLE_JAZZ_TURNS, 0, 4, { D_(0, CC_9), D_(3, CC_9), D_(1, CC_7), D_(4, CC_7) } },
    { "Choir", PH_STYLE_GOSPEL, 0, 8, { D_(0, CC_NONE), D_(3, CC_NONE), D_(0, CC_NONE), D_(4, CC_NONE), D_(5, CC_NONE), D_(3, CC_NONE), D_(4, CC_NONE), D_(0, CC_NONE) } },
    { "Amen", PH_STYLE_GOSPEL, 0, 2, { D_(3, CC_7), D_(0, CC_ADD9) } },
    { "Grace", PH_STYLE_GOSPEL, 0, 4, { D_(0, CC_NONE), D_(2, CC_7), D_(3, CC_NONE), D_(4, CC_SUS4) } },
    { "Rise", PH_STYLE_GOSPEL, 0, 8, { D_(0, CC_NONE), D_(1, CC_7), D_(2, CC_7), D_(3, CC_NONE), D_(4, CC_NONE), D_(5, CC_NONE), D_(3, CC_NONE), D_(4, CC_NONE) } },
    { "Reply", PH_STYLE_GOSPEL, 0, 4, { D_(3, CC_NONE), D_(4, CC_NONE), D_(0, CC_NONE), D_(3, CC_NONE) } },
    { "Hymn", PH_STYLE_GOSPEL, 0, 8, { D_(0, CC_NONE), D_(4, CC_NONE), D_(0, CC_NONE), D_(3, CC_NONE), D_(0, CC_NONE), D_(4, CC_NONE), D_(3, CC_NONE), D_(0, CC_NONE) } },
    { "Glass", PH_STYLE_AMBIENT, 0, 2, { D_(0, CC_SUS2), D_(3, CC_SUS2) } },
    { "Still", PH_STYLE_AMBIENT, 0, 4, { D_(0, CC_ADD9), D_(5, CC_7), D_(3, CC_ADD9), D_(0, CC_ADD9) } },
    { "Fog", PH_STYLE_AMBIENT, 0, 4, { D_(3, CC_7), D_(0, CC_SUS2), D_(2, CC_7), D_(5, CC_7) } },
    { "Drift", PH_STYLE_AMBIENT, 0, 4, { D_(0, CC_NONE), D_(4, CC_SUS4), D_(2, CC_NONE), D_(3, CC_ADD9) } },
    { "Orbit", PH_STYLE_AMBIENT, 0, 4, { D_(5, CC_7), D_(2, CC_7), D_(0, CC_ADD9), D_(3, CC_7) } },
    { "Air", PH_STYLE_AMBIENT, 0, 4, { D_(0, CC_ADD9), D_(3, CC_7), D_(0, CC_SUS2), D_(3, CC_9) } },
    /* Append to preserve the progression numbers in saved songs. */
    { "Lift", PH_STYLE_FUNK, 0, 4, { D_(1, CC_7), D_(2, CC_7), D_(3, CC_7), D_(4, CC_NONE) } },
    { "Turn", PH_STYLE_FUNK, 0, 7, { D_(2, CC_NONE), D_(2, CC_7), D_(0, CC_7), D_(0, CC_9), D_(3, CC_7), D_(3, CC_9), D_(5, CC_7) } },
};
_Static_assert(R_(11,PH_M13) <= 255, "step code overflow");
#define PH_NPROGS ((int)(sizeof PH_PROGS / sizeof PH_PROGS[0]))
enum { PG_NONE = 0, PG_MINE, PG_FBASS, PG_FMEL, PG_FIRST };
static int play_prog[KIT_NTRACKS];
static uint8_t ph_chosen[KIT_NTRACKS]; /* before browsing, Shapes demonstrates Pop and Pads offers degrees */

typedef struct { int8_t deg; uint8_t col; int8_t root; uint16_t iv; } ph_chord_t;   /* deg >= 0, or root + iv */
#define PH_MINE 8
static ph_chord_t ph_mine[KIT_NTRACKS][PH_MINE];   /* Mine: the last chords played on the pads */
static uint8_t ph_nmine[KIT_NTRACKS];
static ph_chord_t ph_last_pad[KIT_NTRACKS];

/* a chord's pitch classes, root first; and its degree in the key (-1: none) */
static int ph_chord_pcs(const ph_chord_t *c, int *pcs, int *deg)
{
    int n = 0, i;
    if (c->deg >= 0) { *deg = c->deg; return ph_deg_notes(c->deg, c->col, pcs); }
    for (i = 0; i < 12; i++) if (c->iv >> i & 1u) pcs[n++] = c->root + i;
    {
        const kit_scale_t *sc = &KIT_SCALES[pads[track].minor ? 1 : 0];
        uint16_t m = ph_mask(pcs, n), tri;
        int d;
        *deg = -1;
        for (i = 0; i < n; i++) if (!kit_scale_has(sc, pads[track].tonic, pcs[i])) return n;
        for (d = 0; d < 7; d++) {
            int t[8], k = ph_deg_notes(d, CC_NONE, t);
            tri = ph_mask(t, k);
            if (pmod(t[0], 12) == pmod(c->root, 12) && (m & tri) == tri) *deg = d;
        }
    }
    return n;
}

/* the recorded notes of the first track with role r sounding now (Follow bass, Follow melody) */
static int ph_track_notes(int r, uint8_t *out, int max)
{
    int t, n = 0;
    uint8_t keep = harm_mask;
    for (t = 0; t < KIT_NTRACKS && !n; t++)
        if (set.role[t] == r) { harm_mask = (uint8_t)(1u << t); n = song_notes_at(&song, kit_seq_playing() ? kit_seq_tick() : 0, out, max); }
    harm_mask = keep;
    return n;
}

static void ph_fixed(int pi, int i, ph_chord_t *c)
{
    const ph_prog_t *p = &PH_PROGS[pi];
    int code = p->s[pmod(i,p->n ? p->n : 1)];
    if (code < 7*CC_N) {
        *c = (ph_chord_t){code/CC_N,code%CC_N,0,0};
    } else {
        int home = pads[track].tonic;
        if (p->mode == 2 && !pads[track].minor) home += 9;
        if (p->mode == 1 && pads[track].minor) home += 3;
        code -= 7*CC_N;
        *c = (ph_chord_t){-1,0,(home+code)%12,PH_ROOTS[code/12].iv};
    }
}

/* the progression's chord i (any integer) */
static void ph_progression(int pi, int i, int rich, ph_chord_t *c)
{
    uint8_t nt[16];
    int n, d, k;
    c->deg = 0; c->col = CC_NONE; c->root = 0; c->iv = 0;
    switch (pi) {
    case PG_NONE: *c = ph_last_pad[track]; return;
    case PG_MINE: if (ph_nmine[track]) *c = ph_mine[track][pmod(i, ph_nmine[track])]; return;
    case PG_FBASS:                              /* the chord of the key on the bass's lowest note */
        n = ph_track_notes(ROLE_BASS, nt, 16);
        if (n) {
            int lo = nt[0];
            for (k = 1; k < n; k++) if (nt[k] < lo) lo = nt[k];
            for (d = 0; d < 7; d++) if (pmod(ph_scale(d, 0), 12) == lo % 12) { c->deg = (int8_t)d; if (rich) c->col = CC_7; return; }
        }
        return;
    case PG_FMEL: {                             /* the key's first chord, of I IV V vi ii iii vii, with the melody's note */
        static const int8_t order[2][7] = {{0,3,4,5,1,2,6}, {5,1,2,3,4,0,6}};
        const int8_t *priority = order[rich];
        n = ph_track_notes(ROLE_MELODY, nt, 16);
        if (n)
            for (k = 0; k < 7; k++) {
                int pcs[8], m = ph_deg_notes(priority[k], rich ? CC_7 : CC_NONE, pcs);
                if (ph_mask(pcs, m) >> (nt[n - 1] % 12) & 1u) { c->deg = priority[k]; if (rich) c->col = CC_7; return; }
            }
        return;
    }
    }
    ph_fixed(pi,i,c);
}

static void ph_prog_chord(int i, ph_chord_t *c)
{
    ph_progression(play_prog[track], i, play_helps[track] == PH_PADS && ph_rich[track], c);
}

static int ph_prog_len(void)
{
    if (play_prog[track] == PG_MINE) return ph_nmine[track] ? ph_nmine[track] : 1;
    return play_prog[track] < PG_FIRST ? 1 : PH_PROGS[play_prog[track]].n;
}

/* Shapes: the progression's chord i voiced on the keys, with K3 COLOUR over its own; its degree in *deg */
static int ph_shape(int i, uint8_t *out, int *deg)
{
    ph_chord_t c;
    int pcs[8], n;
    ph_prog_chord(i, &c);
    if (c.deg >= 0 && play_colour[track] != CC_NONE) c.col = (uint8_t)play_colour[track];
    n = ph_chord_pcs(&c, pcs, deg);
    return ph_voice(pcs, n, pads[track].voicing, out);
}

/* a progression's numerals, in the song's key: "ii9 V13 Imaj7" (R-257) */
static void ph_numerals(int pi, char *out, int len)
{
    static const char *const RB[12] = { "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII" };
    const ph_prog_t *p = &PH_PROGS[pi];
    kit_chord_t tri[7];
    char *d = out, *end = out + len - 12;
    int i;
    out[0] = 0;
    if (pi < PG_FIRST) {
        cat(out, pi == PG_NONE ? "all 7 chords, no order" : pi == PG_MINE ? "the pads you just played" : pi == PG_FBASS ? "the chord on the bass note" : "the chord with the melody note");   /* the lab's words (D-084) */
        return;
    }
    kit_triads(pads[track].tonic, pads[track].minor ? 1 : 0, tri);
    for (i = 0; i < p->n && d < end; i++) {
        int code = p->s[i];
        if (i) d = cat(d, "  ");
        if (code < 7*CC_N) {
            int col = code%CC_N;
            d = cat(d, tri[code/CC_N].roman);
            if (col != CC_NONE && col != CC_DIM) d = cat(d, CC_NAMES[col]);
        } else {
            int home = pads[track].tonic + (p->mode == 2 && !pads[track].minor ? 9 : p->mode == 1 && pads[track].minor ? 3 : 0);
            d = cat(d, RB[pmod(home + code - 7*CC_N - pads[track].tonic, 12)]);
            d = cat(d, PH_ROOTS[(code-7*CC_N)/12].sym);
        }
    }
}

/* Key: the key's chords, with COLOUR, that hold every note held, those with the lowest note as root first, then as
 * 3rd, then as 5th (R-248) */
static int ph_cands(const uint8_t *held, int nh, int *out)
{
    int pos, d, n = 0, pcs[8], k;
    uint16_t hm = 0;
    for (k = 0; k < nh; k++) hm |= (uint16_t)(1u << (held[k] % 12));
    for (pos = 0; pos < 3; pos++)
        for (d = 0; d < 7; d++)
            if (pmod(ph_scale(d, pos * 2), 12) == held[0] % 12) {
                int m = ph_deg_notes(d, play_colour[track], pcs);
                if (!(hm & ~ph_mask(pcs, m))) out[n++] = d;
            }
    return n;
}

/* the key a sounding note is on, nearest to `near`, through TRANSPOSE (-1: none) */
static int ph_key_near(int pc, int near)
{
    int k, best = -1, bd = 999, sh = play_shift();
    for (k = 0; k < KIT_NKEYS; k++) {
        int s = key_note(k) + sh, dd = s > near ? s - near : near - s;
        if (pmod(s, 12) == pmod(pc, 12) && dd < bd) { bd = dd; best = k; }
    }
    return best;
}

static void ph_light(uint8_t *lv, int k, int level)   /* off < dim < half < on */
{
    static const uint8_t RANK[] = { 0, 1, 3, 0, 2 };
    if (k >= 0 && k < KIT_NKEYS && RANK[level] > RANK[lv[k]]) lv[k] = (uint8_t)level;
}

/* ---- Pads (ST-80, R-254..R-258): C = I on the white keys in every key, ten colours on the black keys ---- */
/* the white keys F3..E5 play the key's chords by their letter (C = I, D = ii ... B = vii), in their own octave; the
 * black keys F#3..D#5 held add a colour; F5 NEXT, F#5 LOCK, G5 AGAIN (the Chord Lab's layout) */
#define PK_NEXT 24
#define PK_LOCK 25
#define PK_AGAIN 26
static const int8_t PH_BLACK[KIT_NKEYS] = { -1, CC_SUS2, -1, CC_SUS4, -1, CC_6, -1, -1, CC_7, -1, CC_MAJ7, -1, -1, CC_9, -1,
                                            CC_ADD9, -1, CC_11, -1, -1, CC_13, -1, CC_DIM, -1, -1, -1, -1 };
static const char *const PH_BLACK_LAB[CC_N] = { "", "s2", "s4", "6", "7", "M7", "9", "a9", "11", "13", "o" };
static uint8_t ph_lock[KIT_NTRACKS];                /* LOCK: a colour on every pad (CC_NONE: none) */
static int ph_pad_oct[KIT_NTRACKS];             /* the octave of the last pad: -12, 0, 12 */

static ph_chord_t ph_now[KIT_NTRACKS];          /* the chord played last */
static int play_feel[KIT_NTRACKS];              /* K4 FEEL on Pads: FEEL_* (ST-81, R-260) */
static struct { uint8_t note, vel; uint32_t due; } ph_q[KIT_CHORD_MAX];   /* the chord's notes still to start */
static int ph_nq;
static uint32_t ph_rng = 1u;
static uint8_t ph_now_on[KIT_NTRACKS];

static int ph_pad_deg(int key)                  /* a white key's degree by its letter (-1: none) */
{
    static const int8_t L[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
    return key < 0 || key >= PK_NEXT ? -1 : L[(KIT_KEY0_NOTE + key) % 12];
}

static int ph_held_colour(void)                 /* the black key held pressed last, else LOCK */
{
    int k, best = -1;
    uint32_t at = 0;
    for (k = 0; k < PK_NEXT; k++)
        if (PH_BLACK[k] >= 0 && kit_key_held(k) && black_at[k] >= at) { at = black_at[k]; best = PH_BLACK[k]; }
    return best >= 0 ? best : ph_lock[track];
}

/* play a chord from a key: voiced on the keys, then in the pad's octave; the way FEEL says */
static void ph_play(int key, const ph_chord_t *c, int vel)
{
    int pcs[8], n, deg, i, offset = ph_pad_oct[track];
    uint8_t v[KIT_CHORD_MAX];
    kit_vchord_t *now = &pads[track].now;
    chord_release();
    n = ph_chord_pcs(c, pcs, &deg);
    if (deg >= 0) {
        /* Put the tonic at the centre C pad's register and walk up the scale from it. */
        int tonic = pads[track].tonic;
        int root = 57 + pmod(tonic - 57, 12) + (ph_scale(deg, 0) - tonic) + oct12() + offset;
        n = ph_voice_from(pcs, n, pads[track].voicing, root, 0, v);
        offset = 0;
    } else {
        n = ph_voice(pcs, n, pads[track].voicing, v);
    }
    if (pads[track].voicing == PH_SMOOTH) {
        /* Keep common tones on the very same keys, even after AGAIN or
         * a jump across the progression. Preserve the written root below. */
        int base = 57 + pmod(pads[track].tonic - 57, 12) + oct12() + ph_pad_oct[track];
        for (i = 0; i < n; i++) {
            int x = base + pmod(v[i] - base, 12), j = i;
            while (j && v[j-1] > x) { v[j] = v[j-1]; j--; }
            v[j] = (uint8_t)x;
        }
        offset = 0;
    }
    now->n = 0;
    for (i = 0; i < n; i++) {
        int x = v[i] + offset;
        if (x >= 0 && x < 128) now->notes[now->n++] = (uint8_t)x;
    }
    now->root = (uint8_t)pmod(pcs[0], 12);
    now->bass = 0xFF;
    now->sym = 0;
    pads[track].now_degree = deg;
    pads[track].now_step = -1;
    ph_now[track] = *c;
    ph_now_on[track] = 1;
    if (c->deg >= 0) ph_last_pad[track] = *c;
    chord_key = key;                            /* FEEL: each note at its time and velocity (R-260) */
    chord_vel = vel;
    strum_i = now->n;
    ph_nq = 0;
    for (i = 0; i < now->n; i++) {
        int dl, vp, vv;
        feel_note(play_feel[track], i, now->n, (int)kit_beat_ms(song.bpm) / 4, &ph_rng, &dl, &vp);
        vv = vel * vp / 100;
        vv = vv < 1 ? 1 : vv > 127 ? 127 : vv;
        if (dl <= 0) note_on(now->notes[i], vv);
        else { ph_q[ph_nq].note = now->notes[i]; ph_q[ph_nq].vel = (uint8_t)vv; ph_q[ph_nq].due = kit_ms() + (uint32_t)dl; ph_nq++; }
    }
    dirty = 1;
}

static void ph_feel_poll(uint32_t now)
{
    int i, j;
    if (chord_key < 0 || !is_play_pads()) { ph_nq = 0; return; }   /* let go, or left: the rest never starts */
    for (i = 0; i < ph_nq; )
        if ((int32_t)(now - ph_q[i].due) >= 0) {
            note_on(ph_q[i].note, ph_q[i].vel);
            for (j = i + 1; j < ph_nq; j++) ph_q[j - 1] = ph_q[j];
            ph_nq--;
        } else {
            i++;
        }
}

/* A fixed progression has two views. The strip retains every occurrence.
 * The white keys keep the first occurrence of each distinct chord per octave.
 * Cache only the current (progression, tonic, mode), never the sequence cursor. */
enum { PH_FILL = -1, PH_BORROW = -2, PH_MAIN = -3 };
static struct {
    uint8_t prog, tonic, minor, count;
    ph_chord_t chord[14];
    int8_t role[14], slot[8];
} ph_map KIT_BIG;
static int8_t ph_source[KIT_NTRACKS]; /* physical key + 1, zero before playing */

static int ph_root(const ph_chord_t *c)
{
    return c->deg < 0 ? c->root : ph_scale(c->deg,0) % 12;
}

static uint16_t ph_intervals(const ph_chord_t *c)
{
    if (c->deg < 0) return c->iv;
    int notes[8], n = ph_deg_notes(c->deg,c->col,notes);
    for (int i = n-1; i >= 0; --i) notes[i] -= notes[0];
    return ph_mask(notes,n);
}

static int ph_add(int pos, ph_chord_t c, int role)
{
    for (int i = 0; i < pos; i++) {
        const ph_chord_t *a = &ph_map.chord[i];
        if (ph_root(&c) == ph_root(a) && ph_intervals(&c) == ph_intervals(a)) return i;
    }
    ph_map.chord[pos] = c;
    ph_map.role[pos] = role;
    return pos;
}

static void ph_layout(void)
{
    static const uint8_t order[] = {3,4,5,1,0,2,6};
    int pi = play_prog[track], tonic = pads[track].tonic, minor = pads[track].minor;
    if (ph_map.prog == pi && ph_map.tonic == tonic && ph_map.minor == minor) return;
    ph_map.prog = pi;
    ph_map.tonic = tonic;
    ph_map.minor = minor;
    int n = 0, roots = 0, rich = 0, len = ph_prog_len();
    for (int i = 0; i < len; ++i) {
        ph_chord_t c = {0};
        ph_prog_chord(i, &c);
        roots |= 1 << ph_root(&c);
        rich += c.deg < 0 ? c.iv != PH_ROOTS[PH_MAJ].iv && c.iv != PH_ROOTS[PH_MIN].iv &&
                            c.iv != PH_ROOTS[PH_SUS4].iv : c.col != CC_NONE;
        ph_map.slot[i] = ph_add(n,c,PH_MAIN);
        if (ph_map.slot[i] == n) ++n;
    }
    ph_map.count = n;
    if (n <= 7) for (int i = 0; i < n; ++i) {
        ph_map.chord[i+7] = ph_map.chord[i];
        ph_map.role[i+7] = PH_MAIN;
    }
    /* Fill missing scale degrees below. Above, offer V7 into the first
     * chord, borrowed colours, then approaches to the remaining chords. */
    /* Reserve unused diatonic chords for the lower bank too. In minor,
     * for example, VII7 may double as the dominant of III. */
    unsigned reserved = 0;
    for (int i = 0, j = n; i < 7; ++i) {
        int d = order[i];
        if (roots & (1 << (ph_scale(d,0) % 12))) continue;
        ph_chord_t fill = {d,rich*2 >= len ? CC_7 : CC_NONE,0,0};
        if (j < 7) ph_add(j++,fill,PH_FILL);
        else if (ph_intervals(&fill)==PH_ROOTS[PH_DOM7].iv) reserved |= 1u << ph_root(&fill);
    }
    int pos = n > 7 ? n : 7+n;
    for (int i = 0; i < 2*n+3 && pos < 14; ++i) {
        int target = i ? i-2 : 0, root;
        uint16_t iv = PH_ROOTS[PH_DOM7].iv;
        if (i == 1 || i == 2) {
            target = PH_BORROW;
            root = tonic + (minor ? (i == 1 ? 7 : 1) : (i == 1 ? 10 : 5));
            iv = PH_ROOTS[minor ? (i == 1 ? PH_DOM7 : PH_MAJ7) : (i == 1 ? PH_MAJ : PH_MIN)].iv;
        } else if (target < n) {
            root = ph_root(&ph_map.chord[target]) + 7;
        } else if (target == n) {
            target = 0;
            root = ph_root(&ph_map.chord[0]) + 1;
        } else {
            target -= n+1;
            root = ph_root(&ph_map.chord[target]) + 11;
            iv = 0x249; /* diminished seventh below the target */
        }
        if (iv == PH_ROOTS[PH_DOM7].iv && (reserved >> (root%12) & 1u)) continue;
        if (ph_add(pos,(ph_chord_t){-1,0,root%12,iv},target) == pos) ++pos;
    }
    /* A one-chord vamp can have more spare keys than approach chords. */
    for (int i = 0; i < 7 && pos < 14; ++i) {
        static const uint8_t to[] = {4,1,3,5,0,2,6};
        int root = (ph_scale(to[i],0)+7)%12;
        if (ph_add(pos,(ph_chord_t){-1,0,root,PH_ROOTS[PH_DOM7].iv},7+to[i]) == pos) ++pos;
    }
}

static int ph_position(int key)
{
    return (key >= 12 ? 7 : 0) + (ph_pad_deg(key) + 4) % 7;
}

static int ph_step_key(int step)
{
    static const uint8_t keys[] = {0,2,4,6,7,9,11};
    ph_layout();
    int pos = ph_map.slot[pmod(step,ph_prog_len())];
    return keys[pos%7] + (ph_map.count > 7 ? pos >= 7 : ph_pad_oct[track] >= 0)*12;
}

/* F3..E5. Negative results distinguish a free degree (-1) from a
 * suggestion (-2). The same slot drives sound, key lights and labels. */
static int ph_slot_plain;                       /* #364: the keys' labels leave out the colour held (the owner, 2026-12-25) */
static int ph_slot(int key, ph_chord_t *out, int *oct)
{
    int degree = ph_pad_deg(key), pi = play_prog[track], step = -1;
    int n = pi >= PG_FIRST ? PH_PROGS[pi].n : pi == PG_MINE ? ph_nmine[track] : 0;
    if (degree < 0) return -1;
    if (pi >= PG_FIRST) {
        int pos = ph_position(key);
        ph_layout();
        if (oct) *oct = key < 12 && ph_map.count <= 7 ? -12 : 0;
        if (out) *out = ph_map.chord[pos];
        step = -2;
        if (ph_map.role[pos] == PH_MAIN) {
            for (int i = 1; i <= n; ++i) {
                int j = pmod(play_step[track]+i,n);
                if (ph_map.slot[j] == (ph_map.count > 7 ? pos : pos%7)) { step = j; break; }
            }
        }
    } else if (n) {
        int pos = ph_position(key), span = n <= 2 ? 4 : n, bank = pos/span;
        if (span <= 4) bank--;
        if (oct) *oct = 12 * (bank > 1 ? 1 : bank);
        step = pos % span;
        if (step < n) {
            if (out) ph_prog_chord(step, out);
        } else {
            if (out) {
                static const uint8_t order[] = {1,4,0,3,5,2,6};
                int skip = step - n, used = 0;
                for (int j = 0; j < n; ++j) {
                    ph_chord_t c;
                    ph_prog_chord(j, &c);
                    used |= 1 << ph_root(&c);
                }
                for (int j = 0; j < 7; ++j) {
                    if (used & (1 << (ph_scale(order[j],0)%12))) continue;
                    if (!skip--) { *out = (ph_chord_t){order[j],CC_7,0,0}; break; }
                }
            }
            step = -2;
        }
    } else {
        int note = KIT_KEY0_NOTE + key;
        if (oct) *oct = note < 60 ? -12 : note >= 72 ? 12 : 0;
        if (out) *out = (ph_chord_t){degree,CC_NONE,0,0};
    }
    if (out && out->deg >= 0 && !ph_slot_plain) {
        int col = ph_held_colour();
        if (col != CC_NONE) out->col = (uint8_t)col;
    }
    return step;
}

static uint32_t ph_menu_until;
static void ph_pad_down(int key, int vel)
{
    int d = ph_pad_deg(key);
    ph_menu_until = 0;
    ph_chord_t c;
    if (d >= 0) {
        int step = ph_slot(key, &c, &ph_pad_oct[track]);
        ph_source[track] = key + 1;
        if (step >= 0) play_step[track] = step;
        if (play_prog[track] != PG_MINE) {
            if (ph_nmine[track] == PH_MINE) {
                for (int i = 1; i < PH_MINE; i++) ph_mine[track][i-1] = ph_mine[track][i];
                ph_nmine[track]--;
            }
            ph_mine[track][ph_nmine[track]++] = c;
        }
        ph_play(key, &c, vel);
    } else if (key == PK_NEXT) {                /* the progression's next chord, in the last pad's octave (R-258) */
        int col = ph_held_colour();
        play_step[track] = pmod(play_step[track] + 1, ph_prog_len());
        if (play_prog[track] >= PG_FIRST) ph_source[track] = 1 + ph_step_key(play_step[track]);
        ph_prog_chord(play_step[track], &c);
        if (c.deg >= 0 && col != CC_NONE) c.col = (uint8_t)col;
        ph_play(key, &c, vel);
    } else if (key == PK_AGAIN) {
        if (ph_now_on[track]) ph_play(key, &ph_now[track], vel);
    } else if (key == PK_LOCK) {                /* a colour held: lock it; again: unlock */
        int k, h = -1;
        uint32_t at = 0;
        for (k = 0; k < PK_NEXT; k++)
            if (PH_BLACK[k] >= 0 && kit_key_held(k) && black_at[k] >= at) { at = black_at[k]; h = PH_BLACK[k]; }
        ph_lock[track] = h >= 0 && h != ph_lock[track] ? h : CC_NONE;
    } else if (PH_BLACK[key] >= 0) {
        black_at[key] = ++presses;
    }
    dirty = 1;
}

static void ph_pad_up(int key)
{
    if (key == chord_key) chord_release();
    dirty = 1;
}

/* the lights on Pads: the pads and colours dim, the next chord's pads half, the chord now and what is held full, LOCK
 * full while locked */
static void ph_pads_lights(uint8_t *lv)
{
    ph_chord_t nx;
    int k;
    ph_prog_chord(play_step[track] + 1, &nx);
    for (k = 0; k < KIT_NKEYS; k++) {
        int d = ph_pad_deg(k);
        int slot = ph_slot(k, 0, 0);
        if ((d >= 0 && slot != -2) || PH_BLACK[k] >= 0 || k == PK_NEXT || k == PK_AGAIN) ph_light(lv, k, KIT_LIGHT_DIM);
        if (play_prog[track] >= PG_FIRST) {
            if (k == ph_step_key(play_step[track]+1)) ph_light(lv,k,KIT_LIGHT_HALF);
            if (k+1 == ph_source[track]) ph_light(lv,k,KIT_LIGHT_ON);
        } else if (slot >= 0 ? slot == pmod(play_step[track]+1, ph_prog_len()) :
            (d >= 0 && (play_prog[track] == PG_FBASS || play_prog[track] == PG_FMEL) && d == nx.deg))
            ph_light(lv, k, KIT_LIGHT_HALF);
        if (k == PK_NEXT && play_prog[track] != PG_NONE) ph_light(lv, k, KIT_LIGHT_HALF);
        if (PH_BLACK[k] >= 0 && PH_BLACK[k] == ph_lock[track]) ph_light(lv, k, KIT_LIGHT_ON);
        if (k == PK_LOCK && ph_lock[track] != CC_NONE) ph_light(lv, k, KIT_LIGHT_ON);
        if (kit_key_held(k)) ph_light(lv, k, KIT_LIGHT_ON);
    }
}

/* the keyboard drawn with what each key plays (R-256): a white key its chord and numeral, a black key its colour,
 * F5 NX, F#5 LK, G5 AG; the chord now lit, the next one half */
static void ph_draw_keys(int y)
{
    kit_chord_t tri[7];
    ph_chord_t nx;
    int k, wi = 0;
    kit_triads(pads[track].tonic, pads[track].minor ? 1 : 0, tri);
    ph_prog_chord(play_step[track] + 1, &nx);
    for (k = 0; k < KIT_NKEYS; k++) {
        int n = KIT_KEY0_NOTE + k;
        if (!kit_is_white(n)) continue;
        {
            int x = wi * 15, d = ph_pad_deg(k), on = kit_key_held(k), hf = 0;
            const char *nm, *q = "";
            char num[2] = { 0, 0 };
            if (d >= 0) {                       /* the root, its quality under it, the degree at the bottom */
                on = on || (k == chord_key);
                hf = !on && play_prog[track] != PG_NONE && d == nx.deg;
                nm = kit_note_name_in_key(tri[d].root, pads[track].tonic, pads[track].minor, KIT_NAMES_LETTERS);
                q = tri[d].quality == KIT_Q_MINOR ? "m" : tri[d].quality == KIT_Q_DIM ? "o" : "";
                num[0] = (char)('1' + d);
            } else {
                nm = k == PK_NEXT ? "NX" : "AG";
                on = on || k == chord_key;
            }
            kit_round_rect(x + 1, y + 26, 13, 54, 3, on ? ACC : hf ? ACC_D : CARD);
            ctext(x + 8, y + 38, nm, KIT_FONT_TINY, on ? BG : FG);
            if (q[0]) ctext(x + 8, y + 51, q, KIT_FONT_TINY, on ? BG : MUTED);
            if (num[0]) ctext(x + 8, y + 70, num, KIT_FONT_TINY, on ? BG : hf ? ACC : MUTED);
        }
        wi++;
    }
    wi = 0;
    for (k = 0; k < KIT_NKEYS; k++) {
        int n = KIT_KEY0_NOTE + k;
        if (kit_is_white(n)) { wi++; continue; }
        {
            int x = wi * 15 - 7, c = PH_BLACK[k], on = kit_key_held(k) || (c >= 0 && c == ph_lock[track]) || (k == PK_LOCK && ph_lock[track] != CC_NONE);
            kit_round_rect(x, y, 14, 22, 3, on ? ACC : CARD2);
            ctext(x + 7, y + 11, c >= 0 ? PH_BLACK_LAB[c] : k == PK_LOCK ? "LK" : "", KIT_FONT_TINY, on ? BG : MUTED);
        }
    }
}

/* the progression menu (R-257): while PROGRESSION turns, the progressions numbered, with their style and numerals */

static const char *ph_group(int i) { return i < PG_FIRST ? "Source" : PH_STYLE_NAMES[PH_PROGS[i].style]; }
static int ph_same_group(int a, int b)
{
    const char *x = ph_group(a), *y = ph_group(b);
    while (*x && *x == *y) { ++x; ++y; }
    return *x == *y;
}
static void ph_choose(int i, int h)
{
    ph_source[track] = ph_now_on[track] = ph_pad_oct[track] = 0;
    ph_chosen[track] = 1;
    play_prog[track] = i;
    play_step[track] = h == PH_PADS ? -1 : 0;
    ph_menu_until = kit_ms() + 2000;
    if (!ph_menu_until) ph_menu_until = 1;
}
static void ph_draw_menu(void)
{
    int i, first = play_prog[track] - 2, y = 70;
    char s[64], *d;
    if (first < 0) first = 0;
    if (first > PH_NPROGS - 6) first = PH_NPROGS - 6;
    kit_round_rect(4, 66, 232, 162, 8, KIT_RGB(22, 26, 36));
    for (i = first; i < first + 6; i++, y += 26) {   /* six rows: the number, the style and name, the numerals under */
        int cur = i == play_prog[track];
        if (cur) kit_round_rect(6, y, 228, 25, 5, ACC_D);
        d = cat_int(s, i + 1);
        cat(d, " ");
        kit_text(10, y + 3, s, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, cur ? ACC : MUTED);
        d = cat(s, PH_STYLE_NAMES[PH_PROGS[i].style]);
        if (PH_STYLE_NAMES[PH_PROGS[i].style][0]) d = cat(d, " ");
        cat(d, PH_PROGS[i].name);
        kit_text(34, y + 3, s, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, cur ? FG : MUTED);
        ph_numerals(i, s, sizeof s);
        kit_text(34, y + 15, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, cur ? ACC : MUTED);
    }
}

/* the PLAY page on Pads */
static void ch_draw_play(void);
static void ph_draw_pads_page(void) { ch_draw_play(); }   /* the lab's Pads page (chdraw.c, D-084) */

/* PLAY's lights (R-247, R-248, R-252): what you hold full; Key: the key dim, its tonic half, the rest of the chord
 * suggested full; Shapes: the key dim, the chord full, the next one half */
static void play_levels(uint8_t *lv)            /* the keys' lights on PLAY (the screen draws them too, D-084) */
{
    const kit_scale_t *sc = &KIT_SCALES[pads[track].minor ? 1 : 0];
    uint8_t held[16], v[KIT_CHORD_MAX];
    int k, i, nh = play_held(held, 16), h = play_helps[track], sh = play_shift();
    for (k = 0; k < KIT_NKEYS; k++) {
        int n = key_note(k) + sh;
        lv[k] = KIT_LIGHT_OFF;
        if (h == PH_KEY || h == PH_SHAPES)
            ph_light(lv, k, h == PH_KEY && n % 12 == pads[track].tonic ? KIT_LIGHT_HALF
                            : kit_scale_has(sc, pads[track].tonic, n) ? KIT_LIGHT_DIM : KIT_LIGHT_OFF);
        if (kit_key_held(k)) ph_light(lv, k, KIT_LIGHT_ON);
    }
    for (i = 0; i < nh && h != PH_PADS; i++) ph_light(lv, held[i] - sh - kb_low(), KIT_LIGHT_ON);
    if (h == PH_KEY && nh) {
        int c[21], nc = ph_cands(held, nh, c);
        if (nc) {
            int pcs[8], m = ph_deg_notes(c[pmod(play_cand[track], nc)], play_colour[track], pcs);
            for (i = 0; i < m; i++) {
                int j, have = 0;
                for (j = 0; j < nh; j++) if (held[j] % 12 == pmod(pcs[i], 12)) have = 1;
                if (!have) ph_light(lv, ph_key_near(pcs[i], held[0] + 4), KIT_LIGHT_ON);
            }
        }
    }
    if (h == PH_PADS) ph_pads_lights(lv);
    if (h == PH_SHAPES) {
        int d, n = ph_shape(play_step[track] + 1, v, &d);
        for (i = 0; i < n; i++) ph_light(lv, v[i] - kb_low(), KIT_LIGHT_HALF);
        n = ph_shape(play_step[track], v, &d);
        for (i = 0; i < n; i++) ph_light(lv, v[i] - kb_low(), KIT_LIGHT_ON);
    }
}
static void play_lights(void)
{
    uint8_t lv[KIT_NKEYS];
    int k;
    play_levels(lv);
    for (k = 0; k < KIT_NKEYS; k++) kit_key_light(k, lv[k]);
}

/* PLAY's knobs and SELECT (R-246, R-249, R-251, R-253) */
static void ch_turned(int id);
static void play_knob(int id, int d)
{
    int h = play_helps[track];
    ch_turned(id);
    if (id == KIT_ENC_KNOB1 && (h == PH_PADS || h == PH_SHAPES) && kit_ms() < ph_menu_until) {
        int i = play_prog[track];
        while (d > 0) {
            int j = i + 1;
            while (j < PH_NPROGS && ph_same_group(i,j)) ++j;
            if (j == PH_NPROGS) break;
            i = j;
            --d;
        }
        while (d < 0 && i) {
            while (i && ph_same_group(i-1,i)) --i;
            if (i) --i;
            while (i && ph_same_group(i-1,i)) --i;
            ++d;
        }
        ph_choose(i,h);
        return;
    }
    if (id == KIT_ENC_KNOB1) {
        chord_release();
        kit_track_notes_off(track);
        clampi(&play_helps[track], d, 0, PH_N - 1);
        play_cand[track] = 0;
        if (play_helps[track] != PH_PADS && pads[track].voicing == PH_SMOOTH) pads[track].voicing = KIT_VOICE_ROOT;
        if (!ph_chosen[track]) {
            play_prog[track] = play_helps[track] == PH_SHAPES ? PG_FIRST : PG_NONE;
            play_step[track] = 0;
        } else if (play_helps[track] == PH_SHAPES && play_step[track] < 0) play_step[track] = 0;
        return;
    }
    if (h == PH_FREE || h == PH_KEY) {
        if (id == KIT_ENC_KNOB2) { kit_track_notes_off(track); clampi(&play_trans[track], d, 0, 1); }
        if (id == KIT_ENC_KNOB3 && h == PH_KEY) clampi(&play_colour[track], d, 0, CC_N - 1);
        if (id == KIT_ENC_SELECT && h == PH_KEY) play_cand[track] += d;
        return;
    }
    if (id == KIT_ENC_KNOB2) {
        clampi(&play_prog[track], d, 0, PH_NPROGS - 1);
        ph_choose(play_prog[track],h);
    }
    if (h == PH_SHAPES) {
        if (id == KIT_ENC_KNOB3) clampi(&play_colour[track], d, 0, CC_N - 1);
        if (id == KIT_ENC_KNOB4) clampi(&pads[track].voicing, d, 0, KIT_NVOICINGS - 1);
        if (id == KIT_ENC_SELECT) play_step[track] += d;
    } else {                                    /* Pads */
        if (id == KIT_ENC_KNOB3) clampi(&pads[track].voicing, d, 0, PH_SMOOTH);
        if (id == KIT_ENC_SELECT && (play_prog[track] == PG_FBASS || play_prog[track] == PG_FMEL)) {
            ph_rich[track] = d > 0;
            ph_menu_until = 0;
        }
        if (id == KIT_ENC_KNOB4) clampi(&play_feel[track], d, 0, FEEL_N - 1);
    }
}

/* the key's seven chords on a row, the one played lit, those that may come lit half (R-250) */
static void ph_row(int y, int lit, uint8_t half)
{
    kit_chord_t tri[7];
    int d;
    kit_triads(pads[track].tonic, pads[track].minor ? 1 : 0, tri);
    for (d = 0; d < 7; d++) {
        char s[8], *e;
        int x = 4 + d * 33, on = d == lit, hf = !on && (half >> d & 1);
        e = cat(s, kit_note_name_in_key(tri[d].root, pads[track].tonic, pads[track].minor, KIT_NAMES_LETTERS));
        cat(e, tri[d].quality == KIT_Q_MINOR ? "m" : tri[d].quality == KIT_Q_DIM ? "o" : tri[d].quality == KIT_Q_AUG ? "+" : "");
        kit_round_rect(x, y, 31, 22, 4, on ? ACC : hf ? ACC_D : CARD);
        ctext(x + 15, y + 11, s, KIT_FONT_XSMALL, on ? BG : hf ? FG : MUTED);
    }
}

/* the degree of a chord held in the key: its root is the degree's root and every note is in the key (-1: none) */
static int ph_degree_of(const uint8_t *held, int nh, int root)
{
    const kit_scale_t *sc = &KIT_SCALES[pads[track].minor ? 1 : 0];
    int d, i;
    for (i = 0; i < nh; i++) if (!kit_scale_has(sc, pads[track].tonic, held[i])) return -1;
    for (d = 0; d < 7; d++) if (pmod(ph_scale(d, 0), 12) == pmod(root, 12)) return d;
    return -1;
}
