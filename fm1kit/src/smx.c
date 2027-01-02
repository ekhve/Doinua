/* SPDX-License-Identifier: GPL-3.0-only */
/* MY KIT over USB (API 94, D-332, #324): a computer reads and writes the sample slots in SysEx, in the update's own
 * framing (felucca-bsp chip/ota.c: F0, then 8-to-7 LSB first of [00 59 cmd len24 body ~sum(body)], F7), with commands
 * of its own from 0x40 so an installer never mistakes them (0x11 handshake, 0x30 read). docs/SAMPLES-USB.md is the
 * protocol. Included by smp.c: it writes the flash through kit_smp_* and is polled with the take (kit__smp_poll).
 *
 *   0x40 INFO                 -> 0x40 [ver][slots] then per slot [bytes u32][used u32][crc32 u32][keys u8]
 *   0x41 KEYS  [slot]         -> 0x41 [slot][n] then n x [key u8][start u32][len u32]   (start, len: samples)
 *   0x42 READ  [slot][off u32][n u8]   -> 0x42 [slot][off u32] data (n <= SMX_CHUNK)
 *   0x43 BEGIN [slot][total u32]       -> the FM-1 asks on its screen; 0x43 [1] erased and ready, [0] no (MY KIT 1, 2)
 *   0x45 WRITE [off u32] data          -> 0x45 [ok][next u32]   in order, from 0
 *   0x46 END   [crc32 u32]             -> 0x46 [ok]             the CRC of the whole written part, read back
 *   0x48 SET   [slot][n] n x key       -> 0x48 [ok]             the keys, after END; the app keeps them
 *   0x47 CANCEL                        -> 0x47 [1]
 * All numbers little-endian. A slot is erased only after a yes on the FM-1; its keys go at once (they would point at
 * erased flash), so a cancelled or broken load leaves an empty slot, never a wrong sound. */

#define SMX_CHUNK 128                           /* data bytes in one READ or WRITE: a frame stays under 200 bytes */
#define SMX_VER 1
#define SMX_COLD KIT_SMALL __attribute__((noinline))  /* the main loop, a few times a second at most: size, not speed */

void (*kit__usb_sysex)(const uint8_t *wire, int n);   /* the backend's, at boot; none: no replies */
uint32_t (*kit__smx_clock)(void);               /* the backend's kit_ms, at boot; none: no timeouts */
static uint32_t smx_ms(void) { return kit__smx_clock ? kit__smx_clock() : 0; }
static const kit_smx_app_t *smx_app;
static kit_preset_usb_fn preset_usb;
void kit_preset_usb_register(kit_preset_usb_fn fn) { preset_usb = fn; }
static uint8_t smx_state, smx_slot, smx_erased;
static uint32_t smx_total, smx_next, smx_last;   /* smx_last: the last frame's time (a pulled cable: SMX_IDLE_MS) */
#define SMX_IDLE_MS 5000u                       /* no frame this long while loading: stopped (the slot stays empty) */
#define SMX_ASK_MS 60000u                       /* an unanswered ask goes after a minute: nothing changed */

void kit_smx_register(const kit_smx_app_t *app) { smx_app = app; }
int kit_smx_state(void) { return smx_state; }
int kit_smx_asked(int *slot, int *bytes, int *done)
{
    if (slot) *slot = smx_slot;
    if (bytes) *bytes = (int)smx_total;
    if (done) *done = (int)smx_next;
    return smx_state == KIT_SMX_ASK;
}
static void smx_fail(void) { smx_state = KIT_SMX_FAILED; }

static uint32_t smx_rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void smx_wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

uint32_t kit__crc32(const uint8_t *p, uint32_t n)   /* IEEE 802.3 (zlib's crc32), bit by bit: no table in RAM */
{
    uint32_t c = 0xFFFFFFFFu, k;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8u; k++) c = c & 1u ? (c >> 1) ^ 0xEDB88320u : c >> 1;
    }
    return ~c;
}

