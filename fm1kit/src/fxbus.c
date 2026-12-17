/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit's effects bus (ST-69, D-093): each track's DRIVE, then its sends into three shared buses, CHORUS, DELAY and
 * REVERB (synth.c's room, D-060), mono. After Felucca's and fmini-1's fx.c (https://github.com/ruppert/fmini-1,
 * GPL-3.0-only; Felucca by Leo Kuroshita, Hugelton Instruments): the same buses and the same sends, so a preset's
 * FX(DIST, CHORUS, DELAY, REVERB) and an FMini patch's twelve FX settings sound as they were made to. Mono: the
 * FM-1 plays one channel; the stereo chorus and ping-pong delay are summed. synth.c calls it, under the kit's lock
 * or in the audio interrupt; the buses' memory is in the pool. */
#include <stdint.h>
#include "kit_internal.h"

#define DLY_LEN 32768u                          /* 0.74 s (fmini-1: 1.49 s; the pool's room, D-093) */
#define CHO_LEN 2048u
static int16_t dly_buf[DLY_LEN] __attribute__((section(".pool")));
static int16_t cho_buf[CHO_LEN] __attribute__((section(".pool")));

static uint8_t snd[KIT_NTRACKS][4];             /* DRIVE, CHORUS, DELAY, REVERB sends, 0..127 */
static int8_t wheel_fx[KIT_NTRACKS][3];         /* signed offsets for DRIVE, DELAY, REVERB */
static struct {
    uint8_t crush, darkness, dry;               /* zero is an open tone and full wet, the original drive */
    int32_t lp;
} dirt[KIT_NTRACKS];
static kit_fx_t bus = { 0, 60, 40, 0, 40, 60, 90 };   /* fmini-1's defaults: STEREO, DEPTH 60, RATE 40; ANALOG, TIME,
                                                       * FEEDBACK 60, MIX 90 */
static uint8_t delay_tone = 127;               /* retain the delay type's original response until edited */
static struct {
    int track;
    uint8_t drive, crush, delay, reverb, dub, time;
    uint8_t wobble_depth;
    uint32_t wobble_phase, wobble_step;
    int32_t wah_frequency, wah_damping, wah_mix, wah_target, filter_low, filter_band;
    int32_t space_lp, space_mix, space_target;
    uint8_t space_darkness, space_current;
} perform = {.track = -1};
static struct {
    uint32_t cho_w, cho_ph, dly_w, dly_start, dly_ph;
    int32_t cho_lp, dly_lp, dly_hp, dl_q;
    uint32_t cho_left, dly_left;                /* samples to run on after the last sound in or out (a line's length) */
} fx;
static int32_t cho_in[KIT_BLOCK], dly_in[KIT_BLOCK], rev_in[KIT_BLOCK];

