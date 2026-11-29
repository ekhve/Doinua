/* SPDX-License-Identifier: GPL-3.0-only */
/* Samples in flash (API 49, D-132, ST-99): MY KIT 1, MY KIT 2 and the SAMPLE kit, as 4-bit IMA ADPCM at 22050 Hz in
 * the flash from 0x9F000 to 0xE0000 (sector-aligned slots: 19, 19 and 27 sectors; 7.06 s, 7.06 s and 10.03 s). The
 * data is one continuous stream a slot, two samples a byte (low nibble first); whoever plays from the middle keeps the
 * decoder's state there (kit_smp_state_at). Portable: the backends give the flash (kit__smp_*) and the input.
 *
 * The take (TAKE, R-405..R-411): kit_take_arm erases the SAMPLE slot (the sound stops a moment: flash erases stop
 * everything) and waits; the input, given by the backend from its audio interrupt at 44.1 kHz (kit__audio_input),
 * is averaged two by two to 22050 Hz, starts the take when it passes the threshold (or at once), and is encoded into
 * a ring of RAM; the main loop (kit__smp_poll) writes the ring to the flash a page at a time. 32-bit only. */
#include "kit_internal.h"

static const int16_t IMA_STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
    1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
    7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
static const int8_t IMA_IDX[16] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };

int kit__ima_decode(kit_ima_t *s, int nib)      /* one nibble: the next sample */
{
    int step = IMA_STEP[s->idx], d = step >> 3;
    int32_t p = s->pred;
    if (nib & 4) d += step;
    if (nib & 2) d += step >> 1;
    if (nib & 1) d += step >> 2;
    p += (nib & 8) ? -d : d;
    if (p > 32767) p = 32767;
    if (p < -32768) p = -32768;
    s->pred = (int16_t)p;
    s->idx = (uint8_t)(s->idx + IMA_IDX[nib] < 0 ? 0 : s->idx + IMA_IDX[nib] > 88 ? 88 : s->idx + IMA_IDX[nib]);
    return p;
}
static int ima_encode(kit_ima_t *s, int x)      /* one sample: its nibble (the state follows the decoder) */
{
    int step = IMA_STEP[s->idx], diff = x - s->pred, nib = 0;
    if (diff < 0) { nib = 8; diff = -diff; }
    if (diff >= step) { nib |= 4; diff -= step; }
    step >>= 1;
    if (diff >= step) { nib |= 2; diff -= step; }
    step >>= 1;
    if (diff >= step) nib |= 1;
    kit__ima_decode(s, nib);
    return nib;
}

/* a backend without sample flash (the unit tests): none; device.c and host.c give the real ones */
__attribute__((weak)) const uint8_t *kit__smp_base(void) { return 0; }
__attribute__((weak)) int kit__smp_erase(int sector) { (void)sector; return -1; }
__attribute__((weak)) int kit__smp_write(int off, const void *src, int n) { (void)off; (void)src; (void)n; return -1; }

static const uint16_t SLOT_SECT[KIT_SMP_SLOTS] = { 19, 19, 27 };
static int slot_sector(int slot) { int i, s = 0; for (i = 0; i < slot; i++) s += SLOT_SECT[i]; return s; }
int kit_smp_bytes(int slot) { return slot >= 0 && slot < KIT_SMP_SLOTS ? SLOT_SECT[slot] * 4096 : 0; }
const uint8_t *kit_smp_data(int slot) { const uint8_t *b = kit__smp_base(); return b && slot >= 0 && slot < KIT_SMP_SLOTS ? b + slot_sector(slot) * 4096 : 0; }
int kit_smp_erase(int slot)
{
    int i;
    if (slot < 0 || slot >= KIT_SMP_SLOTS) return -1;
    for (i = 0; i < SLOT_SECT[slot]; i++)
        if (kit__smp_erase(slot_sector(slot) + i)) return -1;
    return 0;
}
int kit_smp_write(int slot, int off, const void *src, int n)
{
    if (slot < 0 || slot >= KIT_SMP_SLOTS || off < 0 || n < 0 || off + n > kit_smp_bytes(slot)) return -1;
    return kit__smp_write(slot_sector(slot) * 4096 + off, src, n);
}
void kit_smp_state_at(int slot, int pos, kit_ima_t *st)   /* the decoder's state before sample pos of a slot */
{
    const uint8_t *d = kit_smp_data(slot);
    int i;
    st->pred = 0; st->idx = 0;
    if (!d) return;
    for (i = 0; i < pos; i++) kit__ima_decode(st, (d[i >> 1] >> ((i & 1) * 4)) & 15);
}

