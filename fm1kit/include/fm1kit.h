/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit: the fixed platform API for FM-1 apps.
 *
 * An app is three functions (app_init, app_event, app_frame) and only ever talks to the
 * hardware through this header. The same API has two implementations:
 *   - device (fm1kit/src/device.c): the real FM-1, on felucca-bsp
 *   - host   (fm1kit/src/host.c):   a PC build that renders to PNG/WAV for fast tests
 * Anything not in this header is not part of the platform. Changing it is a versioned decision:
 * bump FM1KIT_API and record why in docs/PLATFORM.md.
 *
 * Conventions: coordinates in pixels, (0,0) top left; notes are MIDI numbers (60 = C4);
 * piano keys are numbered 0 (the leftmost, F3 with no octave shift) to 26 (G5). */
#ifndef FM1KIT_H
#define FM1KIT_H
#include <stdint.h>

#define FM1KIT_API 114

/* ------------------------------------------------------------------ app entry points --- */
/* The app defines these three. The kit calls app_init once after the hardware is up, then
 * loops: input events (app_event, one per change), then app_frame, then flushes the screen. */
typedef struct kit_event kit_event_t;
void app_init(void);
void app_event(const kit_event_t *e);
void app_frame(uint32_t now_ms);
/* API 67 (D-247): an app that wants the sound on both cores also defines `const int app_cores = 2;`. Without it the
 * kit renders on one (a weak default of 1): the second core is started at power-on, before app_init, so it is the
 * build's choice, not a setting */
extern const int app_cores;
/* API 110 (D-436, #418): an app may also define `const int app_cache_ways = n;` (1..7): at power-on, before the second
 * core, n of the data cache's eight 4 KiB ways become RAM (felucca-bsp fm1_cache_ram.h, from Optimist), tested and
 * zeroed; nothing uses that RAM yet. Without it (a weak default of 0) the cache stays as the boot loader left it.
 * kit_cache_ram() says what came of it: the bytes now RAM, 0 none asked, or -1 .. -3 the test refused it (the cache
 * never idle, its masks not taken, the memory failing): the cache then put back as it was */
extern const int app_cache_ways;
int kit_cache_ram(void);

/* ------------------------------------------------------------------------- input --- */
#define KIT_NKEYS 27            /* piano keys: 0 = F3 .. 26 = G5 (before octave shift) */
#define KIT_KEY0_NOTE 53        /* MIDI note of key 0 */
#define KIT_NENCS 7

enum {                          /* the 14 buttons */
    KIT_BTN_OCT_DOWN = 0, KIT_BTN_OCT_UP, KIT_BTN_FX, KIT_BTN_SCL, KIT_BTN_ENV, KIT_BTN_LFO,
    KIT_BTN_EDIT, KIT_BTN_GLO, KIT_BTN_HOME, KIT_BTN_SAVE, KIT_BTN_ARP, KIT_BTN_SEQ,
    KIT_BTN_PLAY, KIT_BTN_REC, KIT_NBTNS
};
enum {                          /* the 7 encoders */
    KIT_ENC_SELECT = 0, KIT_ENC_ALGORITHM, KIT_ENC_KNOB1, KIT_ENC_KNOB2, KIT_ENC_KNOB3,
    KIT_ENC_KNOB4, KIT_ENC_PRESETS
};
enum {
    KIT_EV_KEY_DOWN = 1,        /* id = piano key 0..26, vel = 1..127 */
    KIT_EV_KEY_UP,              /* id = piano key */
    KIT_EV_BTN_DOWN,            /* id = KIT_BTN_* */
    KIT_EV_BTN_UP,
    KIT_EV_ENC,                 /* id = KIT_ENC_*, delta = clicks (+ = clockwise) */
    KIT_EV_MIDI_NOTE_ON,        /* MIDI in (USB or the TRS jack): id = note, vel = velocity 1..127, delta = channel 1..16 */
    KIT_EV_MIDI_NOTE_OFF,       /* id = note, vel = release velocity, delta = channel (note on at 0 arrives as this) */
    KIT_EV_MIDI_CC,             /* id = controller, vel = value 0..127, delta = channel */
    KIT_EV_PLAY_NOTE,           /* the player started a note: id = note, vel = velocity, delta = its index (0..) */
    KIT_EV_PLAY_END,            /* the player finished a sequence that does not loop */
    KIT_EV_SEQ_BAR,             /* the song player reached a bar: id = bar (0..), delta = 1 at the loop's start */
    KIT_EV_MIDI_CLOCK,          /* API 17: MIDI Start / Continue / Stop in: id = 0xFA, 0xFB, 0xFC (clock bytes F8 go to the
                                 * song player, kit_seq_follow) */
    KIT_EV_MIDI_BEND,           /* API 17: pitch bend in: id = its low 7 bits, vel = its high 7 bits (64 0: the middle),
                                 * delta = channel */
    /* API 112 (D-491): what an SMK-37 has and an FM-1 does not (kit_has_pads); an FM-1 never sends them */
    KIT_EV_PAD_DOWN,            /* id = pad 0..15 (0..7 the top row, 8..15 the bottom, left to right), vel = 1..127 */
    KIT_EV_PAD_UP,
    KIT_EV_XBTN_DOWN,           /* id = KIT_XBTN_* */
    KIT_EV_XBTN_UP,
    KIT_EV_XKEY_DOWN,           /* the five keys either side of the FM-1's 27: id = MIDI note 48..52 or 80..84 (before the
                                 * octave shift), vel = 1..127 */
    KIT_EV_XKEY_UP,
    KIT_EV_FADER,               /* id = fader 0..3, vel = 0..127 */
    KIT_EV_WHEEL,               /* id 0 the pitch wheel: vel = its high 7 bits (64: the middle), delta = its low 7;
                                 * id 1 the mod wheel: vel = 0..127 */
};
enum { KIT_XBTN_CHORD = 0, KIT_XBTN_REPEAT, KIT_XBTN_LEFT, KIT_XBTN_RIGHT, KIT_NXBTNS };
#define KIT_NPADS 16
#define KIT_NXKEYS 10
struct kit_event {
    uint8_t type, id, vel;
    int8_t delta;
};
int kit_key_held(int key);      /* 1 while piano key is down */
/* API 110 (D-440): while app_event handles an event, the kit_ms() it happened at: a piano key's press as the kit first
 * saw it (before the wait for its velocity and the frame in between), anything else when it is handed over */
uint32_t kit_event_ms(void);
int kit_btn_held(int btn);
int kit_pot(void);              /* MASTER pot, 0..1023 */

/* ------------------------------------------------------------------------ screen --- */
#define KIT_W 240
#define KIT_H 240
typedef uint16_t kit_color_t;   /* RGB565 */
#define KIT_RGB(r, g, b) ((kit_color_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
#define KIT_BLACK KIT_RGB(0, 0, 0)
#define KIT_WHITE KIT_RGB(255, 255, 255)

enum { KIT_FONT_SMALL = 0, KIT_FONT_MEDIUM, KIT_FONT_LARGE, KIT_FONT_HUGE, KIT_FONT_TINY, KIT_FONT_XSMALL,
       KIT_NFONTS };   /* ~16, 24, 40, 96 px; TINY ~10 and XSMALL ~13 (API 14, D-037) */
enum { KIT_ALIGN_LEFT = 0, KIT_ALIGN_CENTER, KIT_ALIGN_RIGHT };

void kit_clear(kit_color_t c);
void kit_pixel(int x, int y, kit_color_t c);
void kit_rect(int x, int y, int w, int h, kit_color_t c);              /* filled */
void kit_rect_outline(int x, int y, int w, int h, int thick, kit_color_t c);
void kit_round_rect(int x, int y, int w, int h, int r, kit_color_t c); /* filled, rounded corners */
void kit_circle(int cx, int cy, int r, kit_color_t c);                 /* filled */
void kit_line(int x0, int y0, int x1, int y1, kit_color_t c);
/* API 60 (D-198): the screen's row y (0..KIT_H-1) itself, KIT_W pixels to read and write, for a scene that redraws
 * every pixel each frame (Vibe, ST-107); the row counts as changed. NULL outside the screen. */
kit_color_t *kit_row(int y);
/* API 60 (D-198): while the screen goes to the panel, a row at a time, the kit calls fn(sent) between rows: rows
 * 0..sent-1 are on the panel, so fn may draw the next frame there, about a row's sending (0.3 ms) of work a call. Work
 * done early, not instead: the host draws its screen at once and never calls fn, so the next frame must finish what fn
 * did not. NULL: no calls. */
void kit_on_sending(void (*fn)(int sent));

/* images (API 7, D-028): an app's PNGs in apps/<app>/assets/ become IMG_<name> in "app_assets.h" at build time.
 * Palette-indexed and compressed in flash; `clear` is the palette index left transparent (-1: none).
 * API 33 (D-089): `lz` 1 = the indices LZ-coded (KIT_IMAGE_LZ: about half the run-length size), 0 = run-length pairs. */
typedef struct {
    uint16_t w, h;
    const kit_color_t *pal;
    const uint8_t *rle;         /* lz 0: (count 1..255, palette index) pairs, row after row; lz 1: KIT_IMAGE_LZ */
    int16_t clear;
    uint8_t lz;
} kit_image_t;
/* KIT_IMAGE_LZ: bytes b < 0x80: b + 1 indices follow as they are; b >= 0x80: (b & 0x7F) + 3 indices repeat those
 * `off` back (two bytes, little-endian, 1..4096), row after row. tools/gen_images.py writes it. */
void kit_image(int x, int y, const kit_image_t *im, int scale);        /* top-left at x, y; each pixel scale x scale (1..8) */
/* Text: ASCII 32..126. Returns the advance width. x is the left edge, centre or right edge
 * depending on align; y is the top of the line. */
int kit_text(int x, int y, const char *s, int font, int align, kit_color_t fg);
int kit_text_width(const char *s, int font);
int kit_font_height(int font);

/* ------------------------------------------------------------------------ lights --- */
enum { KIT_LIGHT_OFF = 0, KIT_LIGHT_DIM, KIT_LIGHT_ON, KIT_LIGHT_BREATH,
       KIT_LIGHT_HALF };   /* API 28 (D-075): a steady level between DIM and ON (felucca-bsp fm1_led_mid, ~15 %) */
void kit_key_light(int key, int level);   /* the LED of piano key 0..26 */
void kit_btn_light(int btn, int level);   /* the LED of a button */
void kit_lights_off(void);
/* API 112 (D-491): the SMK-37's pads. On an FM-1 kit_has_pads is 0 and the rest do nothing */
int kit_has_pads(void);
/* API 112 (D-492): 0: no note starts a voice (notes, recording and MIDI go on), what sounds is let go: a controller. An
 * FM-1 has no such mode and keeps sounding */
void kit_sound_on(int on);
int kit_midi_last_out(uint8_t m[3]);           /* the last note, control or bend sent; returns how many so far (an FM-1: 0) */
/* Bluetooth MIDI (API 112): what the radio does. NONE: this build or keyboard has none. FAILED (API 113): it did not
 * start, or a run with it just started ended in a reset; switched off and on again it tries once more */
enum { KIT_BLE_NONE = 0, KIT_BLE_OFF, KIT_BLE_WAITING, KIT_BLE_CONNECTED, KIT_BLE_FAILED };
#define KIT_BLE_NAME "Doinua SMK-37"
int kit_ble_state(void);
/* API 113 (D-493): the radio on (a phone may connect; every message kit_midi_* sends goes there too) or off, from the
 * main loop. Off: what is queued, note-offs first of all, still goes out. Starting it silences the sound for a second */