SMX_COLD static void smx_send(int cmd, const uint8_t *body, uint32_t n)   /* frame, pack 8-to-7, to the backend */
{
    /* KEYS can exceed a READ response when more than 15 pads are mapped. */
    enum { MAX_BODY = 2 + 9 * KIT_DRUM_PADS };
    uint8_t msg[7 + MAX_BODY], wire[2 + ((7 + MAX_BODY) * 8 + 6) / 7];
    uint32_t i, s = 0, acc = 0, nb = 0, o = 0;
    if (n > MAX_BODY) return;
    msg[0] = 0; msg[1] = 0x59; msg[2] = (uint8_t)cmd;
    msg[3] = (uint8_t)n; msg[4] = (uint8_t)(n >> 8); msg[5] = 0;
    for (i = 0; i < n; i++) { msg[6 + i] = body[i]; s += body[i]; }
    msg[6 + n] = (uint8_t)~s;
    wire[o++] = 0xF0;
    for (i = 0; i < 7u + n; i++) {
        acc |= (uint32_t)msg[i] << nb;
        nb += 8u;
        while (nb >= 7u) { wire[o++] = (uint8_t)(acc & 0x7Fu); acc >>= 7; nb -= 7u; }
    }
    if (nb) wire[o++] = (uint8_t)(acc & 0x7Fu);
    wire[o++] = 0xF7;
    if (kit__usb_sysex) kit__usb_sysex(wire, (int)o);
}
static void smx_one(int cmd, int v) { uint8_t b = (uint8_t)v; smx_send(cmd, &b, 1); }

SMX_COLD static int smx_keys(int slot, kit_smx_key_t *k, int max)
{
    return slot < 2 && smx_app && smx_app->keys ? smx_app->keys(slot, k, max) : 0;
}
SMX_COLD static uint32_t smx_used(int slot, const kit_smx_key_t *k, int n)   /* bytes the keys reach (MY KIT), the take's */
{
    uint32_t u = 0;
    int i;
    if (slot >= 2) return smx_app && smx_app->take_bytes ? (uint32_t)smx_app->take_bytes() : 0;
    for (i = 0; i < n; i++) {
        uint32_t e = (uint32_t)(k[i].start + k[i].len + 1) / 2u;
        if (e > u) u = e;
    }
    return u;
}

SMX_COLD static void smx_info(void)
{
    uint8_t b[2 + 3 * 13];
    kit_smx_key_t k[KIT_DRUM_PADS];
    int s;
    b[0] = SMX_VER; b[1] = KIT_SMP_SLOTS;
    for (s = 0; s < KIT_SMP_SLOTS; s++) {
        int n = smx_keys(s, k, KIT_DRUM_PADS);
        uint32_t used = smx_used(s, k, n), cap = (uint32_t)kit_smp_bytes(s);
        if (used > cap) used = cap;
        smx_wr32(b + 2 + 13 * s, cap);
        smx_wr32(b + 6 + 13 * s, used);
        smx_wr32(b + 10 + 13 * s, kit__crc32(kit_smp_data(s), used));
        b[14 + 13 * s] = (uint8_t)n;
    }
    smx_send(0x40, b, sizeof b);
}

SMX_COLD static void smx_send_keys(int slot)
{
    uint8_t b[2 + KIT_DRUM_PADS * 9];
    kit_smx_key_t k[KIT_DRUM_PADS];
    int i, n = smx_keys(slot, k, KIT_DRUM_PADS);
    b[0] = (uint8_t)slot; b[1] = (uint8_t)n;
    for (i = 0; i < n; i++) {
        b[2 + 9 * i] = k[i].key;
        smx_wr32(b + 3 + 9 * i, (uint32_t)k[i].start);
        smx_wr32(b + 7 + 9 * i, (uint32_t)k[i].len);
    }
    smx_send(0x41, b, 2u + 9u * (uint32_t)n);
}

