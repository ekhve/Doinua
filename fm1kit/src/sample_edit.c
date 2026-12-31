/* Included by drums.c. API 71: independent history for each key sounding,
 * including its delayed double. Never process a factory drum or a flat slice. */
const uint16_t kit_cut_hz[31] = { 20, 25, 32, 40, 50, 63, 80, 100, 126, 159, 200, 252, 317, 399, 502, 632, 796, 1002, 1262, 1589, 2000, 2518, 3170, 3991, 5024, 6325, 7962, 10024, 12619, 15887, 20000 };
const uint16_t kit_mid_hz[21] = { 200, 241, 289, 348, 418, 503, 605, 727, 875, 1052, 1265, 1521, 1829, 2200, 2645, 3181, 3825, 4600, 5532, 6653, 8000 };
/* tan(pi * Hz / 44100) in Q14, and 10^(dB/20) - 1 in Q12.
 * synth.c uses the integer-only device build. */
static const int32_t se_cut[31] = { 23, 29, 37, 47, 58, 74, 93, 117, 147, 186, 233, 294, 370, 466, 586, 738, 930, 1171, 1477, 1863, 2350, 2971, 3764, 4788, 6128, 7926, 10437, 14199, 20602, 34889, 111391 };
static const int32_t se_mid[21] = { 233, 281, 337, 406, 488, 587, 707, 849, 1023, 1230, 1480, 1782, 2147, 2589, 3124, 3778, 4578, 5570, 6813, 8404, 10499 };
static const int16_t se_gain[25] = { -3067, -2942, -2801, -2643, -2465, -2266, -2043, -1793, -1512, -1196, -842, -445, 0, 500, 1061, 1690, 2396, 3188, 4077, 5074, 6193, 7448, 8857, 10437, 12210 };

typedef struct { int32_t z1, z2; } se_state_t;
typedef struct { int32_t a, b, c, k; } se_coeff_t;
typedef struct { se_state_t filter, bell; int32_t low, high; } se_tone_t;
typedef struct {
    kit_sample_edit_t edit;
    se_tone_t tone[2];
    /* Only these fields advance independently in the second decoder. */
    kit_ima_t ast;
    uint32_t pos, frac, step;
    int32_t penv, block;
    int16_t a0, a1, delay, wet;
} se_voice_t;
static se_voice_t se_voice[KIT_NVOICES];
static kit_sample_edit_t se_pad[KIT_NTRACKS][KIT_DRUM_PADS] KIT_BIG;

void kit_drum_pad_edit(int t, int p, const kit_sample_edit_t *e)
{
    uint32_t lock;
    if (!e || t < 0 || t >= KIT_NTRACKS || p < 0 || p >= KIT_DRUM_PADS) return;
    if (e->type > 3 || e->cutoff > 30 || e->resonance > 100 || e->env < -100 || e->env > 100 ||
        e->low < -12 || e->low > 12 || e->mid < -12 || e->mid > 12 || e->high < -12 || e->high > 12 ||
        e->freq > 20 || e->width > 100 || e->delay < 5 || e->delay > 35 || e->detune > 15 || e->mix > 100) return;
    lock = kit__lock();
    se_pad[t][p] = *e;
    kit__unlock(lock);
}

static void se_start(int i, int t, int p, int sample)
{
    se_voice_t *v = &se_voice[i];
    const kit_sample_edit_t *e = &se_pad[t][p];
    v->wet = 0;
    v->edit = (kit_sample_edit_t){0};
    if (!sample) return;
    v->edit = *e;
    v->tone[0] = (se_tone_t){0};
    if (!e->width || !e->mix) return;
    v->tone[1] = (se_tone_t){0};
    v->wet = (e->width * e->mix * 16384 + 5000) / 10000;
    v->delay = (e->delay * KIT_FS + 500 * KIT_BLOCK) / (1000 * KIT_BLOCK);
    dvoice_t *d = &dv[i];
    if (d->rvi >= 0) { d->rhalf = 1; d->rblk = -1; }
    v->block = -1;
    v->ast = d->ast; v->pos = d->apos; v->frac = d->afrac;
    v->a0 = d->a0; v->a1 = d->a1; v->penv = d->penv;
    /* 2^(cents/1200)-1, linear over the first 15 cents. */
    v->step = d->pinc + (((d->pinc >> 4) * e->detune * 38u) >> 12);
}

static se_coeff_t se_coeff(int32_t g, int32_t k)
{
    /* a = 1/(1+g*(g+k)), b = g*a, c = g*b. Q12 in the product
     * only, so even tan(pi*20000/44100) fits the 32-bit multiply. */
    int32_t den = 16384 + (((g >> 2) * ((g+k) >> 2)) >> 10);
    int32_t a = (268435456 + den/2) / den;
    int32_t b = (g*a + 8192) >> 14;
    return (se_coeff_t){ a, b, (g*b + 8192) >> 14, k };
}

static inline int32_t se_limit(int32_t x)
{
    return x > 32767 ? 32767 : x < -32767 ? -32767 : x;
}

