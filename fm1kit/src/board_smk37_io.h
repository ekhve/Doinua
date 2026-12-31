/* SPDX-License-Identifier: GPL-3.0-only */
/* The SMK-37 under device.c, part 2: the keyboard in the FM-1's shape (D-491). felucca-bsp's boards/smk37 scans the
 * matrix, pads, faders and wheels into its own fm1_in; here it is named smk_in, and device.c gets an fm1_in with what an
 * FM-1 has: 27 keys, 14 buttons in the FM-1's order, 7 encoders, the MASTER pot. So device.c's update, UBOOT and
 * boot-guard code runs here exactly as it does on the FM-1. What the FM-1 lacks goes to the app as API 112's events.
 *
 *   SMK-37        Doinua            SMK-37        Doinua
 *   OCTAVE -/+    OCT-/OCT+         K1..K4        KNOB1..KNOB4
 *   PATCH         HOME              K5            MASTER (the volume; it has no pot)
 *   GLOBE         GLO               K6            SELECT
 *   PARA          EDIT              K7            PRESETS
 *   SCALE         SCL               K8            ALGORITHM
 *   BT            SAVE              CHORD, NOTE REPEAT, <, >    KIT_EV_XBTN_* (the pads')
 *   KNOB BANK     ENV               pads, faders, wheels        KIT_EV_PAD_*, KIT_EV_FADER, KIT_EV_WHEEL
 *   FADER BANK    LFO               the ten outer keys          KIT_EV_XKEY_*
 *   FX, ARP, SEQ, SEQ PLAY, SEQ REC as printed */
#ifndef BOARD_SMK37_IO_H
#define BOARD_SMK37_IO_H
#define fm1_in smk_in
#define fm1_an smk_an
#include "fm1_input.h"
#undef fm1_in
#undef fm1_an
#include "fm1_adc.h"
#include "fm1_lcd.h"
#include "fm1_audio.h"
#include "fm1_uart.h"

/* what device.c reads: the names and meanings of the FM-1's */
static volatile struct { uint32_t notes, buttons, pressed, released, notes_pressed; } fm1_in;
static volatile struct { uint8_t drive, probe; uint16_t con, master, batt; } fm1_an;

/* the SMK's button -> the FM-1's (KIT_BTN_*), -1: one of the pads' own */
static const int8_t SMK_BTN[FM1_NBTN] = {
    /* KNOB BANK, FADER BANK, <, > */ 4, 5, -1, -1,
    /* OCTAVE -, OCTAVE + */ 0, 1,
    /* ARP, NOTE REPEAT, SCALE, CHORD */ 10, -1, 3, -1,
    /* GLOBE, BT, PATCH, PARA */ 7, 9, 8, 6,
    /* FX, SEQ, SEQ PLAY, SEQ REC */ 2, 11, 12, 13 };
static const uint8_t SMK_ENC[7] = { 5, 7, 0, 1, 2, 3, 6 };   /* KIT_ENC_* -> K1..K8 (0..7); K5 is MASTER */
#define SMK_ENC_MASTER 4u

static uint32_t smk_btns(uint32_t b)
{
    uint32_t i, o = 0;
    for (i = 0; i < FM1_NBTN; i++)
        if ((b >> i & 1u) && SMK_BTN[i] >= 0) o |= 1u << SMK_BTN[i];
    return o;
}

/* ---- TRS MIDI OUT: a byte goes from the scan's tick when the last has gone, so nothing waits for the jack ---- */
#define TRS_N 256u
static volatile uint8_t trs_q[TRS_N];
static volatile uint32_t trs_w, trs_r;
static void smk_trs_put(const uint8_t *b, uint32_t n)   /* a whole message or none (the caller holds the interrupts) */
{
    uint32_t i;
    if (TRS_N - (trs_w - trs_r) < n) return;
    for (i = 0; i < n; i++) trs_q[(trs_w + i) % TRS_N] = b[i];
    trs_w += n;
}
static void smk_midi_out(uint8_t st, uint8_t d1, uint8_t d2)
{
    uint8_t b[3] = { st, d1, d2 };
    smk_trs_put(b, st >= 0xF8u ? 1u : (st & 0xE0u) == 0xC0u ? 2u : 3u);
}

