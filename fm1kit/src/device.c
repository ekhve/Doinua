/* SPDX-License-Identifier: MPL-2.0
 * Derived from felucca-bsp examples/hwtest/hwtest.c,
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments. Changes for fm1kit. */
/* fm1kit device backend: the FM-1, on felucca-bsp. One translation unit with the BSP headers.
 *
 *   boot     watchdog, boot-loop guard (two boots that never reach 2 s healthy -> UBOOT),
 *            fault screen; then LCD, keys (TIMER5 10 kHz), ADC, audio (ALNK0 I2S), USB
 *   safety   kept from hwtest and never left to the app: the USB-MIDI update entry (the installer
 *            replaces this firmware), the SysEx UBOOT soft key, and OCT- + OCT+ held 5 s -> UBOOT
 *   screen   a 240x240 RGB565 framebuffer in the pool; the dirty rows go out after each app_frame
 *   sound    kit__synth_render fills each half of the I2S buffer from the audio interrupt
 *   lights   off / dim / on / breath through the scan's LED arrays */
#include <stdint.h>
#define FELUCCA_CDC 1
#define FELUCCA_OTA 1
#ifndef FM1KIT_PRODUCT
#define FM1KIT_PRODUCT "FM-1_1301"
#endif
#define FELUCCA_ID FM1KIT_PRODUCT       /* the identity the installer sees, == the package's --product */
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
/* the second core (D-247): felucca-bsp's chip/fm1_cpu1.h (Melodee's, as fm1-base and LOOM-8 run it), a worker for a
 * part of the render. With the fallback: a misread, a fault, a late job or a start it does not answer holds it, and
 * the FM-1 plays on one core until it is switched off (no restart) */
#define FM1_CPU1 1
#define FM1_CPU1_FALLBACK 1
#ifdef KIT_BOARD_SMK37                           /* the SMK-37 (D-491): its own flash map, and the names below from it */
#include "board_smk37.h"
#else
/* the only flash this firmware may write: the update's staging area (ota.c) and fm1kit's store (kit_store_*,
 * store.c: four candidate 4 KiB sectors in the BSP's extended data area XDATA0, 0x93000..0x96FFF, D-022). Never
 * the stock firmware's VM, BTIF and USR areas (0xE7000..0xFBFFF) or key_mac, as Felucca and Optimist keep them;
 * every package (ours too) writes the app area only up to 0x93000, so a reinstall leaves the store alone.
 * Everything else is read-only to us (felucca-bsp fm1_flash_policy.h). */
#define KIT_STORE_LO 0x00093000u
#define KIT_STORE_HI 0x00097000u
/* and the song (kit_bank_*, bank.c, API 31, D-085): Felucca's project area 0x97000..0x9EFFF, the owner's choice B in
 * Decision #115; the bank, as the store, writes only sectors that are blank or its own */
#define KIT_BANK_LO 0x00097000u
#define KIT_BANK_HI 0x0009F000u           /* KIT_BANK_SECTORS (8) sectors: checked below */
/* and the samples (API 49, D-132): MY KIT 1, MY KIT 2, SAMPLE, Felucca's sample area 0x9F000..0xDFFFF (the owner: no
 * compatibility with Felucca needed); below the update records (0xE0000), above the app window the updater erases */
#define KIT_SMP_LO 0x0009F000u
#define KIT_SMP_HI 0x000E0000u
#define FM1_FLASH_PLAIN_LO KIT_SMP_LO           /* read as written through XIP: the sample slots alone (the store and bank use fl_read) */
#define FM1_FLASH_PLAIN_HI KIT_SMP_HI
#define FM1_FLASH_WRITE_REGIONS(X) X(0x000E0000u, 0x000E5000u) X(KIT_STORE_LO, KIT_STORE_HI) X(KIT_BANK_LO, KIT_BANK_HI) X(KIT_SMP_LO, KIT_SMP_HI)
#endif
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_irq.h"
#include "fm1_cpu1.h"
#include "fm1_cache_ram.h"                    /* D-436: the data cache's ways as RAM (the TEST firmware) */
#if __has_include("build_version.h")              /* (the companion's: tools/build.py) */
#include "build_version.h"
#endif
#ifndef DOINUA_BUILD_VERSION
#define DOINUA_BUILD_VERSION "0"
#endif
#include "fm1_guard.h"
#include "fm1_timer.h"
#ifdef KIT_BOARD_SMK37
#include "kit_internal.h"
#include "board_smk37_io.h"                     /* the keyboard in the FM-1's shape */
#include "board_smk37_ble.h"                    /* what the radio needs of the board (D-493) */
#else
/* velocity: the keys' carbon pills, read by the scan (felucca-bsp fm1_input.h "Analog rows", as fm1-velocity, CS-1
 * and fm1-ctl read them). A held key on rows PA7 / PA8 (keys 0..19) is read with its row driven: lower = pressed
 * harder; the top row (keys 20..26) through the PA10 probe: higher = harder. Per key since its press: the extreme
 * reading and how many there were; the main loop turns them into the key's velocity (key_velocity). */
#define KIT_ROWKEYS 20u
static volatile uint16_t touch_ext[27];        /* rows: the lowest driven reading; top row: the highest probe reading */
static volatile uint8_t touch_n[27];
static inline void kit__touch_row(int32_t k, uint32_t v, uint32_t driven)
{
    if (driven && k >= 0 && k < (int32_t)KIT_ROWKEYS) {
        if (!touch_n[k] || v < touch_ext[k])
            touch_ext[k] = (uint16_t)v;
        if (touch_n[k] < 255u)
            touch_n[k]++;
    }
}
static inline void kit__touch_top(int32_t k, uint32_t v, uint32_t pressed)
{
    if (pressed && k >= (int32_t)KIT_ROWKEYS && k < 27) {
        if (!touch_n[k] || v > touch_ext[k])
            touch_ext[k] = (uint16_t)v;
        if (touch_n[k] < 255u)
            touch_n[k]++;
    }
}
#define KIT_HELD(col, rowbit) (FM1_KEYMAP[rowbit][col] >= 14 && ((fm1_in.notes >> (FM1_KEYMAP[rowbit][col] - 14)) & 1u))
#define FM1_INPUT_DRIVE(col, rowbit) KIT_HELD(col, rowbit)
#define FM1_INPUT_LED_OK(col, rowbit) (!KIT_HELD(col, rowbit))
#define FM1_INPUT_ANALOG(col, rowbit, v, driven) kit__touch_row(FM1_KEYMAP[rowbit][col] - 14, v, driven)
#define FM1_INPUT_PROBE(col, rowbit, v, pressed) kit__touch_top(FM1_KEYMAP[rowbit][col] - 14, v, pressed)
#include "fm1_input.h"
#include "fm1_adc.h"
#include "fm1_lcd.h"
#include "fm1_flash.h"
#include "fm1_audio.h"
#include "fm1_uart.h"
#define KIT_VEL_READY(i) (touch_n[i] >= 2u)
#define KIT_KEY_VELOCITY(k) key_velocity(k)
#endif
#include "libc.c"
/* USB audio (API 48, D-130, ST-98): felucca-bsp's class-compliant UAC1 at 44.1 kHz, as Felucca ships it: the FM-1's
 * output to the computer (EP4 IN) and the computer's audio in (EP4 OUT). The update loader stays MIDI-only (its own
 * build); the SysEx soft key and the installer's session go over the same USB-MIDI interface as before. */