void kit_ble_enable(int on);
/* API 114 (D-496): the song out as MIDI, for a controller: track t's recorded notes go out on channel 1..16 as the song
 * plays (0: they don't), also with the sound off; a track at level 0 sends none. What was sent is let go on the channel it
 * went out on. A drums track's sounds go as General MIDI's: kit_drum_gm is that note for a pad's (F3..G5), any other as it
 * is. An FM-1 sends no song: there both do nothing (kit_drum_gm gives the note back) */
void kit_seq_midi_out(int track, int channel);
int kit_drum_gm(int note);
extern const int app_board_smk37;             /* the PC simulator has them when the app defines this as 1 */
void kit_pad_light(int pad, kit_color_t c);   /* a pad's own colour, 0 = off */
void kit_xbtn_light(int btn, int level);      /* KIT_XBTN_*'s light, KIT_LIGHT_* */
/* their chords, a record that survives power-off as kit_store's (settled 3 s, never while playing). kit_pads_save does
 * not copy: buf is the app's (static), and the app calls it again after each change */
#define KIT_PADS_MAX 2048
int kit_pads_load(void *buf, int len);        /* bytes loaded (at most len); 0 = nothing saved */
int kit_pads_save(const void *buf, int len);  /* 0 = queued; KIT_STORE_ERR_SIZE = too big */
int kit_pads_status(void);                    /* the last write: 0 or KIT_STORE_ERR_* */

/* ------------------------------------------------------------------------- sound --- */
/* A sound is an engine and one of its presets. Engine 0, "Basic", is the kit's own: clean tones for
 * learning (its presets are the KIT_INST_* below). Engines 1.. are Felucca-Engines (MIT): Analog, Phase,
 * Lo-fi, Trio, Organ wheel, Noise, each with its own presets. The last, "Drums", has four kits (its presets, API 23,
 * D-053): Dusty, 808, Live, Latin, of 27 sounds each, one a key from F3 (KIT_DRUM_LO), named as sound files are
 * (kick1, snare2, conga1). Notes outside the keys: General MIDI's drums (36 kick, 38 snare, 42 hat ...), else by
 * pitch class. A drums track's pads can each play any kit's sound, tuned and with its own decay (My kit).
 *
 * Tracks (API 8, D-029): four tracks sound at once, each with its own sound. Together they share up to KIT_NVOICES
 * voices (API 20, D-047), within a CPU budget: each voice counts its engine's measured cost, and a note starts only
 * while the estimate stays under KIT_CPU_LIMIT %. When there is no room, a new note takes (1) a releasing voice,
 * (2) the oldest voice of another track that has two or more, the song's tracks before the ones played live, (3) the
 * oldest of its own track; a track never loses its last note (else the new note is dropped). Every voice taken or
 * note dropped counts in kit_voices_stolen. The functions without a track (kit_sound, kit_note_on, ...) are track 0's. */
enum {
    KIT_INST_SINE = 0,          /* pure tone: ear training, tuning */
    KIT_INST_PIANO,             /* bright attack, decays */
    KIT_INST_ORGAN,             /* steady while held */
    KIT_INST_MUSICBOX,          /* short, bell-like */
    KIT_NINSTS
};
#define KIT_ENGINE_BASIC 0
#define KIT_ENGINE_DRUMS 7
#define KIT_ENGINE_FMINI 8              /* API 32 (D-086): fmini-1's Minimoog engine, the owner's 66 picks */
#define KIT_ENGINE_OBERVAVE 11          /* API 38: OberVave (ST-72) */
#define KIT_ENGINE_CF_VA 12             /* API 40: CoralFlower VA (ST-73) */
#define KIT_ENGINE_TINE 14              /* API 106 (D-441): four-voice Tine FM and hybrid keys, Studio */
#define KIT_ENGINE_GRAIN 13             /* API 84 (D-300, #142): grains read from a sample; Studio only */
#define KIT_ENGINE_BS2 10               /* API 37: Bass Something 2 (ST-92) */
#define KIT_ENGINE_JUNO 9               /* API 34 (D-090): FM-106's Juno-106 engine, the owner's 28 picks */
#define KIT_DRUM_KITS 4
#define KIT_DRUM_PADS 27
#define KIT_DRUM_LO 53                          /* F3: the first pad */
/* a track's FX (API 23, D-055): its Basic and drum voices through the drum lab's Punch (a compressor), MPC (a hard
 * compressor and a soft clip), Lofi (fewer bits, a band, a soft compressor, vinyl crackle), Tape (saturation, a
 * gentle low-pass and compressor). Felucca-Engines parts are not put through it. */
enum { KIT_FX_OFF = 0, KIT_FX_PUNCH, KIT_FX_MPC, KIT_FX_LOFI, KIT_FX_TAPE, KIT_NFX };
void kit_track_fx(int track, int fx);
int kit_track_fx_of(int track);
/* the user kit (API 23, D-056): sounds an app brings (tools/gen_images.py makes USER_KIT from kits/user/NN-name.wav,
 * mono, 22 050 Hz): kit_drum_user_kit makes them the fifth kit, "USER" (KIT_DRUM_USER), each on its pad; a pad
 * without one plays Dusty's. */
typedef struct { uint8_t pad; const char *name; const uint8_t *adp; uint32_t len; } kit_sample_t;   /* API 50 (D-134): adp is
                                                 * len samples of 4-bit IMA ADPCM (low nibble first) from the state {0, 0} */
#define KIT_DRUM_USER 4
#define KIT_DRUM_TRAP 5                 /* API 93 (D-328): TRAP, the trap kit, after USER (there when USER is) */
void kit_drum_user_kit(const kit_sample_t *sounds, int n);
const char *kit_drum_kit_name(int kit);
const char *kit_drum_name(int kit, int pad);    /* "kick1" */
int kit_drum_group(int kit, int pad);           /* 0 kick, 1 snare, claps and rims, 2 hats, shakers, cymbals, 3 the rest */
int kit_drum_note(int kit, int pad, int tune);  /* the note a pitched sound sounds, tuned tune semitones; -1: unpitched */
int kit_drum_pad_of(int note);                  /* the pad a note plays */
int kit_drum_key_of(int sound);
/* API 45 (D-124, ST-96): a pad's shape. level 0..10 (8: as the kit plays it; API 76: 0..100), vel 0..10 (0: fixed, 10: follows the
 * velocity fully; API 101, D-374: 0..100), attack, hold and decay in ms (hold KIT_DRUM_HOLD_FULL: the whole sound; KIT_DRUM_HOLD_KEY: while the
 * key is held, a sample's end looping, then decay), group 0..4 (0 none; a pad stops the others of its group within
 * 10 ms), reverb 0..127 (the pad's own send to the reverb bus). Defaults: 8, 10, 0, FULL, 80, the hats in group 1, 0. */
int kit_drum_len_ms(int kit, int pad);        /* API 45: how long a kit's sound lasts at its own decay, ms (to -80 dB;
                                                 * a sample: its length), for drawing it */
/* API 47 (D-129, ST-97): a drums track's two kit effects, each run once a block, fed by its keys' sends: PUNCH (COMP
 * 0..100, SPEED 0 fast 1 medium 2 slow, CLIP 0..100, SHAPE 0 soft 1 hard) and COLOR (TAPE, LOFI, DRIVE, CRUSH 0..100; they
 * add up). A key keeps its dry sound and sends 0..100 to PUNCH, COLOR and the bus's DELAY (100, 100, 0 at first; its
 * REVERB send is kit_drum_pad_shape's). An effect whose amounts are all 0 does not run. */
typedef struct { uint8_t comp, speed, clip, shape, tape, lofi, drive, crush; } kit_drum_fx_t;   /* API 101 (D-374): comp, clip, tape, lofi, drive, crush 0..100 (were 0..10; the same sound at x10) */
void kit_drum_fx(int track, const kit_drum_fx_t *fx);
void kit_drum_fx_of(int track, kit_drum_fx_t *fx);
void kit_drum_pad_sends(int track, int pad, int punch, int color, int delay);
int kit_delay_time_for(int ms);                 /* API 47: the bus's DELAY TIME (0..127) nearest ms, for its type */
#define KIT_DRUM_HOLD_FULL 0xFFFF
#define KIT_DRUM_HOLD_KEY 0xFFFE
#define KIT_DRUM_HOLD_END 0xFFFD   /* API 64 (D-242): DECAY FROM END, the decay ends where the sound ends (an MPC's Decay Mode END) */
void kit_drum_pad_shape(int track, int pad, int level, int vel, int attack_ms, int hold_ms, int decay_ms, int group, int reverb);                 /* API 44: the key (pad) a kit sound is on in the drum map (0 kick1, 4 snare1, 12 hat1 ...); API 76 (D-267): level 0..100 (was 0..10), 80 as level 8 was */
void kit_drum_pad_set(int track, int pad, int kit, int src, int tune, int decay);   /* pad plays kit's (-1: the track's
                                                 * kit's) sound src, tune -24..24 semitones (API 75, D-265: a
                                                 * synthesized sound tunes as a drum machine's), decay 16..255 x/64 */
void kit_drum_pad_fine(int track, int pad, int cents);   /* API 56 (D-149): the pad -50..50 cents on its tune (TUNE's snap
                                                 * to the note, R-445); not on ENV's notes, which are tuned on their own */
#define KIT_NVOICES 12
enum { KIT_TRACK_CHORDS = 0, KIT_TRACK_BASS, KIT_TRACK_MELODY, KIT_TRACK_DRUMS, KIT_TRACK_5, KIT_TRACK_6, KIT_NTRACKS };
#define KIT_CPU_LIMIT 75        /* % of the CPU the voices may take (API 35, D-091: the cpu gate's limit is 80) */
void kit_track_sound(int track, int engine, int preset);   /* stops what the track sounds, then switches */
/* API 44 (D-119): select a base sound and its track sends while preserving the song's shared effects. */
void kit_track_sound_local(int track, int engine, int preset);
/* Factory arpeggio metadata. Ticks are at 24 per quarter. Gate is a fraction of 128.
 * Swing is 0..100; probability is 0..127 (127 always plays). */
enum {
    KIT_PRESET_ARP_UP, KIT_PRESET_ARP_DOWN, KIT_PRESET_ARP_UP_DOWN,
    KIT_PRESET_ARP_AS_PLAYED, KIT_PRESET_ARP_RANDOM, KIT_PRESET_ARP_REPEAT,
    KIT_PRESET_ARP_UP_OCTAVE, KIT_PRESET_ARP_DIVERGE
};
typedef struct { uint8_t mode, ticks, octaves, gate, swing, probability; } kit_preset_arp_t;
int kit_preset_arp(int engine, int preset, kit_preset_arp_t *arp); /* 0 if no factory arp */

/* API 26 (D-067): a track's level, 0..10 (10 at start), a mixer's fader: each note the track starts plays at its
 * velocity x level / 10; at 0 the track stops what it sounds and starts nothing */
void kit_track_level(int track, int level);
int kit_track_level_of(int track);
/* API 27 (ST-46, D-073): how a synth track plays its notes. mode: KIT_VMODE_POLY (chords), KIT_VMODE_MONO (one note, the
 * last key; letting it go returns to a key still held) or KIT_VMODE_LEGATO (one note; a key pressed while another is held
 * slides there without a new attack). glide_ms 0..2000: the time a note takes to slide from the last one (0: no glide); a
 * chord's notes each slide from the nearest note of the chord before. slide: KIT_SLIDE_ALWAYS (portamento: even after the
 * keys were let go) or KIT_SLIDE_LEGATO (only while a key is held). Drums are never mono and never glide. Every track
 * starts POLY with no glide. */