/* ---- the scan's tick (TIMER5, 10 kHz) ---- */
static volatile uint32_t smk_gap;               /* keys struck again before a full lift: hidden from device.c until it has
                                                 * looked once, so the app gets the note's end and its new start */
static void smk_tick(void)
{
    static uint32_t raw;
    uint32_t r;
    fm1_input_tick();
    r = smk_in.keys37_retrig_lo;
    if (r) {
        smk_in.keys37_retrig_lo = 0;
        smk_gap |= (r >> FM1_KEY_FM1_FIRST) & 0x07FFFFFFu;
    }
    fm1_in.notes = smk_in.notes & ~smk_gap;
    if (smk_in.notes_pressed) { fm1_in.notes_pressed |= smk_in.notes_pressed; smk_in.notes_pressed = 0; }
    if (smk_in.buttons != raw || smk_in.pressed) {
        raw = smk_in.buttons;
        fm1_in.buttons = smk_btns(raw);
        fm1_in.pressed |= smk_btns(smk_in.pressed);
        fm1_in.released |= smk_btns(smk_in.released);
        smk_in.pressed = smk_in.released = 0;
    }
    if (trs_r != trs_w && fm1_uart1_tx_ready()) fm1_uart1_tx_byte(trs_q[trs_r++ % TRS_N]);
}
static uint32_t smk_edges(uint32_t *released)
{
    uint32_t f = fm1__lock(), p = fm1_in.pressed;
    *released = fm1_in.released;
    fm1_in.pressed = fm1_in.released = 0;
    fm1__unlock(f);
    return p;
}
static uint32_t smk_note_edges(void)
{
    uint32_t f = fm1__lock(), p = fm1_in.notes_pressed;
    fm1_in.notes_pressed = 0;
    fm1__unlock(f);
    return p;
}
static int32_t smk_enc_take(uint32_t e) { return fm1_enc_take(SMK_ENC[e]); }

/* ---- MASTER on K5: 32 clicks from silent to full, starting where the emulator's pot rests ---- */
static int32_t smk_master = 900;
static void smk_master_poll(void)
{
    int32_t d = fm1_enc_take(SMK_ENC_MASTER);
    if (!d) return;
    smk_master += d * 32;
    smk_master = smk_master < 1 ? 1 : smk_master > 1023 ? 1023 : smk_master;   /* (0: no reading, device.c) */
    fm1_an.master = (uint16_t)smk_master;
}

static void smk_adc_init(void)
{
    fm1_adc_init();
    smk_an.con = (uint16_t)FM1_ADC_CON(7, 2);  /* the scan converts from here on: pads, faders, wheels */
    fm1_an.master = (uint16_t)smk_master;
}

/* ---- the buttons' lights: on two commons (the keys have none) ---- */
static void smk_led(int led, int level)         /* the caller holds the interrupts */
{
    uint32_t g = FM1_LEDMAP[led] >> 4;
    uint16_t m = (uint16_t)(1u << (FM1_LEDMAP[led] & 15u));
    int dim = level == KIT_LIGHT_DIM || level == KIT_LIGHT_HALF;
    fm1_led[g] = (uint16_t)(level == KIT_LIGHT_ON ? fm1_led[g] | m : fm1_led[g] & ~m);
    fm1_led_dim[g] = (uint16_t)(dim ? fm1_led_dim[g] | m : fm1_led_dim[g] & ~m);
    fm1_led_mid[g] = (uint16_t)(level == KIT_LIGHT_HALF ? fm1_led_mid[g] | m : fm1_led_mid[g] & ~m);
    fm1_led_breath[g] = (uint16_t)(level == KIT_LIGHT_BREATH ? fm1_led_breath[g] | m : fm1_led_breath[g] & ~m);
}
static void smk_light(int id, int level)        /* KIT_BTN_* */
{
    int i;
    for (i = 0; i < (int)FM1_NBTN; i++) if (SMK_BTN[i] == id) smk_led(i, level);
}
static const uint8_t SMK_XBTN[KIT_NXBTNS] = { FM1_BTN_CHORD, FM1_BTN_REPEAT, FM1_BTN_LEFT, FM1_BTN_RIGHT };