/* Keep eight fractional bits in both integrators. A quiet slice can
 * otherwise lose the entire low-pass output to rounding. Split the Q14
 * product into whole and fractional parts to stay in signed 32 bits. */
static inline int32_t se_mul(int32_t x, int32_t a)
{
    return (x >> 14)*a + (((x & 16383)*a + 8192) >> 14);
}
static inline int32_t se_state_limit(int32_t x)
{
    return x > 8388607 ? 8388607 : x < -8388607 ? -8388607 : x;
}

/* Topology-preserving state variable filter. The bell uses its band output. */
static inline int32_t se_run(int32_t x, se_state_t *z, se_coeff_t c, int type)
{
    int32_t v = x*256 - z->z2;
    int32_t band = se_mul(z->z1, c.a) + se_mul(v, c.b);
    int32_t low = z->z2 + se_mul(z->z1, c.b) + se_mul(v, c.c);
    z->z1 = se_state_limit(2*band - z->z1);
    z->z2 = se_state_limit(2*low - z->z2);
    return ((type == 1 ? low : type == 2 ? x*256 - se_mul(band, c.k) - low : band) + 128) >> 8;
}

static void se_tone(const kit_sample_edit_t *e, se_tone_t *z, int32_t *buf, int env)
{
    int j, n = e->cutoff + e->env * env / 218450;
    se_coeff_t f = se_coeff(se_cut[n < 0 ? 0 : n > 30 ? 30 : n], 23170 - 197*e->resonance);
    /* A cut is its boost's mirror (D-473): the same curve upside down, so -12 dB takes off as wide a band as +12 dB adds.
     * 1 + (A-1) x filter has its pole at the band's own frequency for a boost; for a cut the pole moves by the gain. */
    int32_t lo = se_gain[e->low + 12], hi = se_gain[e->high + 12], mid = se_gain[e->mid + 12];
    int32_t lc = 117, hc = 10502, k = 16384;    /* tan(pi 100 / 44100), tan(pi 8000 / 44100), Q14; the bell's 1/Q */
    if (e->low < 0) lc = (117 * (4096 + se_gain[12 - e->low])) >> 12;
    if (e->high < 0) hc = (10502 * (4096 + hi)) >> 12;
    if (e->mid < 0) { k = 16384 + 4*se_gain[12 - e->mid]; mid = -se_gain[12 - e->mid]; }
    se_coeff_t bell = se_coeff(se_mid[e->freq], k);
    lc = (lc * 16384 + 8192) / (16384 + lc);
    hc = (hc * 16384 + 8192) / (16384 + hc);
    for (j = 0; j < KIT_BLOCK; j++) {
        int32_t x = buf[j] >> 2;
        if (e->type) x = se_limit(se_run(x, &z->filter, f, e->type));
        if (e->low) {
            int32_t v = se_mul(x*256 - z->low, lc); /* 100 Hz, Q8 state */
            x = se_limit(x + ((lo * ((z->low + v) >> 8)) >> 12));
            z->low += 2*v;
        }
        if (e->mid) x = se_limit(x + ((mid * se_run(x, &z->bell, bell, 3)) >> 12));
        if (e->high) {
            int32_t v = ((x - z->high) * hc + 8192) >> 14; /* 8 kHz */
            x += (hi * (x - z->high - v)) >> 12;
            z->high += 2*v;
        }
        buf[j] = se_limit(4*x);
    }
}

static void se_process(int i, const uint8_t *source, int32_t *buf, int32_t amp, int env, int de)
{
    se_voice_t *v = &se_voice[i];
    const kit_sample_edit_t *e = &v->edit;
    int tone = e->type || e->low || e->mid || e->high;
    static int32_t other[KIT_BLOCK];
    int j;
    if (tone) se_tone(e, &v->tone[0], buf, env);
    if (!v->wet) return;
    for (j = 0; j < KIT_BLOCK; j++) other[j] = 0;
    if (v->delay) v->delay--;
    else if (source && v->step) {
        dvoice_t copy = dv[i];
        copy.adp = source; copy.rhalf = 2; copy.rblk = v->block;
        copy.ast = v->ast; copy.apos = v->pos; copy.afrac = v->frac;
        copy.a0 = v->a0; copy.a1 = v->a1; copy.penv = v->penv; copy.pinc = v->step;
        if (!drum_render(i, &copy, other, amp)) v->step = 0;
        v->block = copy.rblk; v->ast = copy.ast; v->pos = copy.apos; v->frac = copy.afrac;
        v->a0 = copy.a0; v->a1 = copy.a1; v->penv = copy.penv;
        if (tone) se_tone(e, &v->tone[1], other, env);
    }
    /* L = dry, R = crossfade(dry, double). Apply the same envelope
     * to mid and side so note releases and mute groups stop both. */
    for (j = 0; j < KIT_BLOCK; j++, env += de) {
        int32_t side = ((buf[j] - other[j]) * v->wet) >> 15;
        buf[j] -= side;
        other[j] = (side * env) >> 15;
        if (dv[i].oamp > 32768) other[j] += other[j] >> 2;
    }
    kit__sample_side(vs[i].track, other);
}