#define HALF_FRAMES 128u                       /* (the SPEAKER fade shifts by 7: 128) the audio's half buffer, frames (usb.c sizes its rings by it) */
#define FELUCCA_UAC 1
#define FELUCCA_UAC_48K 0
#define FELUCCA_UAC_OUT 1
#include "usb.c"
#include "ota.c"
#include "kit_internal.h"

extern uint32_t _data_start[], _data_end[], _data_load[], _bss_start[], _bss_end[];
extern uint32_t _pool_start[], _pool_end[], _rt_start[], _rt_end[], _rt_load[];

static volatile uint32_t ms;
static uint32_t boots_ok;
/* volatile (felucca-bsp#17): a compiler that sees the record only ever given the magic can drop the compare,
 * and the first boot after an install lands in UBOOT */
static volatile struct { uint32_t magic, pending, failed; } guard __attribute__((section(".noinit")));
static volatile int pot_value = 1023;
volatile int kit__audio_rc = 1;                /* fm1_audio_init_checked's answer (0 = running): diagnostics */

/* ---- backend services ---- */
uint32_t kit__lock(void) { return irq_save(); }
void kit__unlock(uint32_t k) { irq_restore(k); }
int kit__pot(void) { return pot_value; }
int kit_battery_raw(void) { return fm1_an.batt; }
int kit_usb_audio_connected(void) { return usb.config && (uac.alt || uo.alt); }   /* API 48 */
int kit_usb_recording(void) { return usb.config && uac.alt && !usb.suspended; }   /* API 59: the computer has opened the FM-1's audio, and the cable is in (D-392: unplugged, the bus goes quiet and the setup stays as it was) */
uint32_t kit_ms(void) { return ms; }

/* ---- timer: 10 kHz key scan, ms, USB at 2 kHz ---- */
void fm1_timer5_irq(void)
{
    static uint32_t sub, last, acc;
    uint32_t t = fm1_ticks();
    fm1_timer5_ack();
    fm1_input_tick();
    acc += t - last;
    last = t;
    while (acc >= 1000u * FM1_TICKS_PER_US) {
        acc -= 1000u * FM1_TICKS_PER_US;
        ms++;
    }
    if (++sub == 5u) {
        sub = 0;
        usb_poll();
    }
}
extern void isr_timer5(void);

/* ---- audio: ALNK0 I2S, two halves of HALF_FRAMES stereo frames, 24-bit right-justified in int32.
 * Q15 << 7: a -6 dBFS ceiling, as Felucca (its audio.c OUT_SHIFT: the codec ran clean at -18 dBFS) ---- */
#define OUT_SHIFT 7
#define HALF_WORDS (HALF_FRAMES * 2u)
static int32_t abuf[2u * HALF_WORDS];
static int16_t st[2u * HALF_FRAMES];              /* L R, from the synth (API 58) */
static uint32_t audio_late;                       /* how often a half came late (read only, #407) */
/* API 109 (D-454, the owner 2026-12-30: "Yes, 1"): each half's render timed by TIMER4 against the time since the
 * last half began; synth.c keeps the busiest of each second (kit__load_note) */
static uint32_t ld_t0;
int kit_cpu_load(void) { return kit__load_shown(); }

