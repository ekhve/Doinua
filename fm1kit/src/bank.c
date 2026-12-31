/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit bank: the song's pieces, kept over power-off (API 112, #465; before it one record of 16 KB: API 31, D-085).
 * Portable: the backend gives three primitives over KIT_BANK_SECTORS 4 KiB sectors (kit__bank_*); the format is here.
 *
 * A log, as Optimist's sec_log.c (w0ts/optimist): records by id, one after another; the newest whole one of an id counts.
 * So only what changed is written, and the whole area holds one song instead of two copies.
 *
 *   sector: magic "FKS2" | order (4) | CRC-16 of those 8 | done (1, 0 = done) | 0xFF, then records
 *   record: id | flags | length (2) | batch (2) | CRC-16 of the data | CRC-16 of those 8 | 0xFF 0xFF | the data
 *   length 0: the id is empty
 *
 * Power cuts. Records are written in batches (a sequence's tracks together): a batch counts once its last record
 * (LAST) is whole, so a cut leaves all of it as it was. A record whose head is broken closes its sector; one whose data is
 * broken is passed over.
 *
 * Room. One sector is always kept free. Opening it makes the oldest sector's live records be copied in (COPY: each
 * counts alone), then the new sector is marked done, then the oldest is let go. A cut before "done": the new sector holds
 * only copies, and is dropped at the next start; after it: the oldest holds nothing that is not in the new one, and is let
 * go then. factory/unit/test_bank.c cuts the power at every step.
 *
 * The old record ("FKSG", two slots of four sectors) is read (kit_bank_old) until the song is wholly in the log
 * (kit_bank_moved, a record of its own); its sectors are not touched before that.
 *
 * Other firmwares' data here is written over (the owner, 2026-12-31: "if we install doinua i dont expect to keep
 * felucca or other firmware data in flash"; before, a sector that was not ours was never written, D-022, D-085). */
#include "kit_internal.h"

#define MAGIC 0x47534B46u           /* "FKSG": the old record */
#define LOGM 0x32534B46u            /* "FKS2": a sector of the log */
#define HDR 16
#define SECTOR 4096
#define PART (SECTOR - HDR)
#define SLOT 4                      /* the old record: two slots of four sectors, the first eight */

static uint16_t crc16_upd(uint16_t c, const uint8_t *d, int n)
{
    int i, b;
    for (i = 0; i < n; i++) {
        c ^= (uint16_t)(d[i] << 8);
        for (b = 0; b < 8; b++)
            c = (uint16_t)(c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1);
    }
    return c;
}

static uint32_t rd32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

