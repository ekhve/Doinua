/* SPDX-License-Identifier: GPL-3.0-only */
/* D-441. Tine Keys. The host owns the voices and their three main phases.
 * Sample playback and the fourth FM operator never sound on the same patch. */
#define TINE_OFF (FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_TINE))
#include "bank.h"
#if !TINE_OFF
typedef struct {
    union { float pos; uint32_t ph; } aux;
    float amp, attack, bite, ring, dc, lp, old;
} ti_voice_t;
_Static_assert(sizeof(ti_voice_t) == sizeof(((voice_t *)0)->s), "Tine voice slots");
_Static_assert(NELEM(ti_bank) == NELEM(TINE_PRESETS), "one model per patch");
static float ti_dial[NPART][8];
static uint32_t ti_phase[NPART];

static const ti_patch_t *ti_model(track_t *t)
{
    const preset_t *p = part[t - trk].pre;
    return &ti_bank[p == &tine_init ? 1 : p - TINE_PRESETS];
}
static float ti_unit(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static inline float ti_sin(uint32_t p)
{
    unsigned i = p >> 22;
    int a = SINE[i], b = SINE[i + 1];
    return (a + (((b - a) * (int)((p >> 8) & 16383)) >> 14)) * (1.f / 32768);
}
KIT_SMALL static void ti_note(track_t *t, voice_t *v)
{
    const ti_patch_t *p = ti_model(t);
    float vel = v->vel * (1.f / 127);
    float hz = pitch_inc(v->pitch16) * (44100.f / 4294967296.f);
    vel += (t->p[P_E4] * .01f - .5f) * 1.8f * vel * (1 - vel);
    float touch = .11f + 1.23f * vel * vel;
    ti_voice_t s = { .amp = vel * (.73f + .27f * vel) * p->gain,
        .bite = touch * ti_unit((96 - v->note) / 20.f),
        .ring = touch * ti_unit((18000 - hz * p->ring) / 4000), .old = v->env_out / 1048576.f };
    v->env = v->note < 50 ? 0 : v->note < 60 ? 1 : 2;
    for (int j = 0; j < 3; j++)
        v->ph[j] = p->mode == 1 ? (uint32_t)(ti_fit[v->env][2 + 2*j] * 4294967296.f) : 0;
    memcpy(v->s, &s, sizeof s);
}
static void ti_block(track_t *t)
{
    float *d = ti_dial[t - trk];
    for (int i = 0; i < 8; i++) d[i] += .12f * (t->p[P_E0+i] * .01f - d[i]);
}
static KIT_HOT void ti_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const ti_patch_t *p = ti_model(t);
    const float *d = ti_dial[t - trk];
    const float *f = ti_fit[v->env];
    const signed char *pcm = ti_attacks[v->env];
    ti_voice_t s;
    memcpy(&s, v->s, sizeof s);
    float tone = .048f + .79f*d[0]*d[0];
    float fall = v->gate ? 1 - p->fall * (1.9f - 1.72f*d[2]) : .995f + .00486f*d[3];
    float body = p->body*d[0], depth = d[1]*p->index*s.bite, second = p->level*s.ring;
    uint32_t a = v->ph[0], b = v->ph[1], c = v->ph[2], inc = m->inc;
    uint32_t db = p->mode == 1 ? 2*inc : (uint32_t)(inc * (p->ratio ? p->ratio : v->note < 49 ? 2.f : 1.f));
    uint32_t dc = p->mode == 1 ? 3*inc : (uint32_t)(inc * p->ring);
    uint32_t dm = (uint32_t)(inc * p->mod);
    float rate = inc * (16000.f / 4294967296.f) / f[0];
    for (uint32_t i = 0; i < n; i++) {
        float x;
        if (p->mode == 1) {
            x = ti_sin(a) + s.ring * (f[3]*ti_sin(b) + f[5]*ti_sin(c));
            if (s.aux.pos < 1520) {
                int k = (int)s.aux.pos;
                float y = (pcm[k] + (pcm[k+1] - pcm[k])*(s.aux.pos-k)) * (1.f/128)*f[7];
                x = y + (x-y)*ti_unit((s.aux.pos-816)*(1.f/704));
                s.aux.pos += rate;
            }
            x += x*x*(.33f*depth);
        } else {
            float mod = (body + depth)*ti_sin(b);
            x = ti_sin(a + (uint32_t)(int)(mod*683565276.f));
            if (p->mode == 4) {
                float mod2 = depth*ti_sin(s.aux.ph);
                x += second * ti_sin(c + (uint32_t)(int)(mod2*683565276.f));
                s.aux.ph += dm;
            }
        }
        a += inc; b += db; c += dc;
        depth *= p->strike;
        second *= p->fade;
        s.attack += p->rise*(1-s.attack);
        s.amp *= fall;
        s.dc += .002f*(x-s.dc);
        s.lp += tone*(x-s.dc-s.lp);
        s.old *= .965f;
        v->env_out = (int32_t)((s.amp*s.attack*s.lp + s.old)*1048576.f);
        out[i] += v->env_out;
    }
    v->ph[0] = a; v->ph[1] = b; v->ph[2] = c;
    s.bite *= p->strike32;
    s.ring *= p->fade32;
    memcpy(v->s, &s, sizeof s);
    if (s.amp < .00008f) v->active = v->stage = 0;
}
static KIT_HOT uint32_t ti_post(track_t *t, int32_t *out, uint32_t n)
{
    const float *d = ti_dial[t - trk];
    uint32_t step = (uint32_t)(97391.55f*(.5f + 10*d[6]));
    float gain = 12500 + 8000*d[7], drive = .08f + .55f*d[7];
    for (uint32_t i = 0; i < n; i++) {
        float x = out[i]*(1.f/1048576)*(1 - .5f*d[5]*(1 + ti_sin(ti_phase[t - trk])));
        ti_phase[t - trk] += step;
        out[i] = (int32_t)(x*gain/(1 + drive*x*x));
    }
    return 0;
}
static const engine_t ENG_TINE = {
    .name = "Tine", .page_title = {"TONE", "MOTION"},
    .edit = {
        {"TONE", F_INT, 0, 100, 50, 0, "%"}, {"BITE", F_INT, 0, 100, 25, 0, "%"},
        {"DECAY", F_INT, 0, 100, 55, 0, "%"}, {"TAIL", F_INT, 0, 100, 60, 0, "%"},
        {"TOUCH", F_INT, 0, 100, 50, 0, "%"}, {"TREM", F_INT, 0, 100, 0, 0, "%"},
        {"RATE", F_INT, 0, 100, 40, 0, "%"}, {"DRIVE", F_INT, 0, 100, 0, 0, "%"}
    },
    .presets = TINE_PRESETS, .npresets = NELEM(TINE_PRESETS), .poly = 4,
    .knob = {P_E0,P_E1,P_E2,P_E3}, .ownenv = 1, .note_on = ti_note,
    .render = ti_render, .block = ti_block, .post = ti_post
};
#endif