enum { KIT_VMODE_POLY = 0, KIT_VMODE_MONO, KIT_VMODE_LEGATO };
enum { KIT_SLIDE_ALWAYS = 0, KIT_SLIDE_LEGATO };
void kit_track_voice(int track, int mode, int glide_ms, int slide);
int kit_track_voice_mode(int track);
int kit_track_glide_ms(int track);
int kit_track_slide(int track);
int kit_voices_used(void);      /* API 20: voices sounding (or releasing) now */
int kit_voices_load(void);      /* API 20: the estimated CPU the voices take, % */
uint32_t kit_voices_stolen(void);   /* API 20: how many voices were taken or notes dropped since start */
uint32_t kit_notes_lost(void);      /* API 105 (#407, D-434): notes the budget could not play at all, since start */
int kit_budget_mix(void);           /* API 105: the budget's estimate of the mix sounding now, tenths of % (D-432) */
int kit_cpu_load(void);        /* API 109 (D-454): the busiest audio block of the last second, measured, % of its time
                                 * (at 100 it is late and heard); the host, which has no real time: kit_voices_load() */
uint32_t kit_audio_late(void);      /* API 105: audio halves finished after the FM-1 had started playing them (0 on the host) */
int kit_track_engine(int track);
int kit_track_preset(int track);
/* Native filter controls of the active sound, 0..127. Return 0 for unsupported tracks. */
typedef struct { uint8_t cutoff, resonance, amount, keytrack; } kit_sound_filter_t;
/* API 59: BS2's native portamento dial (0 off, 1..127). Getter returns -1 on other engines. */
int kit_track_bs2_glide_of(int track);
int kit_track_bs2_glide(int track, int dial);
int kit_bs2_glide_ms(int dial);
/* API 70 (D-258): BS2's voice. mode: KIT_BS2_MONO (each note starts the envelopes again) or KIT_BS2_LEGATO (a note
 * played while another is held does not); slide: KIT_SLIDE_ALWAYS (glide to every note) or KIT_SLIDE_LEGATO (only to a
 * note played while another is held). Getters return -1 on other engines. The pitch wheel bends a BS2 by the track's
 * kit_track_bend_range. */
enum { KIT_BS2_MONO, KIT_BS2_LEGATO };
int kit_track_bs2_mode_of(int track);
int kit_track_bs2_slide_of(int track);
int kit_track_bs2_voice(int track, int mode, int slide);
/* Bass Something 2 oscillator 1, oscillator 2, sub and noise levels (0..127). */
/* Bass Something 2 oscillator settings. Footage 0..3 corresponds to 16', 8', 4', 2'. */
enum { KIT_BS2_SAW, KIT_BS2_SQUARE, KIT_BS2_SINE, KIT_BS2_TRIANGLE, KIT_BS2_PULSE, KIT_BS2_WAVE_COUNT };
typedef struct { uint8_t wave, footage; int8_t semitones, cents; } kit_bs2_osc_t;
int kit_track_bs2_osc_of(int track, int oscillator, kit_bs2_osc_t *osc);
int kit_track_bs2_osc(int track, int oscillator, const kit_bs2_osc_t *osc);
int kit_track_bs2_levels_of(int track, uint8_t levels[4]);
int kit_track_bs2_levels(int track, const uint8_t levels[4]);
/* Juno allocation and native DCO portamento. Mode getter returns -1 on other engines. */
enum { KIT_JUNO_MONO, KIT_JUNO_POLY_I, KIT_JUNO_POLY_II, KIT_JUNO_NMODES };
int kit_track_juno_mode_of(int track);
int kit_track_juno_mode(int track, int mode);
int kit_track_juno_glide(int track, int ms);
/* The Juno panel's own parameters, by their FM-106 preset index (D-243). The getter returns -1 on other engines or for
 * an index not listed; the setter clamps to the parameter's range: levels 0..127, HPF 0..3 (0 bass boost, 1 flat,
 * 2 and 3 cut), RANGE 0..2 (16', 8', 4'), the rest switches 0..1 (PWM_MANUAL 0: the LFO moves the width).
 * API 111 (D-475): the Juno's own LFO: LFO_RATE 1..127 (0.12 Hz a step; 0 stands still) or KIT_LFO_SYNC + a length, LFO_DELAY,
 * and how far it moves the pitch and the cutoff. kit_juno_lfo_phase: where it is, 0..255 (0 its top); 0 on other engines. */
enum { KIT_JUNO_BEND_CUT = 1, KIT_JUNO_LFO_RATE = 3, KIT_JUNO_LFO_DELAY = 4, KIT_JUNO_LFO_PITCH = 5, KIT_JUNO_PWM = 6, KIT_JUNO_SUB = 7, KIT_JUNO_NOISE = 8, KIT_JUNO_HPF = 9, KIT_JUNO_LFO_CUT = 13,
       KIT_JUNO_PULSE = 23, KIT_JUNO_SAW = 24, KIT_JUNO_SUB_ON = 25, KIT_JUNO_CHORUS_I = 27, KIT_JUNO_CHORUS_II = 28,
       KIT_JUNO_RANGE = 29, KIT_JUNO_PWM_MANUAL = 33 };
int kit_track_juno_param_of(int track, int param);
int kit_track_juno_param(int track, int param, int value);
int kit_juno_lfo_phase(int track);
/* OberVave's native voice stacking and portamento dial. Times indicate 99% of the transition. */
enum { KIT_OBV_POLY, KIT_OBV_DUAL, KIT_OBV_UNISON, KIT_OBV_MONO };
typedef struct { uint8_t mode, glide, unison, detune; } kit_obv_voice_t;
int kit_track_obv_voice_of(int track, kit_obv_voice_t *voice);
int kit_track_obv_voice(int track, const kit_obv_voice_t *voice);
int kit_obv_glide_ms(int dial);
/* API 68 (D-255): an OberVave sound's own controls, by its parameter numbers: the waves 0..3 (0 off, 1 SAW, 2 PULSE,
 * 3 both), SYNC 0..1, SEMI 0..48 (24 = the same pitch as OSC 1), BEND 0..24 semitones, the rest 0..127 (ENV_O2 and
 * FINE: 64 is none). -1 / 0 when the track is not playing an OberVave sound or the number is not one of these. */
enum { KIT_OBV_O1_WAVE = 0, KIT_OBV_O1_PW = 1, KIT_OBV_O1_LEVEL = 2, KIT_OBV_NOISE = 3, KIT_OBV_O2_WAVE = 4,
       KIT_OBV_O2_PW = 5, KIT_OBV_O2_LEVEL = 6, KIT_OBV_O2_SEMI = 7, KIT_OBV_SYNC = 8, KIT_OBV_XMOD = 9,
       KIT_OBV_ENV_O2 = 10, KIT_OBV_O2_FINE = 11, KIT_OBV_DRIVE = 17, KIT_OBV_VINTAGE = 42, KIT_OBV_SPREAD = 43,
       KIT_OBV_BEND = 44 };
int kit_track_obv_param_of(int track, int param);
int kit_track_obv_param(int track, int param, int value);
/* API 69 (D-257): a CoralFlower VA sound's own controls, by its patch numbers: per oscillator k (0..3) WAVE 0..5 (SAW,
 * SQR, TRI, SIN, PWM, NOISE; in MODE NOISE 0..2: WHITE, BROWN, VINYL), LEVEL and SHAPE 0..127, COARSE -24..24, FINE
 * -64..63; MODE 0..2 (BASIC, MORPH, NOISE); SYNC2 (OSC 2 to OSC 1) and RING4 (OSC 4 by OSC 3) 0..1; DETUNE and SPREAD
 * 0..127. -1 / 0 when the track is not playing a CoralFlower VA sound or the number is not one of these (FINE can be
 * -1 itself: check the track's engine first). */
enum { KIT_CF_WAVE, KIT_CF_LEVEL, KIT_CF_COARSE, KIT_CF_FINE, KIT_CF_SHAPE, KIT_CF_KTRK, KIT_CF_OSC_N };
#define KIT_CF_OSC(k, f) ((k) * KIT_CF_OSC_N + (f))
enum { KIT_CF_SYNC2 = 24, KIT_CF_RING4 = 25, KIT_CF_DETUNE = 98, KIT_CF_MODE0 = 99, KIT_CF_SPREAD = 104 };
enum { KIT_CF_BASIC, KIT_CF_MORPH, KIT_CF_NOISE };
int kit_track_cf_param_of(int track, int param);
int kit_track_cf_param(int track, int param, int value);
/* The native two-page controls on the six Felucca engines, in engine units. */
enum { KIT_NATIVE_INT, KIT_NATIVE_PERCENT, KIT_NATIVE_CUTOFF, KIT_NATIVE_ENUM };
typedef struct {
    const char *label, *unit;
    const char *const *names;
    int value, min, max, format;
} kit_native_control_t;
const char *kit_native_page(int engine, int page);
int kit_native_value_valid(int engine, int control, int value);
int kit_track_native_of(int track, int control, kit_native_control_t *control_value);
int kit_track_native(int track, int control, int value);
int kit_native_cutoff_hz(int dial);
int kit_track_filter_of(int track, kit_sound_filter_t *filter);
int kit_track_filter(int track, const kit_sound_filter_t *filter);
/* Selected FMini or Juno-106 track's spectrum before the shared effects. A negative track disables capture. */
#define KIT_SPECTRUM_BANDS 24
void kit_track_spectrum(int track);
int kit_track_spectrum_read(uint8_t bands[KIT_SPECTRUM_BANDS]);
int kit_track_spectrum_position(int track, int cutoff);   /* nominal cutoff on the spectrum axis, 0..100 */
/* API 63 (D-218): the cutoff a FILTER dial (0..127) gives on the track's engine, in Hz, before key tracking and the
 * envelope; 0 when the engine has no such filter. Native pages' cutoffs use kit_native_cutoff_hz. */
int kit_track_cutoff_hz(int track, int cutoff);
/* First two oscillators of an editable sound. Detune is signed cents, mix is oscillator 2's share (0..127). */
enum { KIT_OSC_TRI, KIT_OSC_SHARK, KIT_OSC_SAW, KIT_OSC_SQR, KIT_OSC_WIDE, KIT_OSC_NARROW, KIT_OSC_SINE, KIT_OSC_NWAVES };
enum { KIT_OSC_WAVE1, KIT_OSC_WAVE2, KIT_OSC_DETUNE, KIT_OSC_MIX };
typedef struct { uint8_t wave1, wave2, mix; int16_t detune; } kit_sound_osc_t;
int kit_track_osc_of(int track, kit_sound_osc_t *osc);
int kit_track_osc(int track, int control, int value);
/* API 45 (D-120): exact active levels of oscillators 1 and 2, without balance rounding.
 * Zero means the oscillator is off. Both calls return 0 on unsupported tracks. */
int kit_track_osc_levels_of(int track, uint8_t levels[2]);
int kit_track_osc_levels(int track, const uint8_t levels[2]);
/* Native envelopes of an editable sound. Controls are 0..127; times use the engine's dial scale. */
/* API 73 (D-263): KIT_ENV_AMP also on the six Felucca engines (their preset's A D S R, as edited; no FILTER envelope);
 * kit_track_envelope_stage_ms gives their times (1 ms + 4 s x (dial / 127)^2). */
