/* SPDX-License-Identifier: GPL-3.0-only */
/* stress6.c: the six-track stress song (#166, D-296), in the factory-only build companion-stress only (FM1_FEAT_STRESS6).
 * At power-on it puts the heaviest synths on all six of the kit's tracks and plays a dense two-bar song on them, looping,
 * with every track sending to the effects, so factory/cpu_six.py can measure the interrupts while six tracks play.
 * The owner, 2026-12-19: "The stress tests for load should be with a dense song, i am mostly worried about synths more
 * than samples". app.c includes it; the app itself still shows four tracks, the song plays straight on the kit. */
static kit_song_t stress_song __attribute__((section(".noinit")));   /* (Studio has no RAM to spare: the factory build only, D-432) */
#ifndef STRESS6_MASK
#define STRESS6_MASK 0x3F          /* the tracks that play (bit t: track t); fewer to find which costs what */
#endif

static unsigned stress_mask = STRESS6_MASK;       /* the tracks that play: scenes 7..12 one track alone, 13 none */
static void stress_add(int t, int start, int len, int note, int vel)
{
    if (stress_mask >> t & 1) kit_song_add(&stress_song, t, start, len, note, vel);
}

static int stress_find(int engine, const char *name)   /* the preset of that name (any case), else the first */
{
    int p, n = kit_preset_count(engine), i;
    for (p = 0; p < n; p++) {
        const char *a = kit_preset_name(engine, p);
        for (i = 0; a && a[i] && name[i]; i++) {
            char x = a[i], y = name[i];
            if (x >= 'a' && x <= 'z') x = (char)(x - 32);
            if (y >= 'a' && y <= 'z') y = (char)(y - 32);
            if (x != y) break;
        }
        if (a && !name[i] && !a[i]) return p;
    }
    return 0;
}

static void stress_chord(int t, int start, int len, int root, int n, int vel)
{
    static const int8_t IV[4] = { 0, 7, 12, 16 };
    int i;
    for (i = 0; i < n; i++) stress_add(t, start, len, root + IV[i], vel);
}

/* The scenes (the owner, 2026-12-28: "a full performance check again of all flows and functions ... 6 track busy with
 * samples, vocoder, scratch, fx chain, glitch"): PRESETS turned n clicks (a key script: T:e6:+n) plays scene n from
 * then on, the same song. 0 the synths (as before); 1 samples: the USER kit's drums, TRAP's on track 6, Grain's SOFT
 * CHORDS held on track 5; 2 the vocoder singing the melody (Saw Chords) with the USER kit; 3 a SCRATCH track (AHHH)
 * scratching 8ths on track 6; 4 the FX chain on scene 0, as MIX FX CHAIN sets it: CRUSH, the filter and PAN on every
 * track, the drums' PUNCH and COLOR, DUCK from the kick on chords and bass, every send up, the chorus (MULTI) and the
 * delay (TAPE) busy; 5 GLITCH on every track of scene 4 (a pattern of the moves
 * that cost most); 6 everything at once: scene 2's vocoder, 1's samples and Grain, 4's FX chain and 5's GLITCH */