static int32_t clamp32(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int32_t louder(int32_t a, int32_t b) { return a > b ? a : b; }
/* a * b / 32768, rounded (b <= 32768: 32-bit, rule 8). Rounded, not floored: a loop's last -1 dies out instead of
 * going round for ever (a floor rounds every small negative down) */
KIT_HOT static int32_t mulq15(int32_t a, int32_t b) { return (a >> 15) * b + (((a & 32767) * b + 16384) >> 15); }
static int32_t tri(uint32_t ph) { int32_t t = (int32_t)(ph >> 16) - 32768; return (t < 0 ? -t : t) * 2 - 32768; }   /* -32768..32767 */

void kit_track_sends(int t, int drive, int chorus, int delay, int reverb)
{
    uint32_t k;
    if (t < 0 || t >= KIT_NTRACKS) return;
    k = kit__lock();
    snd[t][0] = (uint8_t)clamp32(drive, 0, 127);
    snd[t][1] = (uint8_t)clamp32(chorus, 0, 127);
    snd[t][2] = (uint8_t)clamp32(delay, 0, 127);
    snd[t][3] = (uint8_t)clamp32(reverb, 0, 127);
    kit__unlock(k);
}
int kit_track_send_of(int t, int which) { return t >= 0 && t < KIT_NTRACKS && which >= 0 && which < 4 ? snd[t][which] : 0; }

/* API 57 (D-183, D-187): each track's fader, a true gain after its DRIVE and before its sends (post-fader), so the
 * notes already sounding follow it; and a meter. Away from 0 dB (or while the meters are on) the track goes through
 * its own buffer, as a track with sends does (kit__fx_sends); at 0 dB with no sends nothing changes on the audio path.
 * A change glides in a straight line over 8 blocks (~5.8 ms), whatever its size: no click (R-493). */
#define VOL_UNITY 16384                         /* Q14: 0 dB */
#define VOL_BLOCKS 8                            /* a change glides over 8 blocks: ~5.8 ms (R-493) */
static const uint16_t VOL_Q14[KIT_VOL_MAX - KIT_VOL_MIN + 1] = {   /* 16384 * 10^(dB/20), -40 .. +6 dB */
    164, 184, 206, 231, 260, 291, 327, 367, 412, 462, 518, 581, 652, 732, 821, 921, 1034, 1160, 1301, 1460, 1638,
    1838, 2063, 2314, 2597, 2914, 3269, 3668, 4115, 4618, 5181, 5813, 6523, 7318, 8211, 9213, 10338, 11599, 13014,
    14602, 16384, 18383, 20626, 23143, 25967, 29135, 32690 };
static volatile uint16_t vol_tgt[KIT_NTRACKS] = { VOL_UNITY, VOL_UNITY, VOL_UNITY, VOL_UNITY };
static uint16_t vol_now[KIT_NTRACKS] = { VOL_UNITY, VOL_UNITY, VOL_UNITY, VOL_UNITY };
static uint16_t vol_from[KIT_NTRACKS] = { VOL_UNITY, VOL_UNITY, VOL_UNITY, VOL_UNITY }, vol_step[KIT_NTRACKS];
static int8_t vol_db[KIT_NTRACKS];
static volatile uint8_t meters_on;
static volatile int32_t meter_pk[KIT_NTRACKS];

void kit_track_volume(int t, int db)
{
    if (t < 0 || t >= KIT_NTRACKS) return;
    if (db < KIT_VOL_MIN) db = KIT_VOL_OFF;
    if (db > KIT_VOL_MAX) db = KIT_VOL_MAX;
    vol_db[t] = (int8_t)db;
    vol_tgt[t] = db == KIT_VOL_OFF ? 0 : VOL_Q14[db - KIT_VOL_MIN];
}
/* API 58 (D-190): pan as a balance. pan_now glides to pan_tgt PAN_STEP a block (100 steps: 25 blocks, ~18 ms); a
 * panned track adds (gl + gr) / 2 of itself to the mix and (gl - gr) / 2 to side, so L = mix + side, R = mix - side */
#define PAN_STEP 4
static int8_t pan_tgt[KIT_NTRACKS], pan_now[KIT_NTRACKS];
static int32_t side[KIT_BLOCK], nul[KIT_BLOCK];
static uint8_t side_used;
void kit_track_pan(int t, int pan)
{
    if (t < 0 || t >= KIT_NTRACKS) return;
    pan_tgt[t] = (int8_t)(pan < KIT_PAN_MIN ? KIT_PAN_MIN : pan > KIT_PAN_MAX ? KIT_PAN_MAX : pan);
}
int kit_track_pan_of(int t) { return t >= 0 && t < KIT_NTRACKS ? pan_tgt[t] : 0; }

/* API 80 (D-280): the mix filter, a state-variable low-pass (as PERFORM's), its corner gliding a quarter of the way a block */
static uint8_t mf_cut[KIT_NTRACKS] = { KIT_MIX_FILTER_OPEN, KIT_MIX_FILTER_OPEN, KIT_MIX_FILTER_OPEN, KIT_MIX_FILTER_OPEN };
static uint8_t mf_res[KIT_NTRACKS];
static int32_t mf_now[KIT_NTRACKS], mf_low[KIT_NTRACKS], mf_band[KIT_NTRACKS];
static const uint16_t MF_HZ[9] = { 120, 200, 334, 557, 930, 1551, 2587, 4316, 7200 };   /* 120 Hz x 60^(i/8) */
static const uint16_t MF_COEF[9] = { 560, 935, 1559, 2601, 4336, 7225, 12009, 19833, 32160 };   /* 2 sin(pi f / 44100), Q15 */
static int32_t mf_table(const uint16_t *tab, int c)
{
    int i = c * 8 / 126, f = c * 8 % 126;
    return f ? tab[i] + (tab[i + 1] - tab[i]) * f / 126 : tab[i];
}
int kit_mix_filter_hz(int c) { return c < 0 || c >= KIT_MIX_FILTER_OPEN ? 0 : (int)mf_table(MF_HZ, c); }
void kit_track_mix_filter(int t, int cutoff, int resonance)
{
    uint32_t k;
    if (t < 0 || t >= KIT_NTRACKS) return;
    k = kit__lock();
    mf_cut[t] = (uint8_t)clamp32(cutoff, 0, KIT_MIX_FILTER_OPEN);
    mf_res[t] = (uint8_t)clamp32(resonance, 0, 127);
    if (mf_cut[t] == KIT_MIX_FILTER_OPEN) mf_now[t] = mf_low[t] = mf_band[t] = 0;
    else if (!mf_now[t]) mf_now[t] = mf_table(MF_COEF, mf_cut[t]);
    kit__unlock(k);
}
int kit_track_mix_filter_of(int t, int which)
{
    if (t < 0 || t >= KIT_NTRACKS) return which ? 0 : KIT_MIX_FILTER_OPEN;
    return which ? mf_res[t] : mf_cut[t];
}
static void fx_mix_filter(int t, int32_t *x)
{
    int32_t low = mf_low[t], band = mf_band[t], c = mf_now[t];
    int32_t damping = (32768 * 256) / (256 + mf_res[t] * 3507 / 127);
    int i;
    c += (mf_table(MF_COEF, mf_cut[t]) - c) / 4;
    for (i = 0; i < KIT_BLOCK; i++) {
        int32_t high;
        low = clamp32(low + mulq15(band, c), -65535, 65535);
        high = clamp32(x[i], -65535, 65535) - low - mulq15(band, damping);
        band = clamp32(band + mulq15(high, c), -65535, 65535);
        if (!x[i] && low >= -16 && low <= 16 && band >= -16 && band <= 16) low = band = 0;
        x[i] = low;
    }
    mf_now[t] = c;
    mf_low[t] = low;
    mf_band[t] = band;
}
static int32_t pan_gl(int p) { return p > 0 ? ((KIT_PAN_MAX - p) << 10) / KIT_PAN_MAX : 1024; }   /* Q10 */
static int32_t pan_gr(int p) { return p < 0 ? ((KIT_PAN_MAX + p) << 10) / KIT_PAN_MAX : 1024; }
KIT_HOT static void fx_pan(int t, const int32_t *x, int32_t *mix)
{
    int i, p0 = pan_now[t], p1 = pan_tgt[t];
    int32_t m0, s0, m1, s1, ma, sa;
    if (p1 > p0 + PAN_STEP) p1 = p0 + PAN_STEP;
    if (p1 < p0 - PAN_STEP) p1 = p0 - PAN_STEP;
    pan_now[t] = (int8_t)p1;
    m0 = (pan_gl(p0) + pan_gr(p0)) >> 1; s0 = (pan_gl(p0) - pan_gr(p0)) >> 1;
    m1 = (pan_gl(p1) + pan_gr(p1)) >> 1; s1 = (pan_gl(p1) - pan_gr(p1)) >> 1;
    ma = m0 << 5; sa = s0 << 5;                 /* Q10 << 5: a straight line across the 32 samples */
    for (i = 0; i < KIT_BLOCK; i++) {
        ma += m1 - m0; sa += s1 - s0;
        mix[i] += (x[i] * (ma >> 5)) >> 10;     /* |x| < 2^20: stays in 32 bits (rule 8) */
        side[i] += (x[i] * (sa >> 5)) >> 10;
    }
    side_used = 1;
}
/* A sample's difference signal folds out in mono. Narrow it toward either
 * pan extreme and follow the same fader glide as the dry track. */
void kit__sample_side(int t, const int32_t *diff)
{
    int j, p = pan_now[t], g = vol_now[t], target = vol_tgt[t];
    int step = vol_step[t], distance = target > g ? target - g : g - target;
    int balance = p > 0 ? pan_gl(p) : pan_gr(p);
    if (target != vol_from[t]) step = distance / VOL_BLOCKS + 1;
    if (step > distance) step = distance;
    if (target < g) step = -step;
    for (j = 0; j < KIT_BLOCK; j++) {
        int gain = ((g * KIT_BLOCK + (j + 1) * step) >> 9) * balance >> 10;
        side[j] += (diff[j] * gain) >> 10;
    }
    side_used = 1;
}
int32_t *kit__fx_side(void) { return side_used ? side : 0; }
int kit_track_volume_of(int t) { return t >= 0 && t < KIT_NTRACKS ? vol_db[t] : 0; }
void kit_track_meters(int on) { int t; meters_on = (uint8_t)(on != 0); for (t = 0; t < KIT_NTRACKS; t++) meter_pk[t] = 0; }
int kit_track_meter(int t)                      /* the loudest since the last call, 0..32767; then it starts again */
{
    int32_t v;
    uint32_t k;
    if (t < 0 || t >= KIT_NTRACKS) return 0;
    k = kit__lock();
    v = meter_pk[t];
    meter_pk[t] = 0;
    kit__unlock(k);
    return v > 32767 ? 32767 : (int)v;
}

KIT_HOT static void fx_volume(int t, int32_t *x)   /* the fader (and the meter) on a track's block */
{
    int i;
    int32_t g = vol_now[t], tg = vol_tgt[t];
    if (tg != vol_from[t]) {                    /* a new target: the glide to it takes VOL_BLOCKS blocks, any size */
        int32_t d = tg > g ? tg - g : g - tg;
        vol_from[t] = (uint16_t)tg;
        vol_step[t] = (uint16_t)(d / VOL_BLOCKS + 1);
    }
    if (g != tg) {                              /* gliding: a straight line across the block, sample by sample */
        int32_t s = vol_step[t], g1 = g < tg ? (tg - g > s ? g + s : tg) : (g - tg > s ? g - s : tg);
        int32_t acc = g << 5, dd = g1 - g;      /* Q14 << 5, KIT_BLOCK = 32 samples */
        for (i = 0; i < KIT_BLOCK; i++) { acc += dd; x[i] = (x[i] * (acc >> 9)) >> 10; }
        vol_now[t] = (uint16_t)g1;
    } else if (g != VOL_UNITY) {
        int32_t g10 = g >> 4;                   /* Q10: x * g10 stays in 32 bits for |x| < 2^20 (rule 8) */
        for (i = 0; i < KIT_BLOCK; i++) x[i] = (x[i] * g10) >> 10;
    }
    if (meters_on) {
        int32_t pk = meter_pk[t];
        for (i = 0; i < KIT_BLOCK; i += 4) { int32_t a = x[i] < 0 ? -x[i] : x[i]; if (a > pk) pk = a; }
        meter_pk[t] = pk;
    }
}

void kit__fx_mod(int t, int drive, int delay, int reverb)
{
    wheel_fx[t][0] = clamp32(drive, -127, 127);
    wheel_fx[t][1] = clamp32(delay, -127, 127);
    wheel_fx[t][2] = clamp32(reverb, -127, 127);
}

void kit_fx_bus(const kit_fx_t *f)
{
    uint32_t k;
    if (!f) return;
    k = kit__lock();
    bus = *f;
    bus.cho_type %= 3u;
    bus.dly_type %= 4u;
    kit__unlock(k);
}
void kit_fx_bus_of(kit_fx_t *f) { if (f) *f = bus; }

void kit_delay_tone(int tone)
{
    uint32_t k = kit__lock();
    delay_tone = (uint8_t)clamp32(tone, 0, 127);
    kit__unlock(k);
}

int kit_delay_tone_of(void) { return delay_tone; }

static int32_t wah_frequency(int x)
{
    /* 2 * sin(pi * Hz / 44100), Q15, across the lab's 250 Hz to 5.7 kHz sweep. */
    static const uint16_t coeff[] = {1167, 2178, 4062, 7567, 14043, 25701};
    int interval = x * 5 / 127, fraction = x * 5 % 127;
    return fraction ? coeff[interval] + (coeff[interval + 1] - coeff[interval]) * fraction / 127 : coeff[interval];
}

static uint32_t wobble_step(int x)
{
    /* Phase increments per 32 samples at 44.1 kHz, from the lab's 0.1 * 200^(0.25 + 0.6 * x). */
    static const uint32_t step[] = {1172003, 1743837, 2594677, 3860651, 5744308, 8547025, 12717222, 18922107, 28154430};
    int interval = x * 8 / 127, fraction = x * 8 % 127;
    return fraction ? step[interval] + (step[interval + 1] - step[interval]) * fraction / 127 : step[interval];
}

void kit_perform_fx(int t, int pair, int x, int y)
{
    uint32_t k = kit__lock();
    int same_wah = perform.wah_frequency && perform.track == t && pair == KIT_PERFORM_WAH;
    int same_space = perform.track == t && pair == KIT_PERFORM_SPACE &&
                     (perform.space_mix || perform.space_target);
    int keep_wobble = perform.wobble_depth && perform.track == t && pair == KIT_PERFORM_WOBBLE && y >= 2;
    int32_t old_wah_frequency = perform.wah_frequency, old_wah_damping = perform.wah_damping;
    x = (int)clamp32(x, 0, 127);
    y = (int)clamp32(y, 0, 127);
    perform.track = -1;
    perform.drive = perform.crush = perform.delay = perform.reverb = perform.dub = 0;
    perform.wah_frequency = 0;
    perform.wobble_depth = 0;
    if (!same_wah && !keep_wobble) {
        perform.wah_mix = perform.wah_target = 0;
        perform.filter_low = perform.filter_band = 0;
    }
    if (!same_space) {
        perform.space_lp = perform.space_mix = perform.space_target = 0;
        perform.space_current = perform.space_darkness = 0;
    }
    if (!keep_wobble) perform.wobble_phase = 0;
    if (t >= 0 && t < KIT_NTRACKS && pair >= 0 && pair < KIT_NPERFORM_FX) {
        if (pair == KIT_PERFORM_DIRT && (x || y)) {
            perform.drive = (uint8_t)x;
            perform.crush = (uint8_t)y;
            perform.track = t;
        } else if (x >= 2 && pair == KIT_PERFORM_DUB) {
            perform.delay = (uint8_t)(x * 4 / 5);
            perform.dub = 1;
            perform.time = (uint8_t)y;
            perform.track = t;
        } else if (x >= 2 && pair == KIT_PERFORM_SPACE) {
            perform.reverb = (uint8_t)x;
            perform.space_darkness = (uint8_t)(y * 85 / 100);
            perform.space_target = 32768;
            perform.track = t;
        } else if (same_space && pair == KIT_PERFORM_SPACE) {
            perform.space_target = 0;
            perform.track = t;
        } else if (x >= 2 && pair == KIT_PERFORM_WAH) {
            int32_t q = 256 + y * 3507 / 127;
            perform.wah_frequency = wah_frequency(x);
            perform.wah_damping = (32768 * 256) / q;
            perform.wah_target = 32768;
            perform.track = t;
        } else if (same_wah && pair == KIT_PERFORM_WAH) {
            perform.wah_frequency = old_wah_frequency;
            perform.wah_damping = old_wah_damping;
            perform.wah_target = 0;
            perform.track = t;
        } else if (y >= 2 && pair == KIT_PERFORM_WOBBLE) {
            perform.wobble_step = wobble_step(x);
            perform.wobble_depth = (uint8_t)y;
            perform.track = t;
        }
    }
    kit__unlock(k);
}

static int32_t delay_samples(int time)
{
    uint32_t ms = 10u + (uint32_t)time * time * 1390u / 16129u;
    if (bus.dly_type == 3u) ms = 31u + ms / 10u;
    return clamp32((int32_t)(ms * 441u / 10u), 2, (int32_t)DLY_LEN - 4);
}

int kit_delay_ms_of(void) { return (delay_samples(bus.dly_time) * 10 + 220) / 441; }
int kit_delay_time_for(int ms)
{
    int v, best = 0, bd = 0x7FFFFFFF;
    for (v = 0; v < 128; v++) {
        int d = (delay_samples(v) * 10 + 220) / 441 - ms;
        if (d < 0) d = -d;
        if (d < bd) { bd = d; best = v; }
    }
    return best;
}

static int32_t tone_coefficient(int tone)
{
    /* Q15 one-pole coefficients at 400, 800, 1600, 3200, 6400 and 12800 Hz. */
    static const int16_t coefficients[] = { 1815, 3530, 6680, 11998, 19602, 27478 };
    int octave = tone * 5 / 126;
    int fraction = tone * 5 % 126;
    int32_t lower = coefficients[octave];
    return fraction ? lower + (coefficients[octave + 1] - lower) * fraction / 126 : lower;
}

void kit_track_dirt(int t, const kit_dirt_t *f)
{
    uint32_t k;
    if (!f || t < 0 || t >= KIT_NTRACKS) return;
    k = kit__lock();
    if (!dirt[t].darkness || dirt[t].dry == 127) dirt[t].lp = 0;
    dirt[t].crush = (uint8_t)clamp32(f->crush, 0, 127);
    dirt[t].darkness = (uint8_t)(127 - clamp32(f->tone, 0, 127));
    dirt[t].dry = (uint8_t)(127 - clamp32(f->mix, 0, 127));
    kit__unlock(k);
}

void kit_track_dirt_of(int t, kit_dirt_t *f)
{
    if (!f || t < 0 || t >= KIT_NTRACKS) return;
    *f = (kit_dirt_t){dirt[t].crush, (uint8_t)(127 - dirt[t].darkness), (uint8_t)(127 - dirt[t].dry)};
}

int kit__fx_sends(int t)
{
    return t >= 0 && t < KIT_NTRACKS &&
           (snd[t][0] | snd[t][1] | snd[t][2] | snd[t][3] | dirt[t].crush | dirt[t].darkness |
            wheel_fx[t][0] | wheel_fx[t][1] | wheel_fx[t][2] | (perform.track == t) |
            (vol_tgt[t] != VOL_UNITY) | (vol_now[t] != VOL_UNITY) | meters_on |   /* API 57: the fader, the meter */
            pan_tgt[t] | pan_now[t] |                                            /* API 58: the pan */
            (mf_cut[t] != KIT_MIX_FILTER_OPEN));                                 /* API 80: the mix filter */
}

void kit__fx_begin(void)                        /* a block: the buses' inputs empty */
{
    int i;
    for (i = 0; i < KIT_BLOCK; i++) cho_in[i] = dly_in[i] = rev_in[i] = 0;
    if (side_used) { for (i = 0; i < KIT_BLOCK; i++) side[i] = nul[i] = 0; side_used = 0; }
}

static inline int32_t fx_drive(int32_t x, int32_t gain)
{
    int32_t u = clamp32((x >> 4) * gain >> 4, -49152, 49152);
    int32_t u2 = ((u >> 1) * (u >> 1)) >> 13;
    int32_t u3 = ((u2 >> 1) * (u >> 1)) >> 13;
    return clamp32(u - u3 * 4 / 27, -32767, 32767);
}

int kit_dirt_bits(int crush) { return 16 - (clamp32(crush, 0, 127) * 13 + 63) / 127; }

static inline int32_t dirt_shape(int32_t in, int32_t gain, int32_t mask)
{
    int32_t out = gain ? fx_drive(in, gain) : in;
    if (mask) {
        int32_t magnitude = out < 0 ? -out : out;
        magnitude = (magnitude + ((mask + 1) >> 1)) & ~mask;
        out = clamp32(out < 0 ? -magnitude : magnitude, -32767, 32767);
    }
    return out;
}

int32_t kit_track_dirt_curve(int t, int32_t sample)
{
    int32_t wet, gain, mask, shaped;
    sample = clamp32(sample, -32767, 32767);
    if (t < 0 || t >= KIT_NTRACKS) return sample;
    wet = (127 - dirt[t].dry) * 32768 / 127;
    gain = snd[t][0] ? 256 + snd[t][0] * 8 : 0;
    mask = (1 << (16 - kit_dirt_bits(dirt[t].crush))) - 1;
    shaped = dirt_shape(sample, gain, mask);
    return sample + mulq15(shaped - sample, wet);
}

static void fx_dirt_block(int t, int32_t *x, int32_t drive, int32_t crush, int32_t darkness)
{
    int32_t wet = (127 - dirt[t].dry) * 32768 / 127;
    int32_t gain = drive ? 256 + drive * 8 : 0;
    int32_t mask = (1 << (16 - kit_dirt_bits(crush))) - 1;
    int32_t tone = darkness ? tone_coefficient(127 - darkness) : 0;
    int i;
    if (!wet) return;
    for (i = 0; i < KIT_BLOCK; i++) {
        int32_t dry = x[i], shaped = dirt_shape(dry, gain, mask);
        if (tone) {
            dirt[t].lp += mulq15(shaped - dirt[t].lp, tone);
            if (!shaped && dirt[t].lp >= -9 && dirt[t].lp <= 9) dirt[t].lp = 0;
            shaped = dirt[t].lp;
        }
        x[i] = dry + mulq15(shaped - dry, wet);
    }
}

static void fx_perform_filter(int32_t *x, int32_t coefficient, int32_t damping, int32_t lowpass_mix)
{
    int32_t low = perform.filter_low, band = perform.filter_band;
    int i;
    for (i = 0; i < KIT_BLOCK; i++) {
        int32_t high;
        low = clamp32(low + mulq15(band, coefficient), -65535, 65535);
        high = clamp32(x[i], -65535, 65535) - low - mulq15(band, damping);
        band = clamp32(band + mulq15(high, coefficient), -65535, 65535);
        if (!x[i] && low >= -16 && low <= 16 && band >= -16 && band <= 16) low = band = 0;
        x[i] = lowpass_mix ? x[i] + mulq15(low - x[i], lowpass_mix) : mulq15(band, damping);
    }
    perform.filter_low = low;
    perform.filter_band = band;
}

static void fx_wah_block(int32_t *x)
{
    /* Fade the bypass crossing across 512 samples (about 12 ms at 44.1 kHz). */
    enum { WAH_FADE_STEP = 64 };
    int32_t low = perform.filter_low, band = perform.filter_band, mix = perform.wah_mix;
    int i;
    for (i = 0; i < KIT_BLOCK; i++) {
        int32_t dry = x[i], high;
        low = clamp32(low + mulq15(band, perform.wah_frequency), -65535, 65535);
        high = clamp32(dry, -65535, 65535) - low - mulq15(band, perform.wah_damping);
        band = clamp32(band + mulq15(high, perform.wah_frequency), -65535, 65535);
        mix += clamp32(perform.wah_target - mix, -WAH_FADE_STEP, WAH_FADE_STEP);
        x[i] = dry + mulq15(mulq15(band, perform.wah_damping) - dry, mix);
    }
    perform.filter_low = low;
    perform.filter_band = band;
    perform.wah_mix = mix;
}

static void fx_space_block(int32_t *x)
{
    int32_t low = perform.space_lp, mix = perform.space_mix;
    int target = perform.space_darkness;
    int current = perform.space_current;
    int32_t tone;
    int i;
    if (current < target) current += target - current > 2 ? 2 : target - current;
    else if (current > target) current -= current - target > 2 ? 2 : current - target;
    tone = current ? tone_coefficient(127 - current) : 0;
    for (i = 0; i < KIT_BLOCK; i++) {
        int32_t dry = x[i];
        if (tone) low += mulq15(dry - low, tone);
        else low = dry;
        mix += clamp32(perform.space_target - mix, -256, 256);
        x[i] = dry + mulq15(low - dry, mix);
    }
    perform.space_current = (uint8_t)current;
    perform.space_lp = low;
    perform.space_mix = mix;
}

static void fx_wobble_block(int32_t *x)
{
    int32_t lfo = tri(perform.wobble_phase);
    int32_t depth = perform.wobble_depth * 32768 / 127;
    /* Shape the triangle toward a sine; low-pass sweeps roughly 200–3800 Hz at maximum depth. */
    int32_t magnitude = lfo < 0 ? -lfo : lfo;
    int32_t smooth = lfo + mulq15(lfo, 32768 - magnitude);
    int32_t coefficient = 9500 + mulq15(mulq15(smooth, depth), 8566);
    fx_perform_filter(x, coefficient, 32768, depth);
    perform.wobble_phase += perform.wobble_step;
}

/* track t's block x (Q15, KIT_BLOCK samples): its DRIVE (fmini-1's DIST: a soft clip, its tone darker as it drives
 * harder), into the mix, and its sends into the buses */
KIT_HOT void kit__fx_track(int t, int32_t *x, int32_t *mix)
{
    int i;
    int32_t d = snd[t][0], c = snd[t][1] * 258, l = snd[t][2], r = snd[t][3];
    int32_t crush = dirt[t].crush, darkness = dirt[t].darkness;
    if (wheel_fx[t][0] | wheel_fx[t][1] | wheel_fx[t][2]) {
        d = clamp32(d + wheel_fx[t][0], 0, 127);
        l = clamp32(l + wheel_fx[t][1], 0, 127);
        r = clamp32(r + wheel_fx[t][2], 0, 127);
    }
    if (perform.track == t) {
        if (perform.wah_frequency) fx_wah_block(x);
        if (perform.wobble_depth) fx_wobble_block(x);
        d = louder(d, perform.drive);
        l = louder(l, perform.delay);
        r = louder(r, perform.reverb);
        crush = louder(crush, perform.crush);
    }
    l *= 258;
    r *= 258;
    if (crush || darkness || dirt[t].dry) {
        fx_dirt_block(t, x, d, crush, darkness);
    } else if (d) {
        int32_t g = 256 + d * 8;                /* Q8: 1x .. 5x into the clip */
        for (i = 0; i < KIT_BLOCK; i++) x[i] = fx_drive(x[i], g);
    }
    if (perform.track == t && (perform.space_mix || perform.space_target)) fx_space_block(x);
    if (mf_cut[t] != KIT_MIX_FILTER_OPEN) fx_mix_filter(t, x);   /* API 80 (D-280) */
    fx_volume(t, x);                            /* the fader: after DRIVE, before the sends (API 57) */
    if (pan_tgt[t] | pan_now[t]) { fx_pan(t, x, mix); mix = nul; }   /* panned: into mix and side; the sends as before */
    if (c && r && !l) {             /* The chorus + room path used by several factory patches. */
        for (i = 0; i < KIT_BLOCK; i++) {
            int32_t sample = x[i];
            mix[i] += sample;
            cho_in[i] += mulq15(sample, c);
            rev_in[i] += mulq15(sample, r);
        }
    } else {
        for (i = 0; i < KIT_BLOCK; i++) {
            int32_t sample = x[i];
            mix[i] += sample;
            if (c) cho_in[i] += mulq15(sample, c);
            if (l) dly_in[i] += mulq15(sample, l);
            if (r) rev_in[i] += mulq15(sample, r);
        }
    }
    if (perform.track == t && !perform.wah_target && !perform.wah_mix &&
        !perform.space_target && !perform.space_mix && !perform.drive && !perform.crush &&
        !perform.delay && !perform.reverb && !perform.wobble_depth)
        perform.track = -1;
}

int32_t *kit__fx_rev_in(void) { return rev_in; }
int32_t *kit__fx_dly_in(void) { return dly_in; }   /* API 47: the drums' delay sends */

static int any(const int32_t *b)
{
    int i;
    for (i = 0; i < KIT_BLOCK; i += 4)
        if (b[i] | b[i + 1] | b[i + 2] | b[i + 3]) return 1;
    return 0;
}

static int32_t cho_tap(uint32_t wp, int32_t r)  /* Q8 samples back, between two */
{
    uint32_t ri = (uint32_t)r >> 8;
    int32_t f = r & 255, c0 = cho_buf[(wp - ri) & (CHO_LEN - 1u)], c1 = cho_buf[(wp - ri - 1u) & (CHO_LEN - 1u)];
    return (c0 + (((c1 - c0) * f) >> 8)) * 2;
}
static int32_t dly_at(uint32_t w, uint32_t available, uint32_t d)
{
    return d <= available ? dly_buf[(w - d) & (DLY_LEN - 1u)] : 0;
}

/* the chorus and the delay into mix (the reverb is synth.c's, on kit__fx_rev_in) */
KIT_HOT void kit__fx_buses(int32_t *mix)
{
    int i;
    int cho = any(cho_in);
    if (cho || fx.cho_left) {                     /* CHORUS: fmini-1's three types, summed to one side */
        uint32_t ty = bus.cho_type, rate = bus.cho_rate > 127 ? 127u : bus.cho_rate;
        uint32_t cinc = 1460u + rate * rate * 9u;        /* ~0.03 .. 3.3 Hz */
        int32_t sw = (int32_t)clamp32((int32_t)(6400000u / (cinc / 32u + 1u)), 2, 137) * 3 * bus.cho_depth / 60;
        int32_t d = ty == 0u ? (sw * 3) >> 2 : ty == 1u ? sw >> 1 : (sw * 5) >> 3, kc = ty == 0u ? 14500 : ty == 1u ? 21500 : 26000;
        int loud = cho;
        uint32_t wp = fx.cho_w, phase = fx.cho_ph;
        int32_t low = fx.cho_lp;
        for (i = 0; i < KIT_BLOCK; i++, wp++) {
            int32_t y;
            cho_buf[wp & (CHO_LEN - 1u)] = (int16_t)clamp32(cho_in[i] >> 1, -32768, 32767);
            phase += cinc;
            if (ty == 0u)                       /* STEREO (Boss CE-2): one line ~6.8 ms, the right a quarter later */
                y = (cho_tap(wp, (300 << 8) + (((tri(phase) + 32768) * d) >> 8))
                     + cho_tap(wp, (300 << 8) + (((tri(phase + 0x40000000u) + 32768) * d) >> 8))) >> 1;
            else if (ty == 1u) {                /* JUNO: two sides in opposite phase about 3.4 ms */
                int32_t a = tri(phase) + 32768;
                y = (cho_tap(wp, (150 << 8) + ((a * d) >> 8)) + cho_tap(wp, (150 << 8) + (((65535 - a) * d) >> 8))) >> 1;
            } else                              /* MULTI: four voices 9.5 .. 17 ms in quadrature */
                y = (cho_tap(wp, (500 << 8) + (((tri(phase) + 32768) * d) >> 8))
                     + cho_tap(wp, (640 << 8) + (((tri(phase + 0x40000000u) + 32768) * d) >> 8))
                     + cho_tap(wp, (420 << 8) + (((tri(phase + 0x80000000u) + 32768) * d) >> 8))
                     + cho_tap(wp, (760 << 8) + (((tri(phase + 0xC0000000u) + 32768) * d) >> 8))) >> 2;
            low += mulq15(y - low, kc);
            mix[i] += low;
            loud |= (uint32_t)low + 8u > 16u;  /* outside [-8, 8] */
        }
        fx.cho_left = loud ? CHO_LEN : fx.cho_left > KIT_BLOCK ? fx.cho_left - KIT_BLOCK : 0;
        fx.cho_w = wp;
        fx.cho_ph = phase;
        fx.cho_lp = fx.cho_left ? low : 0;
    }
    if (fx.dly_left || any(dly_in)) {             /* DELAY: ANALOG, DIGITAL, TAPE, SLAP (fmini-1's, mono) */
        uint32_t ty = bus.dly_type;
        int32_t tgt, fb = (bus.dly_fb > 120 ? 120 : bus.dly_fb) * 230, dmix = bus.dly_mix * 258, kc, loud = 0;
        int time = bus.dly_time;
        int edited_tone = delay_tone < 127;
        if (perform.dub) {
            fb = louder(fb, 70 * 230);
            time = ty == 3u ? perform.time : perform.time * 93 / 127;
        }
        if (ty == 3u) fb /= 3;                    /* SLAP: one short echo, a repeat or two */
        tgt = delay_samples(time) << 8;
        if (!fx.dly_left) { fx.dly_start = fx.dly_w; fx.dly_lp = fx.dly_hp = 0; fx.dl_q = tgt; }
        int32_t slew = clamp32(tgt - fx.dl_q, -2048, 2048);
        /* Distribute the same block slew across individual samples to keep the tape bend continuous. */
        int32_t delay_pos = fx.dl_q * KIT_BLOCK;
        uint32_t w = fx.dly_w, start = fx.dly_start, phase = fx.dly_ph;
        int32_t low = fx.dly_lp, high = fx.dly_hp;
        kc = ty == 1u ? 26000 : ty == 2u ? 14000 : 11500;  /* the loop's low-pass: DIGITAL ~11 kHz, TAPE ~3.4, ANALOG ~2.6 */
        if (edited_tone) kc = tone_coefficient(delay_tone);
        for (i = 0; i < KIT_BLOCK; i++, w++) {
            delay_pos += slew;
            uint32_t dq = (uint32_t)delay_pos / KIT_BLOCK;
            if (ty == 0u || ty == 2u) {         /* ANALOG drifts, TAPE wows */
                phase += ty == 2u ? 6400u : 10700u;
                dq += (uint32_t)((tri(phase) * (ty == 2u ? 24 : 12)) >> 7);
            }
            uint32_t dd = dq >> 8, available = w - start;
            int32_t a = dly_at(w, available, dd), b = dly_at(w, available, dd + 1u);
            int32_t x = a + (((b - a) * (int32_t)(dq & 255u)) >> 8), source = dly_in[i];
            low += mulq15(x - low, kc);
            int32_t in = (source >> 1) + mulq15(low, fb);
            if (ty == 2u) { high += (in - high) >> 6; in -= high; }   /* TAPE's low cut */
            if (ty != 1u) in = in > 24000 ? 24000 + ((in - 24000) >> 2) : in < -24000 ? -24000 + ((in + 24000) >> 2) : in;
            dly_buf[w & (DLY_LEN - 1u)] = (int16_t)clamp32(in, -32768, 32767);
            mix[i] += mulq15((edited_tone ? low : x) * 2, dmix);
            loud |= ((uint32_t)x + 8u > 16u) | (source != 0);
        }
        fx.dly_w = w;
        fx.dly_ph = phase;
        fx.dly_lp = low;
        fx.dly_hp = high;
        fx.dl_q += slew;
        /* on while there is sound, and one line's length after it (an echo may still be on its way) */
        fx.dly_left = loud ? (uint32_t)(fx.dl_q >> 8) + 2u * KIT_BLOCK : fx.dly_left > KIT_BLOCK ? fx.dly_left - KIT_BLOCK : 0;
    }
}

/* D-273, D-286: the reverb's four voicings, one network at half rate. The caller lends the classic tank's 2,966
 * samples. Four allpasses diffuse the input before eight unequal lines; a Householder reflection mixes their damped
 * returns, and the taps sum with alternating signs so the late tail stays diffuse. A voicing sets the lines' and the
 * diffusers' lengths (each set fits the 2,966 samples), the diffusers' gain and the decay's range over SIZE:
 *   ROOM: short lines, a quick dense build and a short tail.
 *   PLATE: middle lines and strong diffusion: dense from the first ms, bright (the page's DAMP is low).
 *   HALL: Codex's voicing, the owner's choice (2026-12-13): long lines, a slower build, the longest tail.
 *   SPRING: near-equal lines and short, strong diffusers: the twang and flutter of a spring tank. */
enum { FDN_LINES = 8, FDN_DIFFUSERS = 4 };
typedef struct {
    uint16_t length[FDN_LINES], diffuse[FDN_DIFFUSERS];
    uint16_t gain;                              /* the diffusers' gain, Q15 */
    uint16_t rt_min, rt_span;                   /* the decay (RT60, ms) at SIZE 0 and its rise to SIZE 127 */
    uint8_t depth;                              /* each line's length swings by up to this many samples (the owner's
                                                 * "metallic", 2026-12-17: a fixed line rings, a moving one does not) */
} fdn_voice_t;
static const fdn_voice_t FDN_VOICE[4] = {
    { { 89, 107, 127, 139, 163, 181, 199, 223 }, { 29, 41, 67, 97 }, 16384, 200, 1300, 16 },          /* ROOM */
    { { 149, 173, 199, 229, 257, 281, 307, 337 }, { 37, 61, 113, 173 }, 22938, 600, 3000, 24 },       /* PLATE */
    { { 181, 227, 257, 283, 331, 349, 397, 443 }, { 47, 83, 149, 219 }, 16384, 400, 4000, 24 },       /* HALL */
    { { 211, 223, 239, 251, 263, 277, 293, 307 }, { 11, 13, 17, 19 }, 24576, 500, 2000, 10 },         /* SPRING */
};
static struct {
    const fdn_voice_t *v;
    int32_t low[FDN_LINES];
    uint16_t at[FDN_LINES], ap[FDN_DIFFUSERS], feedback[FDN_LINES], base[FDN_LINES], dbase[FDN_DIFFUSERS];
    uint32_t phase[FDN_LINES];
} fdn KIT_BIG;
/* the lines' slow sweeps: about 0.6 .. 1.1 Hz at 22 050 Hz, each its own, so they never line up */
static const uint32_t FDN_RATE[FDN_LINES] = { 116900, 132400, 147100, 160300, 175900, 189200, 203600, 219000 };

void kit__fdn_voice(int type)
{
    int i, at = 0;
    fdn.v = &FDN_VOICE[type & 3];
    for (i = 0; i < FDN_LINES; ++i) fdn.base[i] = (uint16_t)at, at += fdn.v->length[i];
    for (i = 0; i < FDN_DIFFUSERS; ++i) fdn.dbase[i] = (uint16_t)at, at += fdn.v->diffuse[i];
}

int kit__fdn_tail_ms(int size) { return fdn.v->rt_min + size * fdn.v->rt_span / 127; }

void kit__fdn_shape(int ms)
{
    int i;
    for (i = 0; i < FDN_LINES; ++i) {
        /* (1-x/2)/(1+x/2) for exp(-x), with x = ln(1000) * delay / RT60. */
        int x = (int)fdn.v->length[i] * 5132 / ms;
        fdn.feedback[i] = (uint16_t)((16384 - x) * 32768 / (16384 + x));
    }
}

void kit__fdn_clear(void)
{
    int i;
    for (i = 0; i < FDN_LINES; ++i) fdn.at[i] = 0, fdn.low[i] = 0, fdn.phase[i] = (uint32_t)i << 29;
    for (i = 0; i < FDN_DIFFUSERS; ++i) fdn.ap[i] = 0;
}

static inline int32_t fdn_q15(int32_t value)
{
    return value / 32768;    /* truncate toward zero so the final samples die away */
}

static inline int16_t fdn_clip(int32_t sample)
{
    return sample > 32767 ? 32767 : sample < -32767 ? -32767 : (int16_t)sample;
}

int32_t kit__fdn_tick(int16_t *memory, int32_t input, int32_t damping)
{
    const fdn_voice_t *v = fdn.v;
    int i;
    int32_t sum = 0, taps = 0, g = v->gain;
    int16_t *write[FDN_LINES];
    input = fdn_clip(input);
    for (i = 0; i < FDN_DIFFUSERS; ++i) {
        unsigned at = fdn.ap[i];
        int16_t *cell = &memory[fdn.dbase[i] + at];
        int32_t delayed = *cell;
        int32_t next = input + fdn_q15(delayed * g);
        *cell = fdn_clip(next);
        input = delayed - fdn_q15(next * g);
        fdn.ap[i] = at + 1u < v->diffuse[i] ? at + 1u : 0;
    }
    for (i = 0; i < FDN_LINES; ++i) {
        unsigned at = fdn.at[i], len = v->length[i], tri, off, k, r0, r1;
        int16_t *line = &memory[fdn.base[i]];
        int32_t delayed;
        write[i] = &line[at];
        /* a triangle sweep shortens the line by 0..depth samples (Q8): read between two cells, linearly */
        fdn.phase[i] += FDN_RATE[i];
        tri = fdn.phase[i] >> 16; tri = tri < 32768u ? tri : 65535u - tri;
        off = (tri * v->depth) >> 7;                /* Q8 samples, 0 .. depth * 256 */
        k = off >> 8;
        r0 = at + k; r0 = r0 < len ? r0 : r0 - len;
        r1 = r0 + 1u; r1 = r1 < len ? r1 : 0;
        delayed = line[r0] + (((int32_t)line[r1] - line[r0]) * (int32_t)(off & 255u) >> 8);
        fdn.low[i] += fdn_q15((delayed - fdn.low[i]) * damping);
        sum += fdn.low[i];
        taps += i & 1 ? -delayed : delayed;
        fdn.at[i] = at + 1u < v->length[i] ? at + 1u : 0;
    }
    for (i = 0; i < FDN_LINES; ++i) {
        /* Clamp the reflected signal before multiplying by Q15. */
        int32_t reflected = fdn_clip(fdn.low[i] - sum / 4);
        int32_t injection = (i & 2 ? -input : input) / 2;
        *write[i] = fdn_clip(injection + fdn_q15(reflected * fdn.feedback[i]));
    }
    return taps / 2;
}