/* ---- the 16 pad lights: one frame between two of the screen's transfers, only when a colour changed ---- */
static uint32_t smk_padled[FM1_PADLED_FRAME / 4u + 1u] __attribute__((section(".pool")));   /* (zeroed at boot) */
static kit_color_t smk_pad_rgb[KIT_NPADS];
static uint8_t smk_pad_dirty = 1;
/* the chain's order on the wire (fm1-to-smk37 docs/01 section 4): slot -> pad */
static const uint8_t SMK_PAD_SLOT[KIT_NPADS] = { 0, 15, 14, 13, 12, 11, 10, 9, 1, 2, 3, 4, 5, 6, 7, 8 };
static void smk_pads_flush(void)                /* the main loop, the screen's DMA done */
{
    uint8_t *f = (uint8_t *)smk_padled + FM1_PADLED_RESET;
    uint32_t p, i;
    if (!smk_pad_dirty) return;
    smk_pad_dirty = 0;
    for (p = 0; p < KIT_NPADS; p++) {
        kit_color_t c = smk_pad_rgb[p];
        uint32_t v = (uint32_t)((c >> 5) & 63u) << 18 | (uint32_t)(c >> 11) << 11 | (uint32_t)(c & 31u) << 3;   /* GRB */
        uint8_t *d = f + (uint32_t)SMK_PAD_SLOT[p] * 24u;
        for (i = 0; i < 24u; i++) d[i] = (v >> (23u - i)) & 1u ? 0xF0u : 0xC0u;
    }
    fm1_padled_send(smk_padled, FM1_PADLED_FRAME);
    fm1_padled_done();
}

/* ---- what the FM-1 does not have, to the app (API 112): the main loop, after the keys and buttons ---- */
static void smk_poll(void)
{
    static uint32_t pads, xb, xk;
    static uint8_t fader[4], mod;
    static int16_t bend, rest = -1;
    static uint8_t seen;
    uint32_t f, now, press, i, d, lo, hi;
    uint8_t vel[KIT_NPADS];
    smk_master_poll();
    f = fm1__lock();
    now = smk_in.pads;
    press = smk_in.pads_pressed;
    smk_in.pads_pressed = 0;
    for (i = 0; i < KIT_NPADS; i++) vel[i] = smk_in.pad_vel[i];
    lo = smk_in.keys37_lo;
    hi = smk_in.keys37_hi;
    fm1__unlock(f);
    for (i = 0; i < KIT_NPADS; i++) {
        uint32_t b = 1u << i;
        if ((pads & b) && (!(now & b) || (press & b))) kit__core_ext(KIT_EV_PAD_UP, (int)i, 0, 0);
        if ((press & b) || ((now & b) && !(pads & b))) kit__core_ext(KIT_EV_PAD_DOWN, (int)i, vel[i] ? vel[i] : 1, 0);
        if ((press & b) && !(now & b)) kit__core_ext(KIT_EV_PAD_UP, (int)i, 0, 0);   /* a tap between two looks */
    }
    pads = now;
    d = 0;
    for (i = 0; i < KIT_NXBTNS; i++) d |= (smk_in.buttons >> SMK_XBTN[i] & 1u) << i;
    for (i = 0; i < KIT_NXBTNS; i++)
        if ((d ^ xb) >> i & 1u) kit__core_ext((d >> i & 1u) ? KIT_EV_XBTN_DOWN : KIT_EV_XBTN_UP, (int)i, 0, 0);
    xb = d;
    d = (lo & 31u) | hi << 5;                   /* C3..E3, G#5..C6: bits 0..4, 5..9 */
    for (i = 0; i < KIT_NXKEYS; i++)
        if ((d ^ xk) >> i & 1u)
            kit__core_ext((d >> i & 1u) ? KIT_EV_XKEY_DOWN : KIT_EV_XKEY_UP, i < 5u ? (int)i - 5 + KIT_KEY0_NOTE : (int)i - 5 + KIT_KEY0_NOTE + KIT_NKEYS,
                          smk_in.key_vel[i < 5u ? i : i + 27u], 0);
    xk = d;
    if (kit_ms() < 400u) return;                /* the faders and wheels settle after power-on: no moves from that */
    if (!seen) {
        seen = 1;
        for (i = 0; i < 4u; i++) fader[i] = smk_in.fader[i];
        rest = (int16_t)smk_in.wheel[0];
        mod = (uint8_t)(smk_in.wheel[1] >> 3);
    }
    for (i = 0; i < 4u; i++)
        if (smk_in.fader[i] != fader[i]) {
            fader[i] = smk_in.fader[i];
            kit__core_ext(KIT_EV_FADER, (int)i, fader[i], 0);
        }
    {   /* the pitch wheel around where it rested, a dead band of 24 readings either way; 14 bits out */
        int32_t v = (int32_t)smk_in.wheel[0] - rest, span;
        v = v > 24 ? v - 24 : v < -24 ? v + 24 : 0;
        span = v > 0 ? 1023 - rest - 40 : rest - 40;
        if (span < 64) span = 64;
        v = v * 8191 / span;
        v = v > 8191 ? 8191 : v < -8191 ? -8191 : v;
        if (v - bend > 48 || bend - v > 48 || (!v && bend)) {
            bend = (int16_t)v;
            kit__core_ext(KIT_EV_WHEEL, 0, (v + 8192) >> 7, (v + 8192) & 127);
        }
    }
    {   uint8_t m = (uint8_t)(smk_in.wheel[1] >> 3);
        int32_t df = (int32_t)smk_in.wheel[1] - (mod << 3);
        if (m != mod && (df > 10 || df < -3)) { mod = m; kit__core_ext(KIT_EV_WHEEL, 1, m, 0); } }
}

