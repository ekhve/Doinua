/* SPDX-License-Identifier: GPL-3.0-only */
/* ble_radio.c: Bluetooth MIDI on the SMK-37 (D-493): fm1-base's open stack (third_party/fm1-base-ble, unchanged) and
 * what fm1kit does with it. A phone or computer connects to the keyboard; there is no pairing, so nothing is kept.
 *
 * The stack runs in the radio's two interrupts (priority 2, below the audio) and shares two rings with the rest: what goes
 * out (kit__midi_send, with the interrupts off) and what came in (the main loop). How the radio is started follows
 * Stage 37 (app/radio/ble_own.c, GPL-3.0) and fm1-base (device/bt_own.c, MPL-2.0): M-VAVE's supplies and clock first, our
 * own calibration at every start, the sound held for the first second.
 *
 * Kept on the safe side:
 *   - it does not start before the boot counts as healthy (BLE_AFTER_MS), so a radio that crashes cannot spoil the boot guard
 *   - a run that ends in a reset within BLE_PROVE_MS of a start bars the radio until the player switches it on again
 *   - it is stopped before an update or the update mode (kit__ble_stop_now)
 *
 * factory/unit/test_ble_radio.sh builds this file with KIT_BLE_TEST: the same code and stack against a simulated phone
 * (factory/unit/ble_phone.c). */
