/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit internals: what the portable parts (gfx.c, synth.c, music.c, core.c) and a backend
 * (device.c on the FM-1, host.c on a PC) share. Not for apps. */
#ifndef KIT_INTERNAL_H
#define KIT_INTERNAL_H
/* the audio path every block runs, kept together in the flash so its lines do not push each other out of the
 * instruction cache (D-136): app.ld puts .text.hot first */
#define KIT_HOT __attribute__((section(".text.hot")))
#ifdef __clang__                                /* main-loop code run seldom (an analysis, a USB command): size first (D-332) */
#define KIT_SMALL __attribute__((minsize))
#else
#define KIT_SMALL                               /* the host's gcc */
#endif
#include "fm1kit.h"

/* An INIT base ID lives outside the factory bank enumeration. */
#define KIT__INIT_PRESET 255

#define KIT_FS 44100            /* audio sample rate */
void kit__load_note(uint32_t per, uint32_t used, uint32_t per_max, uint32_t n);   /* API 109 (D-454): synth.c */
int kit__load_shown(void);
#define KIT_BLOCK 32            /* synth control block, samples */

/* screen: native RGB565, row-major; the backend flushes rows [dirty_y0, dirty_y1] */
extern uint16_t *kit__fb;
extern int kit__dirty_y0, kit__dirty_y1;
void kit__dirty(int y0, int y1);

/* sound: render n mono samples (n a multiple of KIT_BLOCK), Q15 */
void kit__synth_init(void);
void kit__synth_render(int16_t *out, int n);     /* mono: the middle, (L + R) / 2 (the unit tests) */
void kit__synth_render_st(int16_t *out, int n);  /* API 58: n stereo frames, L R interleaved (the backends) */

/* engines.c: Felucca-Engines, engine numbers 0.. here (1.. in the API) */
int kit__eng_count(void);
const char *kit__eng_name(int i);
int kit__eng_npresets(int i);
const char *kit__eng_preset_name(int i, int p);
void kit__eng_select(int part, int i, int p);     /* i < 0: none */
void kit__fx_mod(int track, int drive, int delay, int reverb);    /* caller holds the kit lock */
void kit__eng_note_on(int part, int note, int vel);
/* API 27: from16 the pitch (1/16 semitones) the note slides from (-1: none) over glide_ms; mono: the part's one voice takes
 * the note (legato: without a new attack). Returns 1 when it played. */
int kit__eng_note_glide(int part, int note, int vel, int from16, int glide_ms, int mono, int legato);
int kit__eng_retarget(int part, int from_note, int note, int glide_ms);   /* mono: the voice sounding from_note slides to note, no new attack */
void kit__eng_note_off(int part, int note);
void kit__eng_all_off(int part);
void kit__eng_render(int32_t *mix, int n);      /* every part */
int kit__eng_active(void);
int kit__eng_nactive(int part);
int kit__eng_has(int part, int note);
int kit__eng_steal(int part);

/* lights: the backend shows them */
void kit__light_set(int led_id, int level);   /* led_id: 0..13 buttons, 14..40 piano keys */

/* input: the backend reports raw state; core.c turns it into events */
extern uint32_t kit__key_at[KIT_NKEYS];        /* D-440: set by the backend before kit__core_poll */
void kit__core_poll(uint32_t notes, uint32_t buttons, const int8_t enc_steps[KIT_NENCS], const uint8_t vel[KIT_NKEYS]);
uint32_t kit__core_buttons(void);

/* store: KIT_STORE_SECTORS candidate 4 KiB sectors (0..) the backend keeps; 0 = done */
#define KIT_STORE_SECTORS 4
int kit__store_write(const void *src, int len);   /* now (tests, and kit__store_poll) */
int kit__sounds_write(const void *src, int len);  /* the sounds record (API 71), now: tests */
void kit__store_poll(uint32_t now_ms);            /* the main loop, every pass */
void kit__player_poll(uint32_t now_ms);
/* D-246: the song player runs in the audio interrupt (kit__seq_poll from the render, every KIT_BLOCK samples). What
 * the main loop changes there (the voices, the song, the player's state) it changes between KIT_MAIN_IN and
 * KIT_MAIN_OUT; a render that finds it inside leaves the player for the next block (0.7 ms), so the two never meet
 * halfway through a change. One core runs both (the main loop and the interrupt): a compiler barrier is enough. */