static int smx_busy(void) { return smx_state != KIT_SMX_IDLE; }

/* D-501: a read-only window onto the display. Echo offset and request
 * tag. Each run is [count, RGB565 low, high]. No persistent stream state. */
SMX_COLD static void smx_screen(const uint8_t *b)
{
    uint32_t pos = b[0] | ((uint32_t)b[1] << 8), n = 3;
    uint8_t out[3 + 44 * 3];
    if (pos >= KIT_W * KIT_H) return;
    out[0] = b[0]; out[1] = b[1]; out[2] = b[2];
    if (!kit__fb || kit__fb_top || smx_busy()) {
        out[n++] = 0;    /* TAKE borrows framebuffer rows for private audio */
    } else {
        while (pos < KIT_W * KIT_H && n + 3 <= sizeof out) {
            uint32_t start = pos;
            uint16_t color = kit__fb[pos++];
            while (pos < KIT_W * KIT_H && pos - start < 255 && kit__fb[pos] == color) pos++;
            out[n++] = (uint8_t)(pos - start);
            out[n++] = (uint8_t)color;
            out[n++] = (uint8_t)(color >> 8);
        }
    }
    smx_send(0x4a, out, n);
}

SMX_COLD void kit__smx_frame(const uint8_t *msg, uint32_t d)   /* a decoded frame from the computer: [00 59 cmd len24 body chk] */
{
    const uint8_t *b = msg + 6;
    uint32_t n, i, s = 0;
    if (d < 7u || msg[0] != 0 || msg[1] != 0x59) return;
    n = (uint32_t)msg[3] | (uint32_t)msg[4] << 8 | (uint32_t)msg[5] << 16;
    if (n + 7u != d) return;
    for (i = 0; i < n; i++) s += b[i];
    if ((uint8_t)~s != msg[d - 1u]) return;
    if (msg[2] == 0x4a) {
        if (n == 3) smx_screen(b);
        return;     /* never extend the timeout of a kit transfer */
    }
    if (msg[2] == 0x49) {
        uint8_t reply[68];
        if (preset_usb && n <= 132) {
            int len = preset_usb(b, (int)n, reply);
            if (len > 0 && len <= (int)sizeof reply) smx_send(0x49, reply, (unsigned)len);
        }
        return;
    }
    smx_last = smx_ms();
    switch (msg[2]) {
    case 0x40: smx_info(); break;
    case 0x41: if (n == 1 && b[0] < KIT_SMP_SLOTS) smx_send_keys(b[0]); break;
    case 0x42:
        if (n == 6 && b[0] < KIT_SMP_SLOTS && b[5] <= SMX_CHUNK) {
            uint8_t r[5 + SMX_CHUNK];
            uint32_t off = smx_rd32(b + 1), m = b[5], cap = (uint32_t)kit_smp_bytes(b[0]);
            if (off > cap) off = cap;
            if (m > cap - off) m = cap - off;
            r[0] = b[0]; smx_wr32(r + 1, off);
            for (i = 0; i < m; i++) r[5 + i] = kit_smp_data(b[0])[off + i];
            smx_send(0x42, r, 5u + m);
        }
        break;
    case 0x43:
        if (n != 5 || b[0] > KIT_SMP_KIT2 || smx_busy() || smx_rd32(b + 1) == 0 ||
            smx_rd32(b + 1) > (uint32_t)kit_smp_bytes(b[0]) ||
            (unsigned)(kit_take_state() - KIT_TAKE_ARMED) <= KIT_TAKE_ENDING - KIT_TAKE_ARMED) { smx_one(0x43, 0); break; }   /* not while a take is armed, recording or saved */
        smx_slot = b[0]; smx_total = smx_rd32(b + 1); smx_next = 0; smx_erased = 0;
        smx_state = KIT_SMX_ASK;                /* the app shows the question; kit_smx_answer */
        break;
    case 0x45: {
        uint8_t r[5];
        r[0] = smx_state == KIT_SMX_LOADING && n >= 5 && n - 4u <= SMX_CHUNK && smx_rd32(b) == smx_next &&
               smx_next + (n - 4u) <= smx_total;           /* in order, inside the load */
        if (r[0]) { kit_smp_write(smx_slot, (int)smx_next, b + 4, (int)(n - 4u)); smx_next += n - 4u; }
        smx_wr32(r + 1, smx_next);
        smx_send(0x45, r, 5);
        break;
    }
    case 0x46:
        if (smx_state == KIT_SMX_LOADING && n == 4 && smx_next == smx_total &&
            kit__crc32(kit_smp_data(smx_slot), smx_total) == smx_rd32(b)) {
            smx_state = KIT_SMX_KEYS;
            smx_one(0x46, 1);
        } else {
            if (smx_state == KIT_SMX_LOADING) smx_fail();
            smx_one(0x46, 0);
        }
        break;
    case 0x48:
        if (smx_state == KIT_SMX_KEYS && n >= 2 && b[0] == smx_slot && b[1] <= KIT_DRUM_PADS && n == 2u + 9u * b[1]) {
            kit_smx_key_t k[KIT_DRUM_PADS];
            int ok = 1;
            for (i = 0; i < b[1]; i++) {
                k[i].key = b[2 + 9 * i];
                k[i].start = (int32_t)smx_rd32(b + 3 + 9 * i);
                k[i].len = (int32_t)smx_rd32(b + 7 + 9 * i);
                if (k[i].key >= KIT_DRUM_PADS || k[i].start < 0 || k[i].len <= 0 ||
                    (uint32_t)k[i].start + (uint32_t)k[i].len > 2u * smx_total) ok = 0;
            }
            if (ok && smx_app && smx_app->set) ok = smx_app->set(smx_slot, k, b[1]) == 0;
            smx_state = ok ? KIT_SMX_IDLE : KIT_SMX_FAILED;
            smx_one(0x48, ok);
        } else smx_one(0x48, 0);
        break;
    case 0x47:
        if (smx_state == KIT_SMX_ASK) smx_state = KIT_SMX_IDLE;   /* not answered yet: nothing changed */
        else if (smx_state != KIT_SMX_IDLE && smx_state != KIT_SMX_FAILED) smx_fail();   /* the slot stays empty (its keys gone) */
        smx_one(0x47, 1);
        break;
    default: break;
    }
}

