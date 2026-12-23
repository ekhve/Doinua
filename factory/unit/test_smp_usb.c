/* SPDX-License-Identifier: GPL-3.0-only */
/* MY KIT over USB (API 94, D-332, #324), on a simulated flash, with a computer that speaks docs/SAMPLES-USB.md:
 *   - INFO gives each slot's size, the bytes its keys use, their CRC-32 and the number of keys; KEYS and READ give them
 *   - BEGIN asks on the FM-1 and touches nothing before the yes; a no answers 0 and leaves the slot as it was
 *   - after the yes the keys go first, then the sectors the load needs are erased, one a main loop pass, then "ready"
 *   - WRITE only in order; END checks the CRC read back from the flash; SET gives the app the keys
 *   - a wrong CRC, out-of-order data or keys past the data are refused; CANCEL leaves an empty slot, never a wrong one
 *   - every reply is a valid frame (8-to-7 LSB first, [00 59 cmd len24 body ~sum]) */
#include <stdio.h>
#include <string.h>
#include "kit_internal.h"

static uint16_t fbm[KIT_W * KIT_H];
uint16_t *kit__fb = fbm;
int kit__fb_top;
void kit__screen_lend(int rows) { (void)rows; }
void kit__dirty(int y0, int y1) { (void)y0; (void)y1; }

static uint8_t fl[65 * 4096];
static int erases;
const uint8_t *kit__smp_base(void) { return fl; }
int kit__smp_erase(int sector) { erases++; memset(fl + sector * 4096, 0xFF, 4096); return 0; }
int kit__smp_write(int off, const void *src, int n)
{
    int i;
    for (i = 0; i < n; i++) fl[off + i] &= ((const uint8_t *)src)[i];
    return 0;
}
int kit__smp_save(int off, const void *src, int n) { return kit__smp_write(off, src, n); }

static int fails;
static void check(int ok, const char *what) { if (!ok) { printf("FAIL: %s\n", what); fails++; } }

/* the computer's side: the last reply, decoded */
static uint8_t rep[400];
static int rep_n, rep_cmd, replies;
static void sysex(const uint8_t *w, int n)
{
    uint32_t acc = 0, nb = 0, o = 0, s = 0, len;
    int i;
    uint8_t d[400] = { 0 };
    replies++;
    check(n >= 2 && w[0] == 0xF0 && w[n - 1] == 0xF7, "a reply is one F0..F7 message");
    for (i = 1; i < n - 1; i++) {
        check(w[i] < 0x80, "7-bit data");
        acc |= (uint32_t)(w[i] & 0x7F) << nb; nb += 7;
        if (nb >= 8) { d[o++] = (uint8_t)acc; acc >>= 8; nb -= 8; }
    }
    len = (uint32_t)d[3] | (uint32_t)d[4] << 8 | (uint32_t)d[5] << 16;
    check(o >= 7 && d[0] == 0 && d[1] == 0x59 && len + 7 == o, "a reply's framing");
    for (i = 0; i < (int)len; i++) s += d[6 + i];
    check((uint8_t)~s == d[o - 1], "a reply's checksum");
    rep_cmd = d[2]; rep_n = (int)len;
    memcpy(rep, d + 6, len);
}
static void send(int cmd, const uint8_t *body, int n)
{
    uint8_t m[400];
    uint32_t s = 0;
    int i;
    m[0] = 0; m[1] = 0x59; m[2] = (uint8_t)cmd; m[3] = (uint8_t)n; m[4] = (uint8_t)(n >> 8); m[5] = 0;
    for (i = 0; i < n; i++) { m[6 + i] = body[i]; s += body[i]; }
    m[6 + n] = (uint8_t)~s;
    rep_cmd = -1;
    kit__smx_frame(m, (uint32_t)n + 7);
}
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

/* the app's side: one key table a MY KIT slot */
static kit_smx_key_t app_keys[2][KIT_DRUM_PADS];
static int app_n[2], app_sets, app_take;
static int a_keys(int slot, kit_smx_key_t *out, int max)
{
    int n = app_n[slot] < max ? app_n[slot] : max;
    memcpy(out, app_keys[slot], (size_t)n * sizeof *out);
    return n;
}
static int a_set(int slot, const kit_smx_key_t *k, int n)
{
    app_sets++;
    if (slot >= 2) { app_take = -n; return 0; }
    app_n[slot] = n;
    if (n > 0) memcpy(app_keys[slot], k, (size_t)n * sizeof *k);
    return 0;
}
static int a_take(void) { return app_take; }
static const kit_smx_app_t APP = { a_keys, a_set, a_take };