void kit_smp_advance(int slot, int from, int to, kit_ima_t *st)   /* API 51 */
{
    const uint8_t *d = kit_smp_data(slot);
    int i;
    if (!d || !st) return;
    for (i = from; i < to; i++) kit__ima_decode(st, (d[i >> 1] >> ((i & 1) * 4)) & 15);
}
int kit_smp_scan(int slot, int from, int to, const kit_ima_t *st0, uint8_t *peaks, int cols)   /* API 51; 32-bit only */
{
    const uint8_t *d = kit_smp_data(slot);
    kit_ima_t st;
    int i = from, c, top = 0, span = to - from;
    if (!d || !st0 || span <= 0) { for (c = 0; c < cols; c++) if (peaks) peaks[c] = 0; return 0; }
    st = *st0;
    for (c = 0; c < (cols > 0 ? cols : 1); c++) {
        int end = cols > 0 ? from + span / cols * (c + 1) + span % cols * (c + 1) / cols : to, m = 0;
        for (; i < end; i++) {
            int v = kit__ima_decode(&st, (d[i >> 1] >> ((i & 1) * 4)) & 15);
            if (v < 0) v = -v;
            if (v > m) m = v;
        }
        if (m > top) top = m;
        if (peaks && cols > 0) peaks[c] = (uint8_t)(m > 32767 ? 255 : m >> 7);   /* as kit_smp_peaks */
    }
    return top > 32767 ? 32767 : top;
}
void kit_smp_states(int slot, const int *pos, int n, kit_ima_t *out)
{
    const uint8_t *d = kit_smp_data(slot);
    kit_ima_t st = { 0, 0 };
    int i = 0, k;
    for (k = 0; k < n; k++) {
        for (; d && i < pos[k]; i++) kit__ima_decode(&st, (d[i >> 1] >> ((i & 1) * 4)) & 15);
        out[k] = st;
    }
}
void kit_smp_peaks(int slot, int from, int to, uint8_t *peaks, int cols)
{
    const uint8_t *d = kit_smp_data(slot);
    kit_ima_t st;
    int c, i = from, span = to - from;
    if (!d || cols <= 0 || span <= 0) { for (c = 0; c < cols; c++) peaks[c] = 0; return; }
    kit_smp_state_at(slot, from, &st);
    for (c = 0; c < cols; c++) {
        int end = from + span / cols * (c + 1) + span % cols * (c + 1) / cols, m = 0;   /* 32-bit (rule 8) */
        for (; i < end; i++) {
            int v = kit__ima_decode(&st, (d[i >> 1] >> ((i & 1) * 4)) & 15);
            if (v < 0) v = -v;
            if (v > m) m = v;
        }
        peaks[c] = (uint8_t)(m >> 7);
    }
}
int kit_smp_hits(int slot, int len, int *at, int max)   /* the lab's: a hop's peak well above the recent ones */
{
    const uint8_t *d = kit_smp_data(slot);
    kit_ima_t st = { 0, 0 };
    int i = 0, n = 0, hop = 512, last = -100000, top = 1;
    int32_t fol = 0;
    if (!d || max <= 0) return 0;
    at[n++] = 0;
    {   /* the loudest hop, for "well above" */
        kit_ima_t s2 = { 0, 0 };
        int j;
        for (j = 0; j < len; j++) { int v = kit__ima_decode(&s2, (d[j >> 1] >> ((j & 1) * 4)) & 15); if (v < 0) v = -v; if (v > top) top = v; }
    }
    while (i + hop <= len && n < max) {
        int32_t pk = 0;
        int h = i;
        for (; i < h + hop; i++) { int v = kit__ima_decode(&st, (d[i >> 1] >> ((i & 1) * 4)) & 15); if (v < 0) v = -v; if (v > pk) pk = v; }
        if (pk * 4 > fol * 7 && pk * 8 > top && h - last > 1100 && h > 1100) { at[n++] = h > hop ? h - hop : 0; last = h; }   /* x1.75, an eighth of the top, 50 ms apart */
        fol = pk > fol ? pk : fol - (fol >> 3);
    }
    return n;
}

