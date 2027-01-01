// SPDX-License-Identifier: GPL-3.0-only
// Key tones: the MPC Sample gives an effect no notes, only sound. The pads play a sine (KEYS.wav, C8 on note C4) at the
// pitch of each note; this hears which sines sound and turns them into note on / off. The sine is in opposite phase left
// and right, so (L - R) / 2 holds only the keys and (L + R) / 2 only a voice that is the same on both sides.
#pragma once
#include <cmath>
#include <cstring>
struct KeyTone {
    static constexpr int N = 1024, HOP = 128, LO = 36, HI = 84;
    static constexpr float C4_HZ = 4186.009f, FULL = 0.25f;     // the tone's frequency on note 60 and its peak in the file
    float ring[N], win[N], re[N], im[N], cs[N / 2], sn[N / 2];
    float was[128], top[128];
    bool on[128];
    int miss[128], pos, left;
    KeyTone() {
        for (int i = 0; i < N; i++) win[i] = 0.5f - 0.5f * std::cos(2 * (float)M_PI * i / N);
        for (int i = 0; i < N / 2; i++) { cs[i] = std::cos(2 * (float)M_PI * i / N); sn[i] = -std::sin(2 * (float)M_PI * i / N); }
        reset();
    }
    void reset() { std::memset(ring, 0, sizeof ring); for (int k = 0; k < 128; k++) { was[k] = top[k] = 0; on[k] = false; miss[k] = 0; } pos = 0; left = HOP; }
    template <class On, class Off> void push(float x, On noteOn, Off noteOff) {
        ring[pos] = x; pos = (pos + 1) & (N - 1);
        if (--left) return;
        left = HOP; look(noteOn, noteOff);
    }
private:
    void fft() {
        for (int i = 1, j = 0; i < N; i++) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; } }
        for (int len = 2; len <= N; len <<= 1)
            for (int g = 0, st = N / len; g < N; g += len)
                for (int k = 0; k < len / 2; k++) {
                    int a = g + k, b = a + len / 2;
                    float wr = cs[k * st], wi = sn[k * st], tr = wr * re[b] - wi * im[b], ti = wr * im[b] + wi * re[b];
                    re[b] = re[a] - tr; im[b] = im[a] - ti; re[a] += tr; im[a] += ti;
                }
    }
    template <class On, class Off> void look(On noteOn, Off noteOff) {
        float mag[N / 2], now[128] = {0}, loud = 0;
        for (int i = 0; i < N; i++) { re[i] = ring[(pos + i) & (N - 1)] * win[i]; im[i] = 0; }
        fft();
        for (int i = 0; i < N / 2; i++) { mag[i] = std::sqrt(re[i] * re[i] + im[i] * im[i]) * (4.0f / N); if (i > 15 && mag[i] > loud) loud = mag[i]; }
        for (int i = 16; i < N / 2 - 1; i++) {
            if (mag[i] < 0.004f || mag[i] < 0.12f * loud || mag[i] <= mag[i - 1] || mag[i] < mag[i + 1]) continue;
            float a = std::log(mag[i - 1] + 1e-9f), b = std::log(mag[i]), c = std::log(mag[i + 1] + 1e-9f);
            float off = 0.5f * (a - c) / (a - 2 * b + c), lev = std::exp(b - 0.25f * (a - c) * off);  // the true peak, between bins
            float hz = (i + off) * 44100.0f / N, n = 60 + 12 * std::log2(hz / C4_HZ);
            int k = (int)std::lround(n);
            if (k < LO || k > HI || std::fabs(n - k) > 0.42f) continue;
            if (lev > now[k]) now[k] = lev;
        }
        for (int k = LO; k <= HI; k++) {
            float m = now[k];
            if (!on[k]) {       // the same note twice, and the window three quarters full of it: its level is known
                if (m > 0 && was[k] > 0 && m < 1.35f * was[k] && m > 0.74f * was[k]) {
                    float v = 127 * m / (0.95f * FULL);
                    on[k] = true; top[k] = m; miss[k] = 0;
                    noteOn(k, v > 127 ? 127 : v < 15 ? 15 : (int)v);
                }
            } else {
                if (m > top[k]) top[k] = m;
                if (m < 0.35f * top[k]) miss[k]++; else miss[k] = 0;
                if (miss[k] >= 2) { on[k] = false; noteOff(k); m = 0; }
            }
            was[k] = m;
        }
    }
};
