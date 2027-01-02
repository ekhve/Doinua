/* SPDX-License-Identifier: GPL-3.0-only
 * GLO held: the help of the screen on show, one entry a screen (R-461), each fitting the screen (R-460). Each fits the screen: at most HELP_LINES
 * lines, each at most HELP_W pixels wide in the help's font (factory/unit/test_gfx_help.c measures them). */
#ifndef COMPANION_HELP_H
#define COMPANION_HELP_H

#define HELP_LINES 10
#define HELP_W 224

typedef struct { const char *title; const char *lines[HELP_LINES]; } help_t;

#if FM1_FEAT_SHUFFLE
#define SH_HELP(s) s
#else
#define SH_HELP(s)
#endif
enum {
    HP_KEYS = 0, HP_SONG, HP_TRACKS, HP_MIDI, HP_SYSTEM, HP_USB,
    HP_SQ_SONG, HP_SQ_SEQ, HP_SQ_STEPS, HP_SQ_TRACK, HP_REC, HP_FX, HP_EDIT, HP_ARP, HP_ARP_DRUMS,
    HP_CH_FREE, HP_CH_KEY, HP_CH_SHAPES, HP_CH_PADS, HP_CH_IDEAS, HP_CH_AUTO,
    HP_BASS_PLAY, HP_BASS_IDEAS, HP_BASS_AUTO, HP_MEL_PLAY, HP_MEL_IDEAS, HP_MEL_AUTO,
    HP_DR_PLAY, HP_DR_IDEAS, HP_DR_AUTO, HP_DR_SHUF, HP_DR_EDIT, HP_DR_FX, HP_DR_TAKE, HP_DR_CHOP, HP_DR_ONE,
    HP_ENV_NOTES, HP_ENV_CHORDS, HP_MIX, HP_SQ_MOTION,
    HP_N
};

