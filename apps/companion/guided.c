/* SPDX-License-Identifier: GPL-3.0-only */
/* The guided mode (ST-57, #98, D-068): lessons for a grown-up who never made a beat, as the beat-guide lab the owner
 * shaped. Its own simple room (#94): K1-K4 the mixer, ALGORITHM the tempo, PRESETS the drums, OCT the key, SELECT the
 * step, HOME tapped the lessons. The screen is layout E (the owner, 2026-11-16): the lesson and step, small; what to
 * do, the largest text, its colour saying to do (amber), done (green) or a warning (red); the step's words; the
 * sequencer of the lesson's song with the step's rows lit; one line for the knobs. The lesson's song plays on the
 * kit's sequencer, on its own kit_song_t; each track's level (API 26) is the mixer. The lesson and step are kept over
 * power-off (the settings record, version 6). Lessons 1 to 3 here (lessons 2 and 3: #424, the lab's); the others follow,
 * a story each. */

enum { GS_PLAY, GS_K1, GS_K2, GS_K4, GS_K3OFF, GS_K3ON, GS_SOLO, GS_PARTS, GS_STYLES, GS_TEMPO, GS_KEY, GS_OCT, GS_MELODY,
       GS_FREE, G_STEPS };
#define G_LESSONS 9
static const char *const G_TITLES[G_LESSONS] = { "WHAT'S IN A BEAT", "TEMPO, YOUR FIRST BEAT", "GROOVE", "KEYS AND CHORDS",
    "CHORD COLOURS", "THE BASS", "THE MELODY", "WAYS TO START", "MAKE YOUR OWN BEAT" };
static const uint8_t G_NSTEPS[G_LESSONS] = { G_STEPS, 9, 10, 10, 8, 6, 6, 11, 9 };
/* each step's words (short: the screen carries everything, the owner, #98) */
static const char *const G_WORDS[G_STEPS] = {
    "This beat has 4 tracks: drums, bass, chords, melody. For now only the chords sound.",
    "The knobs K1-K4 are a mixer: each is the volume of one track. K1 is the drums.",
    "K2 is the bass: it locks to the kick and makes you nod.",
    "K4 is the melody: the part you would hum.",
    "Take the chords out. Hear how thin it gets?",
    "Bring them back. Chords are the colour: Am sad, F warm.",
    "Just the drums: the kick (low), the snare (the crack), the hats (the ticking).",
    "PRESETS changes the drums: same song, same speed.",
    "A style is the drums and the speed: each has its own.",
    "BPM, beats per minute, is the song's speed.",
    "A song has a key: a home note and a family of notes that fit. Ours is A minor.",
    "OCT moves the whole song to another key: every note up or down together.",
    "Melody out: you play it. The lit keys are the key: they all work.",
    "Your style, your speed, your mix, your melody.",
};
#define G_OPEN_LESSONS 3                        /* lessons 1 to 3 open; the others come */
/* lesson 2, TEMPO, YOUR FIRST BEAT (#424): the click, your tempo, a beat recorded on the three drum keys */
enum { T_TAP84, T_TAP116, T_TAPTEMPO, T_INTRO, T_KICK, T_SNARE, T_HATS, T_FREE, T_DONE, T_STEPS };
static const char *const T_WORDS[T_STEPS] = {
    "Just a click now: one per beat, 4 beats a bar (the first one higher).",
    "Faster: 116 BPM. Stay with it. Early or late, the screen tells you.",
    "Now YOUR tempo: tap at the speed you like. The band will play at it.",
    "Now you build a beat with three drums: KICK, SNARE, HAT, the three lit keys side by side.",
    "The KICK on beats 1 and 3: the outlined squares.",
    "The SNARE on beats 2 and 4: the backbeat.",
    "HATS: twice as fast as the beat, on every half beat.",
    "Now record freely: any drum, anywhere. A hit in the wrong place? Hold EDIT and that drum's key: it is erased.",
    "That's your beat, with the band, at your tempo. It sounds a bit stiff? That's lesson 3.",
};
static const uint16_t T_NEED[T_STEPS] = { 0, 0, 0, 0, 0x0101, 0x1010, 0x5555, 0, 0 };   /* the outlined squares, a bit a step */
/* lesson 3, GROOVE (#424): K1-K4 shape the feel, PRESETS plays real grooves, rolls and the grid */
enum { R_LISTEN, R_ACCENT, R_GHOSTS, R_SWING, R_POCKET, R_GROOVES, R_FILL, R_ROLLS, R_GRID, R_DONE, R_STEPS };
static const char *const R_WORDS[R_STEPS] = {
    "Only the drums, on a rigid grid: every hit on the line, all the same loudness. A computer.",
    "VELOCITY: how hard each hit is. Listen to the hats: now all the same, like a machine.",
    "GHOST NOTES: very quiet extra SNARE hits between the loud ones. You feel them more than hear them.",
    "SWING: every second hat a little late. Tick-tick-tick-tick becomes ti-tick, ti-tick: the bounce.",
    "The POCKET: every drum sits in its own place around the beat. The snare a hair late, the hats a hair early.",
    "Real grooves: PRESETS plays them.",
    "A FILL: the last bar changes, so everyone knows the loop is turning. Listen to bar 4.",
    "ROLLS: the hats get faster at the end of a bar. A drum machine does it with REPEAT.",
    "AS PLAYED or ON THE GRID: play the hats yourself, then let the grid tidy them up.",
    "Groove is timing and loudness.",
};
/* the lab's grooves: the knobs they set, a digit a step (0 none, 1..9 soft to loud), the hats doubled (a bit a step), and
 * their own pushes and pulls as the player's feel (D-444): the kicks and hats loose, the snare later still */
typedef struct { const char *name, *tip; uint8_t bpm, kit, snare_pad, acc, ghost, swing, pocket, k_loose, s_late, h_loose;
                 const char *k, *s, *g, *h, *o; uint16_t dbl; } g_groove_t;
#define G_NGROOVES 4
static const g_groove_t G_GROOVE[G_NGROOVES] = {
    { "DILLA", "Hats swung hard, the snare late, kicks a little off: drunk, but in the pocket.", 86, KIT_DRUM_USER, 4, 10, 5, 62, 8, 8, 14, 8,
      "9005000600950000", "0000900000009000", "0000000002000002", "8353835383538353", "0000000000000000", 0 },
    { "DOUBLE HATS", "Some hats doubled, ti-ti: a skip in the beat.", 90, KIT_DRUM_USER, 4, 10, 3, 54, 3, 0, 0, 0,
      "9000000500800000", "0000900000009000", "0000000000000000", "8054805080548055", "0000000000000000", 0x8808 },
    { "FOUR ON THE FLOOR", "A kick on every beat, an open hat between: tss.", 120, 2, 9, 10, 0, 52, 0, 0, 0, 0,
      "9000900090009000", "0000600000006000", "0000000000000000", "3202320232023202", "0040004000400040", 0 },
    { "REGGAETON", "The snare moves off 2 and 4, into 3 + 3 + 2.", 94, 3, 4, 10, 0, 50, 0, 0, 0, 0,
      "8000800080008000", "0007008000070080", "0000000000000000", "3020302030203020", "0000000000000000", 0 },
};
static const char *const G_ROLLS[4] = { "OFF", "1/16", "1/32", "TRIPLETS" };
static const char *const G_GRIDS[3] = { "AS PLAYED", "1/16", "1/8" };

/* the drums: a pattern a style, 16 steps a bar, a digit a step (0 none, 1..9 soft to loud) */
typedef struct { const char *name; uint8_t bpm, kit, snare_pad; const char *k, *s, *g, *h, *o; } g_style_t;
#define G_PARTS 3
#define G_NSTYLES 5
static const g_style_t G_PART[G_PARTS] = {
    { "HIP-HOP 1", 88, KIT_DRUM_USER, 4, "9000000000800000", "0000800000008000", "0000000000000000", "8040804080408040", "0000000000000000" },
    { "HIP-HOP 2", 88, KIT_DRUM_USER, 4, "9005000500800000", "0000800000008000", "0000000002000002", "7252725272527250", "0000000000000003" },
    { "HALF-TIME", 88, KIT_DRUM_USER, 4, "9000000507000000", "0000000080000000", "0000000000000000", "8040804080408040", "0000000000000000" },
};
static const g_style_t G_STYLE[G_NSTYLES] = {
    { "HIP-HOP", 88, KIT_DRUM_USER, 4, "9000000000800000", "0000800000008000", "0000000000000000", "8040804080408040", "0000000000000000" },
    { "LO-FI", 76, 0, 4, "8000000000700000", "0000700000007000", "0000000002000000", "5030503050305030", "0000000000000000" },
    { "HOUSE", 120, 2, 9, "8000800080008000", "0000500000005000", "0000000000000000", "0050005000500050", "0000000000000000" },
    { "REGGAETON", 94, 3, 4, "8000800080008000", "0007007000070070", "0000000000000000", "3020302030203020", "0000000000000000" },
    { "TRAP", 140, 1, 4, "9000000000800000", "0000000090000000", "0000000000000000", "7050705070507055", "0000000000000000" },
};
#define G_KICK kit_drum_key_of(0)                /* the sounds kick1, ghost1, hat1, open1, on their drum map keys */
#define G_GHOST kit_drum_key_of(11)
#define G_HAT kit_drum_key_of(12)
#define G_OPEN kit_drum_key_of(15)
/* the song (the lab's first): Am7 | Fmaj7 | Am7 | Fmaj7, the bass on root and octave, a sparse hook */
static const uint8_t G_CHORD[2][4] = { { 57, 60, 64, 67 }, { 53, 57, 60, 64 } };
static const uint8_t G_BASS[2][7][3] = {           /* step (1..16), note, length in steps */
    { { 1, 45, 3 }, { 4, 45, 1 }, { 6, 57, 1 }, { 8, 45, 2 }, { 11, 45, 1 }, { 12, 57, 1 }, { 14, 43, 2 } },
    { { 1, 41, 3 }, { 4, 41, 1 }, { 6, 53, 1 }, { 8, 41, 2 }, { 11, 41, 1 }, { 12, 53, 1 }, { 14, 40, 2 } } };
