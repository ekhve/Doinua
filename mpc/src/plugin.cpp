// SPDX-License-Identifier: GPL-3.0-only
// Doinua Vox and Doinua Synth: effects for the MPC Sample's Knob FX, Input FX and SampQOL's inserts (docs: mpc/README.md).
// VOX=1 builds the vocoder, VOX=0 the synth.
#include "mpc_plugin.h"
#include "doinua_core.h"
#include "keytone.h"
#include "vocoder.h"
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>
#ifndef VOX
#define VOX 1
#endif

struct Sound { const char *name; short engine, preset; float gain; bool held; };
static const Sound SOUNDS[] = {
#include "sounds.inc"
};
static constexpr int NSOUNDS = sizeof SOUNDS / sizeof *SOUNDS;

enum { SRC_PADS = 0, SRC_HOLD, SRC_FIRST };
struct Prog { const char *name; signed char deg[4]; bool seventh; };
static const Prog PROGS[] = {                   // degrees of the key, one a step
    {"Pop", {0, 4, 5, 3}, false}, {"Sad", {5, 3, 0, 4}, false}, {"Doo-wop", {0, 5, 3, 4}, false},
    {"Jazz", {1, 4, 0, 0}, true}, {"Soul", {3, 2, 1, 0}, true}, {"Two", {0, 0, 3, 3}, false}, {"Dark", {0, 5, 2, 6}, false}};