extern volatile uint8_t kit__main_busy;
#define KIT_MAIN_IN() do { kit__main_busy++; __asm__ volatile("" ::: "memory"); } while (0)
#define KIT_MAIN_OUT() do { __asm__ volatile("" ::: "memory"); kit__main_busy--; } while (0)
/* D-247: the second core. kit__core2_run hands it fn(arg) (1) or not (0: do it yourself); kit__core2_wait waits for
 * it (0) or says it was given up and the job dropped (-1: do it yourself). The host has no second core: run is 0. A
 * job writes only its own buffers and its own voices; what it reads is set before it is handed over */
typedef void (*kit_job_fn)(uint32_t);
extern volatile uint8_t kit__c2_tracks;          /* D-362: the second core has whole tracks this block (synth.c) */
int kit__tracks_test(void);                      /* D-362: the host's FM1_TRACKS_SPLIT (1, 2); the FM-1: 0 */
int kit__core2_on(void);                          /* it runs: worth splitting a render for it */
extern uint8_t kit__obv_cap[];                  /* #343 (synth.c): an OberVave unison note's voices that fit, 0 all */
int kit__core2_run(kit_job_fn fn, uint32_t arg);
int kit__core2_wait(void);
void kit__core_sync(void);                      /* #418: a barrier between the cores' reads and writes */
void kit__render_at(uint32_t ms);                 /* the backend: the time (kit_ms) of the render that follows */
void kit__seq_main(void);                         /* the main loop, every pass: the player's bar events to the app */
/* timing, read from RAM by factory/page_timing.py (D-246): the song player's notes against their exact times, the
 * longest gap between its polls while it plays, and the main loop's frames (the app's draw and the screen's send) */
typedef struct {
    uint32_t frames, draw_max, flush_max;        /* frames drawn; the longest app_frame and lcd_flush, ms */
    uint32_t gap_max, late_max, late_sum, late_n; /* ms: the longest poll gap, the latest note, the notes' total lateness */
    uint32_t last_poll;
    uint32_t sends, px_sent;                      /* frames that sent pixels to the panel, and those pixels (D-256) */
} kit__timing_t;
extern kit__timing_t kit__timing;
void kit__seq_poll(uint32_t now_ms);              /* the song player: the main loop, every pass */           /* the main loop, every pass */
int kit__core_busy(void);                         /* a key or button is held */
int kit__synth_active(void);                      /* a voice sounds */
int kit__track_voices(int track);                 /* voices sounding or releasing on a track */
int kit__track_sounding(int track, int note);     /* (Basic and drum voices) the note sounds or releases there */
int kit__flash_read(int sector, int off, uint8_t *dst, int n);
int kit__flash_erase(int sector);
int kit__flash_write(int sector, int off, const uint8_t *src, int n);
/* bank (API 31): KIT_BANK_SECTORS 4 KiB sectors (0..), two slots of half of them; 0 = done */
#define KIT_BANK_SECTORS 8
int kit__bank_write(const void *src, int len);    /* now (tests, and kit__bank_poll) */
void kit__bank_poll(uint32_t now_ms);             /* the main loop, every pass */
int kit__bank_read(int sector, int off, uint8_t *dst, int n);
int kit__bank_erase(int sector);
int kit__bank_write_at(int sector, int off, const uint8_t *src, int n);

/* API 112 (D-491): what only an SMK-37 has. The backend: the pads' and their buttons' lights, and two 4 KiB sectors for
 * the pads' chords (pads.c); core.c makes the events */
#define KIT_PADS_SECTORS 2
void kit__core_ext(int type, int id, int vel, int delta);
void kit__pad_light(int pad, kit_color_t c);
void kit__xbtn_light(int btn, int level);
int kit__pads_read(int sector, int off, uint8_t *dst, int n);
int kit__pads_erase(int sector);
int kit__pads_write(int sector, int off, const uint8_t *src, int n);
void kit__pads_poll(uint32_t now_ms);

/* Bluetooth MIDI (ble_radio.c, D-493; the SMK-37's build only) */
extern volatile uint8_t kit__ble_quiet;            /* the radio is measuring itself: no render, no flash writes */
void kit__ble_send(uint32_t pkt);                  /* a USB-MIDI event packet, with the interrupts off */
int kit__ble_take(uint32_t *pkt);
void kit__ble_poll(uint32_t now_ms);
void kit__ble_stop_now(void);
int kit__ble_power(void);                          /* the board: the supplies and the clock as the radio needs them */
const uint8_t *kit__ble_id(void);                  /* .. 16 bytes of this keyboard's own */
void kit__ble_wait(void);                          /* .. a turn of a wait */