static const uint8_t G_MEL[12][4] = { { 0, 3, 76, 2 }, { 0, 5, 74, 2 }, { 0, 7, 72, 8 }, { 1, 3, 69, 2 }, { 1, 5, 72, 10 },
    { 2, 3, 76, 2 }, { 2, 5, 74, 2 }, { 2, 7, 76, 2 }, { 2, 9, 79, 8 }, { 3, 5, 76, 2 }, { 3, 7, 74, 2 }, { 3, 9, 72, 8 } };
#define G_SIXT (KIT_TICKS_PER_BEAT / 4)         /* a sixteenth, in ticks */
#define G_TA KIT_RGB(255, 181, 71)              /* amber: to do */
#define G_TG KIT_RGB(79, 192, 127)              /* green: done */
#define G_TR KIT_RGB(255, 100, 100)             /* red: a warning */
#define G_INK KIT_RGB(241, 239, 232)
#define G_DIMT KIT_RGB(143, 151, 179)
#define G_OFF KIT_RGB(59, 66, 86)
static const kit_color_t G_TRK_COL[4] = { COL_DRUMS, COL_BASS, COL_CHORDS, COL_MELODY };   /* DRUMS, BASS, CHORDS, MELODY: the track colours (D-270) */

static kit_song_t g_song;
static struct {
    int on, step, list, list_sel, playing;
    int vol[4];                                 /* the mixer: drums, bass, chords, melody (K1..K4) */
    int part, style, styles_on, bpm, key, solo; /* the drums, the speed, the key (semitones from A minor), one drum alone */
    uint8_t solo_seen, parts_seen, styles_seen;
    int bpm_moved, key_moved, home_hit, dim_hits, lit_notes;
    int was_done;
    uint32_t chime_at, note_at, out_at;
    int out_note;
    const char *note;
    int saved_e[4], saved_p[4], saved_lv[4], saved_rv;
    uint8_t held[27];
    int lesson;                                 /* 0..2: lesson 1..3 */
    /* lesson 2: the taps, your tempo, the beat (a bit a step: the kick, the snare, the hats) */
    int taps_good, ntap, my_bpm, tapped, ntt, recording, rec_combo, erased, last_cur, seen;
    int16_t tap_err[8];
    uint32_t tap_at, tt[8], fl_at;
    uint16_t rec[3];
    int fl_d, fl_s, fl_bad;
    /* lesson 3: the knobs, the groove, the roll, the grid, your hats */
    int acc, ghost, swing, pocket, gp, roll, grid, npl, fills, last_bar, feel_set;
    uint8_t gp_seen, roll_seen, grid_seen, played[24];
} G;

static int g_scale_has(int n) { int pc = ((n - 57 - G.key) % 12 + 12) % 12; return pc == 0 || pc == 2 || pc == 3 || pc == 5 || pc == 7 || pc == 8 || pc == 10; }
static int g_is_home(int n) { return ((n - 57 - G.key) % 12 + 12) % 12 == 0; }
static const g_style_t *g_drums(void) { return G.styles_on ? &G_STYLE[G.style] : &G_PART[G.part]; }
static int g_melody_yours(void) { return G.lesson == 0 && G.step >= GS_KEY; }   /* from the key on, the melody track is the keys' */

/* ---- the song ---- */
static void g_add_drum(const char *pat, int pad, char which)
{
    int s, bar;
    if (G.solo && G.solo != which) return;      /* one drum alone (step 7) */
    for (bar = 0; bar < 4; bar++)
        for (s = 0; s < 16; s++)
            if (pat[s] > '0') kit_song_add(&g_song, KIT_TRACK_DRUMS, bar * KIT_TICKS_PER_BAR + s * G_SIXT, G_SIXT, KIT_DRUM_LO + pad, 30 + (pat[s] - '0') * 10);
}
static void g_band(void)                        /* the chords, the bass and (unless it is the keys') the melody */
{
    int bar, i, t = G.key;
    for (bar = 0; bar < 4; bar++) {
        const uint8_t *ch = G_CHORD[bar % 2], *late = bar == 3 ? G_CHORD[0] : ch;   /* the last bar's late hit is the next chord: a push */
        for (i = 0; i < 4; i++) {
            kit_song_add(&g_song, KIT_TRACK_CHORDS, bar * KIT_TICKS_PER_BAR, 13 * G_SIXT + 3, ch[i] + t, 96);
            kit_song_add(&g_song, KIT_TRACK_CHORDS, bar * KIT_TICKS_PER_BAR + 14 * G_SIXT, 2 * G_SIXT - 1, late[i] + t, 70);
        }
        for (i = 0; i < 7; i++) { const uint8_t *b = G_BASS[bar % 2][i]; kit_song_add(&g_song, KIT_TRACK_BASS, bar * KIT_TICKS_PER_BAR + (b[0] - 1) * G_SIXT, b[2] * G_SIXT - 1, b[1] + t, 110); }
    }
    if (!g_melody_yours())
        for (i = 0; i < 12; i++) kit_song_add(&g_song, KIT_TRACK_MELODY, G_MEL[i][0] * KIT_TICKS_PER_BAR + (G_MEL[i][1] - 1) * G_SIXT, G_MEL[i][3] * G_SIXT - 1, G_MEL[i][2] + t, 100);
}
static void g_kit(int kit) { if (kit_track_engine(KIT_TRACK_DRUMS) != KIT_ENGINE_DRUMS || kit_track_preset(KIT_TRACK_DRUMS) != kit) kit_track_sound(KIT_TRACK_DRUMS, KIT_ENGINE_DRUMS, kit); }
static void g_hit(int bar, int pos, int pad, int f)   /* a drum, pos ticks into the bar, f its loudness in thousandths */
{
    int v = 20 + f * 107 / 1000;
    kit_song_add(&g_song, KIT_TRACK_DRUMS, bar * KIT_TICKS_PER_BAR + pos, G_SIXT / 2, KIT_DRUM_LO + pad, v > 127 ? 127 : v < 1 ? 1 : v);
}
static int g_acc(int flat, int v) { return flat + (v - flat) * G.acc / 10; }   /* ACCENT 0: every hit the same */
static void g_build2(void)                      /* lesson 2: the click alone, or your beat with the band */
{
    int bar, st;
    kit_song_init(&g_song, G.bpm, G.step <= T_TAP116 ? 1 : 4);
    kit_song_lock_key(&g_song, 9, 1);
    if (G.step <= T_TAP116 || (G.step == T_TAPTEMPO && !G.tapped)) return;
    g_band();
    for (bar = 0; bar < 4; bar++)
        for (st = 0; st < 16; st++) {
            if (G.rec[0] >> st & 1) g_hit(bar, st * G_SIXT, G_KICK, 950);
            if (G.rec[1] >> st & 1) g_hit(bar, st * G_SIXT, kit_drum_key_of(4), 950);
            if (G.rec[2] >> st & 1) g_hit(bar, st * G_SIXT, G_HAT, st % 4 ? 550 : 850);
        }
}
static void g_build3(void)                      /* lesson 3: the drums as the knobs shape them, a groove, a roll, your hats */
{
    static const uint16_t FILL[4] = { 400, 550, 720, 950 };
    const g_groove_t *gr = G.step == R_GROOVES ? &G_GROOVE[G.gp] : 0;
    int bar, s, i, sn = kit_drum_key_of(gr ? gr->snare_pad : 4);
    kit_song_init(&g_song, G.bpm, 4);
    kit_song_lock_key(&g_song, (9 + G.key + 12) % 12, 1);
    g_band();
    for (bar = 0; bar < 4; bar++)
        for (s = 0; s < 16; s++) {
            int st = s + 1, pos = s * G_SIXT, v;
            if (gr) {                           /* a real groove */
                if ((v = gr->k[s] - '0')) g_hit(bar, pos, G_KICK, g_acc(700, v * 111));
                if ((v = gr->s[s] - '0')) g_hit(bar, pos, sn, g_acc(700, v * 111));
                if ((v = gr->g[s] - '0')) g_hit(bar, pos, G_GHOST, v * 111 * (40 + G.ghost * 10) / 100);
                if ((v = gr->h[s] - '0')) { g_hit(bar, pos, G_HAT, g_acc(700, v * 111)); if (gr->dbl >> s & 1) g_hit(bar, pos + G_SIXT / 2, G_HAT, g_acc(700, v * 111) * 3 / 4); }
                if ((v = gr->o[s] - '0')) g_hit(bar, pos, G_OPEN, v * 111);
                continue;
            }
            if (G.step == R_FILL && bar == 3 && st >= 13) {   /* the fill: a snare roll into the top */
                if (st == 13) g_hit(bar, pos, G_KICK, 1000);
                g_hit(bar, pos, sn, FILL[st - 13]);
                continue;
            }
            if (G.step == R_FILL && bar == 0 && st == 1) g_hit(bar, pos, G_OPEN, 700);
            if (st == 1 || st == 11) g_hit(bar, pos, G_KICK, g_acc(950, st == 1 ? 1000 : 900));
            if (st == 5 || st == 13) g_hit(bar, pos, sn, 1000);
            if (G.ghost && (st == 7 || st == 10 || st == 16)) g_hit(bar, pos, G_GHOST, (80 + 22 * G.ghost) * (st == 7 ? 500 : st == 10 ? 700 : 600) / 1000);
            if (G.step == R_GRID) continue;     /* the hats are yours */
            if (G.step == R_ROLLS) {            /* 8ths; in bars 2 and 4 the last beat rolls */
                if (bar % 2 == 1 && st >= 13 && G.roll) {
                    int f = g_acc(700, 500 + 100 * (st - 12));
                    if (G.roll == 3 && st % 2 == 0) continue;
                    g_hit(bar, pos, G_HAT, f);
                    if (G.roll == 2) g_hit(bar, pos + G_SIXT / 2, G_HAT, f * 3 / 4);
                    if (G.roll == 3) { g_hit(bar, pos + 4, G_HAT, f * 8 / 10); g_hit(bar, pos + 8, G_HAT, f * 9 / 10); }   /* three in the space of two */
                } else if (st % 2 == 1) g_hit(bar, pos, G_HAT, g_acc(700, st % 4 == 1 ? 1000 : 550));
                continue;
            }
            g_hit(bar, pos, G_HAT, g_acc(700, s % 4 == 0 ? 1000 : s % 2 == 0 ? 550 : 260));
        }
    if (G.step == R_GRID)                       /* your hats: as played, or on the nearest 1/16 or 1/8 */
        for (bar = 0; bar < 4; bar++)
            for (i = 0; i < G.npl; i++) {
                int q = G.grid ? G.grid * G_SIXT : 1, at = (G.played[i] + q / 2) / q * q % KIT_TICKS_PER_BAR;
                g_hit(bar, at, G_HAT, 800);
            }
    g_kit(gr ? gr->kit : KIT_DRUM_USER);
}
static void g_feel3(void)                       /* lesson 3: SWING and POCKET as the player's feel (D-444) */
{
    const g_groove_t *gr = G.step == R_GROOVES ? &G_GROOVE[G.gp] : 0;
    int sl = G.pocket * 3 + (gr ? gr->s_late : 0);
    kit_feel_t k = { (uint8_t)G.swing, 0, (uint8_t)(gr ? gr->k_loose : 0) }, sn = { (uint8_t)G.swing, (int8_t)(sl > 40 ? 40 : sl), 0 },
               h = { (uint8_t)G.swing, (int8_t)(-(G.pocket * 12 + 5) / 10), (uint8_t)(gr ? gr->h_loose : 0) };
    kit_seq_quantize(KIT_TRACK_DRUMS, G.step == R_GRID ? 0 : G_SIXT * 16, 100);   /* the grid step: your hats as played */
    kit_seq_feel(KIT_TRACK_DRUMS, 0);
    kit_seq_feel_note(KIT_TRACK_DRUMS, KIT_DRUM_LO + G_KICK, k);
    kit_seq_feel_note(KIT_TRACK_DRUMS, KIT_DRUM_LO + kit_drum_key_of(gr ? gr->snare_pad : 4), sn);
    kit_seq_feel_note(KIT_TRACK_DRUMS, KIT_DRUM_LO + G_GHOST, sn);
    kit_seq_feel_note(KIT_TRACK_DRUMS, KIT_DRUM_LO + G_HAT, h);
    kit_seq_feel_note(KIT_TRACK_DRUMS, KIT_DRUM_LO + G_OPEN, h);
    G.feel_set = 1;
}
static void g_build(void)
{
    const g_style_t *d = g_drums();
    if (G.lesson == 1) { g_build2(); g_kit(KIT_DRUM_USER); return; }
    if (G.lesson == 2) { g_build3(); g_feel3(); return; }
    kit_song_init(&g_song, G.bpm, 4);
    kit_song_lock_key(&g_song, (9 + G.key + 12) % 12, 1);
    g_band();
    g_add_drum(d->k, G_KICK, 'k');
    g_add_drum(d->s, kit_drum_key_of(d->snare_pad), 's');
    g_add_drum(d->g, G_GHOST, 's');
    g_add_drum(d->h, G_HAT, 'h');
    g_add_drum(d->o, G_OPEN, 'h');
    g_kit(d->kit);                              /* only when it changes: switching stops what sounds */
}
static void g_levels(void)
{
    int i;
    for (i = 0; i < 4; i++) kit_track_level(i == 0 ? KIT_TRACK_DRUMS : i == 1 ? KIT_TRACK_BASS : i == 2 ? KIT_TRACK_CHORDS : KIT_TRACK_MELODY, G.vol[i]);
    if (g_melody_yours()) kit_track_level(KIT_TRACK_MELODY, 10);   /* the keys' melody: always heard (K4 shows "you") */
}
static void g_mix(int d, int b, int c, int m) { G.vol[0] = d; G.vol[1] = b; G.vol[2] = c; G.vol[3] = m; g_levels(); }
static void g_restart(void) { if (G.playing) kit_seq_play(&g_song); }