static const char *const KEYS[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const double EACH[5] = {1, 2, 4, 8, 16};

static std::vector<std::string> sourceNames() { std::vector<std::string> v{"Pads", "Hold"}; for (auto &p : PROGS) v.push_back(p.name); return v; }
static std::vector<std::string> keyNames() { std::vector<std::string> v; for (int m = 0; m < 2; m++) for (auto k : KEYS) v.push_back(std::string(k) + (m ? "m" : "")); return v; }
static bool usable(const Sound &s) { return !VOX || s.held; }
static std::vector<std::string> soundNames() { std::vector<std::string> v; for (auto &s : SOUNDS) if (usable(s)) v.push_back(s.name); return v; }

static std::atomic<bool> busy{false};           // this copy of the library already is a plug-in

class Doinua : public mpc::Plugin {
public:
    enum { P_SOUND, P_SOURCE, P_KEY, P_EACH, P_A, P_B };      // A, B: Vox FORMANT, MIX; Synth TONE, SPACE
    static mpc::PluginInfo describe() {
        mpc::PluginInfo i;
        i.name = VOX ? "Doinua Vox" : "Doinua Synth"; i.vendor = "Doinua"; i.version = 100;
        i.uniqueId = VOX ? MPC_FOURCC('D', 'n', 'V', 'x') : MPC_FOURCC('D', 'n', 'S', 'y');
        i.tailSamples = 88200;
        return i;
    }
    Doinua() : mpc::Plugin(describe()) {
        addParam(mpc::choiceParam("sound", "Sound", soundNames()));
        addParam(mpc::choiceParam("chords", "Chords", sourceNames(), VOX ? SRC_FIRST : SRC_PADS));
        addParam(mpc::choiceParam("key", "Key", keyNames()));
        addParam(mpc::choiceParam("each", "Each", {"1 beat", "2 beats", "1 bar", "2 bars", "4 bars"}, 2));
        if (VOX) { addParam(mpc::intParam("formant", "Voice", -12, 12, 0)); addParam(mpc::floatParam("mix", "Mix", 0, 100, 100, "%", 0)); }
        else { addParam(mpc::floatParam("tone", "Tone", 0, 100, 100, "%", 0)); addParam(mpc::floatParam("space", "Space", 0, 100, 20, "%", 0)); }
        dc_init();
    }
    ~Doinua() override { dc_init(); busy = false; }
    void reset() override { allOff(); tone_.reset(); voc_.reset(); have_ = 0; chord_ = -1; sound_ = -1; space_ = -1; lpL_ = lpR_ = 0; }
    void process(mpc::ProcessContext &c) override {
        pick((int)get(P_SOUND));
        int src = (int)get(P_SOURCE), key = (int)get(P_KEY);
        if (src != src_ || key != key_) { allOff(); chord_ = -1; src_ = src; key_ = key; }
        if (src != SRC_PADS) follow(c, src, key);
        const float a = get(P_A), b = get(P_B) / 100;
        if (VOX) voc_.formant((int)a);
        else if ((int)(b * 127) != space_) { space_ = (int)(b * 127); dc_reverb(space_); }
        const float cut = 1 - std::exp(-2 * (float)M_PI * 150 * std::pow(120.0f, a / 100) / 44100);
        const float *il = c.inputs[0], *ir = c.numInputs > 1 ? c.inputs[1] : c.inputs[0];
        float *ol = c.outputs[0], *orr = c.numOutputs > 1 ? c.outputs[1] : c.outputs[0];
        for (int i = 0; i < c.numFrames; i++) {
            float L = il[i], R = ir[i], voice = 0.5f * (L + R), y[2];
            // Vox: the keys are what differs left to right (the voice stays); Synth: anything on the left is a key tone
            if (src == SRC_PADS) tone_.push(VOX ? 0.5f * (L - R) : L, [this](int n, int v) { dc_on(n, v); held_[n] = true; }, [this](int n) { dc_off(n); held_[n] = false; });
            if (!have_) { dc_render(buf_); have_ = DC_BLOCK; }
            y[0] = buf_[2 * (DC_BLOCK - have_)] * gain_; y[1] = buf_[2 * (DC_BLOCK - have_) + 1] * gain_; have_--;
            if (VOX) {
                voc_.run(voice, y[0], y[1]);
                y[0] = voice + (y[0] - voice) * b; y[1] = voice + (y[1] - voice) * b;
            } else if (a < 99.5f) { y[0] = lpL_ += (y[0] - lpL_) * cut; y[1] = lpR_ += (y[1] - lpR_) * cut; }
            ol[i] = std::tanh(y[0]); orr[i] = std::tanh(y[1]);
        }
    }
private:
    void pick(int want) {                       // the want-th usable sound
        if (want == sound_) return;
        int n = -1;
        for (int i = 0; i < NSOUNDS; i++) if (usable(SOUNDS[i]) && ++n == want) { allOff(); dc_sound(SOUNDS[i].engine, SOUNDS[i].preset); gain_ = SOUNDS[i].gain / 32768; break; }
        sound_ = want; chord_ = -1; space_ = -1;
    }
    void allOff() { for (int n = 0; n < 128; n++) if (held_[n]) { dc_off(n); held_[n] = false; } tone_.reset(); }
    void follow(const mpc::ProcessContext &c, int src, int key) {   // the chord of this place in the song; stopped: the first
        const mpc::Transport &t = c.transport;
        long step = 0;
        if (src >= SRC_FIRST && t.valid && t.playing && t.ppqValid) step = (long)std::floor(t.ppqPos / EACH[(int)get(P_EACH)] + 1e-6);
        int at = src == SRC_HOLD ? 0 : (int)(((step % 4) + 4) % 4);
        if (at == chord_) return;
        allOff(); chord_ = at;
        static const int MAJ[7] = {0, 2, 4, 5, 7, 9, 11}, MIN[7] = {0, 2, 3, 5, 7, 8, 10};
        const int *sc = key >= 12 ? MIN : MAJ, root = key % 12;
        const Prog *p = src == SRC_HOLD ? nullptr : &PROGS[src - SRC_FIRST];
        int deg = p ? p->deg[at] : 0, n = p && p->seventh ? 4 : 3;
        play(36 + (root + sc[deg]) % 12 + 12);                      // the root below
        for (int i = 0; i < n; i++) play(57 + (root + sc[(deg + 2 * i) % 7] - 57 % 12 + 12) % 12);   // the chord, A3 to G#4: close to the one before
    }
    void play(int n) { if (!held_[n]) { dc_on(n, 100); held_[n] = true; } }
    KeyTone tone_; Vocoder voc_;
    bool held_[128] = {false};
    int16_t buf_[2 * DC_BLOCK];
    int have_ = 0, sound_ = -1, src_ = -1, key_ = -1, chord_ = -1, space_ = -1;
    float gain_ = 0, lpL_ = 0, lpR_ = 0;
};

// Doinua's engines keep their state in globals: one library, one synth. Each further plug-in loads its own copy of this
// library from memory, which has globals of its own. Called on the host's UI thread only.
typedef AEffect *(*entry_t)(audioMasterCallback);
static AEffect *another(audioMasterCallback host) {
    static entry_t copies[32];
    static int n;
    for (int i = 0; i < n; i++) if (AEffect *e = copies[i](host)) return e;
    Dl_info me;
    if (n == 32 || !dladdr((void *)&another, &me) || !me.dli_fname) return nullptr;
    int in = open(me.dli_fname, O_RDONLY | O_CLOEXEC), out = (int)syscall(SYS_memfd_create, "doinua-copy", 1u);
    char buf[65536], path[64];
    ssize_t k = -1;
    if (in >= 0 && out >= 0) while ((k = read(in, buf, sizeof buf)) > 0) if (write(out, buf, (size_t)k) != k) { k = -1; break; }
    void *lib = nullptr;
    if (k == 0) { std::snprintf(path, sizeof path, "/proc/self/fd/%d", out); lib = dlopen(path, RTLD_NOW | RTLD_LOCAL); }
    if (in >= 0) close(in);
    // `out` stays open: its number is the copy's name, and the next copy needs another one
    entry_t f = lib ? (entry_t)dlsym(lib, "VSTPluginMain") : nullptr;
    if (!f) { if (out >= 0) close(out); mpc::log("Doinua: no second copy: %s", lib ? "no entry" : dlerror()); return nullptr; }
    copies[n++] = f;
    return f(host);
}
static bool isCopy() { Dl_info me; return dladdr((void *)&another, &me) && me.dli_fname && !std::strncmp(me.dli_fname, "/proc/self/fd/", 14); }

extern "C" MPC_EXPORT AEffect *VSTPluginMain(audioMasterCallback host) {
    if (host != nullptr && host(nullptr, audioMasterVersion, 0, 0, nullptr, 0.0f) == 0) return nullptr;
    if (busy.exchange(true)) return isCopy() ? nullptr : another(host);
    return mpc::detail::createEffect(new Doinua(), host);
}