/* midi: the backend feeds bytes in from the main loop, and sends packets out */
#define KIT_MIDI_SOURCES 2      /* 0 USB, 1 TRS (an SMK-37 has no MIDI in jack: Bluetooth) */
void kit__midi_byte(int source, uint8_t b);
void kit__midi_send(uint8_t status, uint8_t d1, uint8_t d2);
void kit__midi_send_rt(uint8_t b);                 /* one real-time byte out (USB) */
void kit__seq_clock(uint32_t now_ms);              /* a MIDI clock (F8) came in */
int kit__track_pitch(int track);
int kit__eng_edit_pitch(int track);  /* Sound Edit overlay, 1/16 semitone */
int kit__track_bend_raw(int track);
extern int kit__bg;                                /* 1 while the song player starts notes (D-047: live notes keep theirs) */
int kit__eng_preset_mono(int eng, int preset);
/* juno.c (D-090): FM-106's Juno-106, one a track (engines.c routes a track that plays it here) */
int kit__juno_npresets(void);
const char *kit__juno_preset_name(int p);
int kit__juno_select(int t, int p);   /* 0: no Juno slot was free (D-296) */
int kit__juno_on(int t);
int kit__juno_chorus_on(int t);                  /* #351: its BBD chorus is on (the voice guard, D-356) */
int kit__juno_envelope_of(int t, uint8_t values[4]);
int kit__juno_envelope(int t, int control, int value);
int kit__juno_envelope_ms(int control, int dial);
int kit__juno_motion_of(int t, kit_sound_motion_t *motion);
int kit__juno_filter_of(int t, kit_sound_filter_t *filter);
int kit__juno_filter(int t, const kit_sound_filter_t *filter);
unsigned kit__juno_cutoff_bin(int cutoff);
int kit__spectrum_wants(int pt);
void kit__spectrum_capture(const int32_t *out, int count);
void kit__juno_note_on(int t, int note, int vel);
void kit__juno_note_off(int t, int note);
void kit__juno_all_off(int t);
int kit__juno_nactive(int t);
int kit__juno_nreleasing(int t);
int kit__juno_has(int t, int note);
int kit__juno_steal(int t);
void kit__juno_render(int t, int32_t *mix, int n);    /* engines.c: the preset is MONO (legato) */
int kit__eng_nreleasing(int part);                 /* engines.c: voices releasing on a part */                   /* the track's bend, vibrato and tune now, 1/16 semitones */

/* backend services */
uint32_t kit__lock(void);
void kit__unlock(uint32_t k);
/* GLITCH (glitch.c, D-313) */
int kit__gl_map(int t, int f, int L, int *off, int *tr, int *cap);
void kit__gl_block(const int32_t *x, int32_t *mix);
int kit__gl_active(void);
int kit__gl_cost(void);                          /* #347 */
void kit__voc_block(int t, int32_t *x);    /* VOCODER (D-319): the singing track's sound, in place */
void kit__voc_note(int t);
int kit__voc_track(void);
int kit__voc_cost(void);                         /* #347: its CPU in the guard's tenths of %, 0 when off */
void kit__voc_yield(void);                  /* SCRATCH (D-321) took the shared memory: the vocoder lets go */
void kit__scr_block(int t, int32_t *x);    /* SCRATCH (D-321): the turntable track's sound, added */
int kit__scr_note(int t, int note, int vel);   /* 1: the turntable's note, taken */
int kit__scr_off(int t, int note);
int kit__scr_track(void);
int kit__scr_cost(void);                         /* #347 */
void kit__scr_yield(void);                  /* VOCODER took the shared memory: the turntable lets go */
int kit__seq_fine(int *bpm, int *L);
/* API 111 (D-475): the song's clock for the LFOs, moved on a block at a time before the tracks render (f, bpm, L as
 * kit__seq_fine gives them); a note length's phase j samples into this block, and how far it goes a sample */
