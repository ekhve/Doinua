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
/* the buses' inputs, one set for each core (D-362): a track rendered on the second core adds its sends, its side and its
 * panned dry into the second set, which kit__fx_merge adds into the first once both cores are done (integer sums: the
 * same samples as one core) */
/* D-478: a render pass of KIT_RBLOCK samples, its tracks a control block (KIT_BLOCK) at a time; each core's tracks
 * write their sends from kit__fx_off[core] on, the buses read the first core's from kit__fx_off[0] */
typedef struct { int32_t cho[KIT_RBLOCK], dly[KIT_RBLOCK], rev[KIT_RBLOCK], side[KIT_RBLOCK]; uint8_t side_used; } fx_in_t;
static fx_in_t fx_in[2];
int kit__fx_off[2];
#define IN_OFF(in) kit__fx_off[(in) - fx_in]
#define cho_in (fx_in[0].cho + kit__fx_off[0])
#define dly_in (fx_in[0].dly + kit__fx_off[0])

static inline __attribute__((always_inline)) int32_t clamp32(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static int32_t louder(int32_t a, int32_t b) { return a > b ? a : b; }
/* a * b / 32768, rounded (b <= 32768: 32-bit, rule 8). Rounded, not floored: a loop's last -1 dies out instead of
 * going round for ever (a floor rounds every small negative down) */
KIT_HOT static int32_t mulq15(int32_t a, int32_t b) { return (a >> 15) * b + (((a & 32767) * b + 16384) >> 15); }
static inline __attribute__((always_inline)) int32_t tri(uint32_t ph) { int32_t t = (int32_t)(ph >> 16) - 32768; return (t < 0 ? -t : t) * 2 - 32768; }   /* -32768..32767 */

void kit_track_sends(int t, int drive, int chorus, int delay, int reverb)
{
    uint32_t k;
    if (t < 0 || t >= KIT_NTRACKS) return;
    if (reverb > 0) (void)kit__sloop_init();   /* D-289: the reverb's SRAM proved before its first send */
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
static volatile uint16_t vol_tgt[KIT_NTRACKS] = { [0 ... KIT_NTRACKS - 1] = VOL_UNITY };   /* (every track, D-296) */
static uint16_t vol_now[KIT_NTRACKS] = { [0 ... KIT_NTRACKS - 1] = VOL_UNITY };
static uint16_t vol_from[KIT_NTRACKS] = { [0 ... KIT_NTRACKS - 1] = VOL_UNITY }, vol_step[KIT_NTRACKS];
static int8_t vol_db[KIT_NTRACKS];
static uint16_t vol_usr[KIT_NTRACKS] = { [0 ... KIT_NTRACKS - 1] = VOL_UNITY };   /* the fader as set (DUCK rides on it) */
static volatile uint8_t dk_depth[KIT_NTRACKS], dk_from[KIT_NTRACKS], dk_key[KIT_NTRACKS];
static volatile uint16_t dk_env[KIT_NTRACKS];
static volatile uint8_t meters_on;
static volatile int32_t meter_pk[KIT_NTRACKS];

void kit_track_volume(int t, int db)
{
    if (t < 0 || t >= KIT_NTRACKS) return;
    if (db < KIT_VOL_MIN) db = KIT_VOL_OFF;
    if (db > KIT_VOL_MAX) db = KIT_VOL_MAX;
    vol_db[t] = (int8_t)db;
    vol_usr[t] = db == KIT_VOL_OFF ? 0 : VOL_Q14[db - KIT_VOL_MIN];
    if (!dk_depth[t]) vol_tgt[t] = vol_usr[t];  /* ducking: kit__duck_block sets the target from it */
}
/* API 96 (D-340): DUCK, a track pushed down when another plays (side-chain). A note on the FROM track (on a drums
 * track, the KEY's note, or any) starts it: the fader's target dips by DEPTH (100: -20 dB) and comes back with a
 * ~95 ms time constant. It rides the fader (its 8-block glide is the attack), so the track's sends and per-key drum
 * sends dip with it, and it costs a few operations a block a ducking track, nothing on the samples. */
void kit_track_duck(int t, int depth, int from, int key)
{
    if (t < 0 || t >= KIT_NTRACKS) return;
    if (depth < 0) depth = 0;
    if (depth > 100) depth = 100;
    dk_from[t] = (uint8_t)(from >= 0 && from < KIT_NTRACKS && from != t ? from : t);
    dk_key[t] = (uint8_t)(key >= 0 && key < 128 ? key : KIT_DUCK_ANY);
    dk_depth[t] = (uint8_t)(dk_from[t] == t ? 0 : depth);
    if (!dk_depth[t]) { dk_env[t] = 0; vol_tgt[t] = vol_usr[t]; }
}
int kit_track_duck_of(int t, int *from, int *key)
{
    if (t < 0 || t >= KIT_NTRACKS) return 0;
    if (from) *from = dk_from[t] == t ? -1 : dk_from[t];
    if (key) *key = dk_key[t] == KIT_DUCK_ANY ? -1 : dk_key[t];
    return dk_depth[t];
}
void kit__duck_hit(int src, int note)           /* a note starts on track src */
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++)
        if (dk_depth[t] && dk_from[t] == src && (dk_key[t] == KIT_DUCK_ANY || dk_key[t] == note)) dk_env[t] = 32767;
}
void kit__duck_block(void)                      /* once a block, before the tracks: the ducking tracks' targets */
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) {
        int32_t e = dk_env[t], g;
        if (!dk_depth[t]) continue;
        g = 32767 - ((e * (dk_depth[t] * 295)) >> 15);   /* 100: 0.1, -20 dB; e * 29500 < 2^31 (rule 8) */
        vol_tgt[t] = (uint16_t)((vol_usr[t] * g) >> 15);
        dk_env[t] = (uint16_t)(e - (e >> 7) - (e > 0));   /* ~95 ms back */
    }
}
/* API 58 (D-190): pan as a balance. pan_now glides to pan_tgt PAN_STEP a block (100 steps: 25 blocks, ~18 ms); a
 * panned track adds (gl + gr) / 2 of itself to the mix and (gl - gr) / 2 to side, so L = mix + side, R = mix - side */