void fm1_alnk0_irq(void)
{
    uint8_t p = fm1_audio_pending();
    fm1_audio_ack_aux(p);
#ifdef KIT_BOARD_SMK37
    if ((p & FM1_AUDIO_HALF) && kit__ble_quiet) {   /* the radio starts (D-493): silence, and nothing read for it */
        uint32_t half = fm1_audio_free_half(), i;
        for (i = 0; i < HALF_WORDS; i++) abuf[half * HALF_WORDS + i] = 0;
        fm1_audio_ack_half();
        return;
    }
#endif
    if (p & FM1_AUDIO_HALF) {
        uint32_t t0 = fm1_ticks(), half = fm1_audio_free_half(), i;
        int32_t *o = &abuf[half * HALF_WORDS];
        uac_render_start();                     /* USB audio (API 48): the computer's half of the exchange */
        kit__render_at(kit_ms());               /* (the song player's time: D-246) */
        kit__synth_render_st(st, (int)HALF_FRAMES);
        for (i = 0; i < 2u * HALF_FRAMES; i++)
            o[i] = (int32_t)st[i] * (1 << OUT_SHIFT);
        uac_tap(o, HALF_FRAMES);                /* the FM-1's output to the computer, before the input joins it */
        {   /* the computer's audio: as the input (API 49: a take, the meter), and heard at its level (0: not) */
            static int32_t inb[2u * HALF_FRAMES];
            static int16_t in16[HALF_FRAMES];
            uint32_t g = kit__usb_in_gain();
            int32_t lv = (int32_t)kit__usb_in_level();   /* IN LEVEL on what the take and the meter get, as the lab (#98) */
            int32_t mg = kit__master_gain();
            for (i = 0; i < 2u * HALF_FRAMES; i++) inb[i] = 0;
            uac_play(inb, HALF_FRAMES, 4096u);  /* as sent: 16-bit x 256 */
            for (i = 0; i < HALF_FRAMES; i++) {
                {   int32_t v = (((inb[2u * i] + inb[2u * i + 1u]) >> 9) * lv) >> 12;   /* 32-bit: 32767 x 64917 < 2^31 */
                    in16[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
                if (g) {   /* at IN LEVEL and MASTER (API 59, #63); 32-bit products all the way (rule 8) */
                    uint32_t c;
                    for (c = 0; c < 2u; c++) {
                        int32_t a = ((inb[2u * i + c] >> 8) * (int32_t)(g >> 1)) >> 3;   /* 16-bit x IN LEVEL: Q23 */
                        o[2u * i + c] += ((a >> 8) * mg) >> 2;                           /* x MASTER / 1024 */
                    }
                }
            }
            kit__audio_input(in16, (int)HALF_FRAMES);
        }
        {   /* SPEAKER off while the computer records (API 59, D-195): the FM-1's own output fades out over a half */
            static int32_t sg = 256;
            int32_t to = kit__hush || (!kit__usb_speaker() && kit_usb_recording()) ? 0 : 256;   /* D-203: a take saving */
            if (sg != 256 || to != 256)
                for (i = 0; i < HALF_FRAMES; i++) {
                    int32_t gi = sg + (((to - sg) * (int32_t)i) >> 7);   /* HALF_FRAMES = 128 */
                    o[2u * i] = (o[2u * i] >> 8) * gi;         /* a fade: 16 bits are plenty */
                    o[2u * i + 1u] = (o[2u * i + 1u] >> 8) * gi;
                }
            { static int z; z = kit__hush && !sg && !to ? z + 1 : 0; kit__hushed = z >= 2; }   /* D-203 */
            sg = to;
        }
        if (fm1_audio_free_half() != half) audio_late++;     /* the DMA reached this half before it was ready (#407) */
        {   uint32_t now = fm1_ticks();
            kit__load_note(t0 - ld_t0, now - t0, 4000u * FM1_TICKS_PER_US, KIT_FS / HALF_FRAMES);
            ld_t0 = t0; }
        fm1_audio_ack_half();
    }
}
extern void isr_alnk0(void);
uint32_t kit_audio_late(void) { return audio_late; }   /* API 105 (#407, D-434) */

/* ---- screen: ST7789 240x240, RGB565 sent high byte first ---- */
static uint16_t fb[KIT_W * KIT_H] __attribute__((section(".pool")));
uint16_t *kit__fb = fb;
/* The screen goes to the panel over SPI: ~77 ms for all of it, and nothing else of the main loop runs meanwhile.
 * Pages draw the whole screen when anything moves (a playhead), so with a song playing the loop was almost always
 * sending, and the keys, the knobs and the song player waited for it (the owner's first tests on an FM-1, 2026-11-29:
 * "laggy ... recording is impossible", the guided mode's song "not properly in time"). D-140: only the rows that
 * changed since they were last sent go (a checksum a row), in strips of at most LCD_STRIP rows. Between strips the
 * song player, the note player and MIDI run. On normal app frames the input scan is serviced there too. */
#define LCD_STRIP 16
/* D-256 (#178): a checksum for each 40-pixel part of a row, so a run of changed rows goes as the window of its changed
 * parts only: a playhead or a meter changes a few columns of many rows, and sent whole they took most of the 77 ms */
#define LCD_SEG 40
#define LCD_SEGS (KIT_W / LCD_SEG)
#ifdef KIT_BOARD_SMK37
#define LCD_SUM_MEM KIT_BIG                     /* D-497: the pool has room without the sampler, and the synths want the RAM. Only
                                                 * what the processor alone touches may move there, never the radio's, USB's or
                                                 * the audio's buffers (felucca-bsp chip/fm1_wifi.h, FM1_WIFI_DMA_TOP) */
#else
#define LCD_SUM_MEM
#endif
static uint32_t lcd_seg_sum[KIT_H][LCD_SEGS] LCD_SUM_MEM;
static uint8_t lcd_row_known[KIT_H] __attribute__((section(".pool")));
static void midi_poll(void);
static void input_poll(uint32_t now);
static int lcd_poll_input;                     /* enabled only for a normal app frame */
static unsigned lcd_changed(int y)              /* the parts of row y that differ from the panel, as bits; they are
                                                 * taken as sent (the caller sends the row) */
{
    const uint32_t *w = (const uint32_t *)(fb + y * KIT_W);
    unsigned mask = 0;
    int s, i;
    for (s = 0; s < LCD_SEGS; s++) {
        uint32_t h = 5381u;
        for (i = 0; i < LCD_SEG / 2; i++) h = ((h << 5) + h) ^ *w++;    /* djb2: shifts and adds, no multiply (the CPU's
                                                                         multiplies are slow, and this runs every pass) */
        if (!lcd_row_known[y] || lcd_seg_sum[y][s] != h) { mask |= 1u << s; lcd_seg_sum[y][s] = h; }
    }
    lcd_row_known[y] = 1;
    return mask;
}
static int lcd_lent;                            /* rows that hold a take (#102): the panel keeps what it showed there */
void kit__screen_lend(int rows)
{
    int y;
    if (!rows)                                  /* back: those rows go to the panel again, whatever they hold */
        for (y = 0; y < lcd_lent; y++) lcd_row_known[y] = 0;
    lcd_lent = rows;
}
/* A run of rows to the panel on a normal app frame (D-197): the next row is byte-swapped, a word at a time, while the
 * DMA sends the one before, so the wire is the only wait (fm1_lcd_blit swaps a row, then waits for it). The same panel
 * commands, SPI clock (BAUD 4, Felucca's and Dinghy's) and one 480-byte DMA a row, CS high after each, as fm1_lcd_blit. The
 * fault and UBOOT screens keep fm1_lcd_blit. */
static uint32_t lcd_rowbuf[2][KIT_W / 2] __attribute__((section(".pool")));
static void lcd_swap_row(uint32_t *d, const uint16_t *src, int px)
{
    const uint32_t *w = (const uint32_t *)src;
    int i;
    for (i = 0; i < px / 2; i++) {
        uint32_t v = w[i];
        d[i] = ((v & 0x00FF00FFu) << 8) | ((v >> 8) & 0x00FF00FFu);
    }
}
static void lcd_between(void)                  /* between strips: what must not wait for the screen */
{
    if (lcd_poll_input) input_poll(kit_ms());
    midi_poll();
    kit__player_poll(kit_ms());
    kit__seq_main();
}
static void (*lcd_sending)(int sent);           /* API 60 (D-198): the app's work between rows */
void kit_on_sending(void (*fn)(int sent)) { lcd_sending = fn; }
static int lcd_rows_fast(int a, int n, int x, int w)
{
    int r, b = 0;
    if (fm1_lcd_window((uint32_t)x, (uint32_t)a, (uint32_t)w, (uint32_t)n)) return -1;
    lcd_swap_row(lcd_rowbuf[0], fb + a * KIT_W + x, w);
    for (r = 0; r < n; r++, b ^= 1) {
        fm1_lcd_send_data(lcd_rowbuf[b], (uint32_t)w * 2u);
        if (r + 1 < n) lcd_swap_row(lcd_rowbuf[b ^ 1], fb + (a + r + 1) * KIT_W + x, w);
        else lcd_between();                     /* the polls while the run's last row is on the wire */
        if (lcd_sending) lcd_sending(a + r);    /* rows above the one on the wire are on the panel */
        if (fm1_lcd_done()) return -1;          /* wait, CS high (each row as fm1_lcd_blit sends it) */
    }
    return 0;
}
static uint32_t lcd_flush(void)                 /* the pixels sent */
{
    uint32_t px = 0;
    int y0 = kit__dirty_y0, y1 = kit__dirty_y1, y = 0;
    kit__dirty_y0 = KIT_H;
    kit__dirty_y1 = -1;
    if (y0 < lcd_lent) y0 = lcd_lent;
    if (y1 < y0)
        return 0;
    for (y = y0; y <= y1; ) {
        int a, n, s0, s1, x, w, r;
        unsigned m = lcd_changed(y), all = 0;
        if (!m) { y++; continue; }              /* as the panel shows it already */
        a = y;
        for (n = 0; m; ) {                      /* a run of changed rows, a strip at most */
            all |= m;
            y++;
            if (++n >= LCD_STRIP || y > y1) break;
            m = lcd_changed(y);
        }
        for (s0 = 0; !(all >> s0 & 1u); s0++) ;
        for (s1 = LCD_SEGS - 1; !(all >> s1 & 1u); s1--) ;
        x = s0 * LCD_SEG;
        w = (s1 + 1 - s0) * LCD_SEG;
        px += (uint32_t)(n * w);
        if (lcd_poll_input) { lcd_rows_fast(a, n, x, w); continue; }   /* D-197: the polls run during its last row */
        for (r = 0; r < n; r++)
            fm1_lcd_blit((uint32_t)x, (uint32_t)(a + r), (uint32_t)w, 1, fb + (a + r) * KIT_W + x, (uint32_t)w);
        lcd_between();
    }
    fm1_wdt_feed();
    return px;
}

static void lcd_fill_now(uint16_t c)            /* outside the framebuffer: fault and UBOOT screens */
{
    int i;
    for (i = 0; i < KIT_W * KIT_H; i++)
        fb[i] = c;
    kit__dirty(0, KIT_H - 1);
    lcd_flush();
}

/* ---- lights ---- */
#ifdef KIT_BOARD_SMK37
void kit__light_set(int id, int level)
{
    uint32_t k = irq_save();
    if (id >= 0 && id < KIT_NBTNS) smk_light(id, level);
    irq_restore(k);
}
void kit__xbtn_light(int b, int level)
{
    uint32_t k = irq_save();
    smk_led(SMK_XBTN[b], level);
    irq_restore(k);
}
void kit__pad_light(int pad, kit_color_t c) { if (smk_pad_rgb[pad] != c) { smk_pad_rgb[pad] = c; smk_pad_dirty = 1; } }
int kit_has_pads(void) { return 1; }
#else
void kit__xbtn_light(int b, int level) { (void)b; (void)level; }   /* API 112: the FM-1 has no pads */
void kit__pad_light(int pad, kit_color_t c) { (void)pad; (void)c; }
int kit_has_pads(void) { return 0; }
static void led_bits(uint8_t *arr, uint32_t id, int on)
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                if (on)
                    arr[p] |= (uint8_t)(1u << r);
                else
                    arr[p] &= (uint8_t)~(1u << r);
            }
}