void kit__lfo_clock(int f, int bpm, int L);
uint32_t kit__lfo_sync(int rate, int mod, uint32_t *step);
int kit__pot(void);
/* samples (API 49, smp.c): the backend's flash for the three slots, 65 sectors from 0x9F000; the input */
const uint8_t *kit__smp_base(void);
int kit__smp_erase(int sector);
int kit__smp_write(int off, const void *src, int n);
void kit__audio_input(const int16_t *in, int n);   /* the input, mono, 44.1 kHz, from the audio interrupt */
void kit__take_bar(void);                       /* RESAMPLE (D-336): the sequencer reached a bar line */
void kit__take_mix(const int32_t *mix, int n);   /* RESAMPLE: the mix after the effects, from the audio interrupt */
void kit__smx_frame(const uint8_t *msg, uint32_t d);   /* API 94: a decoded SysEx frame from the computer (smx.c) */
extern void (*kit__usb_sysex)(const uint8_t *wire, int n);   /* the backend sets it: one F0..F7 message to the computer */
uint32_t kit__crc32(const uint8_t *p, uint32_t n);
extern uint32_t (*kit__smx_clock)(void);        /* the backend sets it: kit_ms, for the transfer's timeouts */
void kit__smp_poll(void);                        /* the main loop */
extern int kit__fb_top;                         /* drawing reaches rows from here: a take holds the screen above (#102) */
void kit__screen_lend(int rows);                /* the backend: rows 0..rows-1 hold a take, not on the panel (0: back) */
extern volatile int kit__hush, kit__hushed;   /* D-203: smp.c asks the sound out while a take saves; the backend fades it
                                                 out and says so after two silent audio blocks (the fade has played) */
int kit__smp_save(int off, const void *src, int n);   /* the backend: a take's page to the flash, the sound paused */
int kit__ima_decode(kit_ima_t *s, int nib);
enum { KIT__LOOP_FORWARD = 1, KIT__LOOP_PING_PONG };
typedef struct {
    int first, end, fade;       /* absolute decoded-sample positions and crossfade length */
    int mode;
} kit__loop_t;
/* Analyze a trimmed ADPCM range. initial is the decoder state immediately before from. */
int kit__smp_loop_find(int slot, int from, int to, const kit_ima_t *initial, kit__loop_t *loop);
/* Main loop only. Derive a loop's decoder state from the pad's trimmed slice. */
int kit__smp_loop_restart(int slot, int from, int to, const kit_ima_t *initial,
                          const kit__loop_t *loop, kit_ima_t *restart);
typedef struct {
    kit__loop_t loop;
    kit_ima_t state, restart, blend;
    int pos, end, mixing;
    unsigned fade_step, fade_rem, weight, weight_rem;
} kit__loop_forward_t;
/* Prepare with the decoder states before the slice and loop starts. */
int kit__loop_forward_init(kit__loop_forward_t *reader, int first, int end,
                           const kit_ima_t *initial, const kit_ima_t *restart, const kit__loop_t *loop);
/* Return one decoded sample, or zero at the end of the slice. */
int kit__loop_forward_next(kit__loop_forward_t *reader, const uint8_t *data, int held, int16_t *sample);
/* Ping-pong uses one immutable seek table per loop, shared by transposed
 * voices. Only a short reverse block belongs to each playback cursor. */
enum { KIT__PING_CACHE = 64, KIT__PING_BLOCK = 4 * KIT__PING_CACHE };
typedef struct {
    kit__loop_t loop;
    const kit_ima_t *seek;
    kit_ima_t state;
    int pos, end, backwards, block;
    int16_t pcm[KIT__PING_CACHE];
} kit__ping_t;
/* Main loop only. Return number of checkpoints or zero if the table cannot fit. */
int kit__ping_prepare(const uint8_t *data, int end, const kit__loop_t *loop,
                      const kit_ima_t *restart, kit_ima_t *seek, int capacity);
int kit__ping_init(kit__ping_t *r, int first, int end, const kit_ima_t *initial,
                   const kit__loop_t *loop, const kit_ima_t *seek, int count);
int kit__ping_next(kit__ping_t *r, const uint8_t *data, int held, int16_t *sample);

/* Zero-initialize at note-on, then initialize the selected reader.
 * One decoded sample of lookahead, no allocation in the mixer. */
typedef struct {
    union { kit__loop_forward_t forward; kit__ping_t ping; } reader;
    uint32_t phase;
    int16_t a, b;
    uint8_t ping, ready, last;
} kit__loop_voice_t;
/* Prepare once per trim on the main thread. The caller owns the seek
 * storage and keeps it immutable until every voice using it has stopped. */
typedef struct {
    kit__loop_t loop;
    kit_ima_t initial, restart;
    const kit_ima_t *seek;
    int first, end, count;
} kit__loop_plan_t;
int kit__loop_prepare(kit__loop_plan_t *plan, int slot, int first, int end,
                      const kit_ima_t *initial, const kit__loop_t *loop, kit_ima_t *seek, int capacity);
int kit__loop_start(kit__loop_voice_t *v, const kit__loop_plan_t *plan);
/* Q16 source frames per output frame. Returns the number of frames written. */
int kit__loop_render(kit__loop_voice_t *v, const uint8_t *data, int held,
                     uint32_t step, int16_t *out, int frames);