static uint8_t tmp[256];            /* (in RAM: the flash driver reads and writes RAM only) */
static int rd16(const uint8_t *p) { return p[0] | p[1] << 8; }
static void wr16(uint8_t *p, int v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static uint16_t crc_of(const uint8_t *h, int n) { return crc16_upd(0xFFFF, h, n); }
static int crc_flash(int s, int off, int len)   /* the CRC-16 of len bytes there; -1: not read */
{
    uint16_t c = 0xFFFF;
    int m;
    for (; len > 0; off += m, len -= m) {
        m = len < (int)sizeof tmp ? len : (int)sizeof tmp;
        if (kit__bank_read(s, off, tmp, m)) return -1;
        c = crc16_upd(c, tmp, m);
    }
    return c;
}

/* ---- the old record (before API 112), read only ---- */
static int parts_of(int len) { return len <= 0 ? 1 : (len + PART - 1) / PART; }

/* the header of a slot's part p, checked: its sequence, parts and length; 0 when it is not a valid header */
static int header(int slot, int p, uint32_t *seq, int *parts, int *len, uint16_t *crc)
{
    uint8_t h[HDR];
    if (kit__bank_read(slot * SLOT + p, 0, h, HDR) || rd32(h) != MAGIC)
        return 0;
    if (rd16(h + 14) != crc_of(h, 14) || h[8] != p)
        return 0;
    *seq = rd32(h + 4);
    *parts = h[9];
    *len = rd16(h + 10);
    *crc = (uint16_t)rd16(h + 12);
    if (*parts < 1 || *parts > SLOT || *len > SLOT * PART || parts_of(*len) != *parts)
        return 0;
    return 1;
}

/* the slot's record, checked through: its sequence and length if every part is there and whole */
static int valid(int slot, uint32_t *seq, int *len)
{
    uint32_t s0, s;
    int n0, parts0, p, parts, n, k;
    uint16_t crc;
    if (!header(slot, 0, &s0, &parts0, &n0, &crc))
        return 0;
    for (p = 0; p < parts0; p++) {
        if (!header(slot, p, &s, &parts, &n, &crc) || s != s0 || parts != parts0 || n != n0)
            return 0;
        k = n0 - p * PART;
        if (crc_flash(slot * SLOT + p, HDR, k > PART ? PART : k) != crc)
            return 0;
    }
    *seq = s0;
    *len = n0;
    return 1;
}

static int newest(uint32_t *seq, int *len)   /* the slot of the newest whole record, or -1 */
{
    int k, best = -1;
    for (k = 0; k < 2; k++) {
        uint32_t s;
        int n;
        if (valid(k, &s, &n) && (best < 0 || (int32_t)(s - *seq) > 0)) {
            best = k;
            *seq = s;
            *len = n;
        }
    }
    return best;
}


/* ---- the log ---- */
#define NS KIT_BANK_SECTORS
#define NID KIT_BANK_IDS
#define MOVED (NID - 1)             /* the old record is not needed any more */
#define HEAD 12                     /* a sector's head, and a record's */
enum { LAST = 1, COPY = 2 };
static uint16_t at[NID] KIT_BIG, pn[NID] KIT_BIG;   /* where an id's record is: sector << 12 | offset (0: none); this batch's */
static uint32_t ord[NS];            /* a sector's order in the log, 0: not in it */
static int8_t head_s;               /* the sector being filled, -1: none */
static uint8_t ready, batch_open, keep, old_slot;    /* keep: the old record's sectors, a bit each */
static uint16_t fill, batch;
static int old_n;

static void batch_done(int counts)              /* the open batch: it counts from now on, or it is forgotten */
{
    int i;
    for (i = 0; i < NID; i++) { if (pn[i] && counts) at[i] = pn[i]; pn[i] = 0; }
    batch_open = 0;
}
static int nfree(void)
{
    int s, n = 0;
    for (s = 0; s < NS; s++) n += !ord[s] && !(keep >> s & 1);
    return n;
}
static int oldest(void)
{
    int s, b = -1;
    for (s = 0; s < NS; s++) if (ord[s] && (b < 0 || ord[s] < ord[b])) b = s;
    return b;
}
static int let_go(int s)            /* out of the log: its magic to 0 (it is erased when it is needed) */
{
    ord[s] = 0;
    if (head_s == s) head_s = -1;
    tmp[0] = tmp[1] = tmp[2] = tmp[3] = 0;
    return kit__bank_write_at(s, 0, tmp, 4);
}

/* a record at the end of the open sector, which has room: h has its id, flags, length and CRC; the data from RAM (src) or, a
 * copy, from the flash (from) */
static int append(uint8_t *h, const uint8_t *src, int from)
{
    int off = fill, len = rd16(h + 2), m, o, p = head_s << 12 | off;
    wr16(h + 4, batch);
    wr16(h + 8, crc_of(h, 8));
    h[10] = h[11] = 0xFF;
    fill = SECTOR;                  /* closed, should the write fail */
    if (kit__bank_write_at(head_s, off, h, HEAD)) return -1;
    for (o = 0; o < len; o += m) {
        m = len - o < (int)sizeof tmp ? len - o : (int)sizeof tmp;
        if (src ? kit__bank_write_at(head_s, off + HEAD + o, src + o, m) :
            kit__bank_read(from >> 12, (from & 0xFFF) + HEAD + o, tmp, m) || kit__bank_write_at(head_s, off + HEAD + o, tmp, m)) return -1;
    }
    fill = (uint16_t)(off + HEAD + len);
    return p;
}

/* the oldest sector's live records into the open one, then it is let go */
static int empty_oldest(int mark)
{
    int s = oldest(), i, p;
    uint8_t h[HEAD];
    if (s < 0 || s == head_s) return KIT_BANK_ERR_FULL;
    for (i = 0; i < NID; i++) if (pn[i] && pn[i] >> 12 == s) return KIT_BANK_ERR_FULL;   /* (a batch as big as the log) */
    for (i = 0; i < NID; i++) {
        int len;
        if (!at[i] || at[i] >> 12 != s) continue;
        if (kit__bank_read(s, at[i] & 0xFFF, h, HEAD)) return KIT_BANK_ERR_FLASH;
        len = rd16(h + 2);
        if (!len) { at[i] = 0; continue; }      /* empty, and nothing older is left: forgotten */
        if (fill + HEAD + len > SECTOR) return KIT_BANK_ERR_FULL;
        h[1] = COPY;
        p = append(h, 0, at[i]);
        if (p < 0) return KIT_BANK_ERR_FLASH;
        at[i] = (uint16_t)p;
    }
    tmp[0] = 0;
    if (mark && kit__bank_write_at(head_s, 10, tmp, 1)) return KIT_BANK_ERR_FLASH;
    return let_go(s) ? KIT_BANK_ERR_FLASH : 0;
}

static int open_sector(void)
{
    uint32_t top = 0;
    uint8_t h[HEAD];
    int s, k = -1, spare;
    for (s = 0; s < NS; s++) if (ord[s] > top) top = ord[s];
    for (s = 1; s <= NS && k < 0; s++) {        /* the next free one round the ring: they wear alike */
        int q = ((head_s < 0 ? NS - 1 : head_s) + s) % NS;
        if (!ord[q] && !(keep >> q & 1)) k = q;
    }
    if (k < 0) return KIT_BANK_ERR_FULL;
    if (kit__bank_erase(k)) return KIT_BANK_ERR_FLASH;
    ord[k] = top + 1; head_s = (int8_t)k; fill = HEAD;
    spare = keep || nfree() > 0;                /* (while the old record is kept there is nothing to tidy: written once) */
    wr32(h, LOGM); wr32(h + 4, ord[k]);
    wr16(h + 8, crc_of(h, 8));
    h[10] = spare ? 0 : 0xFF; h[11] = 0xFF;
    if (kit__bank_write_at(k, 0, h, HEAD)) { fill = SECTOR; return KIT_BANK_ERR_FLASH; }
    s = spare ? 0 : empty_oldest(1);
    if (s) ready = 0;                           /* cut short: as at the next power-on, from what the flash holds */
    return s;
}

/* at the start: the log's sectors in their order, each record that counts */
static void boot(void)
{
    uint8_t h[HEAD];
    uint32_t seq = 0, last = 0;
    int s, i, n;
    ready = 1;
    head_s = -1; keep = 0; old_n = 0; batch = 0; batch_open = 0;
    for (i = 0; i < NID; i++) at[i] = pn[i] = 0;
    for (s = 0; s < NS; s++)
        ord[s] = !kit__bank_read(s, 0, h, HEAD) && rd32(h) == LOGM && rd16(h + 8) == crc_of(h, 8) ? rd32(h + 4) : 0;
    for (;;) {
        int k = -1;
        for (s = 0; s < NS; s++) if (ord[s] > last && (k < 0 || ord[s] < ord[k])) k = s;
        if (k < 0) break;
        last = ord[k];
        kit__bank_read(k, 0, h, HEAD);
        if (h[10]) { let_go(k); continue; }     /* a tidying that was cut: only copies, the originals are there */
        head_s = (int8_t)k; fill = HEAD;
        while (fill + HEAD <= SECTOR) {
            int len, p = k << 12 | fill;
            if (kit__bank_read(k, fill, h, HEAD)) break;
            for (i = 0; i < HEAD && h[i] == 0xFF; i++) {}
            if (i == HEAD) break;               /* the end */
            len = rd16(h + 2);
            if (rd16(h + 8) != crc_of(h, 8) || fill + HEAD + len > SECTOR) { fill = SECTOR; break; }
            fill = (uint16_t)(fill + HEAD + len);
            if (crc_flash(k, (p & 0xFFF) + HEAD, len) != rd16(h + 6) || h[0] >= NID) continue;   /* (an id of a later firmware: left out) */
            if (h[1] & COPY) { at[h[0]] = (uint16_t)p; continue; }
            if (rd16(h + 4) != batch) batch_done(0);    /* another batch: the one before was cut */
            batch = (uint16_t)rd16(h + 4);
            pn[h[0]] = (uint16_t)p;
            if (h[1] & LAST) batch_done(1);
        }
    }
    batch_done(0);
    n = 0;
    if (!at[MOVED] && (s = newest(&seq, &n)) >= 0) {   /* an older firmware's song, not wholly moved: from the start again */
        old_slot = (uint8_t)s; old_n = n;
        for (i = 0; i < parts_of(n); i++) keep |= (uint8_t)(1u << (s * SLOT + i));
        for (i = 0; i < NS; i++) if (ord[i]) let_go(i);
        for (i = 0; i < NID; i++) at[i] = 0;
    }
    if (head_s >= 0 && !nfree()) empty_oldest(0);
}
static void need(void) { if (!ready) boot(); }
void kit__bank_restart(void) { ready = 0; }    /* (the tests: a power-on) */

int kit_bank_get(int id, void *dst, int max)
{
    uint8_t h[HEAD];
    int len;
    need();
    if (id < 0 || id >= NID || !at[id] || kit__bank_read(at[id] >> 12, at[id] & 0xFFF, h, HEAD)) return 0;
    len = rd16(h + 2);
    return len <= max && (!len || !kit__bank_read(at[id] >> 12, (at[id] & 0xFFF) + HEAD, dst, len)) ? len : 0;
}

int kit_bank_put(int id, const void *src, int len, int last)
{
    uint8_t h[HEAD];
    int p, rc = 0, tries;
    need();
    if (id < 0 || id >= NID || len < 0 || len > KIT_BANK_PIECE) return KIT_BANK_ERR_SIZE;
    if (!batch_open) { batch++; batch_open = 1; }
    for (tries = 0; !rc && (head_s < 0 || fill + HEAD + len > SECTOR); tries++)
        rc = tries > NS ? KIT_BANK_ERR_FULL : open_sector();
    if (!rc) {
        h[0] = (uint8_t)id; h[1] = last ? LAST : 0;
        wr16(h + 2, len); wr16(h + 6, crc_of(src, len));
        p = append(h, src, 0);
        if (p < 0) rc = KIT_BANK_ERR_FLASH; else pn[id] = (uint16_t)p;
    }
    if (rc || last) batch_done(!rc);
    if (rc && keep) ready = 0;                  /* moving the old song: from the start again */
    return rc;
}

int kit_bank_old(int off, void *dst, int n)
{
    uint8_t *d = dst;
    int got = 0;
    need();
    if (off + n > old_n) n = old_n - off;
    while (got < n) {
        int in = (off + got) % PART, m = PART - in;
        if (m > n - got) m = n - got;
        if (kit__bank_read(old_slot * SLOT + (off + got) / PART, HDR + in, d + got, m)) return 0;
        got += m;
    }
    return got;
}

int kit_bank_moved(void)
{
    uint8_t v = 1;
    int rc;
    need();
    if (at[MOVED]) return 0;
    rc = kit_bank_put(MOVED, &v, 1, 1);
    if (!rc) { keep = 0; old_n = 0; }
    return rc;
}

/* writing is heard (an erase stops the CPU a moment): only while nothing plays or is held */
int kit_bank_quiet(void) { return !(kit__core_busy() || kit_playing() || kit_seq_playing() || kit__synth_active()); }
