/* SPDX-License-Identifier: GPL-3.0-only */
/* stress37.c: stress6.c's song for the SMK-37 (D-495), in the factory-only build companion-smk37stress: the same dense
 * two bars on all six tracks, looping, with the sounds this version has. factory/cpu.py's sweep of them says which cost
 * most: FULL ORGAN, SPACE DRONE, MIDNIGHT ST, ALIEN CHOIR and SUNSET PAD. PRESETS turned n clicks is scene n: 0 these
 * synths and the 808 kit, every track to the effects; 1 the same with the whole FX chain on every track; 2 two kits and
 * the USER samples with the FX chain; 3 a song as a player makes one (string chords, bass, lead, drums, reverb); 4 none;
 * and with the synths of D-498: 5 their heaviest sounds (an engine each), 6 the same with the FX chain, 7 a player's song,
 * 8 a player's song on all six tracks */
static kit_song_t stress_song __attribute__((section(".noinit")));

static int stress_named(const char *name, int *engine)  /* the first preset of that name in any engine */
{
    int e, p, i;
    for (e = 0; e < kit_engine_count(); e++)
        for (p = 0; p < kit_preset_count(e); p++) {
            const char *a = kit_preset_name(e, p);
            for (i = 0; a && a[i] && a[i] == name[i]; i++) { }
            if (a && !a[i] && !name[i]) { *engine = e; return p; }
        }
    return -1;
}

static void stress_put(int t, const char *name)
{
    int e = 0, p = stress_named(name, &e);
    if (p < 0) kit_log(name);                    /* (the gate looks for this: a sound renamed is not a lighter test) */
    kit_track_sound(t, p < 0 ? KIT_ENGINE_BASIC : e, p < 0 ? 0 : p);
}

static void stress_chord(int t, int start, int len, int root, int n, int vel)
{
    static const int8_t IV[4] = { 0, 7, 12, 16 };
    int i;
    for (i = 0; i < n; i++) kit_song_add(&stress_song, t, start, len, root + IV[i], vel);
}