void kit__light_set(int id, int level)
{
    uint32_t k;
    if (id < 0 || id >= (int)FM1_NKEY)
        return;
    k = irq_save();
    led_bits(fm1_led, (uint32_t)id, level == KIT_LIGHT_ON);
    led_bits(fm1_led_dim, (uint32_t)id, level == KIT_LIGHT_DIM || level == KIT_LIGHT_HALF);   /* HALF: the mid level over the glow */
    led_bits(fm1_led_mid, (uint32_t)id, level == KIT_LIGHT_HALF);
    led_bits(fm1_led_breath, (uint32_t)id, level == KIT_LIGHT_BREATH);
    irq_restore(k);
}
#endif

/* ---- USB serial: kit_log ---- */
static void put(char c)
{
    if (!cdc.dtr || co_w - co_r >= CO_N)
        return;
    cdc_out[co_w % CO_N] = (uint8_t)c;
    RING_PUBLISH();
    co_w++;
}

static void usb_sysex(const uint8_t *p, int n) { ota_wire_send(p, (uint32_t)n); }   /* API 94 (smx.c) */

void kit_log(const char *s)
{
    while (*s)
        put(*s++);
    put('\r');
    put('\n');
}

/* ---- MIDI: in from the TRS jack (UART1 RX DMA ring, felucca-bsp fm1_uart.h) and USB-MIDI (usb.c's ring),
 * fed to the parser from the main loop; out over USB-MIDI ---- */
#define UART_RING 256u
static volatile uint8_t uart_ring[UART_RING] __attribute__((aligned(16)));
static uint32_t uart_pos;

static void midi_poll(void)
{
#ifndef KIT_BOARD_SMK37                          /* (its TRS jack is MIDI OUT only) */
    uint32_t n = fm1_uart1_rx_take();
    while (n--)                                 /* the TRS jack */
        kit__midi_byte(1, uart_ring[uart_pos++ & (UART_RING - 1u)]);
#endif
    if (midi_in_overflow) {                     /* usb.c dropped a broken stream: start clean */
        mi_r = mi_w;
        midi_in_overflow = 0;
    }
    while (mi_r != mi_w) {                      /* USB: 4-byte event packets, [CIN][status][d1][d2] */
        uint32_t pkt = midi_in_q[mi_r % MQ], cin = pkt & 15u, nb, k;
        mi_r++;
        nb = cin == 0xCu || cin == 0xDu ? 2u : cin >= 8u ? 3u : 1u;
        for (k = 0; k < nb; k++)
            kit__midi_byte(0, (uint8_t)(pkt >> (8u * (k + 1u))));
    }
#ifdef KIT_BOARD_SMK37
    {   uint32_t pkt;                           /* Bluetooth, where the FM-1 has its TRS jack */
        while (kit__ble_take(&pkt)) {
            uint32_t cin = pkt & 15u, nb = cin == 0xCu || cin == 0xDu ? 2u : cin >= 8u && cin < 0xFu ? 3u : 1u, k;
            for (k = 0; k < nb; k++) kit__midi_byte(1, (uint8_t)(pkt >> (8u * (k + 1u))));
        } }
#endif
}