/* ---- the steps: what each sets up, and when it is done ---- */
static int g_nsteps(void) { return G_NSTEPS[G.lesson]; }
static int g_last(void) { return G.step == g_nsteps() - 1; }
static void g_set_knobs(int acc, int ghost, int swing, int pocket) { G.acc = acc; G.ghost = ghost; G.swing = swing; G.pocket = pocket; }
static void g_enter2(void)                      /* lesson 2's steps */
{
    if (G.step <= T_TAPTEMPO) { G.recording = 0; G.rec[0] = G.rec[1] = G.rec[2] = 0; }
    switch (G.step) {
    case T_TAP84: case T_TAP116: G.bpm = G.step == T_TAP84 ? 84 : 116; G.taps_good = G.ntap = 0; G.tap_at = 0; g_mix(0, 0, 0, 0); break;
    case T_TAPTEMPO: G.ntt = 0; G.tapped = 0; G.my_bpm = 88; G.bpm = 88; g_mix(8, 7, 6, 6); break;
    case T_INTRO: G.seen = 0; G.bpm = 80; break;
    case T_FREE: G.erased = 0; G.bpm = 80; break;
    case T_DONE: G.bpm = G.my_bpm ? G.my_bpm : 88; break;
    default: G.bpm = 80; break;
    }
    if (G.step > T_TAPTEMPO) g_mix(8, 7, 6, 6);
    kit_seq_metronome(G.step <= T_TAP116 ? 8 : G.step == T_TAPTEMPO && !G.tapped ? 0 : 5);   /* the click: alone, then under your beat */
    g_build(); g_levels();
    if (G.step <= T_TAP116) { G.playing = 1; kit_seq_play(&g_song); }   /* the click starts at once */
    else if (G.step == T_TAPTEMPO) { G.playing = 0; kit_seq_stop(); }
    else g_restart();
}
static void g_enter3(void)                      /* lesson 3's steps */
{
    G.recording = 0;
    switch (G.step) {
    case R_LISTEN: g_set_knobs(0, 0, 50, 0); G.bpm = 88; g_mix(9, 0, 0, 0); break;
    case R_GROOVES: { const g_groove_t *gr = &G_GROOVE[0]; G.gp = 0; G.gp_seen = 1; g_set_knobs(gr->acc, gr->ghost, gr->swing, gr->pocket); G.bpm = gr->bpm; g_mix(9, 6, 0, 0); } break;
    case R_FILL: g_set_knobs(8, 4, 56, 3); G.bpm = 88; G.fills = 0; G.last_bar = -1; g_mix(9, 6, 0, 0); break;
    case R_ROLLS: G.roll = 0; G.roll_seen = 1; break;
    case R_GRID: G.npl = 0; G.grid = 0; G.grid_seen = 1; break;
    case R_DONE: g_mix(9, 7, 7, 0); break;
    default: if (G.step < R_GROOVES) { G.bpm = 88; g_mix(9, 0, 0, 0); } break;
    }
    kit_seq_metronome(0);
    g_build(); g_levels(); g_restart();
}
static void g_enter_step(void)
{
    G.solo = 0; G.note = 0;
    if (G.lesson != 2 && G.feel_set) { sq_apply(KIT_TRACK_DRUMS); G.feel_set = 0; }   /* the Producer's own feel back */
    if (G.lesson) {
        if (G.lesson == 1) g_enter2(); else g_enter3();
        G.was_done = 1;
        set.g_lesson = (uint8_t)G.lesson; set.g_step = (uint8_t)G.step; settings_save();
        return;
    }
    kit_seq_metronome(0);
    if (G.step <= GS_K1 || G.step == GS_PLAY) { G.styles_on = 0; G.part = 0; G.bpm = 88; }
    switch (G.step) {
    case GS_PLAY: g_mix(0, 0, 8, 0); break;
    case GS_SOLO: g_mix(8, 0, 0, 0); G.solo_seen = 0; break;
    case GS_PARTS: G.styles_on = 0; G.part = 0; G.bpm = 88; G.parts_seen = 1; g_mix(8, 7, 8, 6); break;
    case GS_STYLES: G.styles_on = 1; G.style = 0; G.bpm = G_STYLE[0].bpm; G.styles_seen = 1; break;
    case GS_TEMPO: G.bpm_moved = 0; break;
    case GS_KEY: G.styles_on = 1; G.style = 1; G.bpm = G_STYLE[1].bpm; G.home_hit = 0; G.dim_hits = 0; g_mix(0, 0, 8, 0); break;
    case GS_OCT: G.key_moved = 0; g_mix(6, 6, 8, 6); break;
    case GS_MELODY: G.lit_notes = 0; g_mix(6, 6, 8, 0); break;
    default: break;
    }
    g_build(); g_levels(); g_restart();
    G.was_done = 1;                             /* a step done as it opens does not chime */
    set.g_lesson = 0; set.g_step = (uint8_t)G.step; settings_save();
}
static int g_bits(uint8_t b);
static int g_done(void)
{
    if (G.lesson == 1)
        switch (G.step) {
        case T_TAP84: case T_TAP116: return G.taps_good >= 8;
        case T_TAPTEMPO: return G.tapped;
        case T_INTRO: return G.seen == 7;
        case T_KICK: case T_SNARE: { int d = G.step - T_KICK; return (G.rec[d] & T_NEED[G.step]) == T_NEED[G.step]; }
        case T_HATS: return g_bits((uint8_t)G.rec[2]) + g_bits((uint8_t)(G.rec[2] >> 8)) >= 6;
        case T_FREE: return G.erased > 0;
        default: return !G.recording;
        }
    if (G.lesson == 2)
        switch (G.step) {
        case R_LISTEN: return G.playing;
        case R_ACCENT: return G.acc >= 8;
        case R_GHOSTS: return G.ghost >= 4;
        case R_SWING: return G.swing >= 60;
        case R_POCKET: return G.pocket >= 5;
        case R_GROOVES: return g_bits(G.gp_seen) >= G_NGROOVES;
        case R_FILL: return G.fills >= 2;
        case R_ROLLS: return g_bits(G.roll_seen) >= 4;
        case R_GRID: return G.npl >= 8 && g_bits(G.grid_seen) >= 3;
        default: return 1;
        }
    switch (G.step) {
    case GS_PLAY: return G.playing;
    case GS_K1: return G.vol[0] >= 6;
    case GS_K2: return G.vol[1] >= 6;
    case GS_K4: return G.vol[3] >= 6;
    case GS_K3OFF: return G.vol[2] == 0;
    case GS_K3ON: return G.vol[2] >= 6;
    case GS_SOLO: return G.solo_seen == 7;
    case GS_PARTS: return G.parts_seen == 7;
    case GS_STYLES: return (G.styles_seen & 1) + ((G.styles_seen >> 1) & 1) + ((G.styles_seen >> 2) & 1) + ((G.styles_seen >> 3) & 1) + ((G.styles_seen >> 4) & 1) >= 3;
    case GS_TEMPO: return G.bpm_moved;
    case GS_KEY: return G.home_hit && G.dim_hits >= 3;
    case GS_OCT: return G.key_moved && G.key == 0;
    case GS_MELODY: return G.lit_notes >= 12;
    default: return 1;
    }
}
static int g_bits(uint8_t b) { int n = 0; while (b) { n += b & 1; b >>= 1; } return n; }
static void g_cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }
static void g_cat_int(char *d, int v) { char b[8]; int i = 0, n = 0; if (v < 0) { g_cat(d, "-"); v = -v; } do { b[i++] = (char)('0' + v % 10); v /= 10; } while (v); while (d[n]) n++; while (i) d[n++] = b[--i]; d[n] = 0; }
/* what to do (big) and a detail (small) */
static void g_fmt(char *d, const char *f, int a, int b, const char *s)   /* appends f: %d a then b (b at most a's limit), %s s */
{
    int k = 0;
    while (*d) d++;
    for (; *f; f++) {
        if (*f != '%' || f[1] == '%') { *d++ = *f; f += *f == '%'; continue; }
        *d = 0;
        if (*++f == 's') g_cat(d, s); else { g_cat_int(d, k ? b : a); k = 1; }
        while (*d) d++;
    }
    *d = 0;
}
static int g_bits16(uint16_t b) { return g_bits((uint8_t)b) + g_bits((uint8_t)(b >> 8)); }
static int g_min(int a, int b) { return a < b ? a : b; }
static void g_todo2(char *big, char *detail)    /* lesson 2 */
{
    static const char *const DRUM[3] = { "KICK", "SNARE", "HAT" }, *const WHERE[3] = { "On beats 1 and 3", "On beats 2 and 4", "On the half beats" };
    int d = G.step - T_KICK;
    switch (G.step) {
    case T_TAP84: case T_TAP116: g_cat(big, G.step == T_TAP84 ? "Tap any key" : "Tap with the click"); g_fmt(detail, "With each click: %d/%d in time.", g_min(G.taps_good, 8), 8, 0); break;
    case T_TAPTEMPO:
        if (G.tapped) { g_fmt(big, "%d BPM", G.bpm, 0, 0); g_cat(detail, "The band plays at your speed."); }
        else { g_cat(big, "Tap your tempo"); g_cat(detail, "Any key, 4 times or more, steadily. Stop 3 seconds to start over."); }
        break;
    case T_INTRO: g_cat(big, "Try KICK, SNARE, HAT"); g_fmt(detail, "The three lit keys. %d/%d.", g_bits((uint8_t)G.seen), 3, 0); break;
    case T_KICK: case T_SNARE: case T_HATS:
        if (!G.recording) { g_cat(big, "Press REC"); g_cat(detail, "It records as the beat plays."); break; }
        g_fmt(big, "Play the %s key", 0, 0, DRUM[d]);
        g_fmt(detail, "%s: %d/%d. Stuck? Hold REC, press OCT-.", g_min(g_bits16(G.rec[d] & T_NEED[G.step]), d < 2 ? 2 : 6), d < 2 ? 2 : 6, WHERE[d]);
        break;
    case T_FREE:
        g_cat(big, G.erased ? "Erased" : !G.playing ? "Press PLAY" : !G.recording ? "Press REC, add hits" : "Hold EDIT + a drum key");
        g_cat(detail, G.erased ? "Play it again where it belongs." : !G.playing ? "" : !G.recording ? "Any drum, anywhere." : "Until one of its hits vanishes.");
        break;
    default:
        g_cat(big, G.recording ? "Press REC to stop" : "Lesson done");
        if (!G.recording) g_cat(detail, "SELECT > for lesson 3.");
        break;
    }
}
static void g_todo3(char *big, char *detail)    /* lesson 3 */
{
    static const char *const KN[4] = { "Turn K1 ACCENT up", "Turn K2 GHOSTS up", "Turn K3 SWING up", "Turn K4 POCKET up" };
    static const char *const TO[4] = { "To 8 or more, then down again. Now %d.", "To 4 or more. Now %d.", "To 60%% or more. Now %d%%.", "To 5 or more. Now %d." };
    int k = G.step - R_ACCENT;
    switch (G.step) {
    case R_LISTEN: g_cat(big, "Press PLAY"); g_cat(detail, "And listen."); break;
    case R_ACCENT: case R_GHOSTS: case R_SWING: case R_POCKET:
        g_cat(big, KN[k]); g_fmt(detail, TO[k], k == 0 ? G.acc : k == 1 ? G.ghost : k == 2 ? G.swing : G.pocket, 0, 0); break;
    case R_GROOVES: g_cat(big, "Turn PRESETS"); g_fmt(detail, "Try the grooves: %d/%d. Now %s.", g_bits(G.gp_seen), G_NGROOVES, G_GROOVE[G.gp].name); break;
    case R_FILL: g_cat(big, G.playing ? "Listen to bar 4" : "Press PLAY"); g_fmt(detail, "The roll into the top, twice: %d/%d.", g_min(G.fills, 2), 2, 0); break;
    case R_ROLLS: g_cat(big, "Turn PRESETS"); g_fmt(detail, "Try the rolls: %d/%d. Now %s.", g_bits(G.roll_seen), 4, G_ROLLS[G.roll]); break;
    case R_GRID:
        if (G.npl < 8) { g_cat(big, G.playing ? "Play 8 hats" : "Press PLAY"); g_fmt(detail, "Any key, with the beat: %d/%d.", G.npl, 8, 0); }
        else { g_cat(big, "Turn PRESETS"); g_fmt(detail, "GRID %s. Try 1/16 and back: %d/%d.", g_bits(G.grid_seen), 3, G_GRIDS[G.grid]); }
        break;
    default:
        g_cat(big, "Lesson done");
        g_fmt(detail, "Yours: ACCENT %d, GHOSTS %d", G.acc, G.ghost, 0);
        g_fmt(detail, ", SWING %d%%, POCKET %d.", G.swing, G.pocket, 0); break;
    }
}
static void g_todo(char *big, char *detail)
{
    big[0] = detail[0] = 0;
    if (G.lesson == 1) { g_todo2(big, detail); return; }
    if (G.lesson == 2) { g_todo3(big, detail); return; }
    switch (G.step) {
    case GS_PLAY: g_cat(big, "Press PLAY"); break;
    case GS_K1: case GS_K2: case GS_K4:
        { int k = G.step == GS_K1 ? 0 : G.step == GS_K2 ? 1 : 3; g_cat(big, "Turn K"); g_cat_int(big, k + 1); g_cat(big, " up"); g_cat(detail, "To 6 or more. Now "); g_cat_int(detail, G.vol[k]); g_cat(detail, "."); } break;
    case GS_K3OFF: g_cat(big, "Turn K3 down to 0"); g_cat(detail, "Now "); g_cat_int(detail, G.vol[2]); g_cat(detail, "."); break;
    case GS_K3ON: g_cat(big, "Turn K3 up again"); g_cat(detail, "Now "); g_cat_int(detail, G.vol[2]); g_cat(detail, "."); break;
    case GS_SOLO: g_cat(big, G.playing ? "Press KICK, SNARE, HAT" : "Press PLAY"); g_cat(detail, "The three lit keys, side by side. "); g_cat_int(detail, g_bits(G.solo_seen)); g_cat(detail, "/3."); break;
    case GS_PARTS: g_cat(big, "Turn PRESETS"); g_cat(detail, "Try the 3 drum parts: "); g_cat_int(detail, g_bits(G.parts_seen)); g_cat(detail, "/3. Now "); g_cat(detail, G_PART[G.part].name); g_cat(detail, "."); break;
    case GS_STYLES: g_cat(big, "Turn PRESETS"); g_cat(detail, "Try 3 styles: "); g_cat_int(detail, g_bits(G.styles_seen)); g_cat(detail, "/3. Now "); g_cat(detail, G_STYLE[G.style].name); g_cat(detail, "."); break;
    case GS_TEMPO: g_cat(big, "Turn ALGORITHM"); g_cat(detail, "Slower, faster. Now "); g_cat_int(detail, G.bpm); g_cat(detail, " BPM."); break;
    case GS_KEY: g_cat(big, !G.playing ? "Press PLAY" : !G.home_hit ? "Press a bright key" : "Now the dim keys");
        g_cat(detail, !G.home_hit ? "HOME, the A: it sounds settled." : "The family: "); if (G.home_hit) { g_cat_int(detail, G.dim_hits > 3 ? 3 : G.dim_hits); g_cat(detail, "/3."); } break;
    case GS_OCT: g_cat(big, !G.key_moved ? "Press OCT+ or OCT-" : G.key ? "Back to A" : "Back in A"); if (G.key_moved && G.key) g_cat(detail, "Press OCT until the screen says A MIN."); break;
    case GS_MELODY: g_cat(big, G.playing ? "Play the lit keys" : "Press PLAY"); g_cat(detail, "Short notes, some long, some silence. "); g_cat_int(detail, G.lit_notes > 12 ? 12 : G.lit_notes); g_cat(detail, "/12."); break;
    default: g_cat(big, "Lesson done"); g_cat(detail, "Play on as you like. Lesson 2 comes next."); break;
    }
}