enum { KIT_ENV_FILTER, KIT_ENV_AMP };
enum { KIT_ENV_ATTACK, KIT_ENV_DECAY, KIT_ENV_SUSTAIN, KIT_ENV_RELEASE };
int kit_track_envelope_of(int track, int kind, uint8_t values[4]);
int kit_track_envelope(int track, int kind, int control, int value);
int kit_track_envelope_ms(int track, int time_dial);      /* FMini's common time dial */
int kit_track_envelope_stage_ms(int track, int control, int time_dial);
/* Sound Edit LFO rate and depth use 0..127. The editable route has zero depth in factory presets.
 * API 111 (D-475): a rate of KIT_LFO_SYNC + 0..8 is a note length in time with the song: 4 bars, 2 bars, 1 bar, 1/2, 1/4, 1/8,
 * 1/8T, 1/16, 1/16T. While the song plays its cycle starts on the song's grid; stopped, it runs at kit_lfo_tempo's BPM. */
enum { KIT_LFO_SYNC = 128, KIT_LFO_NSYNC = 9 };
void kit_lfo_tempo(int bpm);
enum { KIT_LFO_SINE, KIT_LFO_TRI, KIT_LFO_SAW, KIT_LFO_SQUARE, KIT_LFO_NWAVES };
enum { KIT_LFO_PITCH, KIT_LFO_CUTOFF, KIT_LFO_VOLUME, KIT_LFO_NTARGETS };
typedef struct { uint8_t rate, depth, target, wave; } kit_sound_lfo_t;
int kit_track_lfo_of(int track, kit_sound_lfo_t *lfo);
int kit_track_lfo(int track, const kit_sound_lfo_t *lfo);
int kit_track_lfo_centihz(int track, int dial);
/* Real-time FMini graph markers for its newest sounding voice. Stage 1/2/3 is attack/decay or sustain/release. */
typedef struct { uint8_t amp_stage, amp_level, filter_stage, filter_level, lfo_phase; } kit_sound_motion_t;
int kit_track_motion_of(int track, kit_sound_motion_t *motion);   /* levels 0..127, phase 0..255 */
/* Temporary modulation of native FMini controls and track effects, in control steps (-127..127). */
typedef struct { int16_t cutoff, resonance, rate, drive, delay, reverb, vibrato; } kit_sound_mod_t;
void kit_track_mod_shape(int track, const kit_sound_mod_t *mod);
void kit_track_note_on(int track, int note, int vel);
void kit_track_note_off(int track, int note);
void kit_track_notes_off(int track);
/* A MIDI keyboard's controls on a track (API 17, D-044). Bend: -8192..8191, two semitones each way by default. Mod: 0..127, a
 * vibrato (5.5 Hz) up to half a semitone each way. Sustain: while on, the track's note-offs wait, then all go at once
 * when it goes off (kit_track_notes_off clears them). The drums neither bend nor wobble. */
void kit_track_bend(int track, int value);
void kit_track_bend_range(int track, int semitones);       /* 1..12, retained for the track */
int kit_track_bend_range_of(int track);
void kit_track_mod(int track, int depth);
void kit_track_sustain(int track, int on);
/* API 18 (D-045): a click (a short blip on its own voice, never on a track: 1 kHz, 2 kHz accented), level 1..10; and
 * the FM-1's tuning, -50..+50 cents on every track but the drums. */
void kit_click(int accent, int level);
void kit_tune(int cents);
/* API 24 (D-060): a reverb on the whole sound (a small Freeverb, 0 off .. 100 the most), and sound effects on a
 * voice of their own, never on a track (as the click): PFFT a low fluttering buzz (half a second), PLOP a drop, NEIGH
 * a horse's whinny (a second), GULL a seagull's cry (two falling squawks), BAA a sheep's bleat, CHIRP a small bird far off.
 * API 25 (D-064): WHISTLE a steam whistle's two blasts (choo choo), COUGH an engine's cough, SNEEZE "ah... ah... CHOO",
 * WOOF a dog's bark, MOO a cow, HOOT an owl (two hoots), HOWL a coyote. */
void kit_reverb(int level);
int kit_reverb_of(void);
/* Shared room shape: SIZE 0..127, DAMP 0..100 percent, PRE-DELAY 0..120 ms. */
typedef struct { uint8_t size, damp, pre_ms; } kit_reverb_shape_t;
void kit_reverb_shape(const kit_reverb_shape_t *shape);
/* API 82 (D-289): the shared reverb's type, the name SPACE shows. One tank after SLOOP's (D-287) for all four, set
 * apart by SIZE, DAMP and PRE-DELAY; CLASSIC (the half Freeverb) is retired. ROOM is the default. */
enum { KIT_REVERB_ROOM, KIT_REVERB_PLATE, KIT_REVERB_HALL, KIT_REVERB_SPRING };
void kit_reverb_type(int type);
int kit_reverb_type_of(void);
void kit_reverb_shape_of(kit_reverb_shape_t *shape);
int kit_reverb_tail_ms_of(void);            /* send tail processing time before pre-delay */
/* API 36 (D-093): the effects bus (ST-69), after Felucca's and fmini-1's: each track's DRIVE, then its sends into
 * three shared buses, CHORUS, DELAY and REVERB (the reverb above, fed by the sends as well as by kit_reverb's
 * level). A track's sends are 0..127; kit_track_sound sets them from the sound's preset (its FX(DIST, CHORUS, DELAY,
 * REVERB); every engine's sound, D-094) and an FMini patch also sets the bus (its twelve FX settings), as fmini-1 does; the app may change them
 * after. The bus: CHORUS TYPE 0 STEREO 1 JUNO 2 MULTI, DEPTH 0..127 (60 typical), RATE 0..127; DELAY TYPE 0 ANALOG
 * 1 DIGITAL 2 TAPE 3 SLAP, TIME 0..127 (10 ms .. 0.74 s), FEEDBACK 0..120, MIX 0..127. */
typedef struct { uint8_t cho_type, cho_depth, cho_rate, dly_type, dly_time, dly_fb, dly_mix; } kit_fx_t;
enum { KIT_SEND_DRIVE = 0, KIT_SEND_CHORUS, KIT_SEND_DELAY, KIT_SEND_REVERB };
void kit_track_sends(int track, int drive, int chorus, int delay, int reverb);
int kit_track_send_of(int track, int which);
void kit_fx_bus(const kit_fx_t *fx);
void kit_fx_bus_of(kit_fx_t *fx);
/* API 57 (D-183, D-187): each track's volume, a fader in dB (KIT_VOL_MIN -40 .. KIT_VOL_MAX +6, KIT_VOL_OFF silent),
 * a true gain after its DRIVE and before its sends, so held notes follow it; a change glides over ~6 ms.
 * 0 dB at start. kit_track_level (API 26) stays: it scales the velocity of new notes (the guided mode's mixer).
 * The meters: while on, each track's loudest sample since the last kit_track_meter (0..32767). They cost a little
 * on the audio path, so the app turns them on only while it shows them. */
#define KIT_VOL_MIN (-40)
#define KIT_VOL_MAX 6
#define KIT_VOL_OFF (-41)
void kit_track_volume(int track, int db);
int kit_track_volume_of(int track);
void kit_track_meters(int on);
int kit_track_meter(int track);
/* API 58 (D-190): each track's pan, KIT_PAN_MIN (L50) .. KIT_PAN_MAX (R50), 0 the centre, as a balance: at the centre
 * both sides play the track as before (so a song never panned sounds the same); towards L50 the right side goes down
 * to silence, and the other way round. A change glides over ~18 ms. The effects' returns stay in the centre. */
#define KIT_PAN_MIN (-50)
#define KIT_PAN_MAX 50
void kit_track_pan(int track, int pan);
int kit_track_pan_of(int track);
/* API 100 (D-416): each track's WIDTH, 0..100 (0 at start): a synth track's notes spread across left and right, the
 * low ones to the left and the high ones to the right (middle C in the middle, two octaves either side at 100). Only
 * the difference between the sides changes: both sides together play as before, so a song keeps its level. The
 * engines with their own SPREAD (OberVave, CoralFlower) keep theirs; a track coloured by its own FX plays mono. */
#define KIT_WIDTH_MAX 100
void kit_track_width(int track, int width);
int kit_track_width_of(int track);
/* API 99 (D-398): LIMIT, on at start. The output, after MASTER, is turned down at once where it would go over -1 dB
 * of full scale and comes back up over about 90 ms, in place of clipping flat; off, it clips as before. It only ever
 * turns down, never up. kit_out_meter: the output's loudest sample since the last call, after MASTER and before the
 * limiter (0..32767, 32767 for anything at full scale or over); *over (if not 0) is 1 when, since the last call, the
 * limiter turned the output down (on) or the output clipped (off). Both backends: the portable render does it. */
void kit_out_limit(int on);
int kit_out_meter(int *over);
/* API 96 (D-340): DUCK (side-chain). A track's level dips when FROM plays: any note of track FROM, or, with KEY
 * 0..127, only that note (a drums track's key, e.g. its kick). DEPTH 0 (off) .. 100 (-20 dB); it comes back with a
 * ~95 ms time constant. It rides the track's fader, so the track's sends dip with it. FROM -1 or the track itself: off. */
#define KIT_DUCK_ANY 0xFF
void kit_track_duck(int track, int depth, int from, int key);
int kit_track_duck_of(int track, int *from, int *key);   /* the depth; FROM and KEY -1 when none */
/* API 80 (D-280): a filter on a track's mix, after its DRIVE and before its fader, for the sounds with no filter of their
 * own (the drums, the Basic sounds, the six Felucca engines): a low-pass with resonance. cutoff 0..126 is 120 Hz .. 7.2 kHz,
 * KIT_MIX_FILTER_OPEN (127, the default) no filter; resonance 0..127. A change glides over a few ms. kit_mix_filter_hz:
 * a cutoff in Hz, 0 when open. */
#define KIT_MIX_FILTER_OPEN 127
void kit_track_mix_filter(int track, int cutoff, int resonance);
int kit_track_mix_filter_of(int track, int which);   /* 0 the cutoff, 1 the resonance */
int kit_mix_filter_hz(int cutoff);
/* Shared delay tone: 0 is darkest, 126 brightest, 127 uses the delay type's original tone. */
void kit_delay_tone(int tone);
int kit_delay_tone_of(void);
/* Rounded delay time of the selected type and setting, within the available delay line. */
int kit_delay_ms_of(void);
/* Track DIRT controls, 0..127. DRIVE is the existing drive send. */
typedef struct { uint8_t crush, tone, mix; } kit_dirt_t;
void kit_track_dirt(int track, const kit_dirt_t *dirt);
void kit_track_dirt_of(int track, kit_dirt_t *dirt);
int kit_dirt_bits(int crush);
int32_t kit_track_dirt_curve(int track, int32_t sample);   /* static Q15 transfer: drive, crush, mix */
/* One live performance pair. X and Y are 0..127. A negative track clears the overlay. */
enum { KIT_PERFORM_FILTER, KIT_PERFORM_WAH, KIT_PERFORM_DUB, KIT_PERFORM_SPACE, KIT_PERFORM_DIRT,
       KIT_PERFORM_WOBBLE, KIT_NPERFORM_FX };