#include <stdint.h>
#include "../include/fm1kit.h"
#include "kit_internal.h"
#define BLE_DEVICE_NAME KIT_BLE_NAME
#define BLE_NAME_HEX 0
#define BLE_DIAG 0
#define BLE_CENTRAL 0
#define BLE_MIDI_RUNNING_STATUS 0               /* every message with its status byte: some apps lose track without
                                                 * (Stage 37's finding on Android) */
#ifdef KIT_BLE_TEST
#define FELUCCA_BLE_HW 1                        /* the test's radio */
#else
#define FM1_IRQ_DEFS 0                          /* the crash record is device.c's */
static void ble_isb(void) { __asm__ volatile("" ::: "memory"); }
#include "fm1_time.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#define RING_PUBLISH() ble_isb()
#endif
#include "ble_stack.c"
#ifdef KIT_BLE_TEST
static int radio_begin(void);                   /* the test's, as ble_hw.h's functions */
static void radio_hold(int hold);
#else
/* the SDK board's constants (docs/bt/RF-CALIBRATION.md in fm1-base): crystal load, amplifier bias; the rest is measured */
static const struct ble_rf_trims TRIMS = { { 0x0B, 0x0B }, { 1, 7, 4, 7, 11, 1, 7 }, { 0 }, { 0 } };
static void radio_hold(int hold) { fm1_ble_irqs_hold(hold); }
static int radio_begin(void)
{
    uint32_t k = kit__lock();
    fm1_guard_unlock_top();
    fm1_ble_irq_attach(BLE_HW_IRQ_PRIO);
    fm1_ble_irqs_hold(1);
    fm1_guard_lock_top();
    kit__unlock(k);
    fm1_rf_cal_on = 1;                          /* measured now: the factory's stored calibration is not read */
    return ble_hw_wl82_start(&TRIMS);
}
#endif
#define BLE_AFTER_MS 2500u                      /* device.c calls the boot healthy at 2000 */
#define BLE_QUIET_MS 1000u
#define BLE_PROVE_MS 10000u
#define BLE_FLUSH_MS 300u                       /* the last note-offs get this long before the link closes */
#define BLE_AIR_MS 60u                          /* and from the ring's end to the air */

#define ORING 128u
#define ORING_CC 40u                            /* faders and wheels stop here: the rest is for notes */
#define ORING_ON 104u                           /* and new notes here, so those that sound can still be let go */
static struct { uint32_t pkt, ms; } out_q[ORING];
static volatile uint32_t out_w, out_r;
#define IRING 64u
static uint32_t in_q[IRING];
static volatile uint32_t in_w, in_r;

enum { R_OFF, R_ON, R_CLOSING };
static uint8_t r_state, r_up, r_want, r_bad;
static uint32_t r_t0, r_flush, r_empty;         /* the radio's start; since when it is to close, and the ring was empty */
volatile uint8_t kit__ble_quiet;                /* the radio starts: no render, no flash writes (device.c) */
static volatile struct { uint32_t magic, trying; } r_mark KIT_BLE_NOINIT;
#define R_MAGIC 0x424C4531u                     /* "BLE1" */
static uint8_t r_marked;                        /* r_mark was read this boot */

/* ---- the stack's side (its interrupts) ---- */
BLE_API int ble_app_midi_peek(uint32_t *pkt, uint32_t *t_ms)
{
    if (out_r == out_w) return 0;
    *pkt = out_q[out_r % ORING].pkt;
    *t_ms = out_q[out_r % ORING].ms;
    return 1;
}
BLE_API void ble_app_midi_pop(void) { if (out_r != out_w) out_r++; }
BLE_API void ble_app_midi_in(uint32_t pkt, uint16_t ts, uint16_t last_ts)
{
    (void)ts, (void)last_ts;
    if (in_w - in_r >= IRING) return;
    in_q[in_w % IRING] = pkt;
    BLE_BARRIER();
    in_w++;
}
BLE_API void ble_app_state(void) {}

/* ---- fm1kit's side ---- */
void kit__ble_send(uint32_t pkt)                /* a USB-MIDI event; the interrupts are off (kit__midi_send) */
{
    uint32_t cin = pkt & 15u, n = out_w - out_r;
    if (r_state != R_ON || !ble_midi_ready() || n >= (cin == 8u ? ORING : cin == 9u ? ORING_ON : ORING_CC)) return;
    out_q[out_w % ORING].pkt = pkt;
    out_q[out_w % ORING].ms = kit_ms();
    BLE_BARRIER();
    out_w++;
}
int kit__ble_take(uint32_t *pkt)                /* the main loop: the next message that came in */
{
    if (in_r == in_w) return 0;
    *pkt = in_q[in_r % IRING];
    BLE_BARRIER();
    in_r++;
    return 1;
}

void kit_ble_enable(int on)
{
    if (on && !r_want && r_marked) r_bad = 0;   /* switched on by the player: another try */
    r_want = on != 0;
}
int kit_ble_state(void)
{
    if (!r_want) return KIT_BLE_OFF;
    if (r_bad) return KIT_BLE_FAILED;
    return r_state == R_ON && ble_midi_ready() ? KIT_BLE_CONNECTED : KIT_BLE_WAITING;
}

static void open_link(uint32_t now)
{
    uint8_t a[6];
    uint32_t h = 2166136261u, i;
    const uint8_t *id;
    if (!r_up) {
        r_mark.magic = R_MAGIC;
        r_mark.trying = 1;
        kit__ble_quiet = 1;                     /* a radio measuring itself draws a lot: what is read from the flash
                                                 * then can be wrong (fm1-base radio.c) */
        r_t0 = now;
        if (!kit__ble_power() || !radio_begin()) {
            r_bad = 1;
            r_mark.trying = 0;
            return;
        }
        r_up = 1;
    }
    /* the address: a random static one (Core Vol 6 Part B 1.3.2.1) from the flash's own number: the same every time, so
     * the phone knows the keyboard again; no factory address is used or read */
    id = kit__ble_id();
    for (i = 0; i < 6u; i++) {
        uint32_t j;
        for (j = 0; j < 16u; j++) h = (h ^ (id[j] + i)) * 16777619u;
        a[i] = (uint8_t)(h >> 16);
    }
    a[5] |= 0xC0u;
    radio_hold(1);
    out_r = out_w;
    in_r = in_w;
    ble_init(a, 1);
    ble_enable(1);
    radio_hold(0);
    r_state = R_ON;
}
static void close_link(void)
{
    radio_hold(1);
    ble_enable(0);
    radio_hold(0);
    r_state = R_CLOSING;
}

void kit__ble_poll(uint32_t now)                /* the main loop */
{
    if (!r_marked) {
        r_marked = 1;
        if (r_mark.magic == R_MAGIC && r_mark.trying == 1u) r_bad = 1;   /* the last run ended while the radio was new */
        r_mark.magic = R_MAGIC;
        r_mark.trying = 0;
    }
    if (kit__ble_quiet && kit_ms() - r_t0 >= BLE_QUIET_MS) kit__ble_quiet = 0;
    if (r_mark.trying && kit_ms() - r_t0 >= BLE_PROVE_MS) r_mark.trying = 0;
    if (r_state == R_OFF) {
        if (r_want && !r_bad && now >= BLE_AFTER_MS) open_link(now);
    } else if (r_state == R_ON) {
        if (r_want) { r_flush = 0; return; }
        if (!r_flush) { r_flush = now ? now : 1u; r_empty = 0; }
        if (out_r == out_w && !r_empty) r_empty = now ? now : 1u;
        if (!ble_midi_ready() || (r_empty && now - r_empty >= BLE_AIR_MS) || now - r_flush >= BLE_FLUSH_MS) {
            r_flush = 0;
            close_link();
        }
    } else if (!ble_connected()) {              /* the goodbye was heard, or the link timed out */
        radio_hold(1);
        r_state = R_OFF;
    }
}

void kit__ble_stop_now(void)                    /* before an update or the update mode: nothing may write to the RAM */
{
    uint32_t t0 = kit_ms();
    if (r_state != R_OFF) {
        if (r_state == R_ON) close_link();
        while (ble_connected() && kit_ms() - t0 < 100u) kit__ble_wait();
        radio_hold(1);
        if (ble_connected()) ble_hw_conn_stop();
        r_state = R_OFF;
    }
    r_mark.trying = 0;
}
