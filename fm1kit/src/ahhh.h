/* SPDX-License-Identifier: GPL-3.0-only */
/* The factory voice (D-380: RO-BO-TI, AHHH before it, D-321), made, no recording: SCRATCH plays it as its factory record and
 * VOCODER sings it as its factory voice (API 97, D-358). Sample i at 22050 Hz, 0..KIT_AHHH_LEN-1: the knot's vowel at the
 * voice's phase there, at its level, with its breath. */
#ifndef KIT_AHHH_H
#define KIT_AHHH_H
#include "scratch_voice.h"
#define KIT_AHHH_LEN ((int32_t)SC_VOICE_KNOTS * SC_VOICE_KNOT)

static int32_t sc_hash(int32_t a, int32_t b)    /* -1024..1024 */
{
    uint32_t h = (uint32_t)a * 2654435761u ^ (uint32_t)(b + 1) * 2246822519u;
    h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
    return (int32_t)(h & 2047u) - 1024;
}

static int32_t kit__ahhh(int32_t i)            /* (the name kept: the factory voice, now RO-BO-TI, D-380) */
{
    int k = (int)(i / SC_VOICE_KNOT);
    int32_t off = i - k * SC_VOICE_KNOT, dp = (int32_t)(SC_VOICE_PHASE[k + 1] - SC_VOICE_PHASE[k]);
    uint32_t ph = SC_VOICE_PHASE[k] + (uint32_t)(dp * off / SC_VOICE_KNOT);
    const int8_t *wv = SC_VOICE_WAVE[SC_VOICE_SHAPE[k] & 3];
    int wi = (int)(ph >> 9) & (SC_VOICE_N - 1), wf = (int)(ph >> 1) & 255;
    int32_t w = wv[wi] + (((wv[(wi + 1) & (SC_VOICE_N - 1)] - wv[wi]) * wf) >> 8);
    int32_t lv = SC_VOICE_LEVEL[k] + (((int32_t)(SC_VOICE_LEVEL[k + 1] - SC_VOICE_LEVEL[k]) * off) >> 9);
    int32_t nz = SC_VOICE_SHAPE[k] >> 4;        /* the breath: the consonants */
    return w * lv + ((sc_hash(i, 7) * lv * nz) >> 7);
}
#endif