void kit_perform_fx(int track, int pair, int x, int y);
enum { KIT_SFX_PFFT = 0, KIT_SFX_PLOP, KIT_SFX_NEIGH, KIT_SFX_GULL, KIT_SFX_BAA, KIT_SFX_CHIRP,
       KIT_SFX_WHISTLE, KIT_SFX_COUGH, KIT_SFX_SNEEZE, KIT_SFX_WOOF, KIT_SFX_MOO, KIT_SFX_HOOT, KIT_SFX_HOWL, KIT_NSFX };
void kit_sfx(int id, int level);          /* level 1..10 */
void kit_note_on(int note, int vel);      /* vel 1..127 */
void kit_note_off(int note);
void kit_all_notes_off(void);
int kit_engine_count(void);
const char *kit_engine_name(int engine);
int kit_preset_count(int engine);         /* factory presets only */
int kit_init_preset(int engine);          /* separate native INIT preset ID, or -1 if unsupported */
const char *kit_preset_name(int engine, int preset);
void kit_sound(int engine, int preset);   /* stops what sounds, then switches */
int kit_sound_engine(void);
int kit_sound_preset(void);
void kit_instrument(int inst);            /* = kit_sound(KIT_ENGINE_BASIC, inst) */
const char *kit_instrument_name(int inst);
void kit_volume(int pct);                 /* 0..100, before the MASTER pot */
void kit_volume_limit(int pct);           /* hard ceiling (kid-safe); kit_volume is clamped to it */

/* -------------------------------------------------------------------------- song --- */
/* A song (API 10, D-031): a key (AUTO or locked), a tempo and up to 8 bars of 4/4, with four tracks of notes.
 * Times are in ticks, KIT_TICKS_PER_BEAT a beat. What is recorded is kept as it was played: nothing quantises it or
 * changes it (GRID and FEEL, API 22, only move where it plays). kit_seq_* play a song, looping, on the tracks' sounds, and record into one track while it plays. */
#define KIT_TICKS_PER_BEAT 24
#define KIT_BEATS_PER_BAR 4
#define KIT_TICKS_PER_BAR (KIT_TICKS_PER_BEAT * KIT_BEATS_PER_BAR)
#define KIT_SONG_MAX_BARS 8
#define KIT_SONG_MAX_NOTES 120                  /* per track (API 80, D-280: 128 before, the room for MOTION) */
#define KIT_SONG_POOL_NOTES (4 * KIT_SONG_MAX_NOTES)   /* API 83 (D-296): a sequence's notes, shared by its tracks */
typedef struct { uint16_t start, len; uint8_t note, vel; } kit_song_note_t;
typedef struct {
    uint8_t key_auto;                           /* 1: the key is worked out from the notes (kit_keys_for_notes) */
    uint8_t key_tonic, key_minor;               /* the locked key (or the last one chosen) */
    uint8_t bpm, bars;                          /* KIT_TEMPO_MIN..MAX, 1..KIT_SONG_MAX_BARS */
    uint8_t unpitched;                          /* API 19 (D-046): the tracks that are drums, a bit each (the key and
                                                 * transposing leave them out); kit_song_init: KIT_TRACK_DRUMS */
    uint8_t count[KIT_NTRACKS];
    kit_song_note_t notes[KIT_SONG_POOL_NOTES]; /* API 83 (D-296): the tracks' notes one after another, each by start;
                                                 * reach a track's with kit_song_notes, change its count with kit_song_resize */
} kit_song_t;
/* API 83 (D-296, #166): track t's notes (count[t] of them), after those of the tracks before it */
static inline kit_song_note_t *kit_song_notes(const kit_song_t *s, int t)
{
    int u, o = 0;
    for (u = 0; u < t; u++) o += s->count[u];
    return (kit_song_note_t *)&s->notes[o];
}
/* API 83: track's count to n (at most KIT_SONG_MAX_NOTES, and the sequence's KIT_SONG_POOL_NOTES in all), the later tracks'
 * notes moved along; notes it adds come after the track's last, zeroed. 0, or -1 (nothing changed) when they don't fit. */
int kit_song_resize(kit_song_t *s, int track, int n);
void kit_song_init(kit_song_t *s, int bpm, int bars);        /* empty, key AUTO */
int kit_song_length(const kit_song_t *s);                    /* ticks */
int kit_song_add(kit_song_t *s, int track, int start, int len, int note, int vel);   /* 0, or -1 when full */
int kit_song_add_chord(kit_song_t *s, int track, int bar, const uint8_t *notes, int n, int vel);   /* one bar long */
void kit_song_clear(kit_song_t *s, int track);
void kit_seq_play(kit_song_t *s);                            /* from the top, looping; s must stay valid */
void kit_seq_play_at(kit_song_t *s, int tick);              /* API 79 (D-269): from tick of the loop, looping; 0 or past the end: the top */
/* API 29 (D-081): the sequencer's chain. kit_seq_next: on the next bar line (the end of the loop at the latest) go on
 * with s from its top (its own length) instead of carrying on; NULL cancels; play, resume and stop cancel it.
 * kit_seq_song: the song playing (NULL: none). */
void kit_seq_next(kit_song_t *s);
kit_song_t *kit_seq_song(void);
/* API 98 (D-396): go on with s at once, at the same place in the loop, with no restart: the notes sounding keep on and the
 * recording goes into s from now. s must be as long as the song playing (a copy of it); otherwise nothing changes. */
void kit_seq_swap(kit_song_t *s);
/* API 29: an app's large data (the sequencer's sequences) in the RAM pool, zeroed at boot: `static T x[n] KIT_BIG;` */
#define KIT_BIG __attribute__((section(".pool")))
void kit_seq_stop(void);
/* MIDI clock (API 17, D-044). A MIDI clock is 24 a beat, as the song's ticks: while following, the song player moves a
 * tick for each clock that comes in (USB or the TRS jack) instead of by time, so it keeps exactly in time with the
 * other gear; with no clock it waits. Resume plays on from where kit_seq_stop stopped it (MIDI Continue). Clock out:
 * while on and not following, PLAY sends Start, then a clock a tick, and stopping sends Stop, over USB. */
void kit_seq_follow(int on);
int kit_seq_following(void);
void kit_seq_resume(kit_song_t *s);
int kit_seq_clock_bpm(void);                                 /* the clock in's tempo, rounded; 0 when none for a second */
void kit_seq_clock_out(int on);
/* The metronome and the count-in (API 18, D-045). Metronome: while the song plays, a click on every beat at level
 * 1..10 (0: none), accented on the bar's first. Count-in: bars (1 or 2) of clicks at the song's tempo, then the song
 * plays from the top on the beat after the last; kit_seq_counting says how many beats are left (0: not counting);
 * kit_seq_stop cancels it. */
void kit_seq_metronome(int level);
void kit_seq_count_in(kit_song_t *s, int bars, int level);
int kit_seq_counting(void);
int kit_seq_playing(void);
int kit_seq_tick_fine(void);                                 /* sixteenths of a song tick, -1 when stopped */
int kit_seq_tick(void);                                      /* where the song is (ticks), -1 when stopped */
void kit_seq_record(int track);                              /* record into track while playing; -1: no */
/* API 66 (D-246): the song player plays in the audio interrupt. An app that changes a song's notes itself, more than
 * one store at a time (shifting notes, copying a song, setting a count and its notes), holds the player around it:
 * kit_seq_hold(1) before, kit_seq_hold(0) after (they nest). Meanwhile the player waits; it plays what is due a block
 * (0.7 ms) later. kit_song_* and kit_seq_* hold it themselves. */
void kit_seq_hold(int on);
/* API 67 (D-247): the cores the sound runs on: 2, or 1 in an app without app_cores = 2 or after the second core was
 * given up (on some FM-1s it reads the RAM wrong now and then: it is then held until the FM-1 is switched off, and the
 * render runs on one) */
int kit_cores(void);
void kit_seq_note_on(int track, int note, int vel);          /* play a note, and record it when armed */
void kit_seq_note_off(int track, int note);
/* API 108 (D-450): kit_seq_note_on (vel 1..255, KIT_VEL_ENV allowed) or kit_seq_note_off (vel 0) at kit_ms() == ms,
 * played by the audio interrupt in the block it falls in, so it keeps time however slow the main loop is; queued
 * in order (24 at most: 0 when full, then play it yourself). kit_seq_note_at_flush: a track's queued notes dropped,
 * its queued let-gos done now */
int kit_seq_note_at(int track, int note, int vel, uint32_t ms);
void kit_seq_note_at_flush(int track);
/* GRID and FEEL (API 22, D-051): how a track's notes are placed as the song plays; what is recorded is not changed, so
 * GRID 0 plays it as played again. GRID: a grid in ticks (6 a sixteenth, 12 an eighth, 4 and 8 their triplets), each
 * note played at the nearest grid place. FEEL, by pitch class (a drums track's groups are its pitch classes), with a
 * GRID only: swing 50..75 % (an off-sixteenth played late: 50 straight, 66 the MPC's), shift -40..40 ms (late or
 * early), loose 0..30 ms (a fixed small variation per step, the same every loop). NULL: straight. kit_seq_place: where
 * note i of track plays, in sixteenths of a tick from the loop's start (the screen draws it there). */
typedef struct { uint8_t swing; int8_t shift_ms; uint8_t loose_ms; } kit_feel_t;
void kit_seq_grid(int track, int ticks);
/* API 30 (D-082): the sequencer's QUANTIZE. The grid in sixteenths of a tick (KIT_TICKS_PER_BEAT * 16 a beat: a 1/64 note
 * is 24, a 1/16 96; 0 as played) and STRENGTH, how far a note moves toward it (0..100 %); only the playback changes.
 * kit_seq_grid(t, ticks) is kit_seq_quantize(t, ticks * 16, 100). A note recorded less than half a 16th before the loop's
 * end goes on the next loop's first step. */
void kit_seq_quantize(int track, int fine, int strength_pct);
void kit_seq_feel(int track, const kit_feel_t *by_pitch_class);
void kit_seq_feel_note(int track, int note, kit_feel_t f);   /* API 23: one note's (a drums pad's) own feel */
void kit_seq_rec_grid(int track, int ticks);   /* API 46 (D-127): notes recorded into track land on the nearest
                                                 * multiple of ticks (0: as played); the playback is not changed */
int kit_seq_place(const kit_song_t *s, int track, int i);
/* the song's settings (API 11, D-032: concept v0.2's GLO page underneath): none of them changes a note that was played,
 * except kit_song_transpose, which is the explicit way to move the song */
int kit_song_key(const kit_song_t *s, int *tonic, int *minor);  /* the key: locked, or AUTO's best from the bass, melody
                                                                   and chords; returns 1 when sure, 0 when ambiguous */
void kit_song_lock_key(kit_song_t *s, int tonic, int minor);    /* the notes stay as they are */
void kit_song_auto_key(kit_song_t *s);
void kit_song_transpose(kit_song_t *s, int semitones);          /* every note but the drums', and a locked key */
void kit_song_set_tempo(kit_song_t *s, int bpm);                /* while playing: on from the same tick */
void kit_song_set_bars(kit_song_t *s, int bars);                /* notes beyond the end are kept, not played */

/* ------------------------------------------------------------------------- music --- */
/* Ported from Sketchpad core/notes and core/scales; factory/oracle checks it gives the same
 * answers for every key. Names are ASCII: "C#", "Bb". */
typedef struct {
    const char *id, *name;
    uint8_t n;                  /* notes in the scale */
    uint8_t iv[8];              /* semitones above the tonic */
    uint8_t minor;              /* 1 = a minor-mode scale (spelling follows the minor key) */
} kit_scale_t;
extern const kit_scale_t KIT_SCALES[];
extern const int KIT_NSCALES;