#ifdef KIT_BOARD_SMK37
static uint8_t mo_last[3];
static int mo_n;
int kit_midi_last_out(uint8_t m[3]) { m[0] = mo_last[0]; m[1] = mo_last[1]; m[2] = mo_last[2]; return mo_n; }
#else
int kit_midi_last_out(uint8_t m[3]) { m[0] = m[1] = m[2] = 0; return 0; }
#endif
#ifndef KIT_BOARD_SMK37                          /* (the SMK-37's: ble_radio.c) */
int kit_ble_state(void) { return KIT_BLE_NONE; }   /* no radio in an FM-1's build */
void kit_ble_enable(int on) { (void)on; }
#endif
void kit__midi_send(uint8_t st, uint8_t d1, uint8_t d2)
{
    uint32_t k = irq_save();
    (void)midi_out_try((uint32_t)(st >> 4) | (uint32_t)st << 8 | (uint32_t)d1 << 16 | (uint32_t)d2 << 24);
#ifdef KIT_BOARD_SMK37
    smk_midi_out(st, d1, d2);
    kit__ble_send((uint32_t)(st >> 4) | (uint32_t)st << 8 | (uint32_t)d1 << 16 | (uint32_t)d2 << 24);
    mo_last[0] = st; mo_last[1] = d1; mo_last[2] = d2; mo_n++;
#endif
    irq_restore(k);
}

void kit__midi_send_rt(uint8_t b)               /* a single-byte USB-MIDI event: CIN F */
{
    uint32_t k = irq_save();
    (void)midi_out_try(0x0Fu | (uint32_t)b << 8);
#ifdef KIT_BOARD_SMK37
    smk_midi_out(b, 0, 0);
    kit__ble_send(0x0Fu | (uint32_t)b << 8);
#endif
    irq_restore(k);
}

int kit_midi_connected(void) { return usb_midi_out_ready(); }

/* ---- store: KIT_STORE_SECTORS sectors from KIT_STORE_LO (the only app data region FM1_FLASH_WRITE_REGIONS allows) ---- */
static void audio_silence(void)                 /* both halves zeroed: while the flash is busy no interrupt runs, the
                                                 * DMA repeats the buffer, and it is silence instead of a buzz */
{
    uint32_t i;
    for (i = 0; i < 2u * HALF_WORDS; i++)
        abuf[i] = 0;
}
int kit__flash_read(int sector, int off, uint8_t *dst, int n)
{
    return fl_read(KIT_STORE_LO + (uint32_t)sector * 0x1000u + (uint32_t)off, dst, (uint32_t)n) ? -1 : 0;
}
int kit__flash_erase(int sector)
{
    uint32_t took;
    audio_silence();
    return fl_erase4k(KIT_STORE_LO + (uint32_t)sector * 0x1000u, &took) ? -1 : 0;
}
int kit__flash_write(int sector, int off, const uint8_t *src, int n)
{
    audio_silence();
    return fl_write(KIT_STORE_LO + (uint32_t)sector * 0x1000u + (uint32_t)off, src, (uint32_t)n) ? -1 : 0;
}

/* ---- the pads' chords: two sectors (API 112) ---- */
#ifdef KIT_BOARD_SMK37
int kit__pads_read(int sector, int off, uint8_t *dst, int n)
{
    return fl_read(KIT_PADS_LO + (uint32_t)sector * 0x1000u + (uint32_t)off, dst, (uint32_t)n) ? -1 : 0;
}
int kit__pads_erase(int sector)
{
    uint32_t took;
    audio_silence();
    return fl_erase4k(KIT_PADS_LO + (uint32_t)sector * 0x1000u, &took) ? -1 : 0;
}
int kit__pads_write(int sector, int off, const uint8_t *src, int n)
{
    audio_silence();
    return fl_write(KIT_PADS_LO + (uint32_t)sector * 0x1000u + (uint32_t)off, src, (uint32_t)n) ? -1 : 0;
}
#else
int kit__pads_read(int sector, int off, uint8_t *dst, int n) { (void)sector; (void)off; (void)dst; (void)n; return -1; }
int kit__pads_erase(int sector) { (void)sector; return -1; }
int kit__pads_write(int sector, int off, const uint8_t *src, int n) { (void)sector; (void)off; (void)src; (void)n; return -1; }
#endif

/* ---- samples: 65 sectors from KIT_SMP_LO (API 49) ---- */
#ifdef KIT_BOARD_SMK37                          /* no slots yet (D-491): empty, and a take is refused */
const uint8_t *kit__smp_base(void) { return 0; }
int kit__smp_erase(int sector) { (void)sector; return -1; }
int kit__smp_write(int off, const void *src, int n) { (void)off; (void)src; (void)n; return -1; }
#else
typedef char kit_smp_fits[(KIT_SMP_HI - KIT_SMP_LO == 65u * 0x1000u) ? 1 : -1];
const uint8_t *kit__smp_base(void)               /* the main loop: on first use, the slots read as written through XIP (as Felucca) */
{
    static int plain;
    if (!plain) { plain = 1; fl_plain_window_init(); }
    return fm1_xip_ptr(KIT_SMP_LO);
}
int kit__smp_erase(int sector)
{
    uint32_t took;
    if (sector < 0 || sector >= 65) return -1;
    audio_silence();
    return fl_erase4k(KIT_SMP_LO + (uint32_t)sector * 0x1000u, &took) ? -1 : 0;
}
int kit__smp_write(int off, const void *src, int n)
{
    if (off < 0 || n < 0 || (uint32_t)off + (uint32_t)n > KIT_SMP_HI - KIT_SMP_LO) return -1;
    audio_silence();                            /* #102: a page is 1.5 to 3 ms with the interrupts off (UC25HQ80 tPP) */
    return fl_write(KIT_SMP_LO + (uint32_t)off, src, (uint32_t)n) ? -1 : 0;
}
#endif
int kit__smp_save(int off, const void *src, int n) { return kit__smp_write(off, src, n); }   /* a take, after it ends */

/* ---- bank: KIT_BANK_SECTORS sectors from KIT_BANK_LO (API 31) ---- */
typedef char kit_bank_fits[(KIT_BANK_HI - KIT_BANK_LO == KIT_BANK_SECTORS * 0x1000u) ? 1 : -1];
int kit__bank_read(int sector, int off, uint8_t *dst, int n)
{
    if (sector < 0 || sector >= KIT_BANK_SECTORS) return -1;
    return fl_read(KIT_BANK_LO + (uint32_t)sector * 0x1000u + (uint32_t)off, dst, (uint32_t)n) ? -1 : 0;
}
int kit__bank_erase(int sector)
{
    uint32_t took;
    if (sector < 0 || sector >= KIT_BANK_SECTORS) return -1;
    audio_silence();
    return fl_erase4k(KIT_BANK_LO + (uint32_t)sector * 0x1000u, &took) ? -1 : 0;
}
int kit__bank_write_at(int sector, int off, const uint8_t *src, int n)
{
    if (sector < 0 || sector >= KIT_BANK_SECTORS) return -1;
    audio_silence();
    return fl_write(KIT_BANK_LO + (uint32_t)sector * 0x1000u + (uint32_t)off, src, (uint32_t)n) ? -1 : 0;
}

