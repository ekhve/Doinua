/* Included by drums.c. API 71: independent history for each key sounding,
 * including its delayed double. Never process a factory drum or a flat slice. */
const uint16_t kit_cut_hz[31] = { 20, 25, 32, 40, 50, 63, 80, 100, 126, 159, 200, 252, 317, 399, 502, 632, 796, 1002, 1262, 1589, 2000, 2518, 3170, 3991, 5024, 6325, 7962, 10024, 12619, 15887, 20000 };
const uint16_t kit_mid_hz[21] = { 200, 241, 289, 348, 418, 503, 605, 727, 875, 1052, 1265, 1521, 1829, 2200, 2645, 3181, 3825, 4600, 5532, 6653, 8000 };
/* tan(pi * Hz / 44100), and 10^(dB/20) - 1 */
static const float se_cut[31] = { 0.00142476f, 0.00178095f, 0.00227962f, 0.00284952f, 0.00356191f, 0.00448802f, 0.00569910f, 0.00712391f, 0.00897622f, 0.01132732f, 0.01424855f, 0.01795389f, 0.02258626f, 0.02843159f, 0.03577669f, 0.04505282f, 0.05676625f, 0.07150188f, 0.09014526f, 0.11368305f, 0.14344781f, 0.18132608f, 0.22974294f, 0.29222715f, 0.37400648f, 0.48377048f, 0.63702019f, 0.86666369f, 1.25744808f, 2.12943788f, 6.79879578f };
static const float se_mid[21] = { 0.01424855f, 0.01717003f, 0.02059067f, 0.02479588f, 0.02978626f, 0.03584802f, 0.04312565f, 0.05183633f, 0.06241404f, 0.07508292f, 0.09036072f, 0.10877892f, 0.13103653f, 0.15801934f, 0.19068637f, 0.23056807f, 0.27943540f, 0.33995088f, 0.41584198f, 0.51294000f, 0.64083231f };
/* Byte-to-float conversions lower to an unavailable runtime helper on pi32v2. */
static const float se_damping[101] = {
    1.4142f, 1.4022f, 1.3902f, 1.3782f, 1.3662f, 1.3542f, 1.3422f, 1.3302f, 1.3182f, 1.3062f,
    1.2942f, 1.2822f, 1.2702f, 1.2582f, 1.2462f, 1.2342f, 1.2222f, 1.2102f, 1.1982f, 1.1862f,
    1.1742f, 1.1622f, 1.1502f, 1.1382f, 1.1262f, 1.1142f, 1.1022f, 1.0902f, 1.0782f, 1.0662f,
    1.0542f, 1.0422f, 1.0302f, 1.0182f, 1.0062f, 0.9942f, 0.9822f, 0.9702f, 0.9582f, 0.9462f,
    0.9342f, 0.9222f, 0.9102f, 0.8982f, 0.8862f, 0.8742f, 0.8622f, 0.8502f, 0.8382f, 0.8262f,
    0.8142f, 0.8022f, 0.7902f, 0.7782f, 0.7662f, 0.7542f, 0.7422f, 0.7302f, 0.7182f, 0.7062f,
    0.6942f, 0.6822f, 0.6702f, 0.6582f, 0.6462f, 0.6342f, 0.6222f, 0.6102f, 0.5982f, 0.5862f,
    0.5742f, 0.5622f, 0.5502f, 0.5382f, 0.5262f, 0.5142f, 0.5022f, 0.4902f, 0.4782f, 0.4662f,
    0.4542f, 0.4422f, 0.4302f, 0.4182f, 0.4062f, 0.3942f, 0.3822f, 0.3702f, 0.3582f, 0.3462f,
    0.3342f, 0.3222f, 0.3102f, 0.2982f, 0.2862f, 0.2742f, 0.2622f, 0.2502f, 0.2382f, 0.2262f,
    0.2142f
};
static const float se_gain[25] = { -0.7488114f, -0.7181617f, -0.6837722f, -0.6451866f, -0.6018928f, -0.5533164f, -0.4988128f, -0.4376587f, -0.3690427f, -0.2920542f, -0.2056718f, -0.1087491f, 0.0000000f, 0.1220185f, 0.2589254f, 0.4125375f, 0.5848932f, 0.7782794f, 0.9952623f, 1.2387211f, 1.5118864f, 1.8183829f, 2.1622777f, 2.5481339f, 2.9810717f };

typedef struct { float z1, z2; } se_state_t;
typedef struct { float a, b, c, k; } se_coeff_t;
typedef struct { se_state_t filter, bell; float low, high; } se_tone_t;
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

static se_coeff_t se_coeff(float g, float k)
{
    float a = 1.0f / (1.0f + g * (g + k));
    return (se_coeff_t){ a, g*a, g*g*a, k };
}

/* Topology-preserving state variable filter. The bell uses its band output. */
static inline float se_run(float x, se_state_t *z, se_coeff_t c, int type)
{
    float v = x - z->z2, band = c.a*z->z1 + c.b*v, low = z->z2 + c.b*z->z1 + c.c*v;
    z->z1 = 2.0f*band - z->z1;
    z->z2 = 2.0f*low - z->z2;
    return type == 1 ? low : type == 2 ? x - c.k*band - low : band;
}

static void se_tone(const kit_sample_edit_t *e, se_tone_t *z, int32_t *buf, int env)
{
    int j, n = e->cutoff + e->env * env / 218450;
    se_coeff_t f = se_coeff(se_cut[n < 0 ? 0 : n > 30 ? 30 : n], se_damping[e->resonance]);
    se_coeff_t bell = se_coeff(se_mid[e->freq], 1.0f);
    float lo = se_gain[e->low + 12], hi = se_gain[e->high + 12], mid = se_gain[e->mid + 12];
    for (j = 0; j < KIT_BLOCK; j++) {
        float x = (float)buf[j];
        if (e->type) x = se_run(x, &z->filter, f, e->type);
        if (e->low) {
            float v = (x - z->low) * 0.007074f; /* 100 Hz */
            z->low += v;
            x += lo * z->low;
            z->low += v;
        }
        if (e->mid) x += mid * se_run(x, &z->bell, bell, 3);
        if (e->high) {
            float v = (x - z->high) * 0.3905f; /* 8 kHz */
            z->high += v;
            x += hi * (x - z->high);
            z->high += v;
        }
        buf[j] = (int32_t)(x > 32767 ? 32767 : x < -32767 ? -32767 : x);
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
