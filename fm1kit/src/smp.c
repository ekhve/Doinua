/* SPDX-License-Identifier: GPL-3.0-only */
/* Samples in flash (API 49, D-132, ST-99): MY KIT 1, MY KIT 2 and the SAMPLE kit, as 4-bit IMA ADPCM at 22050 Hz in
 * the flash from 0x9F000 to 0xE0000 (sector-aligned slots: 19, 19 and 27 sectors; 7.06 s, 7.06 s and 10.03 s). The
 * data is one continuous stream a slot, two samples a byte (low nibble first); whoever plays from the middle keeps the
 * decoder's state there (kit_smp_state_at). Portable: the backends give the flash (kit__smp_*) and the input.
 *
 * The take (TAKE, R-405..R-411): kit_take_arm lends it the screen's memory and waits; the input, given by the backend from its audio interrupt at 44.1 kHz (kit__audio_input),
 * is averaged two by two to 22050 Hz, starts the take when it passes the threshold (or at once), and is encoded into
 * the screen's memory (#102): a flash write turns every interrupt off for 1.5 to 3 ms (UC25HQ80 tPP, whatever its
 * length), and while a take wrote as it recorded, the sound and the computer's USB audio missed their turns. The
 * slot's 110,592 bytes fit in the screen's first 231 rows; drawing reaches only the rows below meanwhile, and the panel
 * keeps its picture. When the take ends, the main loop (kit__smp_poll) mutes the sound (kit__hush: the backends fade it
 * out over an audio block), erases the sectors the take needs a pass at a time, saves it a few pages a pass, gives the
 * screen back and lets the sound in again (D-203, #113: the owner chose the mute after the take, so REC records at
 * once; an erase stops everything for 17 ms on an FM-1, and a cut sound in pieces is the glitch). 32-bit only. */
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
int kit__ima_encode(kit_ima_t *s, int x)      /* one sample: its nibble (the state follows the decoder) */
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
__attribute__((weak)) int kit__smp_save(int off, const void *src, int n) { return kit__smp_write(off, src, n); }
__attribute__((weak)) void kit__screen_lend(int rows) { (void)rows; }
/* the screen, for a build without gfx.c (the unit tests): none, so a take there has nowhere to go and records nothing */
__attribute__((weak)) uint16_t *kit__fb;
__attribute__((weak)) int kit__fb_top;
__attribute__((weak)) void kit__dirty(int y0, int y1) { (void)y0; (void)y1; }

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
int kit_smp_erase_sector(int slot, int i)     /* API 62 (D-212) */
{
    if (slot < 0 || slot >= KIT_SMP_SLOTS || i < 0 || i >= SLOT_SECT[slot]) return -1;
    return kit__smp_erase(slot_sector(slot) + i) ? -1 : 0;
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
/* ENV (API 52, D-137): the note a slice sounds, as the lab finds it (YIN): 60 ms from 20 ms after its loudest point in
 * its first second; its period by the cumulative mean normalised difference (under 0.15), refined between samples;
 * in cents (6900: A4), or -1 (no clear pitch: a drum). 32-bit only (rule 8): the samples scaled to +-512 first. */
#define YN 1100
#define YT 600
#define BPM_H 256
#define BPM_N (10 * KIT_SMP_RATE / BPM_H + 8)
/* One scratch for the take's analyses (pitch, loop finding, tempo): each runs to its end in one call from the app's
 * loop, never two at once, so they share it (six tracks and sustain, #166/#198: the pool's room). */
static union {
    struct { int16_t buf[YN + YT]; uint32_t df[YT]; } y;
    uint16_t bpm[BPM_N];
} smp_scratch KIT_BIG;
#define yin_buf smp_scratch.y.buf
#define yin_df smp_scratch.y.df
#define bpm_o smp_scratch.bpm
static uint32_t q12_div(uint32_t a, uint32_t b)  /* a / b in Q12, saturating */
{
    if (!b) return 0xFFFFFFFFu;
    if (a < (1u << 19)) return (a << 12) / b;
    if (b >= 4096u) return a / (b >> 12);
    return 0xFFFFFFFFu;
}

/* Sample Edit LOOP candidate analysis. Call from the main loop, where it
 * can reuse the pitch detector's scratch. No PCM copy or flash writes. */
enum { LP_FRAMES = 6, LP_POINTS = 96, LP_STRIDE = 6, LP_MID = 44, LP_TRACK = 264 };

static int loop_next(const uint8_t *data, int at, kit_ima_t *state)
{
    return kit__ima_decode(state, (data[at >> 1] >> ((at & 1) * 4)) & 15);
}

static unsigned loop_power(const uint8_t *data, int at, kit_ima_t *state)
{
    unsigned power = 0;
    for (int i = 0; i < LP_TRACK; ++i) {
        int sample = loop_next(data, at + i, state) / 64;
        power += (unsigned)(sample * sample);
    }
    return power;
}

static int loop_tonal(const int16_t *window)
{
    for (int lag = 7; lag <= 60; ++lag) {
        unsigned error = 0, power = 0;
        for (int i = 0; i < LP_POINTS - lag; ++i) {
            int a = window[i], b = window[i + lag], delta = a - b;
            error += (unsigned)(delta * delta);
            power += (unsigned)(a * a + b * b);
        }
        if (power > 100 && error < power / 4) return 1;
    }
    return 0;
}

KIT_SMALL static int loop_read_windows(const uint8_t *data, int from, kit_ima_t state,
                             const int *anchors, int16_t *windows)
{
    int cursor = from, tonal = 0;
    for (int j = 0; j < LP_FRAMES; ++j) {
        /* These windows are short. Preserve the running ADPCM state when
         * windows overlap and continue from each successive window start. */
        int start = anchors[j] - LP_MID * LP_STRIDE;
        for (; cursor < start; ++cursor) loop_next(data, cursor, &state);
        kit_ima_t window_state = state;
        int16_t *window = windows + j * LP_POINTS;
        for (int i = 0; i < LP_POINTS * LP_STRIDE; ++i) {
            int x = loop_next(data, start + i, &window_state);
            if (i % LP_STRIDE == 0) window[i / LP_STRIDE] = (int16_t)(x / 64);
        }
        tonal += loop_tonal(window);
    }
    return tonal;
}

static unsigned loop_level(const int16_t *window, int at)
{
    unsigned power = 0;
    for (int i = at - 8; i < at + 8; ++i) power += (unsigned)(window[i] * window[i]);
    return power;
}

static unsigned loop_slope(const int16_t *window, int at, unsigned power)
{
    int slope = window[at + 1] - window[at - 1];
    return 64u * (unsigned)(slope * slope) / (power + 1);
}

KIT_SMALL int kit__smp_loop_find(int slot, int from, int to, const kit_ima_t *initial, kit__loop_t *loop)
{
    const uint8_t *data = kit_smp_data(slot);
    int start = -1, last = -1, active_start = 0, active_end = 0;
    unsigned peak = 0;
    kit_ima_t state;
    if (!loop) return 0;
    *loop = (kit__loop_t){0};
    if (!data || !initial || initial->idx > 88 || from < 0 || from >= to ||
        to > kit_smp_bytes(slot) * 2 || to - from < KIT_SMP_RATE / 5) return 0;

    state = *initial;
    for (int at = from; at <= to - LP_TRACK; at += LP_TRACK) {
        unsigned power = loop_power(data, at, &state);
        if (power > peak) peak = power;
    }
    if (peak < 64u) return 0;

    state = *initial;
    for (int at = from; at <= to - LP_TRACK; at += LP_TRACK) {
        unsigned power = loop_power(data, at, &state);
        if (power < 64u || power <= peak / 400u) continue;
        if (start < 0 || at - last > LP_TRACK * 3) start = at;
        last = at + LP_TRACK;
        if (last - start > active_end - active_start) {
            active_start = start;
            active_end = last;
        }
    }

    int length = active_end - active_start;
    if (length < KIT_SMP_RATE / 5) return 0;
    int head[LP_FRAMES], tail[LP_FRAMES];
    for (int i = 0; i < LP_FRAMES; ++i) {
        head[i] = active_start + length * (25 + i * 5) / 100;
        tail[i] = active_start + length * (65 + i * 4) / 100;
    }
    int16_t *front = yin_buf, *back = yin_buf + LP_FRAMES * LP_POINTS;
    _Static_assert(2 * LP_FRAMES * LP_POINTS <= YN + YT, "loop finder scratch");
    if (loop_read_windows(data, from, *initial, head, front) < 2 ||
        loop_read_windows(data, from, *initial, tail, back) < 2) return 0;

    unsigned early = loop_level(front, LP_MID);
    unsigned late = loop_level(back + (LP_FRAMES - 1) * LP_POINTS, LP_MID);
    unsigned best = 140;
    for (int i = 0; i < LP_FRAMES; ++i) {
        const int16_t *a = front + i * LP_POINTS;
        for (int j = 0; j < LP_FRAMES; ++j) {
            const int16_t *b = back + j * LP_POINTS;
            for (int x = LP_MID - 6; x <= LP_MID + 6; ++x) {
                unsigned power_a = loop_level(a, x);
                unsigned slope_a = loop_slope(a, x, power_a);
                int first = head[i] + (x - LP_MID) * LP_STRIDE;
                for (int y = LP_MID - 6; y <= LP_MID + 6; ++y) {
                    int end = tail[j] + (y - LP_MID) * LP_STRIDE;
                    if (end - first < KIT_SMP_RATE / 11) continue;
                    unsigned power_b = loop_level(b, y);
                    unsigned loud = power_a > power_b ? power_a : power_b;
                    unsigned quiet = power_a < power_b ? power_a : power_b;
                    if (quiet < 32 || quiet * 8u < loud) continue;
                    unsigned level = 100u * (loud - quiet) / loud;
                    unsigned span = 15u * (unsigned)(length - (end - first)) / (unsigned)length;
                    unsigned turn = slope_a + loop_slope(b, y, power_b);

                    if (turn < 30) {
                        unsigned score = turn * 2 + level + span + (late < early / 2 ? 0u : 22u);
                        if (score < best) {
                            best = score;
                            *loop = (kit__loop_t){ first, end + 1, 0, KIT__LOOP_PING_PONG };
                        }
                    }
                    for (int fade = 28; fade <= 42; fade += 14) {
                        unsigned error = 0, power = 0;
                        for (int k = 0; k < fade; ++k) {
                            int u = a[x + k], v = b[y - fade + k], delta = u - v;
                            error += (unsigned)(delta * delta);
                            power += (unsigned)(u * u + v * v);
                        }
                        if (error >= power / 3u) continue;
                        unsigned score = (q12_div(error, power) >> 5) + level + span + (late < early / 2 ? 16u : 0u);
                        if (score < best) {
                            best = score;
                            *loop = (kit__loop_t){ first, end, fade * LP_STRIDE, KIT__LOOP_FORWARD };
                        }
                    }
                }
            }
        }
    }
    if (loop->mode == KIT__LOOP_PING_PONG) {
        /* The search above sees only every sixth sample. A steep edge at a
         * reversal becomes a click twice per period. Refine both turns on
         * decoded PCM, using the actual adjacent pair the reader reverses.
         * Move only inward, so no attack or untrimmed audio enters the loop. */
        int left = loop->first, right = loop->end - 1;
        unsigned best_left = 65536, best_right = 65536;
        state = *initial;
        int previous = 0;
        for (int i = from; i <= right; ++i) {
            int sample = loop_next(data,i,&state);
            unsigned delta = sample > previous ? sample - previous : previous - sample;
            if (i > left && i <= left + 32 && delta < best_left) {
                best_left = delta;
                loop->first = i - 1;
            }
            if (i > right - 32 && delta <= best_right) {
                best_right = delta;
                loop->end = i + 1;
            }
            previous = sample;
        }
    }
    return loop->mode != 0;
}


int kit__smp_loop_restart(int slot, int from, int to, const kit_ima_t *initial,
                          const kit__loop_t *loop, kit_ima_t *restart)
{
    const uint8_t *data = kit_smp_data(slot);
    if (!data || !initial || initial->idx > 88 || !loop || !restart ||
        from < 0 || from >= to || to > kit_smp_bytes(slot) * 2 ||
        loop->first < from || loop->end > to || loop->end <= loop->first) return 0;
    int length = loop->end - loop->first;
    if (loop->mode == KIT__LOOP_FORWARD) {
        if (loop->fade < 0 || loop->fade > length / 2) return 0;
    } else if (loop->mode != KIT__LOOP_PING_PONG || length < 2 || loop->fade != 0) {
        return 0;
    }
    kit_ima_t state = *initial;
    for (int at = from; at < loop->first; ++at) loop_next(data, at, &state);
    *restart = state;
    return 1;
}

int kit__loop_forward_init(kit__loop_forward_t *reader, int first, int end,
                           const kit_ima_t *initial, const kit_ima_t *restart, const kit__loop_t *loop)
{
    if (!reader || !initial || initial->idx > 88 || first < 0 || first >= end) return 0;
    *reader = (kit__loop_forward_t){ .state = *initial, .pos = first, .end = end };
    if (loop && loop->mode == KIT__LOOP_FORWARD && restart && restart->idx <= 88 &&
        loop->first >= first && loop->end <= end && loop->end > loop->first &&
        loop->fade >= 0 && loop->fade <= (loop->end - loop->first) / 2) {
        reader->loop = *loop;
        reader->restart = *restart;
        if (loop->fade) {
            reader->fade_step = 4096u / (unsigned)loop->fade;
            reader->fade_rem = 4096u % (unsigned)loop->fade;
        }
    }
    return 1;
}

int kit__loop_forward_next(kit__loop_forward_t *reader, const uint8_t *data, int held, int16_t *sample)
{
    const kit__loop_t *loop = &reader->loop;
    /* Finish the current blend before looking for the next one. At half
     * the loop length, every wrap lands directly on the next blend start. */
    if (reader->mixing && reader->pos == loop->end) {
        reader->state = reader->blend;
        reader->pos = loop->first + loop->fade;
        reader->mixing = 0;
    }
    if (loop->mode && held && reader->pos == loop->end - loop->fade) {
        if (loop->fade) {
            reader->blend = reader->restart;
            reader->weight = reader->weight_rem = 0;
            reader->mixing = 1;
        } else {
            reader->state = reader->restart;
            reader->pos = loop->first;
        }
    }
    if (reader->pos >= reader->end) return 0;

    int value = loop_next(data, reader->pos, &reader->state);
    if (reader->mixing) {
        int n = reader->pos - (loop->end - loop->fade);
        int next = loop_next(data, loop->first + n, &reader->blend);
        /* Advance floor(4096 * (n + 1) / fade) without dividing in playback. */
        reader->weight += reader->fade_step;
        reader->weight_rem += reader->fade_rem;
        if (reader->weight_rem >= (unsigned)loop->fade) {
            reader->weight_rem -= (unsigned)loop->fade;
            ++reader->weight;
        }
        int weight = (int)reader->weight;
        value = (value * (4096 - weight) + next * weight) / 4096;
    }
    *sample = (int16_t)value;
    ++reader->pos;
    return 1;
}

static int ping_blocks(const kit__loop_t *loop, int end)
{
    if (!loop || loop->mode != KIT__LOOP_PING_PONG || loop->first < 0 ||
        loop->end > end || loop->end <= loop->first || loop->end - loop->first < 2) return 0;
    return 1 + (loop->end - loop->first - 1) / KIT__PING_BLOCK;
}

int kit__ping_prepare(const uint8_t *data, int end, const kit__loop_t *loop,
                      const kit_ima_t *restart, kit_ima_t *seek, int capacity)
{
    int count = ping_blocks(loop, end);
    if (!count || count > capacity || !data || !restart || restart->idx > 88 || !seek) return 0;
    kit_ima_t state = *restart;
    int at = loop->first;
    seek[0] = state;
    for (int b = 1; b < count; ++b) {
        for (int i = 0; i < KIT__PING_BLOCK; ++i) loop_next(data, at++, &state);
        seek[b] = state;
    }
    return count;
}

int kit__ping_init(kit__ping_t *r, int first, int end, const kit_ima_t *initial,
                   const kit__loop_t *loop, const kit_ima_t *seek, int count)
{
    int needed = ping_blocks(loop, end);
    if (!needed || needed > count || !r || !seek || !initial || initial->idx > 88 ||
        first < 0 || first > loop->first) return 0;
    r->loop = *loop;
    r->seek = seek;
    r->state = *initial;
    r->pos = first;
    r->end = end;
    r->backwards = 0;
    r->block = -1;
    return 1;
}

int kit__ping_next(kit__ping_t *r, const uint8_t *data, int held, int16_t *sample)
{
    /* Neither endpoint is repeated. On release finish the return trip,
     * then traverse the loop and the original tail without another turn. */
    if (!r->backwards && held && r->pos == r->loop.end) {
        r->backwards = 1;
        r->pos -= 2;
    }
    if (!r->backwards) {
        if (r->pos >= r->end) return 0;
        *sample = (int16_t)loop_next(data, r->pos++, &r->state);
        return 1;
    }
    int offset = r->pos - r->loop.first;
    int block = offset / KIT__PING_CACHE;
    if (r->block != block) {
        /* Four small caches share a checkpoint. Bound the decode to 256
         * samples even when jumping to a new block at a high pitch. */
        int start = r->loop.first + block * KIT__PING_CACHE;
        int cp = offset / KIT__PING_BLOCK;
        kit_ima_t state = r->seek[cp];
        for (int i = r->loop.first + cp * KIT__PING_BLOCK; i < start; ++i)
            loop_next(data, i, &state);
        for (int i = 0; i < KIT__PING_CACHE && i < r->loop.end - start; ++i)
            r->pcm[i] = (int16_t)loop_next(data, start + i, &state);
        r->block = block;
    }
    *sample = r->pcm[offset % KIT__PING_CACHE];
    if (offset) --r->pos;
    else {
        r->backwards = 0;
        r->state = r->seek[0];
        loop_next(data, r->pos++, &r->state);
    }
    return 1;
}

int kit__loop_prepare(kit__loop_plan_t *plan, int slot, int first, int end,
                      const kit_ima_t *initial, const kit__loop_t *loop, kit_ima_t *seek, int capacity)
{
    kit_ima_t restart;
    if (!plan || !kit__smp_loop_restart(slot, first, end, initial, loop, &restart)) return 0;
    int count = 0;
    if (loop->mode == KIT__LOOP_PING_PONG) {
        count = kit__ping_prepare(kit_smp_data(slot), end, loop, &restart, seek, capacity);
        if (!count) return 0;
    }
    *plan = (kit__loop_plan_t){ *loop, *initial, restart, count ? seek : 0, first, end, count };
    return 1;
}

/* Note-on never scans the trim or rebuilds the seek table. */
int kit__loop_start(kit__loop_voice_t *v, const kit__loop_plan_t *plan)
{
    if (!v || !plan) return 0;
    if (plan->loop.mode == KIT__LOOP_PING_PONG) {
        if (!kit__ping_init(&v->reader.ping, plan->first, plan->end, &plan->initial,
                            &plan->loop, plan->seek, plan->count)) return 0;
    } else if (plan->loop.mode != KIT__LOOP_FORWARD ||
               !kit__loop_forward_init(&v->reader.forward, plan->first, plan->end,
                                       &plan->initial, &plan->restart, &plan->loop) ||
               !v->reader.forward.loop.mode) return 0;
    v->ping = plan->loop.mode == KIT__LOOP_PING_PONG;
    v->phase = v->ready = v->last = 0;
    return 1;
}

static int voice_read(kit__loop_voice_t *v, const uint8_t *data, int held, int16_t *out)
{
    return v->ping ? kit__ping_next(&v->reader.ping, data, held, out)
                   : kit__loop_forward_next(&v->reader.forward, data, held, out);
}

int kit__loop_render(kit__loop_voice_t *v, const uint8_t *data, int held,
                     uint32_t step, int16_t *out, int frames)
{
    if (!v || !data || !out || frames <= 0 || !step || step > (8u << 16)) return 0;
    if (!v->ready) {
        if (!voice_read(v, data, held, &v->a)) return 0;
        v->last = !voice_read(v, data, held, &v->b);
        if (v->last) v->b = v->a;
        v->ready = 1;
    }
    for (int i = 0; i < frames; ++i) {
        while (v->phase >= 65536u) {
            if (v->last) return i;
            v->phase -= 65536u;
            v->a = v->b;
            v->last = !voice_read(v, data, held, &v->b);
        }
        /* Same Q15 interpolation as the drum sample voice. */
        out[i] = v->a + (((v->b - v->a) * (int32_t)(v->phase >> 1)) >> 15);
        v->phase += step;
    }
    return frames;
}

static int32_t log2_q16(uint32_t x)              /* log2(x), Q16, x > 0 */
{
    int32_t r = 0;
    int i;
    while (x >= (1u << 16)) { x >>= 1; r += 65536; }
    while (x < (1u << 15)) { x <<= 1; r -= 65536; }
    for (i = 15; i >= 0; i--) {                 /* the mantissa (x in [2^15, 2^16): 1..2, Q15): squared, bit by bit */
        x = (x * x) >> 15;
        if (x >= (1u << 16)) { x >>= 1; r += 1 << i; }
    }
    return r + 15 * 65536;
}
KIT_SMALL int kit_smp_root(int slot, int start, int len, const kit_ima_t *st0)
{
    const uint8_t *d = kit_smp_data(slot);
    kit_ima_t st;
    int i, at = 0, pk = 0, s0, L, tau = -1, n = len < KIT_SMP_RATE ? len : KIT_SMP_RATE;
    uint32_t run = 0;
    if (!d || !st0 || len < YN + YT + 600) return -1;
    st = *st0;
    for (i = 0; i < n; i++) {                   /* the loudest point of the first second */
        int v = kit__ima_decode(&st, (d[(start + i) >> 1] >> (((start + i) & 1) * 4)) & 15);
        if (v < 0) v = -v;
        if (v > pk) { pk = v; at = i; }
    }
    if (pk < 64) return -1;
    s0 = at + KIT_SMP_RATE / 50;
    if (s0 > len - YN - YT - 1) s0 = len - YN - YT - 1;
    if (s0 < 0) return -1;
    st = *st0;
    kit_smp_advance(slot, start, start + s0, &st);
    pk = 1;
    for (i = 0; i < YN + YT; i++) {
        int a = start + s0 + i, v = kit__ima_decode(&st, (d[a >> 1] >> ((a & 1) * 4)) & 15);
        yin_buf[i] = (int16_t)v;
        if ((v < 0 ? -v : v) > pk) pk = v < 0 ? -v : v;
    }
    for (i = 0; i < YN + YT; i++) yin_buf[i] = (int16_t)(yin_buf[i] * 511 / pk);   /* +-511: e*e*YN fits 32 bits */
    yin_df[0] = 4096;
    for (L = 1; L < YT; L++) {
        uint32_t q = 0;
        for (i = 0; i < YN; i++) { int32_t e = yin_buf[i] - yin_buf[i + L]; q += (uint32_t)(e * e); }
        run += q >> 4;                          /* the running sum, scaled down so it does not overflow */
        yin_df[L] = run ? q12_div((q >> 4), run / (uint32_t)L) : 4096u;
    }
    for (L = 18; L < YT - 1; L++)
        if (yin_df[L] < 614u) {                 /* 0.15 in Q12 */
            while (L + 1 < YT && yin_df[L + 1] < yin_df[L]) L++;
            tau = L;
            break;
        }
    if (tau < 0 || tau >= YT - 1) return -1;
    {
        int32_t a = (int32_t)yin_df[tau - 1], b = (int32_t)yin_df[tau], c = (int32_t)yin_df[tau + 1], den = a - 2 * b + c;
        int32_t sh = den > 0 ? (a - c) * 2048 / den : 0;   /* (a - c) / (2 den), Q12 */
        uint32_t p = (uint32_t)(tau * 4096 + sh);    /* the period in samples, Q12 */
        /* cents = 6900 + 1200 log2(22050 / 440 / p) = 6900 + 6776.6 - 1200 (log2(p_q12) - 12) */
        int32_t lg = log2_q16(p) - 12 * 65536;
        return (int)(13677 - (lg * 75) / 4096);      /* 1200 / 65536 = 75 / 4096 */
    }
}
/* R-442, R-443 (API 54, D-144): a loop's key and tempo, as the Sampler Lab finds them (detectKey, detectBPM), in
 * 32-bit integers (rule 8; the FPU is the audio path's alone). */
static const uint32_t KEY_C[44] = { 2146891610u, 2146819112u, 2146737736u, 2146646396u, 2146543872u, 2146428794u, 2146299627u, 2146154644u, 2145991910u, 2145809253u, 2145604233u, 2145374113u, 2145115823u, 2144825914u, 2144500518u, 2144135293u, 2143725366u, 2143265269u, 2142748868u, 2142169277u, 2141518769u, 2140788678u, 2139969276u, 2139049654u, 2138017569u, 2136859290u, 2135559415u, 2134100668u, 2132463673u, 2130626707u, 2128565407u, 2126252465u, 2123657269u, 2120745511u, 2117478749u, 2113813918u, 2109702785u, 2105091342u, 2099919139u, 2094118530u, 2087613856u, 2080320524u, 2072144004u, 2062978722u };    /* 2 cos(w), Q30, E2..B5 at 22050 Hz */
static const int16_t KEY_P[2][12] = {                /* the major and minor profiles (Krumhansl-Kessler) x 100, as the lab */
    { 635, 223, 348, 233, 438, 409, 252, 519, 239, 366, 229, 288 },
    { 633, 268, 352, 538, 260, 353, 254, 475, 398, 269, 334, 317 } };
static const uint32_t KEY_K[2] = { 2396u, 2621u };   /* 2^20 / the spread of each profile (x 100) */
static int32_t mulq30(int32_t a, uint32_t c)      /* a * c / 2^30 for |a| < 2^27, c < 2^31: 16-bit halves, no 64-bit */
{
    int32_t ah = a >> 15, ch = (int32_t)(c >> 15), cl = (int32_t)(c & 32767u);
    uint32_t al = (uint32_t)a & 32767u;
    return ah * ch + (int32_t)(((uint32_t)ch * al) >> 15) + ((ah * cl) >> 15);
}
static uint32_t isqrt32(uint32_t x)
{
    uint32_t r = 0, bit = 1u << 30;
    while (bit > x) bit >>= 2;
    while (bit) { if (x >= r + bit) { x -= r + bit; r = (r >> 1) + bit; } else r >>= 1; bit >>= 2; }
    return r;
}
KIT_SMALL int kit_smp_key(int slot, int start, int len, const kit_ima_t *st0)
{
    const uint8_t *d = kit_smp_data(slot);
    uint32_t ch[12], top = 1, sum = 0, dx = 0;
    int32_t a[44], b[44], x[12], best = 0;
    kit_ima_t st;
    int i, m, t, mi, pk = 1, end = len < 8 * KIT_SMP_RATE ? len : 8 * KIT_SMP_RATE, frames = end / 2048, key = -1;
    if (!d || !st0 || frames < 1) return -1;
    st = *st0;
    for (i = 0; i < frames * 2048; i++) {       /* the loudest sample: the input is scaled to +-1024 by it */
        int p = start + i, v = kit__ima_decode(&st, (d[p >> 1] >> ((p & 1) * 4)) & 15);
        if ((v < 0 ? -v : v) > pk) pk = v < 0 ? -v : v;
    }
    for (i = 0; i < 12; i++) ch[i] = 0;
    st = *st0;
    for (t = 0; t < frames; t++) {              /* Goertzel at each note, 2048 samples a frame, all notes in one pass */
        for (m = 0; m < 44; m++) a[m] = b[m] = 0;
        for (i = 0; i < 2048; i++) {
            int p = start + t * 2048 + i;
            int32_t v = kit__ima_decode(&st, (d[p >> 1] >> ((p & 1) * 4)) & 15) * 1024 / pk;
            for (m = 0; m < 44; m++) { int32_t q = v + mulq30(a[m], KEY_C[m]) - b[m]; b[m] = a[m]; a[m] = q; }
        }
        for (m = 0; m < 44; m++) {              /* the note's energy: |a - b e^-iw|^2, scaled to fit */
            uint32_t co = KEY_C[m] >> 16, si = isqrt32((1u << 30) - co * co);   /* cos(w) Q15, so sin(w) Q15 */
            int32_t re = (a[m] - mulq30(b[m], KEY_C[m] >> 1)) >> 8, im = mulq30(b[m], si << 15) >> 8;
            ch[(m + 40) % 12] += ((uint32_t)(re * re) + (uint32_t)(im * im)) >> 10;
        }
    }
    for (i = 0; i < 12; i++) if (ch[i] > top) top = ch[i];
    for (i = 0; i < 12; i++) { ch[i] = ch[i] / (top / 1000u + 1u); sum += ch[i]; }   /* 0..1000 */
    for (i = 0; i < 12; i++) { x[i] = (int32_t)(ch[i] * 12u) - (int32_t)sum; dx += (uint32_t)(x[i] / 12 * (x[i] / 12)); }
    for (mi = 0; mi < 2; mi++) {                /* the best of the 24 keys by correlation; the chroma's spread is the same */
        int32_t py = 0;                         /* for every tonic, so r orders as the sum times the profile's 1 / spread */
        for (i = 0; i < 12; i++) py += KEY_P[mi][i];
        for (t = 0; t < 12; t++) {
            int32_t n = 0, sc;
            for (i = 0; i < 12; i++) n += (x[(i + t) % 12] / 12) * (KEY_P[mi][i] * 12 - py);
            sc = (n / 192) * (int32_t)KEY_K[mi];   /* n / 12 / sqrt(dy) * 65536: r * sqrt(dx) * 65536 */
            if (sc > best) { best = sc; key = t + 12 * mi; }
        }
    }
    return key >= 0 && (uint32_t)best > 39322u * isqrt32(dx) ? key : -1;   /* r > 0.6, as the lab */
}
KIT_SMALL int kit_smp_bpm(int slot, int start, int len, const kit_ima_t *st0)
{
    const uint8_t *d = kit_smp_data(slot);
    kit_ima_t st;
    int f, i, n = len / BPM_H, h2, bb = 0, cnt = 0;
    uint32_t e0 = 0, top = 1, best = 0, sum = 0;
    if (!d || !st0 || n < 64) return 0;
    if (n > BPM_N) n = BPM_N;
    st = *st0;
    for (f = 0; f < n; f++) {                   /* the loudness of each 256 samples, and its rises: the onset curve */
        uint32_t q = 0, e;
        for (i = 0; i < BPM_H; i++) {
            int p = start + f * BPM_H + i, v = kit__ima_decode(&st, (d[p >> 1] >> ((p & 1) * 4)) & 15) >> 4;
            q += (uint32_t)(v * v);             /* +-2048 squared, 256 of them: under 2^31 */
        }
        e = isqrt32(q / BPM_H);
        bpm_o[f] = (uint16_t)(f && e > e0 ? e - e0 : 0);
        if (bpm_o[f] > top) top = bpm_o[f];
        e0 = e;
    }
    for (f = 0; f < n; f++) bpm_o[f] = (uint16_t)(bpm_o[f] * 255u / top);   /* 0..255: the sums fit 32 bits */
    for (h2 = 140; h2 <= 360; h2++) {           /* 70 to 180 BPM in half steps; the beat's length in frames, Q8 */
        uint32_t lq = 2646000u / (uint32_t)h2, c = 0, span;   /* 60 s / (h2 / 2) * 22050 / 256, Q8 */
        if ((uint32_t)n * 256u < 2u * lq + 16u * 256u) continue;
        for (f = 0; (uint32_t)f * 256u + 2u * lq < (uint32_t)n * 256u; f++) {
            int f1 = (int)(((uint32_t)f * 256u + lq + 128u) >> 8), f2 = (int)(((uint32_t)f * 256u + 2u * lq + 128u) >> 8);
            c += bpm_o[f] * (2u * bpm_o[f1] + (f2 < n ? bpm_o[f2] : 0u));   /* the beat, and half the next one, as 2:1 */
        }
        span = ((uint32_t)n * 256u - 2u * lq) >> 4;
        c = c / (span ? span : 1u);
        sum += c; cnt++;
        if (c > best) { best = c; bb = h2; }
    }
    return cnt && best * 10u > 14u * (sum / (uint32_t)cnt) ? (bb + 1) / 2 : 0;   /* a clear peak, or no tempo */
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
KIT_SMALL int kit_smp_hits(int slot, int len, int *at, int max)   /* the lab's: a hop's peak well above the recent ones */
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
#define TK_ROWS 231                             /* the screen's rows that hold a take: 231 x 240 x 2 >= 110,592 bytes */
typedef char tk_fits[(TK_ROWS * KIT_W * 2 >= 27 * 4096 && TK_ROWS < KIT_H) ? 1 : -1];
#define TK_SAVE_PAGES 8                         /* pages saved a main loop pass (USB and the watchdog between them) */
static uint8_t *tk_buf;                         /* the take's bytes: the screen's memory while it is lent */
static volatile uint32_t r_w;                   /* bytes written by the interrupt */
static volatile uint8_t tk_state, tk_half, tk_nib;
static volatile int32_t tk_thr, tk_peak, tk_level, tk_samples, tk_max, tk_acc, tk_lost;
static kit_ima_t tk_enc;
static uint32_t tk_flushed;                     /* bytes saved to the flash */
static int tk_erase, tk_sector;                 /* D-146: the take's sectors still to erase, one a main loop pass */
volatile int kit__hush, kit__hushed;            /* D-203: the take asks the sound out; the backend says it is out */
static void tk_lend(int on)                     /* the screen's first TK_ROWS rows to the take, or back */
{
    if (on && !kit__fb_top) { kit__screen_lend(TK_ROWS); kit__fb_top = TK_ROWS; tk_buf = (uint8_t *)kit__fb; }
    else if (!on && kit__fb_top) {
        int i;
        kit__fb_top = 0;
        for (i = 0; i < TK_ROWS * KIT_W; i++) kit__fb[i] = 0;   /* what the take left: black until the page draws */
        kit__dirty(0, TK_ROWS - 1);
        kit__screen_lend(0);
    }
}

int kit_take_arm(int threshold)                 /* 0..32767 (0: at once) */
{
    tk_state = KIT_TAKE_IDLE;
    kit__hush = 0;
    tk_lend(0);
    r_w = 0; tk_flushed = 0; tk_samples = 0; tk_half = 0; tk_nib = 0; tk_lost = 0;
    tk_enc.pred = 0; tk_enc.idx = 0;
    tk_max = kit_smp_bytes(KIT_SMP_SAMPLE) * 2;
    tk_thr = threshold;
    tk_erase = 0;                               /* D-203: erased after the take, as much as it needs */
    tk_lend(1);
    tk_state = KIT_TAKE_ARMED;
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
    if (!tk_buf || r_w >= (uint32_t)kit_smp_bytes(KIT_SMP_SAMPLE)) { tk_lost++; return; }
    tk_buf[r_w] = (uint8_t)(tk_acc | nib << 4);
    r_w = r_w + 1;
}
static uint8_t tk_src;                          /* RESAMPLE (D-336): 0 the input, 1 Doinua's own mix */
void kit_take_source(int src) { tk_src = (uint8_t)(src == KIT_TAKE_FROM_MIX); }
void kit__take_bar(void) { if (tk_state == KIT_TAKE_ARMED && tk_thr < 0) tk_state = KIT_TAKE_RECORDING; }   /* KIT_TAKE_ON_BAR */
static void take_feed(const int16_t *in, int n);
void kit__audio_input(const int16_t *in, int n)   /* the backend's audio interrupt: the input, mono, 44.1 kHz */
{
    if (!tk_src) take_feed(in, n);
}
void kit__take_mix(const int32_t *mix, int n)   /* the mix after the effects, before the click and the input (#329) */
{
    int16_t b[KIT_BLOCK];
    int i;
    if (!tk_src) return;
    for (i = 0; i < n; i++) { int32_t v = mix[i]; b[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }   /* full scale: played back at unity it is as loud as it was (#329) */
    take_feed(b, n);
}
static void take_feed(const int16_t *in, int n)
{
    int i;
    int32_t lvl = 0;
    for (i = 0; i < n; i++) {
        int32_t a = in[i] < 0 ? -in[i] : in[i];
        if (a > lvl) lvl = a;
    }
    tk_level = lvl;
    tk_peak = lvl > tk_peak ? lvl : tk_peak - (tk_peak >> 6) - 1 > 0 ? tk_peak - (tk_peak >> 6) - 1 : 0;
    if (tk_state == KIT_TAKE_ARMED && tk_thr >= 0 && lvl >= tk_thr) tk_state = KIT_TAKE_RECORDING;   /* on sound (R-407); on the bar: kit__take_bar */
    if (tk_state != KIT_TAKE_RECORDING) return;
    for (i = 0; i + 1 < n; i += 2) {            /* 44.1 kHz to 22050 Hz: the mean of two */
        if (tk_samples >= tk_max) { tk_state = KIT_TAKE_ENDING; return; }   /* full (R-409) */
        put_nib(kit__ima_encode(&tk_enc, (in[i] + in[i + 1]) >> 1));
        tk_samples = tk_samples + 1;
    }
}
#include "smx.c"                               /* API 94 (D-332): the slots over USB */
void kit__smp_poll(void)                        /* the main loop: the take's save after it ends (D-203) */
{
    int k;
    kit__smx_poll();
    if (tk_state != KIT_TAKE_ENDING) return;
    if (!kit__hush) {                           /* the take's last nibble, then the sound out */
        if (tk_nib && r_w < (uint32_t)kit_smp_bytes(KIT_SMP_SAMPLE) && tk_buf) { tk_buf[r_w] = (uint8_t)tk_acc; r_w = r_w + 1; tk_nib = 0; }
        tk_flushed = 0;
        tk_sector = 0;
        tk_erase = (int)((r_w + 4095u) / 4096u);
        if (!r_w) { tk_lend(0); tk_state = KIT_TAKE_DONE; return; }   /* nothing to save: no mute */
        kit__hushed = 0;
        kit__hush = 1;
        return;
    }
    if (!kit__hushed) return;                   /* the backend fades it out over an audio block */
    if (tk_erase) {                             /* D-146: a sector a pass, USB and the watchdog served between them */
        if (kit__smp_erase(slot_sector(KIT_SMP_SAMPLE) + tk_sector)) { tk_erase = 0; r_w = 0; tk_samples = 0; }
        else { tk_sector++; tk_erase--; }
        if (tk_erase) return;
    }
    for (k = 0; k < TK_SAVE_PAGES && tk_flushed < r_w; k++) {   /* a page at a time, on page boundaries */
        uint32_t n = r_w - tk_flushed;
        if (n > 256u) n = 256u;
        kit__smp_save(slot_sector(KIT_SMP_SAMPLE) * 4096 + (int)tk_flushed, tk_buf + tk_flushed, (int)n);
        tk_flushed += n;
    }
    if (tk_flushed >= r_w) { tk_lend(0); tk_state = KIT_TAKE_DONE; kit__hush = 0; }
}

/* ---- SILENCE (API 91, D-320, #315): a part of a slot made silent, the decoder landing back exactly ----
 * The rewrite runs from - fade .. e: fade out, silence (the encoder walks the decoder to step 0, where a 0 nibble holds it
 * still), fade in, the sample itself, and the last VS_L nibbles found by a search so that the decoder's state at e is the
 * sample's own there. e moves on a sample at a time (at most VS_SHIFT) until a landing is found: on a synthetic voice 200
 * of 200 random cuts land, e at most 47 samples after the fade in (factory/unit/test_smp_silence.c); a function no app calls
 * is left out of its image (--gc-sections, D-145), so Learn, without the page, carries none of it (D-320). */
#define VS_L 12
#define VS_ABS(v) ((v) < 0 ? -(v) : (v))
#define VS_SHIFT 96
#define VS_MORE 16
#define VS_NODES 20000
static void vs_copy(uint8_t *to, const uint8_t *from) { int i; for (i = 0; i < VS_L; i++) to[i] = from[i]; }   /* no C library on the FM-1 */
static int vs_nodes;
static uint8_t vs_path[VS_L];
static int16_t vs_want[VS_L];
static int vs_reach(int idx, int r)             /* the most the prediction can move in r nibbles from step idx */
{
    int m = 0;
    while (r-- > 0) { m += IMA_STEP[idx] * 15 / 8; idx = idx + 8 > 88 ? 88 : idx + 8; }
    return m;
}
static int vs_best;                             /* the best landing's largest miss of the sample (-1: none yet) */
static uint8_t vs_cur[VS_L];
KIT_SMALL static void vs_search(kit_ima_t s, int k, kit_ima_t target, int miss)   /* every landing within the budget; the closest kept */
{
    uint8_t order[16]; int32_t dist[16]; int i, j, r = VS_L - k;
    if (++vs_nodes > VS_NODES) return;
    if (k == VS_L) {
        if (s.pred == target.pred && s.idx == target.idx && (vs_best < 0 || miss < vs_best)) { vs_best = miss; vs_copy(vs_path, vs_cur); }
        return;
    }
    if ((int)s.idx - r > (int)target.idx && target.idx > 0) return;   /* the step falls one a nibble at most */
    if ((int)s.idx + 8 * r < (int)target.idx) return;
    if (VS_ABS(target.pred - s.pred) > vs_reach(s.idx, r)) return;
    for (i = 0; i < 16; i++) {                  /* the nibbles nearest the sample first */
        kit_ima_t c = s;
        int d = VS_ABS(kit__ima_decode(&c, i) - vs_want[k]);
        for (j = i; j > 0 && dist[j - 1] > d; j--) { dist[j] = dist[j - 1]; order[j] = order[j - 1]; }
        dist[j] = d; order[j] = (uint8_t)i;
    }
    for (i = 0; i < 16; i++) {
        kit_ima_t c = s;
        int m = dist[i] > miss ? dist[i] : miss;
        if (vs_best >= 0 && m >= vs_best) break;   /* no closer landing this way (the rest are further still) */
        kit__ima_decode(&c, order[i]);
        vs_cur[k] = order[i];
        vs_search(c, k + 1, target, m);
        if (vs_nodes > VS_NODES) return;
    }
}
static int vs_target(int k, int a, int b, int f, int x)   /* what the rewrite aims at, sample k (x: the sample's own) */
{
    if (k < a) return f ? x * (a - k) / f : 0;
    if (k < b) return 0;
    if (k < b + f) return x * (k - b + 1) / f;
    return x;
}
KIT_SMALL int kit_smp_silence(int slot, int from, int to, int fade, const kit_ima_t *st, int limit)
{
    const uint8_t *d = kit_smp_data(slot);
    int n = kit_smp_bytes(slot) * 2, k, sh, e = -1, e0, start = from - fade, ring[VS_L], best_sh = 0, best_miss = 0;
    uint8_t best_path[VS_L];
    kit_ima_t g, o, land;
    if (!d || !st || fade < 0 || from < fade || to <= from || limit > n || kit__fb_top > 0) return -1;
    if (to + fade + VS_L > limit) return -1;
    /* the plan: the generator g and the sample's own decoder o side by side up to e0, o then VS_L ahead in a ring */
    g = *st; o = *st;
    e0 = to + fade;
    for (k = start; k < e0; k++) {
        int x = kit__ima_decode(&o, (d[k >> 1] >> ((k & 1) * 4)) & 15);
        kit__ima_encode(&g, vs_target(k, from, to, fade, x));
    }
    for (k = 0; k < VS_L; k++) ring[(e0 + k) % VS_L] = kit__ima_decode(&o, (d[(e0 + k) >> 1] >> (((e0 + k) & 1) * 4)) & 15);
    for (sh = 0; sh <= VS_SHIFT && e0 + sh + VS_L <= limit && (e < 0 || sh <= best_sh + VS_MORE); sh++) {
        int p = e0 + sh;
        land = o;                               /* the sample's own state at p + VS_L */
        for (k = 0; k < VS_L; k++) vs_want[k] = (int16_t)ring[(p + k) % VS_L];
        vs_nodes = 0; vs_best = -1;
        vs_search(g, 0, land, 0);               /* a landing here; after the first, VS_MORE further tried, the closest kept */
        if (vs_best >= 0 && (e < 0 || vs_best < best_miss)) { e = p + VS_L; best_sh = sh; best_miss = vs_best; vs_copy(best_path, vs_path); }
        kit__ima_encode(&g, ring[p % VS_L]);         /* one more sample as it is, then the landing one later */
        if (p + VS_L < limit) ring[(p + VS_L) % VS_L] = kit__ima_decode(&o, (d[(p + VS_L) >> 1] >> (((p + VS_L) & 1) * 4)) & 15);
    }
    if (e < 0) return -1;
    vs_copy(vs_path, best_path);
    /* the rewrite, a 4 KB sector at a time through the screen's memory: the same generator again, then the path */
    {
        uint8_t *buf = (uint8_t *)kit__fb;
        int s0 = (start >> 1) / 4096, s1 = ((e - 1) >> 1) / 4096, s, i;
        g = *st; o = *st;
        k = start;
        for (s = s0; s <= s1; s++) {
            int b0 = s * 4096, last = (b0 + 4096) * 2;
            for (i = 0; i < 4096; i++) buf[i] = d[b0 + i];
            for (; k < e && k < last; k++) {
                int sel = (k & 1) * 4, x = kit__ima_decode(&o, (buf[(k >> 1) - b0] >> sel) & 15), nib;
                if (k >= e - VS_L) { nib = vs_path[k - (e - VS_L)]; kit__ima_decode(&g, nib); }
                else nib = kit__ima_encode(&g, vs_target(k, from, to, fade, x));
                buf[(k >> 1) - b0] = (uint8_t)((buf[(k >> 1) - b0] & (0xF0 >> sel)) | (nib << sel));
            }
            if (kit_smp_erase_sector(slot, s)) return -1;
            for (i = 0; i < 4096; i += 256) if (kit_smp_write(slot, b0 + i, buf + i, 256)) return -1;
        }
    }
    return e;
}
