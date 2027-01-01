// SPDX-License-Identifier: GPL-3.0-only
// The key tones are heard as the notes that were played: single notes, chords, repeats, with a voice over them.
#include "../src/keytone.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>
struct Ev { int at, note, on, vel; };
struct Play { double from, to; int note; float vel; };
static std::vector<Ev> hear(const std::vector<Play> &ps, double secs, float noise = 0, double cents = 0) {
    static KeyTone t; t.reset(); std::vector<Ev> out; int n = (int)(secs * 44100); srand(1);
    for (int i = 0; i < n; i++) {
        double s = 0, T = i / 44100.0;
        for (auto &p : ps) if (T >= p.from && T < p.to + 0.005) {   // an MPC pad: 1 ms attack, 5 ms release
            double g = std::min(1.0, (T - p.from) / 0.001) * (T > p.to ? 1 - (T - p.to) / 0.005 : 1);
            s += p.vel * 0.25 * g * std::sin(2 * M_PI * 4186.009 * std::pow(2.0, (p.note - 60 + cents / 100) / 12) * (T - p.from));
        }
        s += noise * (rand() / (double)RAND_MAX - 0.5);
        s = std::round(s * 32767) / 32767;
        t.push((float)s, [&](int k, int v) { out.push_back({i, k, 1, v}); }, [&](int k) { out.push_back({i, k, 0, 0}); });
    }
    return out;
}
static int bad = 0, tests = 0; static double late = 0;
static void expect(const char *what, const std::vector<Play> &ps, double secs, float noise = 0, double cents = 0) {
    auto ev = hear(ps, secs, noise, cents); std::vector<Play> left = ps; int extra = 0, offs = 0;
    for (auto &e : ev) {
        if (!e.on) { offs++; continue; }
        auto it = std::find_if(left.begin(), left.end(), [&](const Play &p) { double d = e.at / 44100.0 - p.from; return p.note == e.note && d >= 0 && d < 0.05; });
        if (it == left.end()) { extra++; continue; }
        late = std::max(late, e.at / 44100.0 - it->from);
        if (std::abs(e.vel - 127 * it->vel) > 22) { printf("  %s: note %d velocity %d, played %.0f\n", what, e.note, e.vel, 127 * it->vel); bad++; }
        left.erase(it);
    }
    tests++;
    if (!left.empty() || extra || offs != (int)ps.size() - (int)left.size() + extra) { bad++; printf("FAIL %s: %zu missed, %d extra, %d of %zu let go\n", what, left.size(), extra, offs, ps.size()); }
}
int main() {
    char name[64]; std::vector<Play> v;
    for (int n = 36; n <= 84; n++) v.push_back({0.1 + (n - 36) * 0.15, 0.2 + (n - 36) * 0.15, n, 0.8f});
    expect("every note C2 to C6", v, 8);
    expect("15 cents sharp", v, 8, 0, 15);
    for (int root = 48; root <= 72; root++) for (auto &iv : {std::vector<int>{0, 4, 7}, {0, 3, 7}, {0, 4, 7, 11}, {0, 3, 7, 10}, {0, 4, 7, 10, 14}}) {
        v.clear(); for (size_t i = 0; i < iv.size(); i++) if (root + iv[i] <= 84) v.push_back({0.1 + 0.004 * i, 0.6, root + iv[i], i % 2 ? 0.5f : 0.9f});
        snprintf(name, sizeof name, "chord on %d, %zu notes", root, iv.size()); expect(name, v, 0.8);
    }
    v.clear(); for (int i = 0; i < 16; i++) v.push_back({0.1 + i * 0.1, 0.16 + i * 0.1, 60, 0.7f}); expect("the same note, 1/16 at 150 BPM", v, 2);
    v.clear(); for (int i = 0; i < 8; i++) v.push_back({0.1 + i * 0.12, 0.22 + i * 0.12, i % 2 ? 62 : 60, 0.7f}); expect("a whole tone trill, no gaps", v, 2);
    v = {{0.1, 0.5, 60, 0.2f}, {0.7, 1.0, 60, 1.0f}}; expect("soft and loud", v, 1.5, 0.002f);
    expect("nothing but hiss", {}, 2, 0.006f);
    v = {{0.1, 0.5, 60, 0.8f}, {0.1, 0.5, 61, 0.8f}}; expect("a semitone together at C4", v, 1);
    v = {{0.1, 0.5, 48, 0.8f}, {0.1, 0.5, 49, 0.8f}}; expect("a semitone together at C3", v, 1);
    printf("key tones: %d checks, %d wrong, latest note %.1f ms\n", tests, bad, late * 1000);
    return bad != 0;
}