static void stress6_scene(int n)
{
    static const kit_dirt_t clean = { 0, 0, 0 }, dirt = { 60, 60, 90 };
    static const kit_drum_fx_t dry = { 0, 0, 0, 0, 0, 0, 0, 0 }, dfx = { 70, 1, 60, 1, 50, 40, 50, 40 };
    static const kit_fx_t bus = { 2, 90, 70, 2, 60, 90, 90 };          /* stress6.c's: MULTI chorus, TAPE delay */
    const int SB = KIT_TICKS_PER_BAR, SQ = KIT_TICKS_PER_BEAT, SS = SQ / 4;
    int bar, k, chain, heavy;
    char b[] = "stress scene 0";
    if (n < 0) n = 0;
    if (n > 8) n = 8;
    stress_scene = n;
    chain = n == 1 || n == 2 || n == 6;
    heavy = n < 3 || n == 5 || n == 6;
    kit_seq_stop();
    kit_song_init(&stress_song, 120, 2);
    stress_song.key_auto = 0;
    if (n >= 5) {
        stress_put(KIT_TRACK_CHORDS, heavy || n == 8 ? "CLOUD PAD" : "Synth Pad");
        stress_put(KIT_TRACK_BASS, "TXISTU");
        stress_put(KIT_TRACK_MELODY, heavy ? "NEON PAD" : "Soft Reed");
        stress_put(KIT_TRACK_5, "CHOIR HYMN");
        stress_put(KIT_TRACK_6, n == 8 ? "NEON PAD" : "Synth Pad");
    } else {
        stress_put(KIT_TRACK_CHORDS, heavy ? "FULL ORGAN" : "STRINGS");
        stress_put(KIT_TRACK_BASS, heavy ? "MIDNIGHT ST" : "TAURUS PEDAL");
        stress_put(KIT_TRACK_MELODY, heavy ? "ALIEN CHOIR" : "CLAV SOFT");
        stress_put(KIT_TRACK_5, "SPACE DRONE");
        stress_put(KIT_TRACK_6, "SUNSET PAD");
    }
    kit_track_sound(KIT_TRACK_DRUMS, KIT_ENGINE_DRUMS, n == 2 ? KIT_DRUM_USER : 1);   /* 1: the 808, the heaviest kit */
    if (n == 2) kit_track_sound(KIT_TRACK_6, KIT_ENGINE_DRUMS, KIT_DRUM_TRAP);
    for (k = 0; k < KIT_NTRACKS; k++) {
        kit_track_dirt(k, chain ? &dirt : &clean);
        kit_track_mix_filter(k, chain ? 70 : 127, chain ? 60 : 0);
        kit_track_pan(k, !chain ? 0 : k & 1 ? 30 : -30);
        kit_drum_fx(k, chain && (k == KIT_TRACK_DRUMS || (n == 2 && k == KIT_TRACK_6)) ? &dfx : &dry);
        kit_track_duck(k, chain && (k == KIT_TRACK_CHORDS || k == KIT_TRACK_BASS) ? 70 : 0, chain ? KIT_TRACK_DRUMS : -1, chain ? KIT_DRUM_LO : -1);
        if (chain) kit_track_sends(k, 60, 80, 80, 80);
        else if (heavy) kit_track_sends(k, 20, 40, 40, 60);
        else kit_track_sends(k, 0, 0, 0, 40);
    }
    kit_reverb(n == 4 ? 0 : 60);
    if (chain) kit_fx_bus(&bus);
    for (bar = 0; bar < 2 && n != 4; bar++) {
        int b0 = bar * SB, root = bar ? 45 : 48;
        for (k = 0; k < 2; k++) stress_chord(KIT_TRACK_CHORDS, b0 + k * SB / 2, SB / 2, root + 12, 3, 90);
        for (k = 0; k < 16; k += heavy ? 1 : 2) {
            kit_song_add(&stress_song, KIT_TRACK_BASS, b0 + k * SS, SS, root - 12 + (k % 4 == 3 ? 7 : 0), 100);
            kit_song_add(&stress_song, KIT_TRACK_DRUMS, b0 + k * SS, SS, KIT_DRUM_LO + 1, 80);
            if (k % 4 == 0) kit_song_add(&stress_song, KIT_TRACK_DRUMS, b0 + k * SS, SS, KIT_DRUM_LO, 110);
            if (k % 8 == 4) kit_song_add(&stress_song, KIT_TRACK_DRUMS, b0 + k * SS, SS, KIT_DRUM_LO + 2, 100);
        }
        for (k = 0; k < 8; k++) stress_chord(KIT_TRACK_MELODY, b0 + k * 2 * SS, 2 * SS, root + 24 + (k & 3) * 2, heavy ? 2 : 1, 95);
        if (n == 8) {
            kit_song_add(&stress_song, KIT_TRACK_5, b0, SB, root, 80);
            for (k = 0; k < 2; k++) kit_song_add(&stress_song, KIT_TRACK_6, b0 + k * SB / 2, SQ, root + 19 + k * 5, 85);
        }
        if (!heavy) continue;                                          /* scenes 3 and 7: four tracks */
        stress_chord(KIT_TRACK_5, b0, SB, root, 2, 80);
        if (n == 2) for (k = 0; k < 16; k++) kit_song_add(&stress_song, KIT_TRACK_6, b0 + k * SS, SS, KIT_DRUM_LO + (k % 4 ? 1 : 0), 100);
        else for (k = 0; k < 4; k++) stress_chord(KIT_TRACK_6, b0 + k * SQ + SS, SS * 2, root + 19, 3, 85);
    }
    if (n != 4) kit_seq_play(&stress_song);
    b[13] = (char)('0' + n);
    kit_log(b);
}
static void stress6_start(void) { stress6_scene(0); }

static void stress6_frame(uint32_t now_ms)      /* each second, in the log: the voices taken or notes dropped so far */
{
    static uint32_t next = 1000;
    char b[80], *d;
    if (now_ms < next) return;
    next = now_ms - now_ms % 1000 + 1000;
    d = cat_int(cat(b, "stolen "), (int)kit_voices_stolen());
    d = cat_int(cat(d, " voices "), kit_voices_used());
    d = cat_int(cat(d, " lost "), (int)kit_notes_lost());
    cat_int(cat(d, " est "), kit_budget_mix());
    kit_log(b);
}
