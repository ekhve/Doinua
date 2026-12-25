/* SPDX-License-Identifier: GPL-3.0-only */
/* AHHH (D-321): the generated shout SCRATCH plays as its factory record and VOCODER sings as its factory voice (API 97,
 * D-358). Sample i at 22050 Hz, 0..KIT_AHHH_LEN-1: the period at the shout's phase there, at its level, a little breath. */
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

static int32_t kit__ahhh(int32_t i)
{
    int k = (int)(i / SC_VOICE_KNOT);
    int32_t off = i - k * SC_VOICE_KNOT, dp = (int32_t)(SC_VOICE_PHASE[k + 1] - SC_VOICE_PHASE[k]);
    uint32_t ph = SC_VOICE_PHASE[k] + (uint32_t)(dp * off / SC_VOICE_KNOT);
    int wi = (int)(ph >> 8) & 255, wf = (int)(ph & 255);
    int32_t w = SC_VOICE_WAVE[wi] + (((SC_VOICE_WAVE[(wi + 1) & 255] - SC_VOICE_WAVE[wi]) * wf) >> 8);
    int32_t lv = SC_VOICE_LEVEL[k] + (((int32_t)(SC_VOICE_LEVEL[k + 1] - SC_VOICE_LEVEL[k]) * off) >> 9);
    return w * lv + ((sc_hash(i, 7) * lv) >> 6);
}
#endif