enum { KIT_NAMES_LETTERS = 0, KIT_NAMES_SOLFEGE };
int kit_pc(int note);                                    /* pitch class 0..11 */
int kit_octave(int note);                                /* 60 -> 4 */
int kit_is_white(int note);
const char *kit_note_name(int note, int names);         /* sharps: "C#" / "Do#" */
/* The note spelled as the key of (tonic, minor) writes it: Eb in C minor, F# in G. */
const char *kit_note_name_in_key(int note, int tonic, int minor, int names);
int kit_scale_has(const kit_scale_t *s, int tonic, int note);
int kit_scale_degree(const kit_scale_t *s, int tonic, int note);   /* 1..n, or 0 if not in scale */
/* Which scales fit (API 15, D-041): Sketchpad core/scales fitScales. The scales on tonic, ranked by the share of the
 * pitch classes in `used` (bit p: pitch class p) that they hold, best first, fewer notes first on a tie; out[i] is an
 * index into KIT_SCALES and held[i] how many of the used pitch classes it holds (of *nused). Up to limit (17: all). */
int kit_fit_scales(uint16_t used, int tonic, uint8_t *out, uint8_t *held, int limit, int *nused);

/* Run orders (Sketchpad core/arpeggio runOrder): the notes, unique, in the order a run plays them. Up; down; up and
 * back down without repeating the top or the bottom (so it loops); or every note once in an order fixed by `seed`,
 * keeping the top note for last when end_on is 1 (a scale's top). `out` holds up to 2 n notes; returns how many. */
enum { KIT_RUN_UP = 0, KIT_RUN_DOWN, KIT_RUN_UPDOWN, KIT_RUN_RANDOM, KIT_NRUNS };
int kit_run_order(const uint8_t *notes, int n, int pattern, uint32_t seed, int end_on, uint8_t *out);
/* Tempo (Sketchpad core/transport, D-117 there; D-048 here): 40..240 BPM, steps of 5; a beat in ms */
#define KIT_TEMPO_MIN 40
#define KIT_TEMPO_MAX 240
#define KIT_TEMPO_START 90
#define KIT_TEMPO_STEP 5
int kit_tempo_clamp(int bpm);
uint32_t kit_beat_ms(int bpm);

/* chords and keys (API 9, D-030): Sketchpad core/harmony and core/chords, checked by the oracle */
enum { KIT_Q_MAJOR = 0, KIT_Q_MINOR, KIT_Q_DIM, KIT_Q_AUG, KIT_Q_OTHER,
       KIT_Q_SUS2, KIT_Q_SUS4 };   /* chord types for kit_colour_chord (API 13); kit_triads never gives them */
typedef struct {
    uint8_t root;               /* pitch class */
    uint8_t quality;            /* KIT_Q_* */
    uint8_t n;                  /* notes: 3 for a triad */
    uint8_t notes[4];           /* MIDI, ascending from the root at C3 (Sketchpad's voicing) */
    char roman[8];              /* "I", "ii", "viio", "bVII" ... (ASCII: b flat, # sharp, o diminished, + augmented) */
} kit_chord_t;
int kit_triads(int tonic, int scale, kit_chord_t out[7]);   /* a seven-note scale's triads; 0 for other scales */
const char *kit_quality_sym(int quality);                   /* "", "m", "dim", "aug" */
int kit_inversion(const kit_chord_t *c, int inv, uint8_t *out);   /* 0 root position, 1, 2: the notes, ascending */
typedef struct {
    int fits;                   /* chords whose notes are all in the key */
    uint32_t outside;           /* bit i: chord i is not */
    int ok;                     /* every chord fits */
    int suggest_tonic;          /* -1, or a key that holds more of the chords */
    int suggest_minor, suggest_fits;
} kit_keyfit_t;
void kit_key_fit(const kit_chord_t *prog, int n, int tonic, int minor, kit_keyfit_t *out);   /* n <= 32 */
typedef struct { uint8_t note; uint16_t len; } kit_note_ev_t;     /* a played note and its length (any unit) */
typedef struct {
    uint8_t tonic, minor;
    uint16_t outside;           /* bit p: pitch class p was played but is not in the key */
    uint8_t evidence;           /* 0..4: the first, last, lowest and most-played notes that are the tonic */
    uint32_t held, total;       /* the playing the key holds, of all of it (fit = held / total) */
} kit_key_cand_t;
/* the keys played notes could be in, best first (up to limit, of 24); *ambiguous when they can't tell */
int kit_keys_for_notes(const kit_note_ev_t *ev, int n, kit_key_cand_t *out, int limit, int *ambiguous, uint16_t *heard);

/* colour chords (API 12, D-033): a triad with a colour, in one of five voicings. The chords are Sketchpad's (core/chords
 * DICTIONARY: intervals and symbols), the voicings core/voicing voicingsFor's and core/chords inversions; the next chord
 * is core/harmony suggestNextChords' first choice. Checked by the oracle. */
enum { KIT_COL_NONE = 0, KIT_COL_SUS2, KIT_COL_SUS4, KIT_COL_7, KIT_COL_MAJ7, KIT_COL_9, KIT_COL_11, KIT_COL_13,
       KIT_COL_ADD9, KIT_COL_6, KIT_NCOLS };
enum { KIT_VOICE_ROOT = 0, KIT_VOICE_INV1, KIT_VOICE_INV2, KIT_VOICE_OPEN, KIT_VOICE_WIDE, KIT_NVOICINGS };
#define KIT_CHORD_MAX 8
typedef struct {
    uint8_t root;               /* pitch class */
    uint8_t bass;               /* pitch class of a bass note under the chord (a slash chord), or 0xFF */
    uint8_t n;
    uint8_t notes[KIT_CHORD_MAX];   /* MIDI, ascending */
    const char *sym;            /* Sketchpad's symbol in ASCII: "m9", "m7b5", "m(add9)" */
} kit_vchord_t;
const char *kit_colour_name(int colour);                    /* "", "sus2", "sus4", "7", "maj7", "9", "11", "13", "add9", "6" */
const char *kit_colour_sym(int quality, int colour);        /* the chord a triad becomes with a colour: (minor, 9) -> "m9" */
/* The chord on root (pitch class) with that triad quality and colour, voiced from base (48: Sketchpad's C3); slash3 puts the
 * triad's 3rd in the bass, below the chord. Returns the number of notes (0 for an unknown colour or voicing). */
int kit_colour_chord(int root, int quality, int colour, int slash3, int voicing, int base, kit_vchord_t *out);
int kit_chord_label(const kit_vchord_t *c, int tonic, int minor, char *out, int len);   /* "Dm9", "C/E", spelled in the key */
int kit_next_degree(int tonic, int minor, int degree);      /* the likely next chord (0..6) after the key's chord `degree` */
/* What played notes are (API 13, D-035): Sketchpad core/chords identifyChord, exact (every tone of the chord, nothing
 * else), its best reading, labelled in the key: "Cmaj7", "C/E", "C + G" for two notes. Returns 0 when the notes are no
 * chord it knows (and out is ""), else 1; *root the chord's root (pitch class). */
int kit_identify_chord(const uint8_t *notes, int n, int tonic, int minor, char *out, int len, int *root);
/* The closest chord (API 16, D-042): Sketchpad identifyChord with missing: the dictionary chord the notes are part of,
 * the fewest of its tones missing (and the root in the bass) first: "Cmaj9/E". Returns how many tones are missing,
 * or -1 when the notes (three or more different) belong to no chord in the dictionary (out is then ""). */
int kit_closest_chord(const uint8_t *notes, int n, int tonic, int minor, char *out, int len);
/* The melody guide (API 21, D-049): Sketchpad core/melody melodyRole. Over a chord (its pitch classes, a bit each) and a
 * scale (the same): a note of the chord is STABLE (lands well), else one of the scale MOVES, else it PULLS. */
enum { KIT_MEL_STABLE = 0, KIT_MEL_MOVES, KIT_MEL_PULLS };
int kit_melody_role(int pc, uint16_t chord_pcs, uint16_t scale_pcs);
/* Figures (API 21, D-049): Sketchpad core/figures renderFigure. A step: its place and length in sixteenths and a role;
 * the chord as its root's pitch class and its notes as intervals from its lowest (in Sketchpad's order); the scale as
 * pitch classes. Seeded (Sketchpad's rng): the same seed, the same notes. Returns the notes written to out (at most n). */
enum { KIT_FIG_ROOT = 0, KIT_FIG_OCTAVE, KIT_FIG_FIFTH, KIT_FIG_THIRD, KIT_FIG_TOP, KIT_FIG_CHORDTONE, KIT_FIG_STEP,
       KIT_FIG_STEPUP, KIT_FIG_STEPDOWN, KIT_FIG_APPROACH };
typedef struct { uint8_t pos, dur, role; } kit_fig_step_t;
typedef struct { uint8_t note, pos, dur, role; } kit_fig_note_t;
int kit_render_figure(const kit_fig_step_t *steps, int n, int root_pc, const uint8_t *iv, int niv, int next_root_pc,
                      uint16_t scale_pcs, int32_t seed, int center, kit_fig_note_t *out);

/* ------------------------------------------------------------------------ player --- */
/* Plays a sequence of notes by itself, one every step_ms, each sounding for 92 % of a step (Sketchpad's breath before
 * the next), on the current sound. Each note it starts arrives as KIT_EV_PLAY_NOTE, so the app can light and name
 * it; a sequence that does not loop ends with KIT_EV_PLAY_END. Up to KIT_PLAY_MAX notes. */
#define KIT_PLAY_MAX 64
void kit_play_start(const uint8_t *notes, int n, uint32_t step_ms, int vel, int loop);
void kit_play_stop(void);
int kit_playing(void);

/* -------------------------------------------------------------------------- midi --- */
/* In: KIT_EV_MIDI_* events above, from the USB-MIDI port and the TRS MIDI IN jack (the app decides whether a note
 * plays). Out: over USB-MIDI to a computer or tablet; dropped when nothing is connected. Channels 1..16. */
void kit_midi_note_on(int channel, int note, int vel);
void kit_midi_note_off(int channel, int note);
void kit_midi_cc(int channel, int controller, int value);
void kit_midi_bend(int channel, int value);     /* API 112: pitch bend out, 0..16383, 8192 the middle */
int kit_midi_connected(void);   /* 1 while a USB host has the MIDI port open */
void kit_midi_realtime(int byte);   /* API 17: one real-time byte out over USB: 0xF8 clock, 0xFA Start, 0xFB Continue, 0xFC Stop */

/* ------------------------------------------------------------------------- store --- */
/* One record that survives power-off: settings, progress. kit_store_save queues the record and returns at once;
 * the kit writes it to flash when it has stayed the same for 2 s, at least 60 s after the last write, while no
 * key is held and nothing sounds, and only if it differs from what is stored. So an app may save on every change
 * without wearing the flash; a power-off loses at most the last minute's changes. A power cut during a write keeps
 * the previous record. The store never erases another firmware's data: if its flash is all taken by others, the
 * write fails and kit_store_status() says KIT_STORE_ERR_FULL. */
