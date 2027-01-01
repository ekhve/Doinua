// SPDX-License-Identifier: GPL-3.0-only
// The vocoder: the live voice's level in 24 bands shapes the synth. Doinua's own (fm1kit/src/vocoder.c) has 16 bands at
// 22 kHz in integers for the FM-1 and sings a stored slice; this one is written for the MPC's CPU and a live voice.
#pragma once
#include <cmath>
struct Vocoder {
    static constexpr int B = 24;
    struct Bp {                                                 // two state-variable band-passes in a row
        float g = 0, d = 0, s[4] = {0, 0, 0, 0};
        void tune(float hz) { g = std::tan((float)M_PI * (hz > 16000 ? 16000 : hz) / 44100); d = 1 / (1 + g * (g + K)); }
        static constexpr float K = 0.20f;
        float one(float x, float *z) { float v1 = d * (z[0] + g * (x - z[1])), v2 = z[1] + g * v1; z[0] = 2 * v1 - z[0]; z[1] = 2 * v2 - z[1]; return K * v1; }
        float run(float x) { return one(one(x, s), s + 2); }
    };
    Bp v[B], l[B], r[B];
    float ve[B] = {0}, ce[B] = {0}, airLp = 0, vr = 0, yr = 1e-4f;
    int shift = 99;
    static float hz(int b) { return 110 * std::pow(9000 / 110.0f, b / (float)(B - 1)); }
    Vocoder() { for (int b = 0; b < B; b++) v[b].tune(hz(b)); formant(0); }
    void formant(int semis) { if (semis == shift) return; shift = semis; for (int b = 0; b < B; b++) { l[b].tune(hz(b) * std::pow(2.0f, semis / 12.0f)); r[b].g = l[b].g; r[b].d = l[b].d; } }
    void reset() { int k = shift; *this = Vocoder(); formant(k); }
    void run(float voice, float &L, float &R) {
        float yl = 0, yrr = 0, mean = 0;
        for (int b = 0; b < B; b++) mean += ce[b];
        mean = mean / B + 1e-5f;
        for (int b = 0; b < B; b++) {
            float a = std::fabs(v[b].run(voice)), cl = l[b].run(L), cr = r[b].run(R), c = 0.5f * (std::fabs(cl) + std::fabs(cr));
            ve[b] += (a - ve[b]) * (a > ve[b] ? 0.008f : 0.0012f);      // 3 ms up, 19 ms down
            ce[b] += (c - ce[b]) * 0.0005f;
            float g = ve[b] / std::sqrt((ce[b] + 0.02f * mean) * mean);   // half-way to a flat synth: dull sounds still talk
            yl += cl * g; yrr += cr * g;
        }
        airLp += (voice - airLp) * 0.51f;                       // s, t and f as they are, above 5 kHz
        float air = voice - airLp;
        vr += (voice * voice - vr) * 0.0002f;                   // as loud as the voice was (0.1 s)
        yr += (0.5f * (yl * yl + yrr * yrr) - yr) * 0.0002f;
        float lev = std::sqrt((vr + 1e-9f) / (yr + 1e-7f));
        if (lev > 30) lev = 30;
        L = yl * lev + air * 0.35f; R = yrr * lev + air * 0.35f;
    }
};