#define PAN_STEP 4
static int8_t pan_tgt[KIT_NTRACKS], pan_now[KIT_NTRACKS];
void kit_track_pan(int t, int pan)
{
    if (t < 0 || t >= KIT_NTRACKS) return;
    pan_tgt[t] = (int8_t)(pan < KIT_PAN_MIN ? KIT_PAN_MIN : pan > KIT_PAN_MAX ? KIT_PAN_MAX : pan);
}
int kit_track_pan_of(int t) { return t >= 0 && t < KIT_NTRACKS ? pan_tgt[t] : 0; }

/* API 80 (D-280): the mix filter, a state-variable low-pass (as PERFORM's), its corner gliding a quarter of the way a block */
static uint8_t mf_cut[KIT_NTRACKS] = { [0 ... KIT_NTRACKS - 1] = KIT_MIX_FILTER_OPEN };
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
/* The band state is clamped to +/-65535 after each step, and both
 * coefficients are at most 32768. The product plus the Q15 rounding
 * bias fits int32_t. The high-pass residual still needs mulq15. */
static inline __attribute__((always_inline)) int32_t band_gain(int32_t band, int32_t gain)
{
    return (band * gain + 16384) >> 15;
}

/* the state-variable low-pass on a block, from its state (*lowp, *bandp) at coefficient c */
static void fx_svf(int32_t *x, int32_t *lowp, int32_t *bandp, int32_t c, int32_t damping)
{
    int32_t low = *lowp, band = *bandp;
    int i;
    for (i = 0; i < KIT_BLOCK; i++) {
        int32_t high;
        low = clamp32(low + band_gain(band, c), -65535, 65535);
        high = clamp32(x[i], -65535, 65535) - low - band_gain(band, damping);
        band = clamp32(band + mulq15(high, c), -65535, 65535);
        if (!x[i] && low >= -16 && low <= 16 && band >= -16 && band <= 16) low = band = 0;
        x[i] = low;
    }
    *lowp = low;
    *bandp = band;
}
static int32_t mf_damping(int t) { return (32768 * 256) / (256 + mf_res[t] * 3507 / 127); }
static void fx_mix_filter(int t, int32_t *x)
{
    mf_now[t] += (mf_table(MF_COEF, mf_cut[t]) - mf_now[t]) / 4;
    fx_svf(x, &mf_low[t], &mf_band[t], mf_now[t], mf_damping(t));
}
static int32_t pan_gl(int p) { return p > 0 ? ((KIT_PAN_MAX - p) << 10) / KIT_PAN_MAX : 1024; }   /* Q10 */
static int32_t pan_gr(int p) { return p < 0 ? ((KIT_PAN_MAX + p) << 10) / KIT_PAN_MAX : 1024; }
static int pan_glide(int t)                     /* the pan a block on, towards its target: where it was */
{
    int p0 = pan_now[t], p1 = pan_tgt[t];
    if (p1 > p0 + PAN_STEP) p1 = p0 + PAN_STEP;
    if (p1 < p0 - PAN_STEP) p1 = p0 - PAN_STEP;
    pan_now[t] = (int8_t)p1;
    return p0;
}
KIT_HOT static void fx_pan(int t, const int32_t *x, int32_t *mix, fx_in_t *in)
{
    int i, p0 = pan_glide(t), p1 = pan_now[t];
    int32_t m0, s0, m1, s1, ma, sa, *side = in->side + IN_OFF(in);
    m0 = (pan_gl(p0) + pan_gr(p0)) >> 1; s0 = (pan_gl(p0) - pan_gr(p0)) >> 1;
    /* D-463: once the glide settles, both Q10 gains hold for the block. */
    if (p0 == p1) {
        for (i = 0; i < KIT_BLOCK; i++) {
            mix[i] += (x[i] * m0) >> 10;
            side[i] += (x[i] * s0) >> 10;
        }
        in->side_used = 1;
        return;
    }
    m1 = (pan_gl(p1) + pan_gr(p1)) >> 1; s1 = (pan_gl(p1) - pan_gr(p1)) >> 1;
    ma = m0 << 5; sa = s0 * 32;                 /* Q10 << 5: a straight line across the 32 samples */
    for (i = 0; i < KIT_BLOCK; i++) {
        ma += m1 - m0; sa += s1 - s0;
        mix[i] += (x[i] * (ma >> 5)) >> 10;     /* |x| < 2^20: stays in 32 bits (rule 8) */
        side[i] += (x[i] * (sa >> 5)) >> 10;
    }
    in->side_used = 1;
}
/* Read the upcoming fader ramp without advancing it. The track render
 * advances it once, after all voices have contributed to the block. */