/* ---- the keys ---- */
static int g_drum_key(int n) { return n == 60 ? 'k' : n == 62 ? 's' : n == 64 ? 'h' : 0; }
static void g_key_down(int k, int vel)
{
    int n = KIT_DRUM_LO + k, d = g_drum_key(n);
    if (G.step == GS_SOLO && d) {               /* one drum on its own */
        int pad = d == 'k' ? G_KICK : d == 's' ? kit_drum_key_of(g_drums()->snare_pad) : G_HAT;
        kit_track_note_on(KIT_TRACK_DRUMS, KIT_DRUM_LO + pad, 110); kit_track_note_off(KIT_TRACK_DRUMS, KIT_DRUM_LO + pad);
        G.solo = d; G.solo_seen |= (uint8_t)(d == 'k' ? 1 : d == 's' ? 2 : 4); g_build(); return;
    }
    if (G.step < GS_KEY) return;
    kit_track_note_on(KIT_TRACK_MELODY, n, vel < 60 ? 90 : vel);
    G.held[k] = 1;
    if (!g_scale_has(n)) { G.out_note = n; G.out_at = kit_ms(); return; }   /* outside the key: say why it rubs */
    if (G.step == GS_KEY) { if (g_is_home(n)) G.home_hit = 1; else if (G.home_hit) G.dim_hits++; }
    if (G.step == GS_MELODY) G.lit_notes++;
}
static void g_hit_now(int pad, int vel) { kit_track_note_on(KIT_TRACK_DRUMS, KIT_DRUM_LO + pad, vel); kit_track_note_off(KIT_TRACK_DRUMS, KIT_DRUM_LO + pad); }
static int g_fine_at_key(void)                  /* where the song was when the key went down, in sixteenths of a tick; -1: stopped */
{
    int f = kit_seq_tick_fine(), lag = (int)(kit_ms() - kit_event_ms()), len = kit_song_length(&g_song) * 16;
    if (f < 0 || len <= 0) return -1;
    if (lag < 0 || lag > 200) lag = 0;
    f -= lag * G.bpm * (KIT_TICKS_PER_BEAT * 16) / 60000;   /* the key's own time (D-440) */
    return (f % len + len) % len;
}
static void g_key_down2(int k)                  /* lesson 2: the taps, your tempo, the beat */
{
    int n = KIT_DRUM_LO + k, d = g_drum_key(n), di = d == 'k' ? 0 : d == 's' ? 1 : d == 'h' ? 2 : -1, f;
    static const uint8_t PAD_SN = 4;
    if (G.step <= T_TAP116) {                   /* with the click: how far from the beat */
        int e, beat = KIT_TICKS_PER_BEAT * 16, i;
        g_hit_now(G_HAT, 100);
        if ((f = g_fine_at_key()) < 0) return;
        e = f % beat; e = e < beat / 2 ? e : e - beat;
        e = e * 60000 / (G.bpm * beat);
        if (e > -60 && e < 60) G.taps_good++;
        if (G.ntap == 8) { for (i = 1; i < 8; i++) G.tap_err[i - 1] = G.tap_err[i]; G.ntap = 7; }
        G.tap_err[G.ntap++] = (int16_t)e; G.tap_at = kit_ms();
        return;
    }
    if (G.step == T_TAPTEMPO) {                 /* your tempo: 4 taps or more, steadily */
        uint32_t t = kit_event_ms();
        int i;
        g_hit_now(G_HAT, 100);
        if (G.ntt && t - G.tt[G.ntt - 1] > 3000) G.ntt = 0;   /* a stop of 3 seconds starts over */
        if (G.ntt == 8) { for (i = 1; i < 8; i++) G.tt[i - 1] = G.tt[i]; G.ntt = 7; }
        G.tt[G.ntt++] = t;
        if (G.ntt >= 4) {
            int avg = (int)(G.tt[G.ntt - 1] - G.tt[0]) / (G.ntt - 1), bpm = avg ? (60000 + avg / 2) / avg : 160;
            G.bpm = G.my_bpm = bpm < 60 ? 60 : bpm > 160 ? 160 : bpm;
            if (!G.tapped) { G.tapped = 1; kit_seq_metronome(5); g_build(); g_levels(); G.playing = 1; kit_seq_play(&g_song); }
            else kit_song_set_tempo(&g_song, G.bpm);
        }
        return;
    }
    if (di < 0) return;
    G.held[k] = 1;
    if (kit_btn_held(KIT_BTN_EDIT)) return;     /* EDIT held: the key chooses what to erase, it does not play */
    g_hit_now(di == 0 ? G_KICK : di == 1 ? kit_drum_key_of(PAD_SN) : G_HAT, 110);
    if (G.step == T_INTRO) G.seen |= 1 << di;
    if (G.recording && G.playing && G.step <= T_FREE && (f = g_fine_at_key()) >= 0) {
        int st = (f % (KIT_TICKS_PER_BAR * 16) + G_SIXT * 8) / (G_SIXT * 16) % 16, need = T_NEED[G.step];
        G.fl_d = di; G.fl_s = st; G.fl_at = kit_ms();
        if (need && (di != G.step - T_KICK || !(need >> st & 1))) { G.fl_bad = 1; return; }   /* not an outlined square: not kept */
        G.fl_bad = 0;
        if (!(G.rec[di] >> st & 1)) { G.rec[di] |= (uint16_t)(1u << st); g_build(); }
    }
}
static void g_key_down3(int k)                  /* lesson 3: your hats, on the grid step */
{
    int f;
    (void)k;
    if (G.step != R_GRID) return;
    g_hit_now(G_HAT, 105);
    if (!G.playing || (f = g_fine_at_key()) < 0) return;
    if (G.npl == 24) { int i; for (i = 1; i < 24; i++) G.played[i - 1] = G.played[i]; G.npl = 23; }
    G.played[G.npl++] = (uint8_t)((f % (KIT_TICKS_PER_BAR * 16) + 8) / 16 % KIT_TICKS_PER_BAR);
    g_build(); g_feel3();
}
static void g_key_up(int k)
{
    if (G.held[k] && !G.lesson) kit_track_note_off(KIT_TRACK_MELODY, KIT_DRUM_LO + k);
    G.held[k] = 0;
}