/* the Grain engine's sample (D-300): a track's, set in the main loop (synth.c), read by the engine (engines.c) */
enum { KIT_GRAIN_NONE = 0, KIT_GRAIN_EFB, KIT_GRAIN_STREAM };
#define GRAIN_CP 256u                           /* a slice: the decoder's state every GRAIN_CP samples (the REVERSE pool) */
typedef struct {
    const uint8_t *data;                        /* EFB: the blocks; STREAM: the slot's bytes */
    uint32_t start, len;                        /* STREAM: in the slot; len: samples */
    kit_ima_t st;                               /* STREAM: the decoder at start */
    uint16_t rate, roff, rn;                    /* rate Hz; STREAM: the checkpoints in the REVERSE pool */
    uint8_t kind, gen;                          /* gen: bumped when it changes (the grains of an older one stop) */
    int8_t factory;                             /* the factory sample's number, or -1 */
} kit_grain_src_t;
/* engines.c (grain/eng_grain.c) owns a track's Grain sample; synth.c owns the MY KIT slices and their states in the
 * REVERSE pool. Each side has a weak default of the other's, for the unit tests that link one of them (D-300). */
const kit_grain_src_t *kit__grain_src(int t);                       /* engines.c */
void kit__grain_preset(int t, int factory);     /* engines.c: a Grain sound chosen (its factory sample; -1 keeps) */
int kit__grain_stream(int t, const kit_grain_src_t *s);             /* engines.c: a slice ready (0: none); 1 if taken */
kit_ima_t kit__grain_checkpoint(const kit_grain_src_t *s, uint32_t c);   /* synth.c */
void kit__grain_unslice(int t);                 /* synth.c: a factory sample chosen, the slice let go */
uint32_t kit__usb_in_gain(void);                /* API 48: the computer's audio's gain now, Q12 (0: not heard) */
uint32_t kit__usb_speaker(void);               /* API 59: SPEAKER (1 on) */
int32_t kit__master_gain(void);                 /* MASTER x kit_volume as the last render took it, 0..1023 (API 59) */
uint32_t kit__usb_in_level(void);               /* IN LEVEL (Q12, 4096 = 0 dB): the take and the meter (#98) */

/* the effects bus (fxbus.c, D-093) */
int kit__fx_sends(int track);                   /* the track sends to the bus (or drives) */
void kit__fx_begin(void);
void kit__fx_track(int track, int32_t *x, int32_t *mix, int core);   /* core: whose sends set (D-362) */
void kit__fx_merge(void);                       /* D-362: the second core's sends and side into the first's */
void kit__fx_buses(int32_t *mix);
int32_t *kit__fx_rev_in(void);
int32_t *kit__fx_dly_in(void);
/* The upcoming fader ramp, gain in Q19 and step per sample. */
void kit__fx_pad_send_ramp(int track, int *gain, int *step);
void kit__sample_side(int track, const int32_t *diff);
void kit__track_side(int track, const int32_t *diff, int core);   /* D-408: a sound's L - R into the side */
extern int32_t *volatile kit__side_dst[];         /* D-408: where track t's engine adds its L - R this block, or NULL */
extern volatile uint8_t kit__side_got[];          /* D-408: set by the engine when it added some */
int32_t *kit__fx_side(void);                    /* API 58: (L - R) / 2 of the panned tracks; NULL when none */
/* fxbus.c (D-287): the reverb's tank after SLOOP's, in the SRAM below the RAM region (app.ld .lowram) */
#define KIT_LOWRAM __attribute__((section(".lowram")))
int kit__sloop_init(void);                      /* proves its SRAM once; 0: unusable, no reverb */
int kit__sloop_ok(void);
void kit__sloop_clear(void);
void kit__sloop_block(int32_t *x, int n, int32_t g, int32_t lpk);
#define KIT_SLOOP_PRE 1200                     /* the reverb pre-delay's samples past the pool's 4,096 (#345): 120 ms in all */
int16_t *kit__sloop_pre(void);
void kit__rv_room(int size);                    /* synth.c: the reverb's DECAY 0..127 */
void kit__eng_render_part(int part, int32_t *buf, int n);
int kit__eng_fx(int part, uint8_t sends[4], uint8_t bus12[12]);   /* the preset's sends; 1: bus12 holds an FMini patch's FX */

#endif

void kit__duck_hit(int src, int note);
void kit__duck_block(void);
