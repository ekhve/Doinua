/* SPDX-License-Identifier: GPL-3.0-only */
/* A phone that connects to Doinua over Bluetooth MIDI, on the PC (D-493; test_ble_radio.sh). It stands where the radio's
 * driver is (ble_hw.h): one connection event every 15 ms, in which its packets go in and the keyboard's come out. It finds
 * the service as an iPhone does, turns the notes on, and reads each MIDI packet itself, not with the stack's own reader. */
#define KIT_BLE_TEST 1
#define KIT_BLE_NOINIT
#include <stdio.h>
#include <string.h>
#include "../../fm1kit/src/ble_radio.c"

static uint32_t now_ms = 1;
static int fails;
static void check(const char *what, int ok) { printf("  %s %s\n", ok ? "ok  " : "FAIL", what); fails += !ok; }

/* ---- the board ---- */
static int power = 1, begins, held;
uint32_t kit_ms(void) { return now_ms; }
int kit__ble_power(void) { return power; }
const uint8_t *kit__ble_id(void) { static const uint8_t id[16] = { 0x42, 7, 0x51, 0x33, 9, 0xA0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 }; return id; }
static int radio_begin(void) { begins++; return 1; }
static void radio_hold(int h) { held = h; }

/* ---- the radio ---- */
static struct { int adv, conn; uint8_t ad[64], ad_n, sr[64], sr_n; uint32_t from; } hw;
static uint16_t evt;
BLE_API void ble_hw_adv_start(const struct ble_hw_adv *a)
{
    hw.adv = 1; hw.conn = 0;
    memcpy(hw.ad, a->adv, hw.ad_n = a->adv_len);
    memcpy(hw.sr, a->scan_rsp, hw.sr_n = a->scan_rsp_len);
}
BLE_API void ble_hw_adv_stop(void) { hw.adv = 0; }
BLE_API void ble_hw_conn_start(const struct ble_hw_conn *c) { (void)c; hw.adv = 0; hw.conn = 1; evt = 0; }
BLE_API void ble_hw_conn_stop(void) { hw.conn = 0; }
BLE_API void ble_hw_conn_update(const struct ble_hw_conn_upd *u) { (void)u; }
BLE_API void ble_hw_chmap_update(const uint8_t m[5], uint16_t i) { (void)m, (void)i; }
BLE_API void ble_hw_set_lengths(uint8_t t, uint8_t r) { (void)t, (void)r; }
BLE_API void ble_hw_tx_kick(void) {}
BLE_API uint8_t ble_hw_addr(uint8_t a[6]) { memset(a, 0, 6); return 1; }
BLE_API uint32_t ble_hw_time_us(void) { return now_ms * 1000u; }
BLE_API uint32_t ble_hw_diag_now(void) { return now_ms * 1000u; }
BLE_API void ble_hw_rand(uint8_t *o, uint8_t n) { while (n--) *o++ = 0x5A; }

/* ---- the phone ---- */
static uint8_t to_kb[64][32], to_n[64];        /* its packets, one an event */
static int tw, tr, gone, terminated;
static uint8_t fr[600], att[600];               /* the frame coming in; the last answer */
static int frn, attn;
static struct { uint8_t m[3]; } got[4096];
static int ngot, bad_midi;
static uint16_t h_midi, h_ccc;