/* ---- the update (ota.c): the installer's M-UPGRADE session over USB-MIDI ---- */
static uint8_t flash_ok;                        /* a known flash part: the update may write it */
static uint32_t ota_now_ms(void) { return ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int ota_in_area(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    uint32_t took;
    if (!ota_in_area(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fl_erase4k(off, &took);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!ota_in_area(off, n))
        return -8;
    return fl_write(off, p, n);
}
static int ota_fread(uint32_t off, void *p, uint32_t n) { return fl_read(off, p, n); }
static void ota_show(uint32_t step, int32_t code)   /* the steps as a bar across the bottom */
{
    kit_rect(0, 200, 240, 24, KIT_BLACK);
    if (step < 9u)
        kit_rect(0, 200, (int)(step > 6u ? 6u : step) * 40, 24, KIT_RGB(0, 200, 255));
    else
        kit_rect(0, 200, 240, 24, code == 1 ? KIT_RGB(0, 220, 0) : KIT_RGB(255, 0, 0));
    lcd_flush();
}
static void ota_commit(const uint8_t *parm)
{
    guard.pending = 0;                          /* an intentional reset, not a failed boot */
    guard.failed = 0;
    fm1_audio_stop();
    usb_detach();
    fm1_delay_ms(30);
    fm1_enter_update(parm);
}

static void enter_uboot(void)
{
    fm1_audio_stop();
    lcd_fill_now(KIT_RGB(0, 0, 120));
    kit_text(120, 108, "UPDATE MODE", KIT_FONT_MEDIUM, KIT_ALIGN_CENTER, KIT_WHITE);
    lcd_flush();
    fm1_delay_ms(20);
    usb_detach();
    fm1_delay_ms(30);
    guard.pending = 0;
    guard.failed = 0;
    fm1_enter_uboot();
}

/* a fault: red screen, then reset; the record in fm1_crash survives to the next boot */
static void fm1_fault(const fm1_crash_t *c)
{
    (void)c;
    fm1_audio_stop();
    lcd_fill_now(KIT_RGB(255, 0, 0));
    fm1_delay_ms(1500);
    fm1_reboot();
}

/* ---- velocity: a key's pill reading -> 1..127. Rows (keys 0..19): the driven reading at each velocity, measured on
 * fm1-emu's pill model (CS-1's measurements of a real FM-1; factory/scenarios/kit_velocity.json checks it), and
 * interpolated between. The top row (keys 20..26) reads through the PA10 probe, which the emulator does not model:
 * it gets 100 until it is calibrated on a real unit (docs/PLATFORM.md D-017). ---- */
#ifndef KIT_BOARD_SMK37
static const int16_t VEL_READ[6] = { 985, 954, 908, 790, 659, 546 };   /* driven reading ... */
static const int16_t VEL_AT[6] = { 1, 16, 32, 64, 96, 127 };           /* ... at this velocity */
#define VEL_WAIT_MS 12u                         /* a press waits at most this long for its readings */

static int key_velocity(uint32_t k)
{
    int32_t v = touch_ext[k];
    uint32_t i;
    if (!touch_n[k] || k >= KIT_ROWKEYS)
        return 100;                             /* no reading in time, or the top row: a middle velocity */
    if (v >= VEL_READ[0])
        return 1;
    for (i = 1; i < 6u; i++)
        if (v >= VEL_READ[i])
            return VEL_AT[i - 1] + (VEL_READ[i - 1] - v) * (VEL_AT[i] - VEL_AT[i - 1]) / (VEL_READ[i - 1] - VEL_READ[i]);
    return 127;
}
#else
#define VEL_WAIT_MS 0u
#endif

/* D-262 (the owner, #201): the last time a key, button or encoder was in use, and the last time what is held changed.
 * USB is not retried within USB_RETRY_IDLE_MS of the first: usb_start blocks the main loop for about 30 ms, and a key
 * pressed then would start late. A key or button held unchanged for USB_RETRY_STUCK_MS (stuck, or a weight on it) no
 * longer holds it back, so nothing keeps USB, and with it the installer, away */
#define USB_RETRY_IDLE_MS 500u
#define USB_RETRY_STUCK_MS 10000u
static uint32_t input_active_ms, input_change_ms;
static int input_held;                          /* a key or button is down */
static void input_poll(uint32_t now)
{
    static uint32_t shown, pressing, press_at[27];
    static uint32_t pending_notes;              /* scan presses that have not reached the app yet */
    static uint8_t vel[27];
    int8_t steps[KIT_NENCS];
    uint32_t i;
    uint32_t notes, buttons, pressed, ready, tapped, missed;
    int moved = 0;
    uint32_t irq = irq_save();
    notes = fm1_in.notes;
    buttons = fm1_in.buttons;
    /* Read state and take the scan's edge latches in one critical section. The BSP's
     * separate take helpers re-enable interrupts, so they cannot be nested here. */
    pending_notes |= fm1_in.notes_pressed & ~shown;
    fm1_in.notes_pressed = 0;
    pressed = fm1_in.pressed;
    fm1_in.pressed = fm1_in.released = 0;
#ifdef KIT_BOARD_SMK37
    smk_gap = 0;                                /* a key struck again: seen up once, down again from here */
#endif
    irq_restore(irq);
    ready = shown & notes;
    for (i = 0; i < 27u; i++) {
        uint32_t b = 1u << i;
        if ((notes & b) && !(shown & b)) {
            if (!(pressing & b)) {      /* a new press: its readings start now */
                uint32_t f = irq_save();
                touch_n[i] = 0;
                irq_restore(f);
                press_at[i] = now;
                pressing |= b;
            }
            if (KIT_VEL_READY(i) || now - press_at[i] >= VEL_WAIT_MS) {
                vel[i] = (uint8_t)KIT_KEY_VELOCITY(i);
                kit__key_at[i] = press_at[i] ? press_at[i] : 1u;   /* D-440: the press as first seen, not after its readings */
                ready |= b;
                pressing &= ~b;
            }
        } else if (!(notes & b)) {
            pressing &= ~b;
        }
    }
    for (i = 0; i < KIT_NENCS; i++) {
        steps[i] = (int8_t)fm1_enc_take(i);
        moved |= steps[i];
    }
    /* Keep a press latched while waiting for velocity. If its key is already up, emit both edges
     * now. The release must be sent even when the final input state equals the previous poll. */
    tapped = pending_notes & ~notes;
    pending_notes &= ~(ready | tapped);
    missed = pressed & ~buttons & ~kit__core_buttons();
    if (missed || tapped) {
        int8_t none[KIT_NENCS] = { 0 };
        for (i = 0; i < 27u; i++) if (tapped >> i & 1u) { vel[i] = (uint8_t)KIT_KEY_VELOCITY(i); kit__key_at[i] = now ? now : 1u; }
        kit__core_poll(shown | tapped, kit__core_buttons() | missed, none, vel);
    }
    {
        static uint32_t held_notes, held_buttons;
        if (notes != held_notes || buttons != held_buttons || moved || tapped)
            input_change_ms = now;
        held_notes = notes;
        held_buttons = buttons;
        input_held = (notes | buttons) != 0;
    }
    if (notes || buttons || moved || tapped)
        input_active_ms = now;
    if (tapped || ready != shown || moved || buttons != kit__core_buttons()) {
        kit__core_poll(ready, buttons, steps, vel);
        shown = ready;
    }
#ifdef KIT_BOARD_SMK37
    smk_poll();                                 /* the pads, faders, wheels and outer keys (API 112) */
#endif
}

static uint32_t build_id(void)                  /* the build's revision (build_version.h) as a number: a new build
                                                 * lifts the one-core bar an earlier one set (fm1_cpu1_bar_build) */
{
    const char *v = DOINUA_BUILD_VERSION;
    uint32_t id = 0;
    for (; *v; v++) id = id << 4 | (uint32_t)(*v <= '9' ? *v - '0' : (*v | 32) - 'a' + 10) & 15u;
    return id;
}
static void app_main(void)
{
    uint32_t last_frame = 0, oct_held_since = 0, oct_held = 0, i;
    for (i = 0; i < 3u; i++) {                  /* M-VAVE's own supplies before anything loads them (D-247): VDC14 1.60 V,
                                                 * SYSVDD (the core and the RAM) 1.38 V, as its firmware sets them and
                                                 * fm1-base and X0X do; at the boot loader's (1.40 V, 1.26 V) some FM-1s
                                                 * read flash and RAM wrong under load (felucca-bsp fm1_sys.h). Read back */
        fm1_vdc14_raise(7);
        fm1_sysvdd_raise(15);
        if (fm1_vdc14() == 7u && fm1_sysvdd() == 15u)
            break;
    }
    {
        uint32_t id = fl_jedec();
        flash_ok = id == 0x856014u || id == 0xB36014u;   /* the two 1 MiB parts FM-1s ship with */
        if (flash_ok)
            ota_boot_cleanup();                 /* what an interrupted update left behind */
    }
    fm1_lcd_init();
    kit_clear(KIT_BLACK);
    lcd_flush();
#ifdef KIT_BOARD_SMK37
    if (flash_ok) smk_take_store();             /* another firmware's data in our windows: cleared once */
#endif
    fm1_input_init();
    fm1_adc_init();
    pot_value = fm1_adc_read(FM1_ADC_MASTER);   /* (from here on the scan owns the converter: fm1_an.master) */
    fm1_an.drive = 1;                           /* the pills: velocity (felucca-bsp fm1_input.h "Analog rows") */
    fm1_an.probe = 1;
    fm1_an.con = (uint16_t)FM1_ADC_CON(7, 2);
    for (i = 0; i < 2u * HALF_WORDS; i++)
        abuf[i] = 0;
    kit__synth_init();
    kit__usb_sysex = usb_sysex;
    kit__smx_clock = kit_ms;                 /* API 94: the samples' replies, in the update's framing */
    {                                           /* D-436: the app's cache ways as RAM, before the second core, the audio
                                                 * and the interrupts (fm1_cache_ram.h asks that order); read through
                                                 * volatile: the compiler would fold the weak default 0 below */
        int w = *(const volatile int *)&app_cache_ways;
        if (w > 0) fm1_cache_ram_init((uint32_t)(w > (int)FM1_CR_MAX ? (int)FM1_CR_MAX : w));
    }
    fm1_cpu1_bar_build(build_id());             /* the second core: at power-on, before the audio and the timers, with
                                                 * the interrupts off (the start that works: Melodee's, X0X's) */
    if (*(const volatile int *)&app_cores > 1)  /* the app's choice (fm1kit.h, a variant's: D-248); read through
                                                 * volatile: the compiler would fold the weak default 1 below */
        (void)fm1_cpu1_start();                 /* (-1: one core; fm1_cpu1_gave_up says why, kit_cores shows it) */
    kit__audio_rc = fm1_audio_init_checked(abuf, 2u * HALF_WORDS, HALF_WORDS, FM1_AUDIO_RATE, isr_alnk0, 3);
    usb_start();
#ifdef KIT_BOARD_SMK37
    fm1_uart1_tx_init();
#else
    fm1_uart1_midi_init(uart_ring, UART_RING);  /* (before TIMER5: it writes port H) */
#endif
    fm1_timer5_start(isr_timer5, 4);            /* above ALNK0 (3): the scan nests into the render */
    fm1_guard_lock_top();
    fm1_irq_enable_all();
    {
        uint32_t f = irq_save();                /* the scan writes port A too */
        fm1_lcd_backlight(1);
        irq_restore(f);
    }
    if (kit__audio_rc)                          /* refused (an unknown audio clock, ...): silent, and say so */
        kit_log("fm1kit: audio did not start");
    app_init();
    lcd_flush();
    {   /* D-140: what the scan latched while starting (its first frames) is not a tap */
        uint32_t rel;
        (void)fm1_input_edges(&rel);
        (void)fm1_input_note_edges();
    }
    for (;;) {
        uint32_t now = ms;
        fm1_wdt_feed();
        /* D-262: not while playing (a cable is found at the next pause), nor while a voice sounds or a song or a
         * sequence plays (the owner, #201: it would stutter; the quiet a save waits for, store.c), but past a key or
         * button held unchanged for USB_RETRY_STUCK_MS */
        if ((input_held && (int32_t)(now - input_change_ms) >= (int32_t)USB_RETRY_STUCK_MS) ||
            ((int32_t)(now - input_active_ms) >= (int32_t)USB_RETRY_IDLE_MS &&
             !kit__synth_active() && !kit_playing() && !kit_seq_playing()))
            usb_retry(now);
#ifdef KIT_BOARD_SMK37
        smk_ble_leave(usb.uboot_req || (oct_held && now - oct_held_since >= 3000u));   /* the radio off first (D-493) */
#endif
        if (usb.uboot_req)                      /* the SysEx soft key */
            enter_uboot();
        { uint32_t d = ota_service(); if (d) kit__smx_frame(ota_dec, d); }   /* the installer's handshake; API 94: MY KIT over USB (owner OK, #324) */
#ifdef KIT_BOARD_SMK37
        smk_ble_leave(usb.ota_req);
#endif
        if (usb.ota_req) {                      /* and its update: commits and resets, or comes back */
            usb.ota_req = 0;
            kit_all_notes_off();
            if (flash_ok)
                ota_session();
            kit_clear(KIT_BLACK);
            app_init();
        }
        if (!boots_ok && now > 2000u) {         /* it runs: the next boot is not a loop */
            boots_ok = 1;
            guard.pending = 0;
            guard.failed = 0;
        }
        if ((fm1_in.buttons & 3u) == 3u) {      /* OCT- + OCT+ held 5 s: update mode, whatever the app does */
            if (!oct_held) {                    /* (a flag, not a time of 0: ms starts at 0) */
                oct_held = 1;
                oct_held_since = now;
            } else if (now - oct_held_since >= 5000u) {
                enter_uboot();
            }
        } else {
            oct_held = 0;
        }
        if (fm1_an.master)
            pot_value = fm1_an.master;
        while (ci_r != ci_w) {                  /* serial: u = UBOOT, r = reboot */
            char c = (char)cdc_in[ci_r % CI_N];
            ci_r++;
            if (c == 'u')
                enter_uboot();
            if (c == 'r') {
                usb_detach();
                fm1_delay_ms(30);
                fm1_reboot();
            }
        }
        input_poll(kit_ms());
        midi_poll();
        kit__player_poll(kit_ms());             /* the player's next note (player.c) */
        kit__seq_main();                        /* the song player's bar events (it plays in the interrupt: D-246) */
#ifdef KIT_BOARD_SMK37
        kit__ble_poll(now);                     /* Bluetooth: starts and stops the radio (ble_radio.c, D-493) */
        if (!kit__ble_quiet) {                  /* (no flash writes while it measures itself) */
#endif
        kit__store_poll(now);                   /* a queued record, written when it is due (store.c) */
        kit__bank_poll(now);                    /* and the song (bank.c) */
#ifdef KIT_BOARD_SMK37
        kit__pads_poll(now);                    /* and the pads' chords (pads.c, API 112) */
        }
#endif
        kit__smp_poll();                        /* a take's ADPCM to the flash (smp.c) */
#ifdef FM1KIT_TEST_FAULT_MS
        /* factory/safety.py only (tools/build.py --test-fault MS, never a release package): a write to the NULL page
         * MS after boot, so the boot guard can be seen catching a firmware that crashes at boot (R-036, #9) */
        if (now >= FM1KIT_TEST_FAULT_MS)
            *(volatile uint32_t *)0 = 1;
#endif
        if (now - last_frame >= 10u) {          /* ~100 frames a second at most */
            uint32_t t0, t1, t2, px;
            last_frame = now;
            t0 = kit_ms();
            app_frame(now);
            t1 = kit_ms();
            lcd_poll_input = 1;
            px = lcd_flush();
#ifdef KIT_BOARD_SMK37
            smk_pads_flush();                      /* the pads' lights, on the screen's wire between its transfers */
#endif
            if (px) { kit__timing.sends++; kit__timing.px_sent += px; }
            lcd_poll_input = 0;
            t2 = kit_ms();
            kit__timing.frames++;                  /* (factory/page_timing.py, D-246) */
            if (t1 - t0 > kit__timing.draw_max) kit__timing.draw_max = t1 - t0;
            if (t2 - t1 > kit__timing.flush_max) kit__timing.flush_max = t2 - t1;
        }
    }
}

void fm1_cstart(void)
{
    uint32_t *s, *d;
    fm1_cpu1_stop();                            /* a second core a reset left running would read the RAM cleared below:
                                                 * held (registers only; fm1-base's start, D-247) */
    fm1_time_init();
    fm1_wdt_arm(0x0D);
    if (guard.magic != 0x464B4954u || guard.pending > 1u || guard.failed > 1u) {   /* "FKIT"; they only hold 0, 1 */
        guard.magic = 0x464B4954u;
        guard.failed = 0;
        guard.pending = 0;
    }
    if (guard.pending)
        guard.failed++;
    guard.pending = 1;
    if (guard.failed >= 2u) {                   /* two boots that never got healthy: UBOOT */
        guard.failed = 0;
        guard.pending = 0;
        fm1_enter_uboot();
    }
    fm1_irq_init();
    for (d = _bss_start; d < _bss_end; d++)
        *d = 0;
    for (d = _pool_start; d < _pool_end; d++)
        *d = 0;
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++)
        *d = *s;
    for (s = _rt_load, d = _rt_start; d < _rt_end; s++, d++)    /* the flash driver, run from RAM */
        *d = *s;
    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);
    app_main();
    for (;;)
        ;
}