#define KIT_STORE_MAX 1024
enum { KIT_STORE_ERR_SIZE = -1, KIT_STORE_ERR_FULL = -2, KIT_STORE_ERR_FLASH = -3 };
int kit_store_load(void *buf, int len);         /* bytes loaded into buf (at most len); 0 = nothing saved */
int kit_store_save(const void *buf, int len);   /* 0 = queued; KIT_STORE_ERR_SIZE = too big (nothing queued) */
int kit_store_pending(void);                    /* 1 while a queued record waits to be written */
int kit_store_status(void);                     /* the last write: 0 or KIT_STORE_ERR_* (the previous record stands) */
#define KIT_STORE_SETTLE_MS 2000u
#define KIT_STORE_GAP_MS 60000u
/* API 72 (D-261): a second record, for the sounds a player saves (USER). As the store: the same sectors and pacing, a
 * power cut keeps the previous record, another firmware's data is never erased; its own record, so the store's
 * settings and the sounds never crowd each other. kit_sounds_save does not copy: the kit writes what buf holds when
 * the record is due, so buf is the app's (static) and the app calls kit_sounds_save again after each change. Errors as
 * the store's (KIT_STORE_ERR_*). */
#define KIT_SOUNDS_MAX 2048
int kit_sounds_load(void *buf, int len);        /* bytes loaded into buf (at most len); 0 = nothing saved */
int kit_sounds_save(const void *buf, int len);  /* 0 = queued; KIT_STORE_ERR_SIZE = too big (nothing queued) */
int kit_sounds_pending(void);                   /* 1 while the queued record waits to be written */
int kit_sounds_status(void);                    /* the last write: 0 or KIT_STORE_ERR_* (the previous record stands) */

/* ------------------------------------------------------------------------------ bank --- */
/* API 31 (D-085): one big record that survives power-off, for the song. As the store, but up to KIT_BANK_MAX bytes,
 * written sooner (when it has stayed the same for 3 s, at least 10 s after the last write) and only while nothing
 * plays, no key is held and the song is stopped. A power cut during a write keeps the previous record; the bank never
 * erases another firmware's data (KIT_BANK_ERR_FULL). */
#define KIT_BANK_MAX 16320
enum { KIT_BANK_ERR_SIZE = -1, KIT_BANK_ERR_FULL = -2, KIT_BANK_ERR_FLASH = -3 };
int kit_bank_load(void *buf, int len);          /* bytes loaded into buf (at most len); 0 = nothing saved */
int kit_bank_save(const void *buf, int len);    /* 0 = queued; KIT_BANK_ERR_SIZE = too big (nothing queued) */
int kit_bank_pending(void);                     /* 1 while a queued record waits to be written */
uint8_t *kit_bank_buf(void);                    /* the bank's own KIT_BANK_MAX buffer, to build a record in and pass to
                                                 * kit_bank_save (no copy): taking it drops a record queued and not yet
                                                 * written (API 87, #298) */
int kit_bank_status(void);                      /* the last write: 0 or KIT_BANK_ERR_* (the previous record stands) */
#define KIT_BANK_SETTLE_MS 3000u
#define KIT_BANK_GAP_MS 10000u

/* ------------------------------------------------------------------------ usb audio --- */
/* API 48 (D-130, ST-98): the FM-1 is a USB audio device both ways (class compliant, 16-bit stereo, 44.1 kHz): its
 * output always goes to the computer, and the computer's audio always comes in. MONITOR says when that input is heard
 * through the FM-1: off, while sampling (kit_usb_audio_sampling(1): the app's TAKE or CHOP shows), or always; IN LEVEL
 * -12..+24 dB. kit_usb_audio_connected: a computer has opened the FM-1's audio (either way). The host simulator has
 * no USB: never connected. */
enum { KIT_USB_MON_OFF = 0, KIT_USB_MON_SAMPLING, KIT_USB_MON_ON };
void kit_usb_audio(int monitor, int in_db);
void kit_usb_audio_sampling(int on);
int kit_usb_audio_connected(void);
/* API 59 (D-195, #63): SPEAKER. Off: while a computer records the FM-1 (kit_usb_recording: it has opened the FM-1's
 * audio towards it), the FM-1's own output is silent: the speaker and the headphone jack, one line on an FM-1 (the
 * jack mutes the speaker; nothing mutes the speaker alone). What goes over USB is the same either way. On (default):
 * it plays. MASTER (and kit_volume) also sets how loud the monitored input is heard; the take keeps IN LEVEL. */
void kit_usb_speaker(int on);
int kit_usb_recording(void);

/* --------------------------------------------------------------------------- samples --- */
/* API 49 (D-132, ST-99): samples in flash, 4-bit IMA ADPCM at 22050 Hz, two samples a byte (low nibble first), in
 * three slots: MY KIT 1 and MY KIT 2 (7.06 s each) and SAMPLE (10.03 s), from 0x9F000 to 0xE0000. kit_smp_erase stops
 * the sound a moment (a flash erase stops everything); kit_smp_write adds bytes to an erased part. A take records the
 * input (USB audio in on the FM-1; app-host --input on the PC) into SAMPLE: kit_take_arm arms it at once and waits for the
 * input to pass threshold (0..32767; 0: at once), kit_take_stop ends it, and it ends by itself when SAMPLE is full.
 * It is KIT_TAKE_ENDING while it is saved (API 61, D-203): the sound faded out, the sectors it needs erased, a sector
 * a main loop pass (D-146), then written; then KIT_TAKE_DONE and the sound back.
 * A drums key plays a part of a slot with kit_drum_pad_sample (start and length in samples; the decoder's state at
 * start from kit_smp_state_at; length 0: the kit's own sound again). */
enum { KIT_SMP_KIT1 = 0, KIT_SMP_KIT2, KIT_SMP_SAMPLE, KIT_SMP_SLOTS };
#define KIT_SMP_RATE 22050
typedef struct { int16_t pred; uint8_t idx; } kit_ima_t;
int kit_smp_bytes(int slot);
const uint8_t *kit_smp_data(int slot);
int kit_smp_erase(int slot);
int kit_smp_erase_sector(int slot, int i);   /* API 62 (D-212): only the slot's 4 KB sector i; the sound stops a moment */
int kit_smp_write(int slot, int off, const void *src, int n);
void kit_smp_state_at(int slot, int pos, kit_ima_t *st);
void kit_smp_states(int slot, const int *pos, int n, kit_ima_t *out);   /* at n rising positions, in one pass */
void kit_smp_peaks(int slot, int from, int to, uint8_t *peaks, int cols);   /* the loudest of each column, 0..255 */
int kit_smp_hits(int slot, int len, int *at, int max);   /* where the hits start (the first at 0); how many */
/* API 91 (D-320, #315): silence samples [from, to) of a slot, fading out over the fade samples before from and in over the
 * fade samples after to; st is the decoder's state at from - fade. The part is rewritten in flash (its 4 KB sectors erased
 * and written again, the screen's memory lent as the buffer: draw the screen again after; the sound stops a moment) so that
 * the decoder lands back exactly on the sample's own state a few samples after to + fade: the rest of the slot plays as it
 * did and each state taken after that point stays right. Returns where the rewrite ends (at most limit), or -1: nothing
 * changed (a part out of the slot, the screen's rows lent to a take, or no landing found). */
int kit_smp_silence(int slot, int from, int to, int fade, const kit_ima_t *st, int limit);
enum { KIT_TAKE_IDLE = 0, KIT_TAKE_ARMED, KIT_TAKE_RECORDING, KIT_TAKE_ENDING, KIT_TAKE_DONE };
int kit_take_arm(int threshold);
/* API 95 (D-336, #329): RESAMPLE. kit_take_source(KIT_TAKE_FROM_MIX) makes a take record Doinua's own sound: the mix after
 * the track effects, the delay and the reverb, before the click, the sound effects and the USB input, at full scale (a
 * sample played back at unity is as loud as it was); kit_input_level then reads that mix. KIT_TAKE_FROM_INPUT (the start)
 * takes the USB input again. kit_take_arm(KIT_TAKE_ON_BAR) waits for the sequencer's next bar line (it records at once
 * when the song is not playing: the app arms with 0 then). */
enum { KIT_TAKE_FROM_INPUT = 0, KIT_TAKE_FROM_MIX };
#define KIT_TAKE_ON_BAR (-1)
void kit_take_source(int src);
void kit_take_stop(void);
int kit_take_state(void);
int kit_take_samples(void);
int kit_input_level(int *peak);
/* API 61 (#102, D-203): the first screen row drawing reaches. From kit_take_arm until the take is saved, the
 * screen's first rows hold it: they keep their picture on the panel, and only the rows from here down draw. */
int kit_screen_top(void);
void kit_drum_pad_sample(int track, int pad, int slot, int start, int len, const kit_ima_t *st);
/* TRIM (API 51, D-135, R-425..R-427): a key's slice backwards (rev) and its GAIN (Q8: 256 is as it is). Backwards, a
 * slice is decoded a block at a time from states kept for it (made here, in the main loop: call it there). */
/* API 71: per-slice settings, copied at note-on. Frequencies index the tables below.
 * type 0..3 off/LP/HP/BP, resonance and width/mix in %, env -100..100,
 * low/mid/high +/-12 dB, delay 5..35 ms, detune 0..15 cents. */
typedef struct {
    uint8_t type, cutoff, resonance;
    int8_t env, low, mid, high;
    uint8_t freq, width, delay, detune, mix;
} kit_sample_edit_t;
#define KIT_SAMPLE_DEFAULT {0,20,0,0,0,0,0,9,0,17,0,50}
extern const uint16_t kit_cut_hz[31], kit_mid_hz[21];
void kit_drum_pad_edit(int track, int pad, const kit_sample_edit_t *edit);
/* NOTE ON sample sustain. Start and end are percentages of the trim, fade in ms.
 * AUTO reports its chosen controls. Return the effective mode, zero if unavailable. */
enum { KIT_LOOP_OFF, KIT_LOOP_AUTO, KIT_LOOP_FORWARD, KIT_LOOP_PING };
typedef struct { uint8_t mode, start, end, fade; } kit_sample_loop_t;
int kit_drum_pad_loop_mode(int track, int pad);
int kit_drum_pad_loop(int track, int pad, int slot, kit_sample_loop_t *setting);
void kit_drum_pad_trim(int track, int pad, int rev, int gain);
/* ENV (API 53, D-137, R-428..R-440): one pad played across the keys. A note on a drums track with KIT_VEL_ENV in its
 * velocity plays the track's ENV pad at that note's pitch, from the note the pad sounds (root, in cents: 6900 is A4),
 * through kit_track_note_on and kit_seq_note_on alike, so REC keeps it and the song plays it back; a chord's notes do
 * not stop each other (no mute group). The velocity's other 7 bits are the velocity. */
#define KIT_VEL_ENV 0x80
void kit_drum_env(int track, int pad, int root_cents);
int kit_smp_root(int slot, int start, int len, const kit_ima_t *st);   /* the note a part sounds, cents (6900: A4); -1: none */
/* API 54 (D-144): a loop's key and tempo, as the Sampler Lab finds them; for a take of 1.5 s or more without one pitch
 * (R-442, R-443). kit_smp_key: its first 8 s against the 24 keys, the tonic 0..11 (C..B) plus 12 for minor, or -1 (no key
 * fits: r <= 0.6); kit_smp_bpm: the repeat of its hits, 70..180 BPM, or 0 (no clear tempo). Slow (up to ~0.2 s): once. */
int kit_smp_key(int slot, int start, int len, const kit_ima_t *st);
int kit_smp_bpm(int slot, int start, int len, const kit_ima_t *st);
/* a part of a slot read from a known state (a MY KIT copy starts in the middle of a take's stream): the state at to,
 * from st at from; and the loudest of each of cols columns (0..255) and of the whole part (0..32767) */
