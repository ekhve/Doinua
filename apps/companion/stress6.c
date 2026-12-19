/* SPDX-License-Identifier: GPL-3.0-only */
/* stress6.c: the six-track stress song (#166, D-296), in the factory-only build companion-stress only (FM1_FEAT_STRESS6).
 * At power-on it puts the heaviest synths on all six of the kit's tracks and plays a dense two-bar song on them, looping,
 * with every track sending to the effects, so factory/cpu_six.py can measure the interrupts while six tracks play.
 * The owner, 2026-12-19: "The stress tests for load should be with a dense song, i am mostly worried about synths more
 * than samples". app.c includes it; the app itself still shows four tracks, the song plays straight on the kit. */
static kit_song_t stress_song;
#ifndef STRESS6_MASK
#define STRESS6_MASK 0x3F          /* the tracks that play (bit t: track t); fewer to find which costs what */
#endif

static void stress_add(int t, int start, int len, int note, int vel)
{
    if (STRESS6_MASK >> t & 1) kit_song_add(&stress_song, t, start, len, note, vel);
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

static void stress6_start(void)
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
        for (k = 0; k < 4; k++) stress_chord(KIT_TRACK_6, b0 + k * SQ + SS, SS * 2, root + 19, 3, 85);   /* VA stabs */
    }
    kit_seq_play(&stress_song);
}