/* ---- enter, leave ---- */
static void g_enter(void)
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) { G.saved_e[t] = kit_track_engine(t); G.saved_p[t] = kit_track_preset(t); G.saved_lv[t] = kit_track_level_of(t); }
    G.saved_rv = kit_reverb_of();                 /* the song goes on until PLAY here plays the lesson's (R-102) */
    kit_track_sound(KIT_TRACK_CHORDS, KIT_ENGINE_BASIC, KIT_INST_PIANO);   /* the FM-1's own sounds for now (#98, question 2) */
    kit_track_sound(KIT_TRACK_BASS, 1, 2);      /* Analog: SQR BASS */
    kit_track_sound(KIT_TRACK_MELODY, 2, 4);    /* Phase: BELL */
    kit_reverb(25);
    G.on = 1; G.playing = 0; G.list = 0; G.key = 0; G.bpm = 88; G.part = 0; G.style = 0; G.styles_on = 0;
    G.lesson = set.g_lesson < G_OPEN_LESSONS ? set.g_lesson : 0;   /* where it was, over power-off (#98, question 1) */
    G.step = set.g_step < g_nsteps() ? set.g_step : 0;
    G.my_bpm = 88; G.feel_set = 0;
    for (t = 0; t < 27; t++) G.held[t] = 0;
    g_mix(0, 0, 8, 0);
    g_enter_step();
}
static void g_leave(void)
{
    int t;
    if (G.playing) kit_seq_stop();
    kit_seq_metronome(0);
    if (G.feel_set) { sq_apply(KIT_TRACK_DRUMS); G.feel_set = 0; }
    for (t = 0; t < KIT_NTRACKS; t++) { kit_track_notes_off(t); kit_track_level(t, G.saved_lv[t]); kit_track_sound(t, G.saved_e[t], G.saved_p[t]); }
    kit_reverb(G.saved_rv);
    kit_lights_off();
    G.on = 0;
}
static void g_go(int d)                         /* SELECT: the next or the previous step */
{
    int s = G.step + d;
    if (s >= g_nsteps() && G.lesson + 1 < G_OPEN_LESSONS) { G.lesson++; s = 0; }   /* on into the next lesson */
    else if (s < 0 && G.lesson) { G.lesson--; s = g_nsteps() - 1; }
    if (s < 0 || s >= g_nsteps()) return;
    G.step = s; g_enter_step();
}
static void g_note(const char *s) { G.note = s; G.note_at = kit_ms(); }