/* ---- the take ---- */
#define RING 4096                               /* bytes of ADPCM between the interrupt and the flash (0.37 s) */
static uint8_t ring[RING];
static volatile uint32_t r_w, r_r;              /* bytes written by the interrupt, taken by the main loop */
static volatile uint8_t tk_state, tk_half, tk_nib;
static volatile int32_t tk_thr, tk_peak, tk_level, tk_samples, tk_max, tk_acc, tk_lost;
static kit_ima_t tk_enc;
static uint32_t tk_flushed;                     /* bytes written to the flash */
static uint8_t page[256];

int kit_take_arm(int threshold)                 /* 0..32767 (0: at once) */
{
    int rc;
    tk_state = KIT_TAKE_IDLE;
    rc = kit_smp_erase(KIT_SMP_SAMPLE);
    r_w = r_r = 0; tk_flushed = 0; tk_samples = 0; tk_half = 0; tk_nib = 0; tk_lost = 0;
    tk_enc.pred = 0; tk_enc.idx = 0;
    tk_max = kit_smp_bytes(KIT_SMP_SAMPLE) * 2;
    tk_thr = threshold;
    if (rc) return -1;
    tk_state = threshold > 0 ? KIT_TAKE_ARMED : KIT_TAKE_RECORDING;
    return 0;
}
void kit_take_stop(void) { if (tk_state == KIT_TAKE_ARMED || tk_state == KIT_TAKE_RECORDING) tk_state = KIT_TAKE_ENDING; }
int kit_take_state(void) { return tk_state; }
int kit_take_samples(void) { return tk_samples; }
int kit_input_level(int *peak)                  /* the input's level now and its peak (0..32767); the peak falls slowly */
{
    if (peak) *peak = tk_peak;
    return tk_level;
}

static void put_nib(int nib)
{
    if (!tk_nib) { tk_acc = nib; tk_nib = 1; return; }
    tk_nib = 0;
    if (r_w - r_r >= RING) { tk_lost++; return; }   /* the flash fell behind: a byte lost (counted) */
    ring[r_w & (RING - 1)] = (uint8_t)(tk_acc | nib << 4);
    r_w = r_w + 1;
}
void kit__audio_input(const int16_t *in, int n)   /* the backend's audio interrupt: the input, mono, 44.1 kHz */
{
    int i;
    int32_t lvl = 0;
    for (i = 0; i < n; i++) {
        int32_t a = in[i] < 0 ? -in[i] : in[i];
        if (a > lvl) lvl = a;
    }
    tk_level = lvl;
    tk_peak = lvl > tk_peak ? lvl : tk_peak - (tk_peak >> 6) - 1 > 0 ? tk_peak - (tk_peak >> 6) - 1 : 0;
    if (tk_state == KIT_TAKE_ARMED && lvl >= tk_thr) tk_state = KIT_TAKE_RECORDING;   /* on sound (R-407) */
    if (tk_state != KIT_TAKE_RECORDING) return;
    for (i = 0; i + 1 < n; i += 2) {            /* 44.1 kHz to 22050 Hz: the mean of two */
        if (tk_samples >= tk_max) { tk_state = KIT_TAKE_ENDING; return; }   /* full (R-409) */
        put_nib(ima_encode(&tk_enc, (in[i] + in[i + 1]) >> 1));
        tk_samples = tk_samples + 1;
    }
}
void kit__smp_poll(void)                        /* the main loop: the ring to the flash, a page at a time */
{
    while (r_w - r_r >= 256u || (tk_state == KIT_TAKE_ENDING && r_w != r_r)) {
        uint32_t n = r_w - r_r, i;
        if (n > 256u) n = 256u;
        for (i = 0; i < n; i++) page[i] = ring[(r_r + i) & (RING - 1)];
        if (tk_flushed + n <= (uint32_t)kit_smp_bytes(KIT_SMP_SAMPLE)) kit_smp_write(KIT_SMP_SAMPLE, (int)tk_flushed, page, (int)n);
        tk_flushed += n;
        r_r = r_r + n;
    }
    if (tk_state == KIT_TAKE_ENDING && r_w == r_r) {
        if (tk_nib && tk_flushed < (uint32_t)kit_smp_bytes(KIT_SMP_SAMPLE)) {   /* the last half byte */
            page[0] = (uint8_t)tk_acc;
            kit_smp_write(KIT_SMP_SAMPLE, (int)tk_flushed, page, 1);
            tk_flushed++;
            tk_nib = 0;
        }
        tk_state = KIT_TAKE_DONE;
    }
}