/* ---- the second core (D-247): a job of the render, run while CPU0 does its own share (kit_internal.h) ---- */
int kit__tracks_test(void) { return 0; }
int kit__core2_on(void) { return fm1_cpu1_on && !kit__c2_tracks; }   /* (D-362: busy with tracks, no splits) */
int kit__core2_run(kit_job_fn fn, uint32_t arg) { return fm1_cpu1_on && fm1_cpu1_run(fn, arg); }
int kit__core2_wait(void) { return fm1_cpu1_wait(); }
void kit__core_sync(void) { fm1_cpu1_sync(); }   /* #418: a barrier between the cores (the track list) */
int kit_cores(void) { return fm1_cpu1_on ? 2 : 1; }
__attribute__((weak)) const int app_cores = 1;  /* an app without its own: one core (fm1kit.h) */
__attribute__((weak)) const int app_cache_ways = 0;   /* an app without its own: the cache as it is (D-436) */
int kit_cache_ram(void)                         /* API 110 (D-436) */
{
    switch (fm1_cr.status) {
    case FM1_CR_OK: return (int)fm1_cache_ram_bytes();
    case FM1_CR_BUSY: return -1;
    case FM1_CR_REG: return -2;
    case FM1_CR_BAD: return -3;
    default: return 0;
    }
}