static void phone_midi(const uint8_t *p, int n)  /* header, then [timestamp][status][data] each time */
{
    int i = 1;
    if (n < 2 || !(p[0] & 0x80)) { bad_midi++; return; }
    while (i < n) {
        int k, d;
        if (!(p[i] & 0x80) || i + 1 >= n || !(p[i + 1] & 0x80)) { bad_midi++; return; }
        i++;
        d = p[i] >= 0xF8 ? 0 : (p[i] & 0xE0) == 0xC0 ? 1 : 2;
        if (i + d >= n + (d == 0)) { bad_midi++; return; }
        for (k = 0; k < 3; k++) got[ngot].m[k] = k <= d ? p[i + k] : 0;
        ngot++;
        i += d + 1;
    }
}
static void phone_pdu(const uint8_t *p, int n)
{
    int id = p[0] & 3, len = p[1];
    if (n != len + 2) { bad_midi++; return; }
    if (id == 3) { if (p[2] == 0x02) terminated = 1; return; }
    if (id == 2) frn = 0;
    memcpy(fr + frn, p + 2, (size_t)len);
    frn += len;
    if (frn < 4 || frn < 4 + (fr[0] | fr[1] << 8)) return;
    if (fr[2] != 4) return;                     /* (the interval it asks for, on the signalling channel) */
    if (fr[4] == 0x1B) { if ((fr[5] | fr[6] << 8) == h_midi) phone_midi(fr + 7, frn - 7); return; }
    memcpy(att, fr + 4, (size_t)(attn = frn - 4));
}
static void event(void)                         /* 15 ms */
{
    uint8_t pdu[260];
    int k, n;
    now_ms += 15;
    if (hw.conn && !gone && !held) {
        if (tr != tw) { ble_ll_hw_rx(to_kb[tr & 63], to_n[tr & 63]); tr++; }
        for (k = 0; k < 4 && hw.conn && (n = ble_ll_hw_tx(pdu)) > 0; k++) { phone_pdu(pdu, n); ble_ll_hw_tx_acked(); }
        if (hw.conn) ble_ll_hw_event_end(evt++, 1);
    } else if (hw.conn && !held) ble_ll_hw_event_end(evt++, 0);
    kit__ble_poll(now_ms);
}
static void run(int ms) { int i; for (i = 0; i < ms; i += 15) event(); }
void kit__ble_wait(void) { static int d; if (++d % 15 == 0) { int h = held; held = 0; now_ms -= 14; { uint8_t p[260]; int n; if (!gone && hw.conn && (n = ble_ll_hw_tx(p)) > 0) { phone_pdu(p, n); ble_ll_hw_tx_acked(); } if (hw.conn) ble_ll_hw_event_end(evt++, !gone); } now_ms += 14; held = h; } now_ms++; }

static void phone_att(const uint8_t *a, int n)  /* one that fits a packet */
{
    uint8_t *p = to_kb[tw & 63];
    p[0] = 2; p[1] = (uint8_t)(n + 4); p[2] = (uint8_t)n; p[3] = 0; p[4] = 4; p[5] = 0;
    memcpy(p + 6, a, (size_t)n);
    to_n[tw++ & 63] = (uint8_t)(n + 6);
}
static int ask(const uint8_t *a, int n) { attn = 0; phone_att(a, n); run(90); return attn; }
static int phone_connect(void)
{
    uint8_t c[36] = { 0x05 | 0xC0, 34, 1, 2, 3, 4, 5, 0xC6 };
    static const uint8_t ll[22] = { 0x71, 0x9A, 0x3C, 0x50, 1, 2, 3, 2, 3, 0, 12, 0, 0, 0, 100, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0x1F, 9 };
    memcpy(c + 8, hw.ad + 2, 6);
    memcpy(c + 14, ll, 22);
    tw = tr = frn = gone = terminated = 0;
    return hw.adv && !held && ble_ll_hw_connect_ind(c, 36) && hw.conn;
}
static int phone_listen(void)                   /* find MIDI's characteristic and turn it on, as an app does */
{
    static const uint8_t UUID[16] = { 0xF3, 0x6B, 0x10, 0x9D, 0x66, 0xF2, 0xA9, 0xA1, 0x12, 0x41, 0x68, 0x38, 0xDB, 0xE5, 0x72, 0x77 };
    uint8_t mtu[3] = { 2, 185, 0 }, wr[5] = { 0x12, 0, 0, 1, 0 };
    int at = 1, i;
    h_midi = h_ccc = 0;
    if (ask(mtu, 3) < 3 || att[0] != 3) return 0;
    while (!h_midi && at < 0xFFFF) {
        uint8_t q[7] = { 8, (uint8_t)at, (uint8_t)(at >> 8), 0xFF, 0xFF, 0x03, 0x28 };
        if (ask(q, 7) < 4 || att[0] != 9) return 0;
        for (i = 2; i + att[1] <= attn; i += att[1]) {
            at = (att[i] | att[i + 1] << 8) + 1;
            if (att[1] == 21 && !memcmp(att + i + 5, UUID, 16)) h_midi = (uint16_t)(att[i + 3] | att[i + 4] << 8);
        }
    }
    {   uint8_t q[5] = { 4, (uint8_t)(h_midi + 1), (uint8_t)((h_midi + 1) >> 8), 0xFF, 0xFF };
        if (ask(q, 5) < 6 || att[0] != 5 || att[1] != 1) return 0;
        for (i = 2; i + 4 <= attn && !h_ccc; i += 4) if (att[i + 2] == 0x02 && att[i + 3] == 0x29) h_ccc = (uint16_t)(att[i] | att[i + 1] << 8);
    }
    wr[1] = (uint8_t)h_ccc; wr[2] = (uint8_t)(h_ccc >> 8);
    return h_ccc && ask(wr, 5) == 1 && att[0] == 0x13;
}
static void play(int st, int a, int b) { kit__ble_send((uint32_t)(st >> 4) | (uint32_t)st << 8 | (uint32_t)a << 16 | (uint32_t)b << 24); }
static int is(int i, int st, int a, int b) { return i < ngot && got[i].m[0] == st && got[i].m[1] == a && got[i].m[2] == b; }
static int has(const uint8_t *h, int hn, const void *n, int nn) { int i; for (i = 0; i + nn <= hn; i++) if (!memcmp(h + i, n, (size_t)nn)) return 1; return 0; }