static void stress6_song(void);
static void stress6_scene(int n)
{
    if (n < 0) n = 0;
    if (n > 13) n = 13;
    kit_seq_stop();
    {                                           /* what another scene turned on, off (a turn of n clicks comes as a few) */
        static const kit_dirt_t clean = { 0, 0, 0 };
        static const kit_drum_fx_t dry = { 0, 0, 0, 0, 0, 0, 0, 0 };
        int k;
        if (vp_track >= 0) vp_stop(vp_track);
        set.role[KIT_TRACK_6] = ROLE_MELODY; sp_track = -1; sp_sync();
        gp_clear(); gp_apply_pattern(); gp_sync();
        for (k = 0; k < KIT_NTRACKS; k++) {
            kit_track_dirt(k, &clean); kit_track_mix_filter(k, 127, 0); kit_track_pan(k, 0);
            kit_track_duck(k, 0, -1, -1); kit_drum_fx(k, &dry);
        }
    }
    stress_scene = n;
    stress_mask = n >= 13 ? 0u : n >= 7 ? 1u << (n - 7) : STRESS6_MASK;
    stress6_song();
}
static void stress6_start(void) { stress6_song(); }
static void stress6_extras(void)
{
    int sc = stress_scene >= 7 ? 0 : stress_scene, k;
    int samples = sc == 1 || sc == 6, fx = sc >= 4, glitch = sc >= 5, voc = sc == 2 || sc == 6, scr = sc == 3;
    if (samples) {
        kit_track_sound(KIT_TRACK_DRUMS, KIT_ENGINE_DRUMS, KIT_DRUM_USER);
        kit_track_sound(KIT_TRACK_6, KIT_ENGINE_DRUMS, KIT_DRUM_TRAP);
        kit_track_sound(KIT_TRACK_5, KIT_ENGINE_GRAIN, 0);
        kit_track_grain_factory(KIT_TRACK_5, 0);
    }
    if (voc) {
        kit_track_sound(KIT_TRACK_DRUMS, KIT_ENGINE_DRUMS, KIT_DRUM_USER);
        vp_start(KIT_TRACK_MELODY, 0);          /* the VOCODER group's first sound, the factory AHHH */
    }
    if (scr) {
        kit_track_sound(KIT_TRACK_DRUMS, KIT_ENGINE_DRUMS, KIT_DRUM_USER);
        set.role[KIT_TRACK_6] = ROLE_SCRATCH;
        sp_track = KIT_TRACK_6; sp_ahhh = 1;
        sp_sync();
        kit_scratch_set(&sp_set);
    }
    if (fx) {
        static const kit_fx_t bus = { 2, 90, 70, 2, 60, 90, 90 };   /* MULTI chorus, TAPE delay, long feedback */
        static const kit_dirt_t dirt = { 60, 60, 90 };
        static const kit_drum_fx_t dfx = { 70, 1, 60, 1, 50, 40, 50, 40 };   /* PUNCH and COLOR, every amount up */
        for (k = 0; k < KIT_NTRACKS; k++) {     /* the FX CHAIN's inserts (mixchain.c): CRUSH, the filter, PAN */
            kit_track_dirt(k, &dirt);
            kit_track_mix_filter(k, 70, 60);
            kit_track_pan(k, k & 1 ? 30 : -30);
        }
        kit_drum_fx(KIT_TRACK_DRUMS, &dfx);
        if (samples) kit_drum_fx(KIT_TRACK_6, &dfx);
        kit_track_duck(KIT_TRACK_CHORDS, 70, KIT_TRACK_DRUMS, KIT_DRUM_LO);
        kit_track_duck(KIT_TRACK_BASS, 70, KIT_TRACK_DRUMS, KIT_DRUM_LO);
        kit_fx_bus(&bus);
        for (k = 0; k < KIT_NTRACKS; k++) kit_track_sends(k, 60, 80, 80, 80);
    }
    if (glitch) {
        static const uint8_t MV[16] = { KIT_GL_X8, KIT_GL_GRAIN, KIT_GL_REVERSE, KIT_GL_MP3, KIT_GL_CRUSH, KIT_GL_BAND,
                                        KIT_GL_LOWPASS, KIT_GL_SHUFFLE, KIT_GL_X4, KIT_GL_OCT_UP, KIT_GL_GATE, KIT_GL_STOP,
                                        KIT_GL_X3, KIT_GL_DOWN, KIT_GL_OCT_DOWN, KIT_GL_X2 };
        for (k = 0; k < 16; k++) { gp_pat[k].move = MV[k]; gp_pat[k].arg = (uint8_t)(MV[k] == KIT_GL_BAND ? 1 : k); }
        gp_tracks = (1u << KIT_NTRACKS) - 1u;
        gp_apply_pattern();
        gp_sync();
    }
}
static void stress6_report(void)                /* what the scene turned on, in the log (the checks read it) */
{
    char b[64];
    int i = 0, t;
    const char *h = "stress scene ";
    while (*h) b[i++] = *h++;
    b[i++] = (char)('0' + stress_scene);
    b[i++] = ' '; b[i++] = 'v'; b[i++] = (char)('0' + kit_vocoder_track_of() + 1);
    b[i++] = ' '; b[i++] = 's'; b[i++] = (char)('0' + kit_scratch_track_of() + 1);
    b[i++] = ' '; b[i++] = 'g';
    for (t = 0; t < KIT_NTRACKS; t++) b[i++] = (char)('0' + (kit_glitch_tracks_of() >> t & 1u));
    b[i++] = ' '; b[i++] = 'e';
    for (t = 0; t < KIT_NTRACKS; t++) { int e = kit_track_engine(t); b[i++] = (char)(e < 10 ? '0' + e : 'A' + e - 10); }
    b[i] = 0;
    kit_log(b);
}
static void stress6_song(void)
{
    const int SB = KIT_TICKS_PER_BAR, SQ = KIT_TICKS_PER_BEAT, SS = KIT_TICKS_PER_BEAT / 4;
    int bar, k;
    kit_song_init(&stress_song, 120, 2);
    stress_song.key_auto = 0;
    kit_track_sound(KIT_TRACK_CHORDS, KIT_ENGINE_JUNO, 0);
    kit_track_sound(KIT_TRACK_BASS, KIT_ENGINE_BS2, 0);
    kit_track_sound(KIT_TRACK_MELODY, KIT_ENGINE_OBERVAVE, stress_find(KIT_ENGINE_OBERVAVE, "UNISON LD"));
    kit_track_sound(KIT_TRACK_DRUMS, KIT_ENGINE_DRUMS, 0);
    kit_track_sound(KIT_TRACK_5, KIT_ENGINE_FMINI, stress_find(KIT_ENGINE_FMINI, "SPACE DRONE"));
    kit_track_sound(KIT_TRACK_6, KIT_ENGINE_CF_VA, 0);
    for (k = 0; k < KIT_TRACK_6 + 1; k++) kit_track_sends(k, 20, 40, 40, 60);
    kit_reverb(60);
    if (stress_scene >= 7) {                    /* a track alone, dry: its engine's own time (the voices' budget, D-432) */
        for (k = 0; k < KIT_TRACK_6 + 1; k++) kit_track_sends(k, 0, 0, 0, 0);
        kit_reverb(0);
    }
    stress6_extras();
    for (bar = 0; bar < 2; bar++) {
        int b0 = bar * SB, root = bar ? 45 : 48;
        stress_chord(KIT_TRACK_CHORDS, b0, SB / 2, root + 12, 3, 90);                 /* Juno: a chord a half bar */
        stress_chord(KIT_TRACK_CHORDS, b0 + SB / 2, SB / 2, root + 12, 3, 90);
        for (k = 0; k < 16; k++) {
            stress_add(KIT_TRACK_BASS, b0 + k * SS, SS, root - 12 + (k % 4 == 3 ? 7 : 0), 100);   /* 16ths */
            stress_add(KIT_TRACK_DRUMS, b0 + k * SS, SS, KIT_DRUM_LO + 1, 80);                   /* hats */
            if (k % 4 == 0) stress_add(KIT_TRACK_DRUMS, b0 + k * SS, SS, KIT_DRUM_LO, 110);       /* kick */
            if (k % 8 == 4) stress_add(KIT_TRACK_DRUMS, b0 + k * SS, SS, KIT_DRUM_LO + 2, 100);   /* snare */
        }
        for (k = 0; k < 8; k++)                                                        /* OberVave: two-note 8ths */
            stress_chord(KIT_TRACK_MELODY, b0 + k * 2 * SS, 2 * SS, root + 24 + (k & 3) * 2, 2, 95);
        stress_chord(KIT_TRACK_5, b0, SB, root, 2, 80);                                /* FMini: a held drone */
        if (stress_scene == 3)                                                         /* the turntable: 8ths */
            for (k = 0; k < 8; k++) stress_add(KIT_TRACK_6, b0 + k * 2 * SS, SS, 61 + (k % 5) * 2, 100);
        else if (stress_scene == 1 || stress_scene == 6)                               /* TRAP: 808 and hats */
            for (k = 0; k < 16; k++) stress_add(KIT_TRACK_6, b0 + k * SS, SS, KIT_DRUM_LO + (k % 4 ? 1 : 0), 100);
        else for (k = 0; k < 4; k++) stress_chord(KIT_TRACK_6, b0 + k * SQ + SS, SS * 2, root + 19, 3, 85);   /* VA stabs */
    }
    kit_seq_play(&stress_song);
    stress6_report();
}