static inline void fader_ramp(int t, int *gain, int *step)
{
    int g = vol_now[t], target = vol_tgt[t];
    int distance = target > g ? target - g : g - target;
    int amount = target != vol_from[t] ? distance / VOL_BLOCKS + 1 : vol_step[t];
    if (amount > distance) amount = distance;
    *gain = g * KIT_BLOCK;
    *step = target < g ? -amount : amount;
}
void kit__fx_pad_send_ramp(int t, int *gain, int *step) { fader_ramp(t, gain, step); }

int32_t *volatile kit__side_dst[KIT_NTRACKS];   /* D-408: where a stereo engine adds its L-R this block (track_work sets it), and whether it did */
volatile uint8_t kit__side_got[KIT_NTRACKS];

/* A sample's or a sound's difference signal (L - R; D-408) folds out in mono. Narrow it toward either pan extreme
 * and follow the same fader glide as the dry track */
static void side_add(int t, const int32_t *diff, fx_in_t *in)
{
    int j, p = pan_now[t], gain, step;
    int balance = p > 0 ? pan_gl(p) : pan_gr(p);
    int32_t *side = in->side + IN_OFF(in);
    fader_ramp(t, &gain, &step);
    if (!step) {
        int scaled = ((gain >> 9) * balance) >> 10;
        for (j = 0; j < KIT_BLOCK; j++) side[j] += (diff[j] * scaled) >> 10;
        in->side_used = 1;
        return;
    }
    for (j = 0; j < KIT_BLOCK; j++) {
        gain += step;
        int scaled = ((gain >> 9) * balance) >> 10;
        side[j] += (diff[j] * scaled) >> 10;
    }
    in->side_used = 1;
}
/* D-428: a track whose own FX colour its sound (DRIVE, DIRT, the mix filter, PERFORM on it) keeps its side for
 * kit__fx_track, which takes it through them: the side follows the colouring FX's level, block by block, and the mix
 * filter itself. The mid, what the mono speaker plays, is the same samples as before */
static const int32_t *side_hold[2];
static int8_t side_hold_t[2] = { -1, -1 };
static int32_t sf_low[KIT_NTRACKS], sf_band[KIT_NTRACKS];   /* the side's own mix filter state */
static uint16_t sd_q[KIT_NTRACKS];              /* the side's level through the colouring FX, Q12, glided */
static int side_coloured(int t)
{
    return snd[t][0] | dirt[t].crush | dirt[t].darkness | (mf_cut[t] != KIT_MIX_FILTER_OPEN) | (perform.track == t);
}
void kit__track_side(int t, const int32_t *diff, int core)
{
    fx_in_t *in = &fx_in[core & 1];
    if (core >= 0 && side_coloured(t)) {        /* through the track's FX first (kit__fx_track, next) */
        side_hold[core & 1] = diff;
        side_hold_t[core & 1] = (int8_t)t;
        return;
    }
    side_add(t, diff, in);
}
static int32_t block_level(const int32_t *x)    /* the sum of |x| over a block: |x| < 2^20, 32 of them < 2^25 */
{
    int32_t a = 0;
    int i;
    for (i = 0; i < KIT_BLOCK; i++) a += x[i] < 0 ? -x[i] : x[i];
    return a;
}
void kit__sample_side(int t, const int32_t *diff) { kit__track_side(t, diff, -2); }   /* (the drums: the first core's) */
int32_t *kit__fx_side(void) { return fx_in[0].side_used ? fx_in[0].side : 0; }   /* (the pass's: from 0) */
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