static int guided_event(const kit_event_t *e)
{
    if (e->type == KIT_EV_KEY_DOWN) { if (!G.list) { if (G.lesson == 1) g_key_down2(e->id); else if (G.lesson == 2) g_key_down3(e->id); else g_key_down(e->id, e->vel); } return 1; }
    if (e->type == KIT_EV_KEY_UP) { g_key_up(e->id); return 1; }
    if (e->type == KIT_EV_ENC) {
        int d = e->delta > 0 ? 1 : -1, i;
        if (G.list) { if (e->id == KIT_ENC_SELECT) { G.list_sel += d; G.list_sel = G.list_sel < 0 ? 0 : G.list_sel >= G_LESSONS ? G_LESSONS - 1 : G.list_sel; } return 1; }
        if (e->id == KIT_ENC_SELECT) { g_go(d); return 1; }
        if (e->id == KIT_ENC_ALGORITHM) { if (G.lesson == 1 && G.step <= T_TAPTEMPO) return 1;   /* the click's tempo is the step's, and yours is tapped */
            G.bpm += d * 2; G.bpm = G.bpm < 60 ? 60 : G.bpm > 180 ? 180 : G.bpm; kit_song_set_tempo(&g_song, G.bpm); G.bpm_moved = 1; return 1; }
        if (G.lesson == 2) {                    /* lesson 3: K1-K4 shape the groove; PRESETS a groove, a roll, the grid */
            if (e->id == KIT_ENC_PRESETS) {
                if (G.step == R_GROOVES) { const g_groove_t *gr; G.gp = (G.gp + d + G_NGROOVES) % G_NGROOVES; G.gp_seen |= (uint8_t)(1 << G.gp); gr = &G_GROOVE[G.gp];
                    g_set_knobs(gr->acc, gr->ghost, gr->swing, gr->pocket); G.bpm = gr->bpm; }
                else if (G.step == R_ROLLS) { G.roll = (G.roll + d + 4) % 4; G.roll_seen |= (uint8_t)(1 << G.roll); }
                else if (G.step == R_GRID) { G.grid = (G.grid + d + 3) % 3; G.grid_seen |= (uint8_t)(1 << G.grid); }
                else return 1;
            }
            else if (e->id == KIT_ENC_KNOB1) { G.acc += e->delta; G.acc = G.acc < 0 ? 0 : G.acc > 10 ? 10 : G.acc; }   /* each detent counts */
            else if (e->id == KIT_ENC_KNOB2) { G.ghost += e->delta; G.ghost = G.ghost < 0 ? 0 : G.ghost > 10 ? 10 : G.ghost; }
            else if (e->id == KIT_ENC_KNOB3) { G.swing += e->delta * 2; G.swing = G.swing < 50 ? 50 : G.swing > 70 ? 70 : G.swing; }
            else if (e->id == KIT_ENC_KNOB4) { G.pocket += e->delta; G.pocket = G.pocket < 0 ? 0 : G.pocket > 10 ? 10 : G.pocket; }
            else return 1;
            g_build(); return 1;
        }
        if (e->id == KIT_ENC_PRESETS) {
            if (G.lesson) return 1;
            if (G.step == GS_PARTS) { G.part = (G.part + d + G_PARTS) % G_PARTS; G.parts_seen |= (uint8_t)(1 << G.part); }
            else if (G.step >= GS_STYLES) { G.styles_on = 1; G.style = (G.style + d + G_NSTYLES) % G_NSTYLES; G.styles_seen |= (uint8_t)(1 << G.style); G.bpm = G_STYLE[G.style].bpm; }
            else return 1;
            g_build(); return 1;
        }
        for (i = 0; i < 4; i++)
            if (e->id == KIT_ENC_KNOB1 + i) { G.vol[i] += d; G.vol[i] = G.vol[i] < 0 ? 0 : G.vol[i] > 10 ? 10 : G.vol[i]; g_levels(); }
        return 1;
    }
    if (e->type == KIT_EV_BTN_DOWN) {
        if (e->id == KIT_BTN_PLAY) { G.playing = !G.playing; if (G.playing) kit_seq_play(&g_song); else kit_seq_stop(); return 1; }   /* the lesson's song */
        if (e->id == KIT_BTN_REC) {
            if (G.lesson == 0) g_note("REC comes in lesson 2");
            else if (G.lesson == 2) g_note("No REC in this lesson");
            else if (G.step < T_INTRO) g_note("REC comes at step 4");
            else G.rec_combo = 0;               /* lesson 2: REC records when let go (held, with OCT: show me, clear) */
            return 1;
        }
        if (G.lesson == 1 && G.step >= T_INTRO && (e->id == KIT_BTN_OCT_DOWN || e->id == KIT_BTN_OCT_UP) && kit_btn_held(KIT_BTN_REC)) {
            G.rec_combo = 1;
            if (e->id == KIT_BTN_OCT_UP) G.rec[0] = G.rec[1] = G.rec[2] = 0;   /* REC + OCT+: the drums start over */
            else if (T_NEED[G.step]) G.rec[G.step - T_KICK] |= T_NEED[G.step];   /* REC + OCT-: show me */
            g_build();
            if (!G.playing) { G.playing = 1; kit_seq_play(&g_song); }
            return 1;
        }
        if ((e->id == KIT_BTN_OCT_DOWN || e->id == KIT_BTN_OCT_UP) && G.step >= GS_OCT) {
            G.key += e->id == KIT_BTN_OCT_UP ? 1 : -1; G.key = G.key < -6 ? -6 : G.key > 6 ? 6 : G.key; G.key_moved = 1; g_build(); return 1; }
    }
    if (e->type == KIT_EV_BTN_UP && e->id == KIT_BTN_REC && G.lesson == 1 && G.step >= T_INTRO && !G.list) {
        if (!G.rec_combo) {                     /* REC: records, or stops recording */
            G.recording = !G.recording;
            if (G.recording && !G.playing) { G.playing = 1; kit_seq_play(&g_song); }
        }
        G.rec_combo = 0;
        return 1;
    }
    return 1;                                   /* the rest does nothing here */
}
static void guided_home_tap(void)               /* HOME tapped: the lessons; on the list, opens the one chosen */
{
    if (!G.list) { G.list = 1; G.list_sel = 0; return; }
    if (G.list_sel < G_OPEN_LESSONS) { G.list = 0; G.lesson = G.list_sel; G.step = 0; g_enter_step(); }
    else { G.list = 0; g_note("That lesson comes soon"); }
}