void kit_smp_advance(int slot, int from, int to, kit_ima_t *st);
int kit_smp_scan(int slot, int from, int to, const kit_ima_t *st, uint8_t *peaks, int cols);
/* API 94 (D-332, #324): the sample slots over USB. A computer (the web page) reads the slots and their keys and, after a yes
 * on the FM-1, writes one (docs/SAMPLES-USB.md). The app registers how to read and set a MY KIT slot's keys: keys fills
 * up to max keys, returns how many; set gives a slot new keys (n 0: none, the slot is being replaced) and saves them,
 * 0 when kept; take_bytes: the take's bytes in SAMPLE, for INFO (SAMPLE is read only). KIT_SMX_ASK: a computer asks to replace MY KIT 1 or 2
 * (kit_smx_asked: which, how many bytes); the app shows it and answers with kit_smx_answer. KIT_SMX_FAILED: a load stopped
 * (cancelled, a wrong checksum, no frame for 5 s): the slot is empty; kit_smx_answer says the player has seen it. */
typedef struct { uint8_t key; int32_t start, len; } kit_smx_key_t;   /* a MY KIT key: its part of the slot, samples */
typedef struct {
    int (*keys)(int slot, kit_smx_key_t *out, int max);
    int (*set)(int slot, const kit_smx_key_t *keys, int n);
    int (*take_bytes)(void);
} kit_smx_app_t;
enum { KIT_SMX_IDLE = 0, KIT_SMX_ASK, KIT_SMX_ERASING, KIT_SMX_LOADING, KIT_SMX_KEYS, KIT_SMX_FAILED };
/* API 103. USER preset requests (USB 0x49). Return the reply length, up to 68 bytes.
 * The callback runs on the main loop, never in the audio interrupt. */
typedef int (*kit_preset_usb_fn)(const uint8_t *request, int n, uint8_t *reply);
void kit_preset_usb_register(kit_preset_usb_fn fn);
void kit_smx_register(const kit_smx_app_t *app);
int kit_smx_state(void);
int kit_smx_asked(int *slot, int *bytes, int *done);   /* the slot asked for or loading, its bytes, how many came */
void kit_smx_answer(int yes);
/* API 84 (D-300, #142): the Grain engine's sample, a track's. Each Grain sound brings one of the factory samples
 * (kit_grain_factory_name); kit_track_grain_factory sets one, kit_track_grain_slice a part of a slot (a MY KIT slice: its
 * start, length and the decoder's state at its start, as kit_drum_pad_sample; len 0 lets it go: API 88, the sound's own factory sample
 * plays again). Choosing another Grain sound keeps a slice. kit_track_grain_source: the factory sample's
 * number, KIT_GRAIN_SLICE, or -1 (none). kit_track_grain_peaks: the sample's outline, the loudest of each of cols
 * columns (0..255); it returns the sample's length in ms (0: none). kit_track_grain_heads: the grains sounding (where each reads, per mille of the sample; its
 * envelope now, 0..255; 1 an octave up), for the pages' animation. The main loop's (slices: the decoder's states are
 * made there, as REVERSE's). */
#define KIT_GRAIN_SLICE 100
typedef struct { uint16_t pos; uint8_t env, up; } kit_grain_head_t;
int kit_grain_factory_count(void);
const char *kit_grain_factory_name(int i);
int kit_track_grain_factory(int track, int i);
int kit_track_grain_slice(int track, int slot, int start, int len, const kit_ima_t *st);
int kit_track_grain_source(int track);
int kit_track_grain_peaks(int track, uint8_t *peaks, int cols);
int kit_track_grain_heads(int track, kit_grain_head_t *heads, int max);

/* -------------------------------------------------------------------------- misc --- */
uint32_t kit_ms(void);
/* FM-1 battery divider, 0..1023. Zero means no reading. This is not a percent. */
int kit_battery_raw(void);
uint32_t kit_random(void);
void kit_log(const char *s);    /* USB serial on the device, stdout on the host */

/* ------------------------------------------------------------------ GLITCH (API 89, D-313) --- */
/* Glitch moves on the tracks in a mask, locked to the song. A pattern gives each of a bar's 16 steps a move; a punch-in
 * (kit_glitch_punch) is held over it. Moves on notes (SHUFFLE, REPEAT x2..x4, OCTAVE, PLAY's 1/4 1/8 1/8T and OCT) change
 * which notes the song player starts on those tracks; the others work on those tracks' sound (the glitch bus), and the
 * ones that read back (REPEAT x8, GRAIN, REVERSE, TAPE STOP, MP3, PLAY's 1/16 1/32 RISE REV SCRATCH STOP ROBOT) need a
 * buffer from the app (kit_glitch_buffer): without one they pass the sound as it is. Only while the song plays. */
enum { KIT_GL_NONE, KIT_GL_CUT, KIT_GL_X2, KIT_GL_X3, KIT_GL_X4, KIT_GL_X8, KIT_GL_GRAIN, KIT_GL_SHUFFLE, KIT_GL_OCT_UP,
       KIT_GL_OCT_DOWN, KIT_GL_REVERSE, KIT_GL_STOP, KIT_GL_CRUSH, KIT_GL_DOWN, KIT_GL_LOWPASS, KIT_GL_GATE, KIT_GL_BAND,
       KIT_GL_MP3, KIT_GL_NMOVES };
enum { KIT_GL_WHERE_BAR, KIT_GL_WHERE_END, KIT_GL_WHERE_2ND, KIT_GL_WHERE_TURN, KIT_GL_NWHERE };   /* every bar; its
                                                 * last beat; every second bar; the last two beats of every fourth */
#define KIT_GLITCH_STEPS 16
typedef struct { uint8_t move, arg; } kit_glitch_step_t;   /* arg: SHUFFLE's step (0..15), BAND's band (0 low, 1 mid, 2 high) */
void kit_glitch_pattern(const kit_glitch_step_t *steps, int where);   /* 16 steps, copied; 0: no pattern */
void kit_glitch_tracks(unsigned mask);          /* bit t: track t glitches */
unsigned kit_glitch_tracks_of(void);
/* PLAY's punch-ins: one move (KIT_GP_*) and any tones (KIT_GT_* bits), depth and mix 0..10; KIT_GP_NONE and 0: none */
enum { KIT_GP_NONE, KIT_GP_R4, KIT_GP_R8, KIT_GP_R16, KIT_GP_R32, KIT_GP_R8T, KIT_GP_RISE, KIT_GP_STOP, KIT_GP_REV,
       KIT_GP_SCRATCH, KIT_GP_OCT, KIT_GP_ROBOT, KIT_GP_N };
#define KIT_GT_GATE 1u
#define KIT_GT_CRUSH 2u
#define KIT_GT_DOWN 4u
#define KIT_GT_LPSWEEP 8u
#define KIT_GT_HPSWEEP 16u
void kit_glitch_punch(int move, unsigned tones, int depth, int mix);   /* API 101 (D-374): depth and mix 0..100 (were 0..10) */
void kit_glitch_buffer(uint8_t *buf, int n);    /* the read-back buffer, n bytes (a byte a sample at 22.05 kHz, mu-law: Studio
                                                 * 12288, about 0.56 s); 0: none */
int kit_glitch_step(void);                      /* the step of the bar the glitch is on (0..15), -1 when the song stops */

/* ----------------------------------------------------------------- VOCODER (API 90, D-319) --- */
/* One track's sound sings a voice (#310; Studio, FM1_FEAT_VOCODER: elsewhere these do nothing). The track's own synth is the
 * carrier; the voice is a part of a slot (a MY KIT slice: start, length and the decoder's state at its start, as
 * kit_track_grain_slice), or the factory AHHH (API 97: slot KIT_SCRATCH_AHHH, the rest ignored; SCRATCH's record too).
 * The voice plays while the track sounds: a note starts it at START, every note (loop 0, ONCE)
 * or a note after the track was silent (loop 1, LOOP, from START again at its end). 16 bands; FORMANT moves the
 * carrier's bands -12..12 semitones; RELEASE 5..200 ms; AIR 0..100 % of the voice's own top (above about 4 kHz) as it is;
 * DRY 0..100 % of the voice itself. kit_vocoder_meter: the bands' levels now (0..255) and where the voice reads, per
 * mille of it (-1: it does not play). One track at a time: kit_vocoder_track(-1) lets it go. */
typedef struct { uint8_t loop, start, release, air, dry; int8_t formant; } kit_vocoder_t;
void kit_vocoder_track(int track);
int kit_vocoder_track_of(void);
int kit_vocoder_voice(int slot, int start, int len, const kit_ima_t *st);   /* len 0: none; 1 when it took the voice */
void kit_vocoder_set(const kit_vocoder_t *v);   /* start 0..100 (%), as the API comment above */
int kit_vocoder_meter(uint8_t *bands, int n);
void kit_ahhh_peaks(uint8_t *peaks, int cols);    /* API 102: the factory AHHH drawn, a peak (0..255) a column */

/* ----------------------------------------------------------------- SCRATCH (API 92, D-321) --- */
/* One track is a turntable (#314; Studio, FM1_FEAT_SCRATCH: elsewhere these do nothing). Its record is the factory AHHH
 * (slot KIT_SCRATCH_AHHH) or a part of a slot (a MY KIT slice, as kit_vocoder_voice). Its notes move the hand on the
 * record instead of playing its sound: a white key (by pitch class C D E F G A B) holds pattern 0..6 in time (the song's,
 * or bpm from the press while it is stopped), a black key pushes the record by hand, held, and lets it back when let go
 * (C# shortest .. A# longest; the velocity the hand's speed). kit_scratch_platter turns the record by detents (a held
 * pattern gives only its fader then). START 0..100 % (the cue), STROKE 1..10, SWING 50..75 %, HUMAN 0..100 %, HAND speed
 * 5..60, VINYL 0..100 %. The meter: where the needle reads (per mille of the record, -1 at rest), the fader 0..255, what
 * moves the hand (0 rest, 1 pattern, 2 hand, 3 platter), the pattern held (-1) and where in it (per mille), the hand
 * (hundredths of a second from the cue). One of VOCODER and SCRATCH at a time: the one set last takes over. */
#define KIT_SCRATCH_PATTERNS 7
#define KIT_SCRATCH_AHHH (-1)
typedef struct { uint8_t start, stroke, swing, human, hand, vinyl; uint16_t bpm; } kit_scratch_t;
typedef struct { int16_t at, hand; uint16_t phase; uint8_t fader, mode; int8_t pattern; } kit_scratch_meter_t;
void kit_scratch_track(int track);              /* -1: none */
int kit_scratch_track_of(void);
int kit_scratch_sound(int slot, int start, int len, const kit_ima_t *st);   /* 1 when the record is on */
void kit_scratch_set(const kit_scratch_t *s);
void kit_scratch_platter(int detents);
void kit_scratch_cut(int on);                   /* API 104 (#355, D-370): 1, PERFORM: every key is the crossfader (the sound
                                                 * only while one is held) and only the platter moves the record; 0 as above */
int kit_scratch_meter(kit_scratch_meter_t *m);  /* 1 while the hand moves */
void kit_scratch_shape(int pattern, uint8_t *pos, uint8_t *fader, int n);   /* the pattern in n columns: the hand (255: 0.6 s), the fader open */
const char *kit_scratch_name(int pattern);

#endif