static int32_t fader_next(int t, int32_t g, int32_t tg)   /* the gain at the end of this block (a new target: its glide) */
{
    int32_t s;
    if (tg != vol_from[t]) {                    /* a new target: the glide to it takes VOL_BLOCKS blocks, any size */
        int32_t d = tg > g ? tg - g : g - tg;
        vol_from[t] = (uint16_t)tg;
        vol_step[t] = (uint16_t)(d / VOL_BLOCKS + 1);
    }
    s = vol_step[t];
    return g < tg ? (tg - g > s ? g + s : tg) : (g - tg > s ? g - s : tg);
}
static void fx_volume_glide(int t) { vol_now[t] = (uint16_t)fader_next(t, vol_now[t], vol_tgt[t]); }   /* a silent block: the glide alone */
KIT_HOT static void fx_volume(int t, int32_t *x)   /* the fader (and the meter) on a track's block */
{
    int i;
    int32_t g = vol_now[t], tg = vol_tgt[t], g1 = fader_next(t, g, tg);
    if (g != tg) {                              /* gliding: a straight line across the block, sample by sample */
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
    int c;
    for (c = 0; c < 2; c++) {
        fx_in_t *in = &fx_in[c];
        for (i = 0; i < KIT_RBLOCK; i++) in->cho[i] = in->dly[i] = in->rev[i] = 0;
        if (in->side_used) { for (i = 0; i < KIT_RBLOCK; i++) in->side[i] = 0; in->side_used = 0; }
    }
}

void kit__fx_merge(void)                        /* D-362: the second core's sends and side into the first's */
{
    fx_in_t *a = &fx_in[0];
    const fx_in_t *b = &fx_in[1];
    int i;
    for (i = 0; i < KIT_RBLOCK; i++) {
        a->cho[i] += b->cho[i];
        a->dly[i] += b->dly[i];
        a->rev[i] += b->rev[i];
    }
    if (b->side_used) {
        for (i = 0; i < KIT_RBLOCK; i++) a->side[i] += b->side[i];
        a->side_used = 1;
    }
}

static inline __attribute__((always_inline)) int32_t fx_drive(int32_t x, int32_t gain)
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

KIT_SMALL int32_t kit_track_dirt_curve(int t, int32_t sample)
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
    int32_t lp = dirt[t].lp;
    for (i = 0; i < KIT_BLOCK; i++) {
        int32_t dry = x[i], shaped = dirt_shape(dry, gain, mask);
        if (tone) {
            lp += mulq15(shaped - lp, tone);
            if (!shaped && lp >= -9 && lp <= 9) lp = 0;
            shaped = lp;
        }
        x[i] = wet == 32768 ? shaped : dry + mulq15(shaped - dry, wet);
    }
    if (tone) dirt[t].lp = lp;
}