static const help_t HELPS[HP_N] = {
    [HP_KEYS] = { "Help", { "The keys play notes on the track", "ALGORITHM: the track", "SCL on CHORDS: play, ideas, auto",
        "PRESETS: the track's sound", "OCT- OCT+: an octave", "REC, PLAY: record as played" } },
    [HP_SONG] = { "Song", { "K1 key: AUTO hears it, or lock one", "K2 tempo   K3 length (1-8 bars)",
        "K4 TUNE: -50 to +50 cents", "The click and count-in: REC held", "Nothing you played changes",
        "SCL: TRACKS, then SETUP", "GLO: the mixer" } },
#if KIT_NTRACKS == 6
    [HP_TRACKS] = { "Tracks", { "K1 the track, K2 its template:", "  CHORDS, BASS, MELODY or DRUMS",
#else
    [HP_TRACKS] = { "Tracks", { "K1-K4: each track's template:", "  CHORDS, BASS, MELODY or DRUMS",
#endif
        "Each row: its sound and notes", "A track with notes asks first:", "  SAVE changes it, others keep it",
        "SAVE held: a new song, the notes", "  cleared; again: the old one back", "Below: the voices in use, the CPU" } },
    [HP_MIDI] = { "MIDI", { "K1 TRACK   K2 its CHANNEL", "K3 IN: channels, this track,", "  or follow the track played",
        "K4 WAKE: the panel, or +MIDI", "In: each channel plays its track", "Out (USB): these channels, the clock", "SCL: the next page   GLO: back" } },
    [HP_SYSTEM] = { "System", { "K1 SCREEN OFF: never to 60 min",
        "K2 VIBE: info, or the scene only",
#if FM1_FEAT_EXPLAIN
        "K3 EXPLAIN: a turned knob says", "  what its new value does",
#endif
        "SCL: the next page   GLO: back" } },
    [HP_USB] = { "USB audio", { "A sound card over the USB cable:", "  what you hear goes to the phone",
        "K1 MONITOR: hear the phone:", "  off, sampling, on", "K2 IN LEVEL: -12 to +24 dB", "K3 SPEAKER off: the FM-1 is silent", "  while a computer records it", "SCL: the next page   GLO: back" } },
    [HP_SQ_SONG] = { "Song blocks", { "White keys: the 16 sequences", "  stopped: add after the cursor",
        "  playing: it plays next bar", "Hold a lit key + a dark one: copy", "EDIT + lit key, twice: delete it",
        "EDIT: the cursor's block goes", "K1 cursor   K2 REPEATS", "K3 MOVE   K4 SEQUENCE", "SEQ: SEQUENCE   held: the track" } },
    [HP_SQ_SEQ] = { "Sequence", { "The sequence's four tracks", "REC, then PLAY: record here", "K1 QUANTIZE   K2 SWING",
        "K3 STRENGTH: toward the grid", "K4 CURSOR: PLAY starts there", "SCL: mute the track", "EDIT + SEQ: copy to an empty one",
        "SAVE held: undo the last take", "EDIT + REC: clear the track here", "SEQ: SONG   held: the track" } },
    [HP_SQ_STEPS] = { "Steps", { "A bar of the track, step by step", "REC: write at cursor, or live",
        "K1 GRID   K2 STEP: the cursor", "K3 LENGTH   K4 VELOCITY",
        "EDIT + key: remove that note", "EDIT tapped: clear the step", "EDIT + K2: select steps, then",
        "  K2 move, EDIT clear, +SEQ copy", "SCL: MOTION", "SEQ: the track   held: SEQUENCE" } },   /* #253 */
    [HP_SQ_MOTION] = { "Motion", { "K1..K4: four knobs to move", "EDIT + turn: what it holds", "REC + PLAY + turn: record",
        "Turn again: replace", "EDIT tapped: clear the knob", "  turned last (frees moves)", "SAVE held: undo the take",
        "SCL: back to the notes" } },
    [HP_SQ_TRACK] = { "Track sequence", { "This track in the sequence", "REC, then PLAY: record here",
        "K1 SWING   K2 STRENGTH", "  drums: LEVEL, TUNE of the key", "K3 QUANTIZE   K4 LENGTH", "SAVE held: undo the last take",
        "EDIT + REC: clear the track here", "SCL: MOTION", "SEQ: STEPS   held: SEQUENCE", "HOME: the track" } },
    [HP_REC] = { "REC layer", { "K1 GRID: where your notes land", "K2 FEEL: how the track plays back",
        "K3 CLICK: off, or its level 1-10", "K4 COUNT-IN: off, 1 or 2 bars", "Hold OCT+: clear the track", "REC on, playing: EDIT + key", "  erases that key's notes",
        "SAVE held: undo   tap twice: redo", "REC or HOME: close" } },
    [HP_FX] = { "Effects", { "FX tap: the next page  held: PERFORM",
        "PERFORM: SELECT the pair, K3 K4:", "  FILTER cutoff/reso  DUB echo/time", "  WAH sweep/sharp  DIRT drive/crush",
        "  SPACE reverb/dark", "  WOBBLE speed/depth", "DELAY: echoes   REVERB: the room;", "  grey knobs: every track shares them",
        "DIRT: this track's drive, crush", "HOME: back to playing" } },
    [HP_EDIT] = { "Sound edit", { "EDIT tap: the next page (or SELECT)", "  Juno: DCO SUB FILTER ENV VOICE",
        "  others: OSC, FILTER, ENV ... MOD", "EDIT held: back to the first page", "ENV: attack, decay, sustain, release",
        "LFO: rate, depth, target, wave", "VOICE: mode, glide, bend", "MOD: the wheel's targets, amounts",
        "SAVE: keep it as a preset", "HOME: back to playing" } },
    [HP_ARP] = { "ARP", { "ARP tap: on or off, the page stays", "ARP held: these settings", "K1 MODE: the order",
        "K2 RATE: 1/4 to 1/32, in time", "K3 OCTAVES: 1 to 4", "K4 GATE: short to legato", "SELECT: the rhythm",
        "ARP twice here: latch", "REC records what the ARP plays", "HOME: back to the page" } },
    [HP_ARP_DRUMS] = { "Note repeat", { "Hold a drum: it repeats at RATE", "ARP tap: on or off, the page stays",
        "ARP held: these settings", "K1 RAMP: grow or fade", "K2 RATE: 1/4 to 1/32, in time", "K3 PITCH: rise or fall",
        "K4 GATE: short to long", "REC records what it plays", "HOME: back to the page" } },
    [HP_CH_FREE] = { "Chords: Free", { "Play any notes or chord", "The screen names what you hold",
        "K1 HELP: choose a mode", "K2 TRANSPOSE: whites play the key", "SCL: IDEAS, AUTO" } },
    [HP_CH_KEY] = { "Chords: Key", { "The lit keys are in the song key", "Hold notes for chord suggestions",
        "K1 HELP: choose a mode", "K2 TRANSPOSE: whites play the key", "K3 COLOUR: add a chord tone",
        "SELECT: another suggestion", "SCL: IDEAS, AUTO" } },
    [HP_CH_SHAPES] = { "Chords: Shapes", { "Bright keys: play this chord", "Dim keys: the next chord",
        "K1 HELP: choose a mode", "K2 PROGRESSION: pick the chords", "K3 COLOUR   K4 VOICING",
        "SELECT: next chord", "SCL: IDEAS, AUTO" } },
    [HP_CH_PADS] = { "Chords: Pads", { "White keys play chords in the key", "Hold a black key to add colour",
        "F5 NEXT  F#5 LOCK  G5 AGAIN", "K1 HELP: choose a mode", "K2 PROGRESSION   K3 VOICING",
        "K4 FEEL: how the chord is played", "SCL: IDEAS, AUTO" } },
    [HP_CH_IDEAS] = { "Chord ideas", { "An idea: a progression with a rhythm", "PLAY: it plays over the song",
        "Full: play now   Half: next", "SELECT: walk its chords", "K1 STYLE   K2 IDEA", "K3 SPEED: the song slower",
        "K4 HEAR: once, on, off", "SCL: AUTO" } },
    [HP_CH_AUTO] = { "Chord auto", { "White keys: the song's parts", "  intro verse pre chorus bridge",
        "  break outro: low calm, high energy", "Another part: on the next bar", "Hold black: fill build half 8va stop",
        "K1 STYLE   K2 DENSITY", "K3 SWING   K4 FOLLOW", "REC records what it plays   SCL: PLAY" } },
    [HP_BASS_PLAY] = { "Bass", { "The keys: the bass, an octave down", "K1 HELP: free, key, key + root,",
        "  white keys = the scale", "K2 SCALE: on the song's key", "K3 OUTSIDE: play, soft, mute",
        "K4 PLUS: octave, fifth", "SCL: IDEAS" } },
    [HP_BASS_IDEAS] = { "Bass ideas", { "A style's line falls onto its keys:", "  play each note as it lands",
        "K1 style   K2 line (or SELECT)", "K3 SPEED: the whole song slower", "K4 HEAR: listen/play, on, off",
        "PLAY to start   SCL: AUTO" } },
    [HP_BASS_AUTO] = { "Bass auto", { "Hold a pad: a pattern on its root", "  (the song starts; let go: it stops)",
        "K1 style   K2 pattern", "K3 feel: straight or swing", "K4 FOLLOW: plays on the chords", "Notes stay in the scale",
        "SCL: PLAY" } },
    [HP_MEL_PLAY] = { "Melody", { "The keys: the melody", "K1 HELP: free, key, the chord now,", "  white keys = the scale",
        "K2 SCALE: the pentatonic first", "K3 OUTSIDE: play, mute", "K4 PLUS: 3rd, 6th, octave, echo", "SCL: IDEAS, AUTO" } },
    [HP_MEL_IDEAS] = { "Melody ideas", { "An idea falls onto its keys:", "  play each note as it lands",
        "K1 style   K2 idea   SELECT version", "K3 SPEED: the whole song slower", "K4 HEAR: listen/play, on, off",
        "PLAY to start   SCL: AUTO" } },
    [HP_MEL_AUTO] = { "Melody auto", { "Hold a pad: a phrase on its chord", "  a call, then an answer", "K1 style   K2 phrase",
        "K3 feel: straight or swing", "K4 FOLLOW: plays on the chords", "Notes stay in the scale", "SCL: PLAY" } },
    [HP_DR_PLAY] = { "Drums", { "Every key: a drum, named on screen", "  F3 kick  F#3 hat  G3 snare",
        "PRESETS: the kit", "A key held + PRESETS: its sound", "K1 LEVEL  K2 REVERB: the last key", "K3 GRID   K4 FEEL",
        "FX: the kit's effects", "EDIT: build the kit   LFO: sampler", "SCL: IDEAS, AUTO" SH_HELP(", SHUFFLE") } },
    [HP_DR_IDEAS] = { "Drum ideas", { "PLAY: a beat falls onto its keys", "Pink dot: a sound you recorded",
        "Change a sound: SCL to PLAY, then", "  hold its key and turn PRESETS" } },
    [HP_DR_AUTO] = { "Drum auto", { "Hold a pad: a beat   REC records it", "Pink dot: a sound you recorded",
        "Change a sound: SCL to PLAY, then", "  hold its key and turn PRESETS" } },
#if FM1_FEAT_SHUFFLE
    [HP_DR_SHUF] = { "Drum shuffle", { "Your slices in a new order", "Lit keys are in: hold one to change",
        "PLAY: hear it   PRESETS: another", "REC: what you hear is recorded", "K1 MAKE: shuffle, or a new beat",
        "K2 WILD: how far from the loop", "K3 TRICKS: backwards, repeats", "K4 BARS: 1, 2 or 4" } },
#endif
    [HP_DR_EDIT] = { "Kit edit", { "EDIT tap: KIT, SOUND, TRIM, PAD FX", "KIT: PRESETS the key's sound,",
        "  K3 the next kit  K1 LEVEL  K2 VEL", "SOUND: K1 TUNE  K2 ATTACK", "  K3 HOLD  K4 DECAY  SELECT group",
        "TRIM: K1 START  K2 END", "  K3 REVERSE  K4 GAIN", "PAD FX: the key's four sends", "SAVE held: keep it as MY KIT",
        "HOME: back" } },
    [HP_DR_FX] = { "Kit effects", { "FX tap: PUNCH, COLOR, SPACE", "PUNCH: K1 COMP  K2 SPEED", "  K3 CLIP  K4 SHAPE",
        "COLOR: TAPE  LOFI  DRIVE  CRUSH", "SPACE: K1 DELAY  K2 FEEDBACK", "  K3 REVERB  K4 SIZE",
        "Each key's sends: EDIT, PAD FX", "HOME: back" } },
    [HP_DR_TAKE] = { "Sampler: take", { "Phone sound in (GLO, USB)", "REC: take, again: stop (10 s max)",
        "K1 input level  K2 START  F3 plays it", "Green: its note, or key and tempo",
        "K3 FIT a loop to the song's tempo:", "  speed: put on a key, it plays at", "  the song's tempo, higher or lower",
        "  slices: PUT each, PLAY writes", "  its hits as a beat in the song",
        "SELECT: key to song     LFO: CHOP" } },
    [HP_DR_CHOP] = { "Sampler: chop", { "K4 SLICES: 1 to 16, hits, random", "The keys from F3: the slices",
        "SELECT: next slice" SH_HELP("  SCL: SHUFFLE"), "K1 START  K2 END  K3 zoom", "OCT+: split it where it plays",
        "OCT-: join it to the one before", "REC: put slices on MY KIT", "  PRESETS which kit, K4 one or all",
        "  a key, then again: put there", "LFO: TAKE   HOME: close" } },
#if FM1_FEAT_ONESOUND
    [HP_DR_ONE] = { "One sound", { "12 keys made from your sound", "PRESETS: a whole new kit", "Hold a key: another of that one",
        "  turned back: the one before", "K1 WILD  K2 SIZE  K3 DIRT:", "  for the next ones you make", "REC: the slices   HOME: done" } },
#endif
    [HP_ENV_NOTES] = { "ENV: notes", { "The last drum key you played,", "  across the keys, at their notes",
        "K1 MODE: 16 LEVELS, FREE, KEY,", "  WHITES (the scale on the whites)", "16 LEVELS: K2 velocity or tune",
        "K2 the song's key   K3 SCALE", "K4 SOUNDS: the note it plays", "OCT- OCT+: an octave",
        "REC records them, pitch and all", "ENV: CHORDS   HOME: back" } },
    [HP_ENV_CHORDS] = { "ENV: chords", { "White keys: the key's chords", "  on their letter (C is I)",
        "Black keys held: a colour", "F5 NEXT   G5 AGAIN   F#5 LOCK", "K1 CHORD: triads, 7ths, power",
        "K2 PROGRESSION   K3 VOICING", "K4 the key: major or minor", "SELECT: a step of the progression",
        "OCT- OCT+: an octave", "ENV: NOTES   HOME: back" } },
    [HP_MIX] = { "MIX", { "SCL: VOLUMES  TRACK  CUSTOM", "TRACK: K1-K4 VOL REV DLY PAN",   /* R-492: mixer.c draws it, keys too */
        "CUSTOM: EDIT held: K the parameter,", ": ALGORITHM its track", "ALGORITHM: the track",
        "SELECT: keys: mixer or play", "GLO: SONG   HOME: play   FX: the FX" } },
};

#endif