static uint32_t now;
static uint32_t clock_ms(void) { return now; }
static void polls(int n) { while (n--) { now += 10; kit__smp_poll(); } }

static int load(int slot, const uint8_t *data, uint32_t total, int bad_crc)   /* BEGIN .. END; 1 when END said yes */
{
    uint8_t b[200];
    uint32_t off;
    b[0] = (uint8_t)slot; wr32(b + 1, total);
    send(0x43, b, 5);
    check(kit_smx_state() == KIT_SMX_ASK && rep_cmd == -1, "BEGIN asks and answers nothing yet");
    kit_smx_answer(1);
    polls(30);
    check(rep_cmd == 0x43 && rep[0] == 1, "ready after the erase");
    for (off = 0; off < total; off += 128) {
        uint32_t m = total - off < 128 ? total - off : 128;
        wr32(b, off); memcpy(b + 4, data + off, m);
        send(0x45, b, (int)m + 4);
        check(rep_cmd == 0x45 && rep[0] == 1 && rd32(rep + 1) == off + m, "WRITE acknowledged with the next offset");
    }
    wr32(b, kit__crc32(data, total) ^ (bad_crc ? 1u : 0u));
    send(0x46, b, 4);
    return rep_cmd == 0x46 && rep[0] == 1;
}

int main(void)
{
    static uint8_t data[20000];
    uint8_t b[300];
    uint32_t i;
    int k;
    memset(fl, 0x00, sizeof fl);
    kit_smx_register(&APP);
    kit__usb_sysex = sysex;
    kit__smx_clock = clock_ms;
    for (i = 0; i < sizeof data; i++) data[i] = (uint8_t)(i * 7 + (i >> 5));
    for (i = 0; i < 4000; i++) fl[i] = (uint8_t)(i * 3);   /* MY KIT 1's old sound */
    app_n[0] = 2;
    app_keys[0][0].key = 0; app_keys[0][0].start = 0; app_keys[0][0].len = 3000;
    app_keys[0][1].key = 4; app_keys[0][1].start = 3000; app_keys[0][1].len = 5000;

    send(0x40, 0, 0);                           /* INFO */
    check(rep_cmd == 0x40 && rep_n == 2 + 3 * 13 && rep[0] == 1 && rep[1] == KIT_SMP_SLOTS, "INFO's shape");
    check(rd32(rep + 2) == (uint32_t)kit_smp_bytes(0) && rd32(rep + 6) == 4000 && rep[14] == 2, "INFO: MY KIT 1's size, use, keys");
    check(rd32(rep + 10) == kit__crc32(fl, 4000), "INFO: MY KIT 1's CRC");
    check(kit__crc32((const uint8_t *)"123456789", 9) == 0xCBF43926u, "CRC-32 as zlib's");

    b[0] = 0; send(0x41, b, 1);                 /* KEYS */
    check(rep_cmd == 0x41 && rep[1] == 2 && rep[2 + 9] == 4 && rd32(rep + 3 + 9) == 3000 && rd32(rep + 7 + 9) == 5000, "KEYS");

    b[0] = 0; wr32(b + 1, 100); b[5] = 64; send(0x42, b, 6);   /* READ */
    check(rep_cmd == 0x42 && rep_n == 5 + 64 && rd32(rep + 1) == 100 && !memcmp(rep + 5, fl + 100, 64), "READ");

    b[0] = 0; wr32(b + 1, 20000); send(0x43, b, 5);   /* BEGIN, then no */
    check(kit_smx_state() == KIT_SMX_ASK, "BEGIN asks");
    { int s, n; check(kit_smx_asked(&s, &n, 0) && s == 0 && n == 20000, "kit_smx_asked"); }
    erases = 0; polls(10);
    check(erases == 0 && app_sets == 0, "nothing erased before the answer");
    kit_smx_answer(0);
    check(rep_cmd == 0x43 && rep[0] == 0 && kit_smx_state() == KIT_SMX_IDLE && app_n[0] == 2 && fl[5] == 15, "no: the slot as it was");

    erases = 0;                                 /* a whole load into MY KIT 2 */
    check(load(1, data, sizeof data, 0), "END: the CRC read back matches");
    check(erases == 5, "only the sectors the load needs are erased (20000 B: 5)");
    check(!memcmp(fl + 19 * 4096, data, sizeof data), "the data in MY KIT 2");
    check(kit_smx_state() == KIT_SMX_KEYS, "after END: the keys next");
    b[0] = 1; b[1] = 2;
    b[2] = 7; wr32(b + 3, 0); wr32(b + 7, 20000);
    b[11] = 9; wr32(b + 12, 20000); wr32(b + 16, 20000);
    send(0x48, b, 20);
    check(rep_cmd == 0x48 && rep[0] == 1 && app_n[1] == 2 && app_keys[1][1].key == 9 && app_keys[1][1].start == 20000, "SET gives the app the keys");
    check(kit_smx_state() == KIT_SMX_IDLE, "then idle");
    app_n[0] = 2;                               /* MY KIT 1 untouched */
    check(fl[5] == 15, "the other slot untouched");

    check(!load(1, data, 3000, 1), "a wrong CRC is refused");
    b[0] = 1; b[1] = 1; b[2] = 7; wr32(b + 3, 0); wr32(b + 7, 3000);
    send(0x48, b, 11);
    check(rep_cmd == 0x48 && rep[0] == 0 && app_n[1] == 0, "no keys after a failed load: the slot is empty, not wrong");
    check(kit_smx_state() == KIT_SMX_FAILED, "after a refused load: stopped, until the player has seen it");
    kit_smx_answer(0);
    check(kit_smx_state() == KIT_SMX_IDLE, "seen: idle");
    b[0] = 1; wr32(b + 1, 1000); send(0x43, b, 5); kit_smx_answer(1); polls(5);   /* a cable pulled */
    polls(400);
    check(kit_smx_state() == KIT_SMX_LOADING, "4 s without a frame: still loading");
    polls(200);
    check(kit_smx_state() == KIT_SMX_FAILED, "over 5 s without a frame: stopped");
    kit_smx_answer(0);
    b[0] = 1; wr32(b + 1, 1000); send(0x43, b, 5); kit_smx_answer(1); polls(5);   /* cancelled by the computer */
    send(0x47, 0, 0);
    check(rep_cmd == 0x47 && kit_smx_state() == KIT_SMX_FAILED, "CANCEL after the yes: stopped (the slot is empty)");
    kit_smx_answer(0);
    b[0] = 0; wr32(b + 1, 1000); send(0x43, b, 5);
    send(0x47, 0, 0);
    check(kit_smx_state() == KIT_SMX_IDLE && app_n[0] == 2, "CANCEL before the answer: nothing changed");

    b[0] = 1; wr32(b + 1, 1000); send(0x43, b, 5); kit_smx_answer(1); polls(5);   /* out of order */
    wr32(b, 128); send(0x45, b, 4 + 16);
    check(rep_cmd == 0x45 && rep[0] == 0 && rd32(rep + 1) == 0, "WRITE out of order refused, the next offset given");
    for (k = 0; k < 8; k++) { wr32(b, (uint32_t)k * 125); memcpy(b + 4, data, 125); send(0x45, b, 129); }
    wr32(b, 0); send(0x45, b, 4 + 1);
    check(rep_cmd == 0x45 && rep[0] == 0, "WRITE past the announced size refused");
    wr32(b, kit__crc32(fl + 19 * 4096, 1000)); send(0x46, b, 4);
    b[0] = 1; b[1] = 1; b[2] = 3; wr32(b + 3, 1500); wr32(b + 7, 600);   /* 2100 samples > 2000 */
    send(0x48, b, 11);
    check(rep_cmd == 0x48 && rep[0] == 0, "a key past the data refused");
    b[0] = 1; b[1] = 1; b[2] = 40; wr32(b + 3, 0); wr32(b + 7, 100);
    send(0x48, b, 11);
    check(rep_cmd == 0x48 && rep[0] == 0, "a key that is not a key refused");
    send(0x47, 0, 0);
    kit_smx_answer(0);

    b[0] = 0; wr32(b + 1, (uint32_t)kit_smp_bytes(0) + 1); send(0x43, b, 5);
    check(rep_cmd == 0x43 && rep[0] == 0 && kit_smx_state() == KIT_SMX_IDLE, "BEGIN bigger than the slot refused");
    kit_take_arm(0);
    b[0] = 1; wr32(b + 1, 100); send(0x43, b, 5);
    check(rep_cmd == 0x43 && rep[0] == 0, "no load while a take records");
    kit_take_stop();
    b[0] = 2; wr32(b + 1, 100); send(0x43, b, 5);
    check(rep_cmd == 0x43 && rep[0] == 0, "SAMPLE is read only");
    kit_take_stop();

    if (fails) return 1;
    printf("ok    MY KIT over USB: INFO, KEYS, READ, ask, erase, WRITE, END, SET, CANCEL (%d replies)\n", replies);
    return 0;
}
