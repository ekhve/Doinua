/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit pads record (API 112, D-491): the chords an app keeps on the SMK-37's pads, up to KIT_PADS_MAX bytes that survive
 * power-off. Portable: the backend gives two 4 KiB sectors (kit__pads_*); an FM-1 has none, so nothing loads there.
 *
 *   sector: [magic "FKPD" | sequence | length | CRC-16 of the data | CRC-16 of bytes 0..9 | 0xFFFF][data]
 *
 * A save takes the sector that does not hold the newest record, and its header goes last, so a power cut leaves the
 * record before it whole. Written once the record has stayed the same for SETTLE ms and nothing sounds or is held. */
#include "kit_internal.h"

#define MAGIC 0x44504B46u           /* "FKPD" */
#define HDR 16
#define CHUNK 256
#define SETTLE 3000
_Static_assert(HDR + KIT_PADS_MAX <= 4096, "the pads' record is bigger than its sector");

static uint8_t buf[CHUNK];          /* (in RAM: the flash driver reads and writes RAM only) */
static const uint8_t *src;
static int src_len = -1, last_rc;
static uint32_t src_ms;

static uint32_t rd32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t crc16(uint16_t c, const uint8_t *d, int n)
{
    int i, b;
    for (i = 0; i < n; i++) {
        c ^= (uint16_t)(d[i] << 8);
        for (b = 0; b < 8; b++) c = (uint16_t)(c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1);
    }
    return c;
}

static int valid(int s, uint32_t *seq, int *len)
{
    uint8_t h[HDR];
    uint16_t c = 0xFFFF;
    int n, off;
    if (kit__pads_read(s, 0, h, HDR) || rd32(h) != MAGIC || (h[12] | h[13] << 8) != crc16(0xFFFF, h, 10)) return 0;
    n = h[8] | h[9] << 8;
    if (n > KIT_PADS_MAX) return 0;
    for (off = 0; off < n; off += CHUNK) {
        int m = n - off < CHUNK ? n - off : CHUNK;
        if (kit__pads_read(s, HDR + off, buf, m)) return 0;
        c = crc16(c, buf, m);
    }
    if ((h[10] | h[11] << 8) != c) return 0;
    *seq = rd32(h + 4);
    *len = n;
    return 1;
}
static int newest(uint32_t *seq, int *len)
{
    uint32_t a, b;
    int na, nb, va = valid(0, &a, &na), vb = valid(1, &b, &nb), s;
    if (!va && !vb) return -1;
    s = !va || (vb && (int32_t)(b - a) > 0);
    *seq = s ? b : a;
    *len = s ? nb : na;
    return s;
}

int kit_pads_load(void *dst, int len)
{
    uint32_t seq;
    uint8_t *d = dst;
    int n, off, s = newest(&seq, &n);
    if (s < 0 || len <= 0) return 0;
    if (n > len) n = len;
    for (off = 0; off < n; off += CHUNK)
        if (kit__pads_read(s, HDR + off, d + off, n - off < CHUNK ? n - off : CHUNK)) return 0;
    return n;
}

static int write_now(void)
{
    uint8_t h[HDR];
    uint32_t seq = 0;
    uint16_t c = crc16(0xFFFF, src, src_len);
    int n = 0, s = newest(&seq, &n), t = s == 0, i;
    if (s >= 0 && n == src_len && !kit__pads_read(s, 0, h, HDR) && (h[10] | h[11] << 8) == c) return 0;   /* as it is */
    if (kit__pads_erase(t)) return KIT_STORE_ERR_FLASH;
    if (src_len && kit__pads_write(t, HDR, src, src_len)) return KIT_STORE_ERR_FLASH;
    seq = s < 0 ? 1u : seq + 1u;
    for (i = 0; i < 4; i++) { h[i] = (uint8_t)(MAGIC >> (8 * i)); h[4 + i] = (uint8_t)(seq >> (8 * i)); }
    h[8] = (uint8_t)src_len; h[9] = (uint8_t)(src_len >> 8);
    h[10] = (uint8_t)c; h[11] = (uint8_t)(c >> 8);
    c = crc16(0xFFFF, h, 10);
    h[12] = (uint8_t)c; h[13] = (uint8_t)(c >> 8);
    h[14] = h[15] = 0xFF;
    return kit__pads_write(t, 0, h, HDR) ? KIT_STORE_ERR_FLASH : 0;
}

int kit_pads_save(const void *p, int len)
{
    if (!p || len < 0 || len > KIT_PADS_MAX) return KIT_STORE_ERR_SIZE;
    src = p;
    src_len = len;
    src_ms = kit_ms();
    return 0;
}
int kit_pads_status(void) { return last_rc; }

void kit__pads_poll(uint32_t now)
{
    if (src_len < 0 || (int32_t)(now - src_ms) < SETTLE || kit__core_busy() || kit__synth_active() || kit_playing() || kit_seq_playing()) return;
    last_rc = write_now();
    src_len = -1;                   /* (a failure is said, not tried again and again: each try erases) */
}