/* ---- the screen: layout E ---- */
static int g_wrap(int x, int y, int w, const char *s, int font, kit_color_t c, int lh, int max_lines)   /* returns the y below */
{
    char line[96], word[48];
    int n = 0, lines = 0;
    line[0] = 0;
    while (*s && lines < max_lines) {
        int k = 0;
        while (*s == ' ') s++;
        while (*s && *s != ' ' && k < 47) word[k++] = *s++;
        word[k] = 0;
        if (!k) break;
        {
            char t[96]; int i = 0, j = 0;
            while (line[i] && i < 90) { t[i] = line[i]; i++; }
            if (i) t[i++] = ' ';
            while (word[j] && i < 95) t[i++] = word[j++];
            t[i] = 0;
            if (kit_text_width(t, font) > w && line[0]) { kit_text(x, y + lines * lh, line, font, KIT_ALIGN_LEFT, c); lines++; i = 0; while (word[i]) { line[i] = word[i]; i++; } line[i] = 0; }
            else { i = 0; while (t[i]) { line[i] = t[i]; i++; } line[i] = 0; }
        }
        n++;
    }
    if (line[0] && lines < max_lines) { kit_text(x, y + lines * lh, line, font, KIT_ALIGN_LEFT, c); lines++; }
    return y + lines * lh;
}
static void g_tick_mark(int x, int y, kit_color_t c)   /* a tick, drawn (the fonts are ASCII) */
{
    int i;
    for (i = 0; i < 3; i++) { kit_line(x, y + 9 + i, x + 6, y + 15 + i, c); kit_line(x + 6, y + 15 + i, x + 17, y + 2 + i, c); }
}
static void g_draw_seq(int y0)
{
    static const char *const ROWS[6] = { "KICK", "SNARE", "HATS", "BASS", "CHORD", "MELODY" };
    int tick = G.playing ? kit_seq_tick() : -1, bar = tick >= 0 ? (tick / KIT_TICKS_PER_BAR) % 4 : 0, cur = tick >= 0 ? (tick % KIT_TICKS_PER_BAR) / G_SIXT : -1;
    int r, s, i, gx = 44, cw = 12, rh = 12;
    int focus = G.lesson ? (G.lesson == 1 && (G.step <= T_TAPTEMPO || G.step == T_DONE) ? 15 : 1)
              : G.step == GS_K1 || G.step == GS_SOLO || G.step == GS_PARTS || G.step == GS_STYLES ? 1 : G.step == GS_K2 ? 2 : G.step == GS_K3OFF || G.step == GS_K3ON || G.step == GS_KEY ? 4
              : G.step == GS_K4 || G.step == GS_MELODY ? 8 : 15;
    int drows = G.lesson == 1 && G.step >= T_KICK && G.step <= T_HATS ? 1 << (G.step - T_KICK) : 7;   /* lesson 2: the drum being recorded */
    for (r = 0; r < 6; r++) {
        int y = y0 + r * rh, trk = r < 3 ? KIT_TRACK_DRUMS : r == 3 ? KIT_TRACK_BASS : r == 4 ? KIT_TRACK_CHORDS : KIT_TRACK_MELODY;
        int lit = (focus >> (r < 3 ? 0 : r - 2)) & 1 && (r >= 3 || (drows >> r & 1));
        kit_color_t col = lit ? G_TRK_COL[r < 3 ? 0 : r - 2] : G_OFF;
        kit_text(4, y + 1, ROWS[r], KIT_FONT_TINY, KIT_ALIGN_LEFT, col);
        for (s = 0; s < 16; s++) kit_rect(gx + s * cw, y, cw - 1, rh - 2, s == cur ? KIT_RGB(45, 53, 80) : s % 4 == 0 ? KIT_RGB(27, 34, 54) : KIT_RGB(20, 26, 42));
        for (i = 0; i < g_song.count[trk]; i++) {
            const kit_song_note_t *nt = &kit_song_notes(&g_song, trk)[i];
            int b = nt->start / KIT_TICKS_PER_BAR, st = (nt->start % KIT_TICKS_PER_BAR) / G_SIXT, len = (nt->len + G_SIXT - 1) / G_SIXT, w;
            if (b != bar) continue;
            if (r < 3) {
                int pad = nt->note - KIT_DRUM_LO, row = kit_drum_group(0, pad) == 0 ? 0 : kit_drum_group(0, pad) == 1 ? 1 : 2, h = 2 + (rh - 5) * nt->vel / 127;
                if (row != r) continue;
                if (G.lesson == 2) {            /* lesson 3: where it plays, the moves drawn 2.5 times larger; a mark where the grid would put it */
                    int off = kit_seq_place(&g_song, trk, i) - (nt->start - nt->start % G_SIXT) * 16, half = kit_song_length(&g_song) * 8, dx;
                    if (off > half) off -= half * 2; else if (off < -half) off += half * 2;
                    dx = off * cw * 5 / (2 * G_SIXT * 16);
                    dx = dx < -cw ? -cw : dx > cw ? cw : dx;
                    if (dx) kit_rect(gx + st * cw + 1, y + rh - 3, 1, 2, KIT_RGB(124, 132, 168));
                    kit_rect(gx + st * cw + 1 + dx, y + rh - 3 - h, cw - 3, h, col);
                    continue;
                }
                kit_rect(gx + st * cw + 1, y + rh - 3 - h, cw - 3, h, col);
                continue;
            }
            w = len * cw - 3; if (st * cw + w > 16 * cw) w = 16 * cw - st * cw - 2;
            kit_rect(gx + st * cw + 1, y + (r == 4 ? 1 : 3), w, r == 4 ? rh - 4 : 4, col);
        }
        if (r == 4 && lit) kit_text(gx + 4, y, bar % 2 ? "F" : "Am", KIT_FONT_TINY, KIT_ALIGN_LEFT, KIT_RGB(11, 14, 24));
        if (r == 5 && g_melody_yours()) kit_text(236, y + 1, "YOU", KIT_FONT_TINY, KIT_ALIGN_RIGHT, G_TRK_COL[3]);
        if (G.lesson == 1 && r < 3) {           /* lesson 2: the outlined squares still to play; a hit kept flashes white, one not kept red */
            int need = G.step >= T_KICK && G.step <= T_HATS && r == G.step - T_KICK ? T_NEED[G.step] : 0;
            for (s = 0; s < 16; s++) if ((need >> s & 1) && !(G.rec[r] >> s & 1)) kit_rect_outline(gx + s * cw, y, cw - 1, rh - 2, 1, G_TA);
            if (G.fl_at && G.fl_d == r && kit_ms() - G.fl_at < 400) kit_rect(gx + G.fl_s * cw, y, cw - 1, rh - 2, G.fl_bad ? KIT_RGB(255, 90, 90) : G_INK);
        }
    }
    if (cur >= 0) kit_rect(gx + cur * cw + cw / 2, y0 - 2, 1, 6 * rh, G_INK);
    if (G.recording) { kit_rect(186, y0 + 72, 50, 12, KIT_RGB(224, 58, 58)); kit_rect(194, y0 + 76, 4, 4, G_INK); kit_text(202, y0 + 74, "REC", KIT_FONT_TINY, KIT_ALIGN_LEFT, G_INK); }
    for (i = 0; i < 4; i++) kit_rect(gx + i * 48, y0 + 6 * rh + 1, 46, 2, i == bar ? G_TA : KIT_RGB(42, 49, 80));
}
static void g_draw_strip3(int y)                /* lesson 3: the knobs shape the groove */
{
    static const char *const NM[4] = { "ACCENT", "GHOSTS", "SWING", "POCKET" };
    int i, want = G.step >= R_ACCENT && G.step <= R_POCKET ? G.step - R_ACCENT : -1;
    kit_rect(0, y, KIT_W, KIT_H - y, KIT_RGB(21, 26, 43));
    for (i = 0; i < 4; i++) {
        int x = 4 + i * 59, v = i == 0 ? G.acc : i == 1 ? G.ghost : i == 2 ? G.swing : G.pocket;
        char k[4] = { 'K', (char)('1' + i), 0, 0 }, val[8];
        val[0] = 0; g_cat_int(val, v); if (i == 2) g_cat(val, "%");
        if (i == want) kit_rect(x, y + 29, 55, 2, g_done() ? G_TG : G_TA);
        kit_text(x + 2, y + 2, NM[i], KIT_FONT_TINY, KIT_ALIGN_LEFT, G_TA);   /* the knob's name; under it the knob and its value */
        kit_text(x + 2, y + 13, k, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, i == want ? G_INK : G_DIMT);
        kit_text(x + 24, y + 13, val, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, G_INK);
    }
}
static void g_draw_metro(void)                  /* lesson 2: the click: four beat lamps, and where each tap fell */
{
    char b[12];
    int i, beat = G.playing && kit_seq_tick() >= 0 ? kit_seq_tick() / KIT_TICKS_PER_BEAT % 4 : -1, last = G.ntap ? G.tap_err[G.ntap - 1] : 0;
    b[0] = 0; g_fmt(b, "%d BPM", G.bpm, 0, 0);
    kit_text(120, 94, b, KIT_FONT_XSMALL, KIT_ALIGN_CENTER, G_INK);
    for (i = 0; i < 4; i++) {
        int x = 48 + i * 40;
        char n[2] = { (char)('1' + i), 0 };
        kit_rect(x, 112, 30, 22, i == beat ? (i == 0 ? G_TA : G_INK) : KIT_RGB(37, 44, 70));
        kit_text(x + 15, 118, n, KIT_FONT_XSMALL, KIT_ALIGN_CENTER, i == beat ? KIT_RGB(14, 18, 32) : KIT_RGB(124, 132, 168));
    }
    kit_rect(20, 150, 200, 1, KIT_RGB(74, 82, 118));
    kit_rect(120, 144, 1, 13, G_TG);
    kit_text(22, 160, "EARLY", KIT_FONT_TINY, KIT_ALIGN_LEFT, G_DIMT);
    kit_text(218, 160, "LATE", KIT_FONT_TINY, KIT_ALIGN_RIGHT, G_DIMT);
    for (i = 0; i < G.ntap; i++) {
        int e = G.tap_err[i], x = 120 + (e < -95 ? -95 : e > 95 ? 95 : e), ok = e > -60 && e < 60;
        kit_rect(x - 1, 144, 3, 13, i == G.ntap - 1 ? (ok ? G_TG : G_TR) : KIT_RGB(124, 132, 168));
    }
    if (G.tap_at && kit_ms() - G.tap_at < 1000) {
        int ok = last > -60 && last < 60;
        kit_text(120, 172, last > -30 && last < 30 ? "ON TIME!" : ok ? "CLOSE" : last < 0 ? "EARLY" : "LATE", KIT_FONT_SMALL, KIT_ALIGN_CENTER, ok ? G_TG : KIT_RGB(255, 154, 122));
    }
    b[0] = 0; g_fmt(b, "%d/%d", g_min(G.taps_good, 8), 8, 0);
    kit_text(232, 192, b, KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, G_DIMT);
}
static void g_draw_strip(int y)
{
    static const char *const NAMES[4] = { "DRUMS", "BASS", "CHORDS", "MELODY" };
    int i, want = G.lesson ? -1 : G.step == GS_K1 ? 0 : G.step == GS_K2 ? 1 : G.step == GS_K3OFF || G.step == GS_K3ON ? 2 : G.step == GS_K4 ? 3 : -1;
    kit_rect(0, y, KIT_W, KIT_H - y, KIT_RGB(21, 26, 43));
    for (i = 0; i < 4; i++) {
        int x = 4 + i * 59, v = G.vol[i], on = i == want;
        char k[4] = { 'K', (char)('1' + i), 0, 0 };
        if (i == 3 && g_melody_yours()) v = 10;
        if (on) kit_rect(x, y + 29, 55, 2, g_done() ? G_TG : G_TA);
        kit_text(x + 2, y + 2, k, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, on ? G_INK : G_DIMT);   /* K1 and its level; the track under */
        kit_rect(x + 22, y + 6, 30, 5, KIT_RGB(10, 13, 22)); kit_rect(x + 22, y + 6, 3 * v, 5, v ? G_TRK_COL[i] : G_OFF);
        kit_text(x + 2, y + 16, i == 3 && g_melody_yours() ? "YOU" : NAMES[i], KIT_FONT_TINY, KIT_ALIGN_LEFT, v ? G_TRK_COL[i] : G_OFF);
    }
}
static void g_draw_list(void)
{
    int i;
    kit_clear(KIT_RGB(11, 14, 24));
    kit_rect(0, 0, KIT_W, 2, MODE_COL);
    kit_text(120, 8, "LESSONS", KIT_FONT_SMALL, KIT_ALIGN_CENTER, G_INK);
    for (i = 0; i < 6; i++) {
        int li = G.list_sel < 6 ? i : G.list_sel - 5 + i, y = 32 + i * 32, sel = li == G.list_sel;
        char num[3] = { (char)('1' + li), 0, 0 };
        kit_rect(8, y, 224, 28, sel ? KIT_RGB(29, 35, 53) : KIT_RGB(18, 23, 37));
        if (sel) kit_rect(8, y, 3, 28, G_TA);
        kit_text(24, y + 6, num, KIT_FONT_SMALL, KIT_ALIGN_CENTER, sel ? G_TA : G_DIMT);
        kit_text(40, y + 2, G_TITLES[li], KIT_FONT_XSMALL, KIT_ALIGN_LEFT, li < G_OPEN_LESSONS ? G_INK : G_DIMT);
        if (li < G_OPEN_LESSONS) {
            char t[24]; t[0] = 0; g_cat_int(t, G_NSTEPS[li]); g_cat(t, set.g_stars >> li & 1 ? " steps   DONE" : " steps");
            kit_text(40, y + 16, t, KIT_FONT_TINY, KIT_ALIGN_LEFT, G_DIMT);
            if (li == G.lesson && !(set.g_stars >> li & 1)) kit_text(226, y + 16, "HERE", KIT_FONT_TINY, KIT_ALIGN_RIGHT, G_TG);
        } else kit_text(40, y + 16, "coming soon", KIT_FONT_TINY, KIT_ALIGN_LEFT, G_DIMT);
    }
    kit_rect(0, 228, KIT_W, 12, KIT_RGB(21, 26, 43));
    kit_text(120, 229, "SELECT choose   HOME open", KIT_FONT_TINY, KIT_ALIGN_CENTER, G_DIMT);
}
static void g_draw(uint32_t now)
{
    char big[48], detail[96], top[40], st[8], words[200];
    int done = g_done(), y, warn = G.out_at && now - G.out_at < 2000, note = G.note && now - G.note_at < 2500, last = g_last();
    kit_color_t col;
    if (G.list) { g_draw_list(); return; }
    kit_clear(KIT_RGB(11, 14, 24));
    kit_rect(0, 0, KIT_W, 2, MODE_COL);
    top[0] = 0; g_cat_int(top, G.lesson + 1); g_cat(top, "  "); g_cat(top, G_TITLES[G.lesson]);
    st[0] = 0; g_cat_int(st, G.step + 1); g_cat(st, " / "); g_cat_int(st, g_nsteps());
    kit_text(8, 5, top, KIT_FONT_TINY, KIT_ALIGN_LEFT, G_DIMT);
    kit_text(232, 5, st, KIT_FONT_TINY, KIT_ALIGN_RIGHT, G_DIMT);
    g_todo(big, detail);
    if (warn) { big[0] = detail[0] = 0; g_cat(big, kit_note_name(G.out_note, 0)); g_cat(big, ": not in the key"); g_cat(detail, "It rubs: stay on the lit keys."); col = G_TR; }
    else if (note) { big[0] = detail[0] = 0; g_cat(big, G.note); col = G_TR; }
    else if (done && !last) { big[0] = 0; g_cat(big, "Done!"); detail[0] = 0; g_cat(detail, "SELECT > the next step."); col = G_TG; }
    else col = last && done ? G_TG : G_TA;
    /* what to do: 24 px when it fits, else 16 px on two lines (R-233) */
    {
        int bx = done && !warn && !note && !last ? 36 : 12;   /* room for the tick */
        if (kit_text_width(big, KIT_FONT_MEDIUM) <= 234 - bx) { kit_text(bx, 20, big, KIT_FONT_MEDIUM, KIT_ALIGN_LEFT, col); y = 50; }
        else y = g_wrap(bx, 22, 234 - bx, big, KIT_FONT_SMALL, col, 18, 2) + 4;
    }
    kit_rect(0, 20, 4, y - 24, col);
    if (done && !warn && !note && !last) g_tick_mark(12, 25, G_TG);
    if (detail[0]) y = g_wrap(12, y, 220, detail, KIT_FONT_XSMALL, G_INK, 15, 2);
    words[0] = 0; g_cat(words, G.lesson == 1 ? T_WORDS[G.step] : G.lesson == 2 ? R_WORDS[G.step] : G_WORDS[G.step]);
    if (G.lesson == 2 && G.step == R_GROOVES) { g_cat(words, " "); g_cat(words, G_GROOVE[G.gp].tip); }
    g_wrap(12, y, 220, words, KIT_FONT_XSMALL, G_DIMT, 15, (112 - y) / 15 > 0 ? (112 - y) / 15 : 1);
    if (G.lesson == 1 && G.step <= T_TAP116) { g_draw_metro(); g_draw_strip(210); return; }
    g_draw_seq(120);
    {
        char info[48]; info[0] = 0;
        g_cat_int(info, G.bpm); g_cat(info, " BPM   "); g_cat(info, kit_note_name(57 + G.key, 0)); g_cat(info, " MIN   ");
        g_cat(info, G.lesson == 1 ? "YOUR BEAT" : G.lesson == 2 ? (G.step == R_GROOVES ? G_GROOVE[G.gp].name : "GROOVE") : g_drums()->name);
        kit_text(8, 196, info, KIT_FONT_TINY, KIT_ALIGN_LEFT, G_DIMT);
    }
    if (G.lesson == 2) g_draw_strip3(210); else g_draw_strip(210);
}
static void g_lights(void)
{
    int k;
    for (k = 0; k < 27; k++) {
        int n = KIT_DRUM_LO + k, lv = KIT_LIGHT_OFF;
        if (G.list) lv = KIT_LIGHT_OFF;
        else if (G.lesson == 1) lv = G.step >= T_INTRO && g_drum_key(n) ? KIT_LIGHT_ON : KIT_LIGHT_OFF;   /* lesson 2: the three drum keys */
        else if (G.lesson == 2) lv = G.step == R_GRID && g_drum_key(n) == 'h' ? KIT_LIGHT_ON : KIT_LIGHT_OFF;
        else if (G.step == GS_SOLO) lv = g_drum_key(n) ? KIT_LIGHT_ON : KIT_LIGHT_OFF;
        else if (G.step == GS_KEY || G.step == GS_OCT) lv = g_is_home(n) ? KIT_LIGHT_ON : g_scale_has(n) ? KIT_LIGHT_DIM : KIT_LIGHT_OFF;
        else if (G.step >= GS_MELODY) lv = g_scale_has(n) ? KIT_LIGHT_ON : KIT_LIGHT_OFF;
        if (G.held[k]) lv = KIT_LIGHT_ON;
        kit_key_light(k, lv);
    }
    kit_btn_light(KIT_BTN_PLAY, G.playing ? KIT_LIGHT_ON : KIT_LIGHT_OFF);
    kit_btn_light(KIT_BTN_REC, G.recording ? KIT_LIGHT_ON : KIT_LIGHT_OFF);
}
static void guided_frame(uint32_t now)
{
    int done;
    if (!G.on) g_enter();
    if (G.playing && !kit_seq_playing()) G.playing = 0;
    if (G.lesson == 1 && G.playing && G.step >= T_INTRO && G.step <= T_FREE && kit_btn_held(KIT_BTN_EDIT)) {   /* EDIT + a drum key: its hits vanish as the line passes */
        int tk = kit_seq_tick(), cur = tk >= 0 ? tk % KIT_TICKS_PER_BAR / G_SIXT : -1, d;
        if (cur >= 0 && cur != G.last_cur) {
            int nx = (cur + 1) % 16;            /* just before it sounds */
            for (d = 0; d < 3; d++)
                if (G.held[(d == 0 ? 60 : d == 1 ? 62 : 64) - KIT_DRUM_LO] && (G.rec[d] >> nx & 1)) {
                    G.rec[d] &= (uint16_t)~(1u << nx); G.erased++; G.fl_d = d; G.fl_s = nx; G.fl_bad = 0; G.fl_at = now; g_build();
                }
        }
        G.last_cur = cur;
    } else G.last_cur = -1;
    if (G.lesson == 2 && G.step == R_FILL && G.playing) {   /* bar 4 heard: a fill */
        int tk = kit_seq_tick(), bar = tk >= 0 ? tk / KIT_TICKS_PER_BAR % 4 : -1;
        if (bar == 3 && G.last_bar != 3) G.fills++;
        G.last_bar = bar;
    }
    done = g_done();
    if (done && !G.was_done && !g_last()) { kit_click(1, 10); G.chime_at = now + 110; }   /* done: a chime, two notes (R-220) */
    if (G.chime_at && (int32_t)(now - G.chime_at) >= 0) { kit_click(1, 10); G.chime_at = 0; }
    G.was_done = done;
    if (g_last() && done && !(set.g_stars >> G.lesson & 1)) { set.g_stars |= (uint8_t)(1 << G.lesson); settings_save(); }   /* a lesson done */
    g_draw(now);
    g_lights();
}