int main(void)
{
    static const uint8_t SVC[16] = { 0x00, 0xC7, 0xC4, 0x4E, 0xE3, 0x6C, 0x51, 0xA7, 0x33, 0x4B, 0xE8, 0xED, 0x5A, 0x0E, 0xB8, 0x03 };
    uint8_t addr[6];
    uint32_t p;
    int i, n;

    run(1000);
    check("off: no radio, state OFF", !begins && !hw.adv && kit_ble_state() == KIT_BLE_OFF);
    kit_ble_enable(1);
    run(1200);
    check("on at power-on: it waits until the boot counts as healthy", now_ms < 2400 && !begins);
    run(600);
    check("then it starts once, silent and off the flash for a second", begins == 1 && hw.adv && !held && kit__ble_quiet);
    run(1000);
    check("the sound is back after it", !kit__ble_quiet && kit_ble_state() == KIT_BLE_WAITING);
    check("it says it is Bluetooth MIDI, by the name Doinua SMK-37", has(hw.ad, hw.ad_n, SVC, 16) && has(hw.sr, hw.sr_n, KIT_BLE_NAME, sizeof KIT_BLE_NAME - 1));
    memcpy(addr, hw.ad + 2, 6);
    check("its address is a random static one", (addr[5] & 0xC0) == 0xC0);

    check("a phone connects", phone_connect());
    run(60);
    play(0x90, 60, 100);
    check("connected but not listening yet: still waiting, nothing is kept for it", kit_ble_state() == KIT_BLE_WAITING && out_r == out_w);
    check("it finds the MIDI service and turns it on", phone_listen());
    check("state CONNECTED", kit_ble_state() == KIT_BLE_CONNECTED);

    ngot = 0;
    play(0x90, 60, 100); play(0x90, 64, 101); play(0x90, 67, 102);
    run(45);
    play(0x80, 60, 0); play(0x80, 64, 0); play(0x80, 67, 0); play(0xE0, 0, 72); play(0xB1, 24, 33); kit__ble_send(0x0F | 0xF8 << 8);
    run(45);
    check("a chord and its note-offs, a bend, a control and a clock arrive in order, each with its status byte", ngot == 9 && !bad_midi &&
          is(0, 0x90, 60, 100) && is(1, 0x90, 64, 101) && is(2, 0x90, 67, 102) && is(3, 0x80, 60, 0) && is(5, 0x80, 67, 0) &&
          is(6, 0xE0, 0, 72) && is(7, 0xB1, 24, 33) && is(8, 0xF8, 0, 0));
    ngot = 0;
    play(0x90, 50, 90);
    for (i = 0; i < 200; i++) play(0xB0, 20, i & 127);
    play(0x80, 50, 0);
    run(200);
    check("a fader moved too fast never crowds out a note-off", ngot > 2 && is(0, 0x90, 50, 90) && is(ngot - 1, 0x80, 50, 0) && !bad_midi);
    {   int on = 0, hung = 0, k;                /* six tracks' chords at once (D-496), twice the queue */
        static uint8_t up[128];
        ngot = 0;
        for (k = 0; k < 4; k++) { for (i = 0; i < 32; i++) play(0x90, 30 + i, 100); for (i = 0; i < 32; i++) play(0x80, 30 + i, 0); run(60); }
        run(400);
        for (i = 0; i < ngot; i++) for (k = 30; k < 62; k++) { if (is(i, 0x90, k, 100)) { up[k] = 1; on++; } if (is(i, 0x80, k, 0)) up[k] = 0; }
        for (k = 0; k < 128; k++) hung += up[k];
        check("a song's big chords arrive, and none of their notes hangs", on == 128 && !hung && !bad_midi);
    }

    {   uint8_t w[8] = { 0x52, 0, 0, 0x80, 0x80, 0x90, 72, 88 };
        w[1] = (uint8_t)h_midi; w[2] = (uint8_t)(h_midi >> 8);
        phone_att(w, 8);
        run(45);
        n = kit__ble_take(&p);
        check("a note the phone sends comes in", n && p == (9u | 0x90u << 8 | 72u << 16 | 88u << 24) && !kit__ble_take(&p)); }

    ngot = 0;
    play(0x90, 40, 80);
    run(30);
    play(0x80, 40, 0);
    kit_ble_enable(0);                          /* back to the synth with a note just let go */
    run(400);
    check("switched off: the last note-off still arrives, then it says goodbye", is(1, 0x80, 40, 0) && ngot == 2 && terminated && !hw.conn);
    check(".. and is silent: no link, no advertising", !hw.adv && held && kit_ble_state() == KIT_BLE_OFF);
    kit_ble_enable(1);
    run(60);
    check("on again: the same address, no second start of the radio", hw.adv && begins == 1 && !memcmp(addr, hw.ad + 2, 6));

    check("the phone comes back", phone_connect() && (run(60), phone_listen()) && kit_ble_state() == KIT_BLE_CONNECTED);
    gone = 1;
    run(2500);
    check("it walks away: the keyboard waits for it again", hw.adv && !hw.conn && kit_ble_state() == KIT_BLE_WAITING);

    check("connected once more", phone_connect() && (run(60), phone_listen()));
    p = now_ms;
    kit__ble_stop_now();
    check("an update starts: the link ends within 100 ms and the radio is held", now_ms - p <= 101 && !hw.conn && !hw.adv && held && terminated);
    run(60);
    check("the update given up: it is back by itself", hw.adv && !held);
    check(".. and works", phone_connect() && (run(60), phone_listen()));
    gone = 1;
    p = now_ms;
    kit__ble_stop_now();
    check("an update with the phone out of reach: still within 100 ms", now_ms - p <= 101 && !hw.conn && held);

    /* a run that ended in a reset while the radio was new */
    r_mark.magic = R_MAGIC; r_mark.trying = 1;
    r_marked = r_up = r_state = r_want = r_bad = 0; hw.adv = 0; begins = 0; now_ms = 1;
    kit_ble_enable(1);
    run(4000);
    check("after a reset just after its start the radio stays off and says so", !begins && kit_ble_state() == KIT_BLE_FAILED);
    kit_ble_enable(0); kit_ble_enable(1);
    run(60);
    check(".. until it is switched off and on", begins == 1 && kit_ble_state() == KIT_BLE_WAITING && r_mark.trying);
    run(10200);
    check("ten seconds later it counts as good", !r_mark.trying);

    kit_ble_enable(0);
    run(200);
    r_up = 0; power = 0; begins = 0;
    kit_ble_enable(1);
    run(1200);
    check("without the right supplies the radio is not touched", !begins && kit_ble_state() == KIT_BLE_FAILED && !kit__ble_quiet);
    printf("%s: Bluetooth MIDI with a simulated phone, %d failed\n", fails ? "FAIL" : "PASS", fails);
    return fails != 0;
}