/* ---- whose data the flash holds: "SMK37DATA" + the firmware's name at 0xAF000, as every SMK-37 port writes it, so no
 * firmware reads another's. Not ours (the stock firmware's settings, or another port's): our own windows are cleared
 * once and the tag written. Nothing outside them is touched ---- */
static void smk_take_store(void)
{
    static const uint8_t want[16] = { 'S', 'M', 'K', '3', '7', 'D', 'A', 'T', 'A', 'D', 'O', 'I', 'N', 'U', 'A', 0 };
    static const uint32_t win[3][2] = { { KIT_STORE_LO, KIT_STORE_HI }, { KIT_PADS_LO, KIT_PADS_HI }, { KIT_BANK_LO, KIT_BANK_HI } };
    uint8_t tag[16], b[16];
    uint32_t i, k, off, took;
    if (fl_read(KIT_OWNER_LO, tag, 16)) return;
    for (i = 0; i < 16u && tag[i] == want[i]; i++) ;
    if (i == 16u) return;
    for (k = 0; k < 3u; k++)
        for (off = win[k][0]; off < win[k][1]; off += 0x1000u) {
            uint32_t at, used = 0;
            for (at = 0; at < 0x1000u && !used; at += 16u) {
                if (fl_read(off + at, b, 16)) return;
                for (i = 0; i < 16u; i++) used |= b[i] != 0xFFu;
            }
            if (used && fl_erase4k(off, &took)) return;   /* (the tag stays the other's: tried again next time) */
            fm1_wdt_feed();
        }
    for (i = 0; i < 16u; i++) b[i] = want[i];    /* (the flash driver writes from RAM only) */
    if (!fl_erase4k(KIT_OWNER_LO, &took)) fl_write(KIT_OWNER_LO, b, 16);
}

/* ---- device.c's names, from here on ---- */
#define fm1_input_tick smk_tick
#define fm1_input_edges smk_edges
#define fm1_input_note_edges smk_note_edges
#define fm1_enc_take smk_enc_take
#define fm1_adc_init smk_adc_init
#define FM1_ADC_MASTER 0
#define fm1_adc_read(ch) (smk_master)           /* (the scan owns the converter) */
#define fl_jedec() (FL_JEDEC_OK(fl_jedec()) ? 0x856014u : 0u)   /* the parts these keyboards ship with (the Elite's is
                                                 * 0xEB6014) in device.c's own terms: known, or no flash is written */
#define KIT_VEL_READY(i) 1                      /* two contacts a key: its velocity is there with the press */
#define KIT_KEY_VELOCITY(k) (smk_in.key_vel[(k) + FM1_KEY_FM1_FIRST])
static volatile uint8_t touch_n[27];
#define FM1_AUDIO_RATE 0
static int smk_audio_init(int32_t *buf, uint32_t half, void (*isr)(void), uint32_t prio) { fm1_audio_init(buf, half, isr, prio); return 0; }
#define fm1_audio_init_checked(buf, words, half, rate, isr, prio) smk_audio_init(buf, half, isr, prio)
#endif