static void fx_perform_filter(int32_t *x, int32_t coefficient, int32_t damping, int32_t lowpass_mix)
{
    int32_t low = perform.filter_low, band = perform.filter_band;
    int i;
    for (i = 0; i < KIT_BLOCK; i++) {
        int32_t high;
        low = clamp32(low + band_gain(band, coefficient), -65535, 65535);
        high = clamp32(x[i], -65535, 65535) - low - band_gain(band, damping);
        band = clamp32(band + mulq15(high, coefficient), -65535, 65535);
        if (!x[i] && low >= -16 && low <= 16 && band >= -16 && band <= 16) low = band = 0;
        x[i] = lowpass_mix ? x[i] + mulq15(low - x[i], lowpass_mix) : band_gain(band, damping);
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
        low = clamp32(low + band_gain(band, perform.wah_frequency), -65535, 65535);
        high = clamp32(dry, -65535, 65535) - low - band_gain(band, perform.wah_damping);
        band = clamp32(band + mulq15(high, perform.wah_frequency), -65535, 65535);
        mix += clamp32(perform.wah_target - mix, -WAH_FADE_STEP, WAH_FADE_STEP);
        x[i] = dry + mulq15(band_gain(band, perform.wah_damping) - dry, mix);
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
static int any(const int32_t *b)
{
    int i;
    for (i = 0; i < KIT_BLOCK; i += 4)
        if (b[i] | b[i + 1] | b[i + 2] | b[i + 3]) return 1;
    return 0;
}

/* D-477: mulq15(sample, gain * 258) rounds (129*v + 8192) >> 14.
 * Split 129 into 128 + 1 and shift twice to avoid forming 129*v.
 * With |sample| < 2^20 and gain in 0..127, |v| < 2^27. Both sums
 * fit int32_t. Arithmetic shifts preserve rounding for negative v too. */
static inline __attribute__((always_inline)) int32_t send_gain(int32_t sample, int32_t gain)
{
    int32_t v = sample * gain;
    return (v + ((v + 8192) >> 7)) >> 7;
}

KIT_HOT void kit__fx_track(int t, int32_t *x, int32_t *mix, int core)
{
    int i;
    fx_in_t *in = &fx_in[core & 1];
    int32_t *cho = in->cho + IN_OFF(in), *dly = in->dly + IN_OFF(in), *rev = in->rev + IN_OFF(in);
    int32_t d = snd[t][0], c = snd[t][1], l = snd[t][2], r = snd[t][3];
    int32_t crush = dirt[t].crush, darkness = dirt[t].darkness;
    const int32_t *held = 0;
    int32_t pre = 0, sb[KIT_BLOCK];
    int coloured = 0;
    if (side_hold_t[core & 1] != t && perform.track != t && !mf_low[t] && !mf_band[t] && !dirt[t].lp) {
        /* #418: a silent block on a track whose effects hold nothing (a track resting or empty) adds only zeros: the
         * filter, DRIVE, CRUSH, the fader and the sends all keep 0 at 0. Only the glides move on, as below, so the
         * samples are the same as before */
        if (!any(x)) {
            if (mf_cut[t] != KIT_MIX_FILTER_OPEN) mf_now[t] += (mf_table(MF_COEF, mf_cut[t]) - mf_now[t]) / 4;
            else sf_low[t] = sf_band[t] = 0;
            sd_q[t] = 0;
            fx_volume_glide(t);
            if (pan_tgt[t] | pan_now[t]) { pan_glide(t); in->side_used = 1; }
            return;
        }
    }
    if (side_hold_t[core & 1] == t) {           /* D-428: this track's side, held for its FX */
        held = side_hold[core & 1];
        side_hold_t[core & 1] = -1;
        pre = block_level(x);
    }
    if (wheel_fx[t][0] | wheel_fx[t][1] | wheel_fx[t][2]) {
        d = clamp32(d + wheel_fx[t][0], 0, 127);
        l = clamp32(l + wheel_fx[t][1], 0, 127);
        r = clamp32(r + wheel_fx[t][2], 0, 127);
    }
    if (perform.track == t) {
        if (perform.wah_frequency) { fx_wah_block(x); coloured = 1; }
        if (perform.wobble_depth) { fx_wobble_block(x); coloured = 1; }
        d = louder(d, perform.drive);
        l = louder(l, perform.delay);
        r = louder(r, perform.reverb);
        crush = louder(crush, perform.crush);
    }
    if (crush || darkness || dirt[t].dry) {
        fx_dirt_block(t, x, d, crush, darkness);
        coloured = 1;
    } else if (d) {
        int32_t g = 256 + d * 8;                /* Q8: 1x .. 5x into the clip */
        for (i = 0; i < KIT_BLOCK; i++) x[i] = fx_drive(x[i], g);
        coloured = 1;
    }
    if (perform.track == t && (perform.space_mix || perform.space_target)) { fx_space_block(x); coloured = 1; }
    if (held) {                                 /* D-428: the side at the colouring FX's level (a block's |out| / |in|) */
        /* Only these stages can change x since pre was measured. Reuse its
         * exact value on the clean path, including the original ratio rounding. */
        int32_t post = coloured ? block_level(x) : pre, q = pre > 255 ? (post << 4) / ((pre >> 8) + 1) : 4096;
        int32_t q0 = sd_q[t] ? sd_q[t] : q;
        if (q > 16383) q = 16383;
        q = (q0 + q) >> 1;                      /* glided over two blocks: no step from one block to the next */
        sd_q[t] = (uint16_t)(q ? q : 1);
        for (i = 0; i < KIT_BLOCK; i++) sb[i] = (held[i] >> 4) * q >> 8;   /* |side| < 2^20: (2^16 x 2^14) in 32 bits */
    }
    if (mf_cut[t] != KIT_MIX_FILTER_OPEN) {
        fx_mix_filter(t, x);                    /* API 80 (D-280) */
        if (held) fx_svf(sb, &sf_low[t], &sf_band[t], mf_now[t], mf_damping(t));   /* D-428: the side through it too */
    } else sf_low[t] = sf_band[t] = 0;
    if (held) side_add(t, sb, in);              /* (before the fader moves on: the side follows the same glide) */
    else sd_q[t] = 0;
    fx_volume(t, x);                            /* the fader: after DRIVE, before the sends (API 57) */
    /* D-439. Pan writes the mix already. Feed each active send from the
     * post-fader block, without a second mix into a discard buffer. */
    if (pan_tgt[t] | pan_now[t]) {
        fx_pan(t, x, mix, in);
        if (c | l | r) {
            for (i = 0; i < KIT_BLOCK; i++) {
                int32_t sample = x[i];
                if (c) cho[i] += send_gain(sample, c);
                if (l) dly[i] += send_gain(sample, l);
                if (r) rev[i] += send_gain(sample, r);
            }
        }
    } else if (!(c | r | l)) {
        for (i = 0; i < KIT_BLOCK; i++) mix[i] += x[i];
    } else if (c && l && r) {
        /* All buses active. Test the routing once per control block. */
        for (i = 0; i < KIT_BLOCK; i++) {
            int32_t sample = x[i];
            mix[i] += sample;
            cho[i] += send_gain(sample, c);
            dly[i] += send_gain(sample, l);
            rev[i] += send_gain(sample, r);
        }
    } else if (c && r && !l) {             /* The chorus + room path used by several factory patches. */
        for (i = 0; i < KIT_BLOCK; i++) {
            int32_t sample = x[i];
            mix[i] += sample;
            cho[i] += send_gain(sample, c);
            rev[i] += send_gain(sample, r);
        }
    } else {
        for (i = 0; i < KIT_BLOCK; i++) {
            int32_t sample = x[i];
            mix[i] += sample;
            if (c) cho[i] += send_gain(sample, c);
            if (l) dly[i] += send_gain(sample, l);
            if (r) rev[i] += send_gain(sample, r);
        }
    }
    if (perform.track == t && !perform.wah_target && !perform.wah_mix &&
        !perform.space_target && !perform.space_mix && !perform.drive && !perform.crush &&
        !perform.delay && !perform.reverb && !perform.wobble_depth)
        perform.track = -1;
}

int32_t *kit__fx_rev_in(void) { return fx_in[0].rev; }   /* (the pass's: from 0, D-478) */
int32_t *kit__fx_dly_in(void) { return fx_in[0].dly; }   /* API 47: the drums' delay sends */

static inline __attribute__((always_inline)) int32_t cho_tap(uint32_t wp, int32_t r)  /* Q8 samples back, between two */
{
    uint32_t ri = (uint32_t)r >> 8;
    int32_t f = r & 255, c0 = cho_buf[(wp - ri) & (CHO_LEN - 1u)], c1 = cho_buf[(wp - ri - 1u) & (CHO_LEN - 1u)];
    return (c0 + (((c1 - c0) * f) >> 8)) * 2;
}
static inline __attribute__((always_inline)) int32_t dly_at(uint32_t w, uint32_t available, uint32_t d)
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
            cho_buf[wp & (CHO_LEN - 1u)] = (int16_t)kit__sat16(cho_in[i] >> 1);
            phase += cinc;
            if (ty == 0u)                       /* STEREO (Boss CE-2): one line ~6.8 ms, the right a quarter later */
                y = (cho_tap(wp, (300 << 8) + (((tri(phase) + 32768) * d) >> 8))
                     + cho_tap(wp, (300 << 8) + (((tri(phase + 0x40000000u) + 32768) * d) >> 8))) >> 1;
            else if (ty == 1u) {                /* JUNO: two sides in opposite phase about 3.4 ms */
                int32_t a = tri(phase) + 32768;
                y = (cho_tap(wp, (150 << 8) + ((a * d) >> 8)) + cho_tap(wp, (150 << 8) + (((65535 - a) * d) >> 8))) >> 1;
            } else {                            /* MULTI: four voices 9.5 .. 17 ms in quadrature */
                /* tri + 32768 is twice the distance from the midpoint of
                 * a 16-bit phase. A half-turn complements it to 65536. */
                int32_t a = tri(phase) + 32768, b = tri(phase + 0x40000000u) + 32768;
                y = (cho_tap(wp, (500 << 8) + ((a * d) >> 8))
                     + cho_tap(wp, (640 << 8) + ((b * d) >> 8))
                     + cho_tap(wp, (420 << 8) + (((65536 - a) * d) >> 8))
                     + cho_tap(wp, (760 << 8) + (((65536 - b) * d) >> 8))) >> 2;
            }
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
        int32_t tgt, fb = (bus.dly_fb > 120 ? 120 : bus.dly_fb) * 230, dmix = bus.dly_mix * 129, kc, loud = 0;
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
        /* D-467: a settled DIGITAL or SLAP tap is exactly on a sample
         * (tgt is integral in Q8). Preserve the availability check at startup. */
        int fixed = !slew && (ty & 1u);
        uint32_t tap = (uint32_t)tgt >> 8;
        for (i = 0; i < KIT_BLOCK; i++, w++) {
            uint32_t available = w - start;
            int32_t x, source = dly_in[i];
            if (fixed) {
                x = dly_at(w, available, tap);
            } else {
                delay_pos += slew;
                uint32_t dq = (uint32_t)delay_pos / KIT_BLOCK;
                if (ty == 0u || ty == 2u) {         /* ANALOG drifts, TAPE wows */
                    phase += ty == 2u ? 6400u : 10700u;
                    dq += (uint32_t)((tri(phase) * (ty == 2u ? 24 : 12)) >> 7);
                }
                uint32_t dd = dq >> 8;
                int32_t a = dly_at(w, available, dd), b = dly_at(w, available, dd + 1u);
                x = a + (((b - a) * (int32_t)(dq & 255u)) >> 8);
            }
            /* D-461: interpolation stays between signed 16-bit taps.
             * The low pass starts at zero and moves toward x (kc <= 27478),
             * so |x-low| <= 65535. Both rounded products fit int32_t. */
            low += ((x - low) * kc + 16384) >> 15;
            int32_t in = (source >> 1) + ((low * fb + 16384) >> 15);
            if (ty == 2u) { high += (in - high) >> 6; in -= high; }   /* TAPE's low cut */
            if (ty != 1u) in = in > 24000 ? 24000 + ((in - 24000) >> 2) : in < -24000 ? -24000 + ((in + 24000) >> 2) : in;
            dly_buf[w & (DLY_LEN - 1u)] = (int16_t)kit__sat16(in);
            /* Factor four out of 2 * sample * (mix * 258), including
             * the rounding bias. Even mix 255 fits with a signed 16-bit tap. */
            mix[i] += ((edited_tone ? low : x) * dmix + 4096) >> 13;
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

/* D-287: the reverb the owner chose by ear (2026-12-17, "3 is good"), after SLOOP's (isod89/sloop-fm1 fx.c, GPL-3.0,
 * also Melodee's): at 44.1 kHz, two diffusers (556, 441 samples), then four delay lines of 35 .. 63 ms (coprime) mixed
 * by a Hadamard matrix, so every echo feeds all four and the tail thickens instead of ringing; each line damped in the
 * loop; line 0 slowly swept (+-SL_MOD samples), so no resonance stays put. The lines take 19 KB of the SRAM below the
 * RAM region (KIT_LOWRAM, app.ld, as SLOOP: unused by Doinua before); kit__sloop_init proves it once (a pattern in
 * and back) and without it there is no reverb (D-289). Feedback products round towards zero: the tail ends in silence,
 * so switching the reverb on again needs no wipe. */
#define SL_MOD 12
#define SL_L0 (1559u + SL_MOD + 2u)
static const uint16_t SL_BASE[4] = { 0, SL_L0, SL_L0 + 1931, SL_L0 + 1931 + 2389 };
#define SL_AP0 (SL_L0 + 1931 + 2389 + 2791)
#define SL_PRE (SL_AP0 + 556 + 441)          /* then the pre-delay's last KIT_SLOOP_PRE samples (synth.c, #345) */
#define SL_N (SL_PRE + KIT_SLOOP_PRE)
static int16_t sl_mem[SL_N] KIT_LOWRAM;
static struct { uint16_t li[4], ai[2]; int32_t lp[4]; uint32_t ph; uint8_t ok; } sl;

/* (inline and without a divide: the same numbers as x / 32768 and x / 2, rounding towards zero; called as functions
 * with a divide for each half they cost the FULL ORGAN twelve voices 2.7 M instructions a second, D-289) */
static inline __attribute__((always_inline)) int32_t sl_q15(int32_t x) { return (x + ((x >> 31) & 32767)) >> 15; }
static inline __attribute__((always_inline)) int32_t sl_half(int32_t x) { return (x + (int32_t)((uint32_t)x >> 31)) >> 1; }

void kit__sloop_clear(void)
{
    unsigned i;
    for (i = 0; i < SL_N; i++) sl_mem[i] = 0;
    for (i = 0; i < 4; i++) sl.li[i] = 0, sl.lp[i] = 0;
    sl.ai[0] = sl.ai[1] = 0;
    sl.ph = 0;                                  /* a wiped tank starts its sweep again (D-289) */
}

int kit__sloop_init(void)
{
    unsigned i, bad = 0;
    if (sl.ok) return sl.ok == 1;               /* proved once: 1 good, 2 not */
    for (i = 0; i < SL_N; i++) sl_mem[i] = (int16_t)(i * 40503u);
    for (i = 0; i < SL_N; i++) bad |= (uint16_t)sl_mem[i] != (uint16_t)(i * 40503u);
    kit__sloop_clear();
    sl.ok = bad ? 2 : 1;
    return !bad;
}

int kit__sloop_ok(void) { return sl.ok == 1; }
int16_t *kit__sloop_pre(void) { return sl_mem + SL_PRE; }

/* a block of the send in (the classic tank's scale), the return out in its place; g the loop gain, lpk the damping
 * (Q15). The state lives in registers for the block (SLOOP's fx.c works a block at a time too). */
KIT_HOT void kit__sloop_block(int32_t *x, int n, int32_t g, int32_t lpk)
{
    int16_t *const m0 = sl_mem;
    int16_t *c0 = sl_mem + SL_AP0 + sl.ai[0], *c1 = sl_mem + SL_AP0 + 556 + sl.ai[1];
    int16_t *w0 = m0 + sl.li[0], *w1 = sl_mem + SL_BASE[1] + sl.li[1];
    int16_t *w2 = sl_mem + SL_BASE[2] + sl.li[2], *w3 = sl_mem + SL_BASE[3] + sl.li[3];
    int32_t p0 = sl.lp[0], p1 = sl.lp[1], p2 = sl.lp[2], p3 = sl.lp[3];
    uint32_t ph = sl.ph;
    while (n > 0) {
        /* a run up to the first of the six to come round: no index checked each sample (D-289) */
        int k = n, r, e;
        if ((r = (int)(sl_mem + SL_AP0 + 556 - c0)) < k) k = r;
        if ((r = (int)(sl_mem + SL_AP0 + 556 + 441 - c1)) < k) k = r;
        if ((r = (int)(m0 + SL_L0 - w0)) < k) k = r;
        if ((r = (int)(sl_mem + SL_BASE[1] + 1931 - w1)) < k) k = r;
        if ((r = (int)(sl_mem + SL_BASE[2] + 2389 - w2)) < k) k = r;
        if ((r = (int)(sl_mem + SL_BASE[3] + 2791 - w3)) < k) k = r;
        n -= k;
        for (e = 0; e < k; e++) {
            int32_t a = *x, b, v, o0, o1, o2, o3, s0, s1, d0, d1;
            unsigned tri, off, ri, rj;
            b = *c0, v = a + sl_half(b);            /* (halves towards zero: no -1 left going round) */
            *c0++ = (int16_t)kit__sat16(v); a = b - sl_half(v);
            b = *c1, v = a + sl_half(b);
            *c1++ = (int16_t)kit__sat16(v); a = b - sl_half(v);
            ph += 48690u;                           /* a triangle at 0.5 Hz: line 0 shortened by 0 .. 2 SL_MOD */
            tri = ph >> 16; tri = tri < 32768u ? tri : 65535u - tri;
            off = (tri * SL_MOD) >> 6;              /* Q8 samples */
            ri = (unsigned)(w0 - m0) + (off >> 8); if (ri >= SL_L0) ri -= SL_L0;
            rj = ri + 1u >= SL_L0 ? 0u : ri + 1u;
            o0 = m0[ri] + (((m0[rj] - m0[ri]) * (int32_t)(off & 255u)) >> 8);
            o1 = *w1; o2 = *w2; o3 = *w3;
            s0 = o0 + o1, d0 = o0 - o1, s1 = o2 + o3, d1 = o2 - o3;   /* Hadamard / 2 */
            p0 += sl_q15((sl_half(s0 + s1) - p0) * lpk);
            p1 += sl_q15((sl_half(d0 + d1) - p1) * lpk);
            p2 += sl_q15((sl_half(s0 - s1) - p2) * lpk);
            p3 += sl_q15((sl_half(d0 - d1) - p3) * lpk);
            *w0++ = (int16_t)kit__sat16(sl_q15(p0 * g) + a);
            *w1++ = (int16_t)kit__sat16(sl_q15(p1 * g) - a);
            *w2++ = (int16_t)kit__sat16(sl_q15(p2 * g) + a);
            *w3++ = (int16_t)kit__sat16(sl_q15(p3 * g) - a);
            *x++ = s0 + d1;
        }
        if (c0 == sl_mem + SL_AP0 + 556) c0 = sl_mem + SL_AP0;
        if (c1 == sl_mem + SL_AP0 + 556 + 441) c1 = sl_mem + SL_AP0 + 556;
        if (w0 == m0 + SL_L0) w0 = m0;
        if (w1 == sl_mem + SL_BASE[1] + 1931) w1 = sl_mem + SL_BASE[1];
        if (w2 == sl_mem + SL_BASE[2] + 2389) w2 = sl_mem + SL_BASE[2];
        if (w3 == sl_mem + SL_BASE[3] + 2791) w3 = sl_mem + SL_BASE[3];
    }
    sl.ai[0] = (uint16_t)(c0 - (sl_mem + SL_AP0)), sl.ai[1] = (uint16_t)(c1 - (sl_mem + SL_AP0 + 556));
    sl.li[0] = (uint16_t)(w0 - m0), sl.li[1] = (uint16_t)(w1 - (sl_mem + SL_BASE[1]));
    sl.li[2] = (uint16_t)(w2 - (sl_mem + SL_BASE[2])), sl.li[3] = (uint16_t)(w3 - (sl_mem + SL_BASE[3]));
    sl.lp[0] = p0, sl.lp[1] = p1, sl.lp[2] = p2, sl.lp[3] = p3;
    sl.ph = ph;
}