#if FM1_FEAT_TEST
/* The TEST firmware (#407, D-434, docs/labs/test-firmware-lab.html): SETUP SYSTEM's K3 SCENE plays one of the busy scenes
 * (0..6) on all six tracks at once; it then holds the FM-1 until power-off, and the song is not kept meanwhile (app.c),
 * so the owner's own song in flash is never touched. Below Cores, the budget's counters, for a scene or the own song. */
static const char *const TEST_NAMES[7] = { "SYNTHS", "SAMPLES", "VOCODER", "SCRATCH", "FX CHAIN", "FX+GLITCH", "ALL" };
static void test_scene_knob(int d)
{
    int v = test_scene;
    clampi(&v, d, test_on() ? 0 : -1, 6);       /* once a scene plays, there is no going back but power-off */
    if (v == test_scene || v < 0) return;
    test_scene = v;
    stress6_scene(v);
}
static void test_draw(void)
{
    char s[24], *d;
    uint32_t lost = kit_notes_lost(), late = kit_audio_late();
    int est = kit_budget_mix();
    card(2, "SCENE", test_on() ? TEST_NAMES[test_scene] : "-", test_on());
    d = cat_int(s, kit_voices_used());
    cat_int(cat(d, " of "), KIT_NVOICES);
    row(116, "Voices", s, 0);
    cat_int(s, (int)lost);
    row(134, "Notes lost", s, lost != 0);
    cat_int(s, (int)late);
    row(152, "Late audio", s, late != 0);
    cat(cat_int(s, (est + 5) / 10), " %");
    row(170, "Estimate", s, est > KIT_CPU_LIMIT * 10);
    if (test_on()) kit_text(KIT_W / 2, 187, "Power off to get your song back", KIT_FONT_TINY, KIT_ALIGN_CENTER, MUTED);
}
#endif

static void stress6_frame(uint32_t now_ms)      /* each second, in the log: the voices taken or notes dropped so far */
{
    static uint32_t next = 1000;
    char b[80], *d;
    if (now_ms < next) return;
    next = now_ms - now_ms % 1000 + 1000;
    d = cat_int(cat(b, "stolen "), (int)kit_voices_stolen());
#if FM1_FEAT_TEST                               /* and the TEST firmware's counters, for the log page (#408) */
    d = cat_int(cat(d, " test scene "), test_scene);
    d = cat_int(cat(d, " voices "), kit_voices_used());
    d = cat_int(cat(d, " lost "), (int)kit_notes_lost());
    d = cat_int(cat(d, " late "), (int)kit_audio_late());
    d = cat_int(cat(d, " est "), kit_budget_mix());
    cat_int(cat(d, " cores "), kit_cores());
#else
    (void)d;
#endif
    kit_log(b);
}
