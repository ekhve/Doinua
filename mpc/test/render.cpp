// SPDX-License-Identifier: GPL-3.0-only
// A minimal plug-in host for mpc/test/check.py: render PLUGIN IN.f32 OUT.f32 BLOCK BPM COPIES [INDEX=0..1 ...]
// IN and OUT: stereo 32-bit floats, 44.1 kHz. BPM 0: the song stands still. COPIES: that many plug-ins at once; copy n
// takes the parameters written n:INDEX=VALUE (and those without n:), and OUT holds the copies one after another.
#include "mpc_vst2_abi.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <vector>
static VstTimeInfo ti;
static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) { return op == audioMasterVersion ? 2400 : op == audioMasterGetTime ? (VstIntPtr)&ti : 0; }
int main(int c, char **v) {
    if (c < 7) return 2;
    void *lib = dlopen(v[1], RTLD_NOW);
    if (!lib) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    auto entry = (AEffect * (*)(audioMasterCallback)) dlsym(lib, "VSTPluginMain");
    FILE *f = fopen(v[2], "rb"), *o = fopen(v[3], "wb");
    if (!f || !o || !entry) return 1;
    fseek(f, 0, SEEK_END); size_t n = (size_t)ftell(f) / 8; rewind(f);
    std::vector<float> in(n * 2); if (fread(in.data(), 8, n, f) != n) return 1;
    int block = atoi(v[4]), copies = atoi(v[6]); double bpm = atof(v[5]), took = 0;
    std::vector<AEffect *> fx; std::vector<std::vector<float>> out(copies);
    for (int k = 0; k < copies; k++) {
        AEffect *e = entry(host);
        if (!e) { fprintf(stderr, "copy %d: none\n", k); return 1; }
        e->dispatcher(e, effOpen, 0, 0, nullptr, 0); e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 44100); e->dispatcher(e, effSetBlockSize, 0, block, nullptr, 0);
        for (int i = 7; i < c; i++) { int w, p; float x; if (sscanf(v[i], "%d:%d=%f", &w, &p, &x) == 3) { if (w == k) e->setParameter(e, p, x); } else if (sscanf(v[i], "%d=%f", &p, &x) == 2) e->setParameter(e, p, x); }
        e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
        fx.push_back(e); out[k].resize(n * 2);
    }
    std::vector<float> L(block), R(block);
    for (size_t at = 0; at < n; at += block) {
        int m = (int)(n - at < (size_t)block ? n - at : block);
        ti.samplePos = (double)at; ti.sampleRate = 44100; ti.tempo = bpm > 0 ? bpm : 120; ti.ppqPos = bpm > 0 ? at / 44100.0 * bpm / 60 : 0;
        ti.timeSigNumerator = ti.timeSigDenominator = 4; ti.flags = kVstTempoValid | kVstPpqPosValid | (bpm > 0 ? kVstTransportPlaying : 0);
        for (int k = 0; k < copies; k++) {
            for (int i = 0; i < m; i++) { L[i] = in[2 * (at + i)]; R[i] = in[2 * (at + i) + 1]; }
            float *io[2] = {L.data(), R.data()};
            auto t = std::chrono::steady_clock::now();
            fx[k]->processReplacing(fx[k], io, io, m);              // in place, as the MPC does
            took += std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
            for (int i = 0; i < m; i++) { out[k][2 * (at + i)] = L[i]; out[k][2 * (at + i) + 1] = R[i]; }
        }
    }
    for (auto &b : out) fwrite(b.data(), 8, n, o);
    fclose(o);
    for (auto *e : fx) { e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0); e->dispatcher(e, effClose, 0, 0, nullptr, 0); }
    AEffect *again = entry(host);                                   // a closed one's copy is used again
    printf("%.5f %d\n", took / (n / 44100.0) / copies, again != nullptr);
}