SMX_COLD void kit_smx_answer(int yes)                    /* the player's answer to the ask; after a stop: seen */
{
    if (smx_state == KIT_SMX_FAILED) { smx_state = KIT_SMX_IDLE; return; }
    if (smx_state != KIT_SMX_ASK) return;
    if (!yes) { smx_state = KIT_SMX_IDLE; smx_one(0x43, 0); return; }
    if (smx_app && smx_app->set) smx_app->set(smx_slot, 0, 0);   /* its keys go before the flash does */
    smx_state = KIT_SMX_ERASING;
}

SMX_COLD static void kit__smx_poll(void)                 /* the main loop: one sector erased a pass (each stops the sound a moment) */
{
    uint32_t quiet = smx_ms() - smx_last;
    if (smx_state == KIT_SMX_ASK && quiet > SMX_ASK_MS) { smx_state = KIT_SMX_IDLE; return; }
    if (smx_state >= KIT_SMX_LOADING && smx_state != KIT_SMX_FAILED && quiet > SMX_IDLE_MS) { smx_fail(); return; }
    if (smx_state != KIT_SMX_ERASING) return;
    if (smx_erased < (smx_total + 4095u) / 4096u) {
        kit_smp_erase_sector(smx_slot, smx_erased);
        smx_erased++;
        return;
    }
    smx_state = KIT_SMX_LOADING;
    smx_last = smx_ms();                        /* the erase took time: the computer's next frame is not late */
    smx_one(0x43, 1);
}
