/* SPDX-License-Identifier: GPL-3.0-only */
/* fxbus.c, the effects bus (ST-69, D-093):
 *   - a track without sends adds its block to the mix unchanged; with sends, also into the buses
 *   - the DELAY repeats a click after its TIME (fmini-1's dly_ms), quieter each time, and ends (no DC, no hum)
 *   - the DRIVE is a soft clip: a full-scale square stays under 1.0 and keeps its sign; silence stays silence
 *   - the CHORUS makes a delayed, moving copy and stops when its input does */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "kit_internal.h"

uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t k) { (void)k; }

static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)
#define FS 44100
#define N (FS * 6)
static int32_t out[N];

static void run(int track, const int32_t *in, int n)   /* n samples of track's input through the bus into out */
{
    int b, i;
    static int32_t x[KIT_BLOCK], mix[KIT_BLOCK];
    for (b = 0; b + KIT_BLOCK <= n; b += KIT_BLOCK) {
        kit__fx_begin();
        for (i = 0; i < KIT_BLOCK; i++) { x[i] = in ? in[b + i] : 0; mix[i] = 0; }
        kit__fx_track(track, x, mix);
        kit__fx_buses(mix);
        memcpy(&out[b], mix, sizeof mix);
    }
}

static int dub_sweep_peak(int moving)
{
    enum { WARM_BLOCKS = FS / KIT_BLOCK, SWEEP_BLOCKS = 32 * 14 };
    int32_t prev = 0;
    int peak = 0;
    run(0, NULL, N);                           /* discard the previous delay tail */
    kit_perform_fx(0, KIT_PERFORM_DUB, 127, 45);
    for (int b = 0; b < WARM_BLOCKS + SWEEP_BLOCKS; b++) {
        int32_t x[KIT_BLOCK], mix[KIT_BLOCK] = {0};
        if (moving && b >= WARM_BLOCKS && (b - WARM_BLOCKS) % 14 == 0)
            kit_perform_fx(0, KIT_PERFORM_DUB, 127, 46 + (b - WARM_BLOCKS) / 14);
        kit__fx_begin();
        for (int i = 0; i < KIT_BLOCK; i++)
            x[i] = (int32_t)(10000 * sin(6.283185307179586 * 440 * (b * KIT_BLOCK + i) / FS));
        kit__fx_track(0, x, mix);
        kit__fx_buses(mix);
        for (int i = 0; i < KIT_BLOCK; i++) {
            int jump = abs(mix[i] - prev);
            if (b >= WARM_BLOCKS && jump > peak) peak = jump;
            prev = mix[i];
        }
    }
    run(0, NULL, N);
    return peak;
}

static int perform_bypass_edge_peak(int pair, int from_x, int to_x, int y, int *held_peak)
{
    int edge_peak = 0, before_peak = 0;
    for (int phase = 0; phase < 64; phase++) {
        int32_t previous = 0;
        kit_perform_fx(-1, pair, 0, 0);
        kit_perform_fx(0, pair, from_x, y);
        for (int b = 0; b < 32; b++) {
            int32_t x[KIT_BLOCK], mix[KIT_BLOCK] = {0};
            kit__fx_begin();
            for (int i = 0; i < KIT_BLOCK; i++)
                x[i] = (int32_t)(10000 * sin(6.283185307179586 * 440 *
                                             (b * KIT_BLOCK + i + phase) / FS));
            kit__fx_track(0, x, mix);
            for (int i = 0; i < KIT_BLOCK; i++) {
                int jump = abs(mix[i] - previous);
                if (b >= 22 && jump > before_peak) before_peak = jump;
                previous = mix[i];
            }
        }
        kit_perform_fx(0, pair, to_x, y);
        {
            int32_t x[KIT_BLOCK], mix[KIT_BLOCK] = {0};
            kit__fx_begin();
            for (int i = 0; i < KIT_BLOCK; i++)
                x[i] = (int32_t)(10000 * sin(6.283185307179586 * 440 *
                                             (32 * KIT_BLOCK + i + phase) / FS));
            kit__fx_track(0, x, mix);
            int jump = abs(mix[0] - previous);
            if (jump > edge_peak) edge_peak = jump;
        }
    }
    *held_peak = before_peak;
    return edge_peak;
}

int main(void)
{
    static int32_t in[N];
    kit_fx_t f = { 0, 60, 40, 1, 64, 60, 127 };     /* DIGITAL, TIME 64, FEEDBACK 60, MIX 127 */
    int i, peak1 = 0, at1 = -1, peak2 = 0, at2 = -1, late = 0, d = 10 + 64 * 64 * 1390 / 16129;   /* ms */
    int dn = d * FS / 1000;

    memset(in, 0, sizeof in);
    in[100] = 30000;
    run(0, in, N);
    CHECK(out[100] == 30000, "no sends: the block passes unchanged (%d)", (int)out[100]);
    for (i = 101; i < N; i++) CHECK(out[i] == 0, "no sends: nothing after (%d at %d)", (int)out[i], i);

    kit_fx_bus(&f);
    CHECK(kit_delay_ms_of() == d, "displayed time matches DIGITAL delay");
    f.dly_type = 3;
    kit_fx_bus(&f);
    CHECK(kit_delay_ms_of() == 31 + d / 10, "displayed time follows SLAP scaling");
    f.dly_type = 1;
    f.dly_time = 127;
    kit_fx_bus(&f);
    CHECK(kit_delay_ms_of() == 743, "displayed time accounts for the delay line limit");
    f.dly_time = 64;
    kit_fx_bus(&f);
    kit_track_sends(0, 0, 0, 127, 0);
    memset(out, 0, sizeof out);
    run(0, in, N);
    for (i = 200; i < N; i++) {
        int a = abs(out[i]);
        if (i < 100 + dn + dn / 2 && a > peak1) { peak1 = a; at1 = i; }
        if (i > 100 + dn + dn / 2 && i < 100 + 2 * dn + dn / 2 && a > peak2) { peak2 = a; at2 = i; }
    }
    CHECK(abs(at1 - (100 + dn)) < 4, "DELAY's first echo after its TIME, %d ms (%d samples, at %d)", d, dn, at1 - 100);
    CHECK(abs(at2 - (100 + 2 * dn)) < 6 && peak2 < peak1 && peak2 > 0, "a second, quieter (%d < %d)", peak2, peak1);
    for (i = N - FS / 2; i < N; i++) late |= out[i];
    CHECK(!late, "and it ends: silence half a second before the end (no DC, no hum)");

    CHECK(kit_delay_tone_of() == 127, "the delay starts with its type's original tone");
    {
        int tones[] = { 0, 126 };
        int echo[2] = { 0, 0 };
        int setting;
        for (setting = 0; setting < 2; setting++) {
            kit_delay_tone(tones[setting]);
            CHECK(kit_delay_tone_of() == tones[setting], "delay tone reads back");
            run(0, in, N);
            CHECK(out[100] == 30000, "setting delay tone leaves the dry signal unchanged");
            for (i = 100 + dn - 4; i < 100 + dn + 8; i++) {
                int a = abs(out[i]);
                if (a > echo[setting]) echo[setting] = a;
            }
        }
        CHECK(echo[0] > 0 && echo[0] < echo[1], "dark tone softens the impulse echo (%d < %d)", echo[0], echo[1]);
        kit_delay_tone(127);
        run(0, in, N);
        CHECK(abs(out[at1]) == peak1, "type tone restores the original impulse echo");
    }

    kit_track_sends(0, 127, 0, 0, 0);
    for (i = 0; i < N; i++) in[i] = i < FS / 2 ? ((i / 50) & 1 ? 32767 : -32767) : 0;
    memset(out, 0, sizeof out);
    run(0, in, N);
    for (i = 0; i < FS / 2; i++)
        CHECK(abs(out[i]) <= 32768 && (out[i] > 0) == (in[i] > 0), "DRIVE: a full square is clipped softly under 1.0, its sign kept (%d at %d)", (int)out[i], i);
    for (i = FS / 2; i < N; i++) CHECK(out[i] == 0, "DRIVE: silence stays silence (%d at %d)", (int)out[i], i);

    {
        enum { BLOCKS = KIT_BLOCK * 16 };
        kit_dirt_t f = {127, 127, 127}, read;
        kit_track_sends(0, 0, 0, 0, 0);
        for (i = 0; i < BLOCKS; i++) in[i] = (i & 1) ? 12000 : -3000;
        kit_track_dirt(0, &f);
        CHECK(kit__fx_sends(0) && !kit__fx_sends(1), "DIRT routes only its track");
        run(0, in, BLOCKS);
        CHECK(out[0] == 0 && out[1] == 8192, "3-bit crush quantizes the output (%d, %d)", (int)out[0], (int)out[1]);
        CHECK(kit_track_dirt_curve(0, in[1]) == out[1], "the static curve matches the quantized output");
        f = (kit_dirt_t){0, 0, 127};
        kit_track_dirt(0, &f);
        for (i = 0; i < BLOCKS; i++) in[i] = (i & 1) ? 8000 : -8000;
        run(0, in, BLOCKS);
        CHECK(abs(out[BLOCKS - 1]) < 1000, "dark DIRT tone attenuates the alternating input");
        f = (kit_dirt_t){127, 0, 0};
        kit_track_dirt(0, &f);
        kit_track_dirt_of(0, &read);
        CHECK(read.crush == 127 && read.tone == 0 && read.mix == 0, "DIRT reads back its settings");
        kit_track_sends(0, 127, 0, 0, 0);
        run(0, in, BLOCKS);
        CHECK(!memcmp(out, in, BLOCKS * sizeof *in), "zero DIRT MIX keeps the dry samples");
        f = (kit_dirt_t){0, 127, 127};
        kit_track_dirt(0, &f);
    }

    {
        kit_fx_t base;
        kit_dirt_t base_dirt;
        int old_time = kit_delay_ms_of();
        kit_track_sends(0, 0, 0, 0, 0);
        memset(in, 0, sizeof in);
        in[100] = 22000;
        kit_perform_fx(0, KIT_PERFORM_DUB, 127, 0);
        CHECK(kit__fx_sends(0) && !kit__fx_sends(1), "DUB routes the selected track only");
        run(0, in, N);
        CHECK(out[541] > 0 && kit_delay_ms_of() == old_time, "DUB overlays a ten ms echo without changing TIME");
        kit_fx_bus_of(&base);
        CHECK(base.dly_time == 64 && base.dly_fb == 60 && !kit_track_send_of(0, KIT_SEND_DELAY), "DUB preserves base delay settings");
        {
            int fixed = dub_sweep_peak(0), moving = dub_sweep_peak(1);
            CHECK(fixed > 0 && moving < fixed * 2, "DUB time sweep has no large sample jumps (held %d, moving %d)", fixed, moving);
        }
        kit_perform_fx(0, KIT_PERFORM_SPACE, 127, 0);
        kit__fx_begin();
        in[0] = 8000;
        kit__fx_track(0, in, out);
        CHECK(kit__fx_rev_in()[0] > 7000 && !kit_track_send_of(0, KIT_SEND_REVERB), "SPACE overlays reverb send");
        kit_perform_fx(0, KIT_PERFORM_DIRT, 0, 127);
        kit__fx_begin();
        in[0] = 12000;
        kit__fx_track(0, in, out);
        kit_track_dirt_of(0, &base_dirt);
        CHECK(in[0] == 8192 && !base_dirt.crush, "DIRT overlays crush without changing the track setting");
        kit_perform_fx(-1, KIT_PERFORM_DIRT, 0, 0);
        CHECK(!kit__fx_sends(0), "clearing the performance overlay restores base routing");
    }

    {
        int energies[2] = {0, 0}, test;
        enum { LEN = KIT_BLOCK * 128 };
        for (test = 0; test < 2; test++) {
            int hz = test ? 1000 : 100;
            kit_perform_fx(-1, KIT_PERFORM_WAH, 0, 0);
            kit_perform_fx(0, KIT_PERFORM_WAH, 56, 64);
            for (i = 0; i < LEN; i++)
                in[i] = (int32_t)(4000 * sin(i * (6.283185307179586 / FS) * hz));
            run(0, in, LEN);
            for (i = LEN / 2; i < LEN; i++) energies[test] += abs(out[i]);
        }
        CHECK(energies[0] > 0 && energies[1] > 4 * energies[0], "WAH passes the sweep band (%d > %d)",
              energies[1], energies[0]);
        kit_perform_fx(-1, KIT_PERFORM_WAH, 0, 0);
        run(0, in, LEN);
        CHECK(!memcmp(out, in, LEN * sizeof *in), "clearing WAH restores the input");
        memset(in, 0, sizeof in);
        for (i = 0; i < LEN / 2; i++)
            in[i] = (int32_t)(4500 * sin(i * (6.283185307179586 / FS) * 5657));
        kit_perform_fx(0, KIT_PERFORM_WAH, 127, 127);
        run(0, in, N);
        for (i = N - FS / 2; i < N && !out[i]; i++) {}
        CHECK(i == N, "WAH stops ringing at maximum sweep and sharpness");
        kit_perform_fx(-1, KIT_PERFORM_WAH, 0, 0);
    }

    {
        int held, edge = perform_bypass_edge_peak(KIT_PERFORM_WAH, 0, 4, 64, &held);
        CHECK(edge < held * 2, "WAH activation crossfades without a hard edge (%d < 2 * %d)", edge, held);
        edge = perform_bypass_edge_peak(KIT_PERFORM_WAH, 4, 0, 64, &held);
        CHECK(edge < held * 2, "WAH bypass crossfades without a hard edge (%d < 2 * %d)", edge, held);
        edge = perform_bypass_edge_peak(KIT_PERFORM_SPACE, 0, 4, 64, &held);
        CHECK(edge < held * 2, "SPACE activation crossfades without a hard edge (%d < 2 * %d)", edge, held);
        edge = perform_bypass_edge_peak(KIT_PERFORM_SPACE, 4, 0, 64, &held);
        CHECK(edge < held * 2, "SPACE bypass crossfades without a hard edge (%d < 2 * %d)", edge, held);
        kit_perform_fx(-1, KIT_PERFORM_SPACE, 0, 0);
    }

    {
        enum { FADE = 16 * KIT_BLOCK, STEADY = 32 * KIT_BLOCK };
        for (i = 0; i < STEADY; i++) in[i] = 10000;
        /* Constant input isolates the level step from the waveform at the bypass edge. */
        kit_perform_fx(0, KIT_PERFORM_WAH, 2, 114);
        run(0, in, STEADY);
        CHECK(abs(out[0] - in[0]) <= 24, "WAH near-zero engagement starts gently (%d)", (int)out[0]);
        int32_t wet = out[STEADY - 1];
        kit_perform_fx(0, KIT_PERFORM_WAH, 0, 114);
        run(0, in, STEADY);
        CHECK(abs(out[0] - wet) <= 24, "WAH near-zero bypass starts gently (%d to %d)", (int)wet, (int)out[0]);
        CHECK(!memcmp(out + FADE, in + FADE, (STEADY - FADE) * sizeof *in), "WAH settles to exact bypass");
        kit_perform_fx(-1, KIT_PERFORM_WAH, 0, 0);
    }

    {
        enum { LEN = KIT_BLOCK * 512 };
        int tone, window, energy[2][2] = {{0, 0}, {0, 0}};
        for (tone = 0; tone < 2; tone++) {
            int hz = tone ? 3000 : 80;
            for (i = 0; i < LEN; i++) in[i] = (int32_t)(4000 * sin(i * (6.283185307179586 / FS) * hz));
            kit_perform_fx(-1, KIT_PERFORM_WOBBLE, 0, 0);
            kit_perform_fx(0, KIT_PERFORM_WOBBLE, 127, 127);
            run(0, in, LEN);
            for (window = 0; window < 2; window++) {
                int start = window ? 2150 : 4700;
                for (i = start; i < start + 400; i++) energy[tone][window] += abs(out[i]);
            }
        }
        CHECK(energy[0][0] > energy[0][1] / 2 && energy[0][1] > energy[0][0] / 2,
              "WOBBLE keeps the low-frequency fundamental through the cycle");
        CHECK(energy[1][0] > 5 * energy[1][1], "WOBBLE varies cutoff (%d > %d)", energy[1][0], energy[1][1]);
        kit_perform_fx(-1, KIT_PERFORM_WOBBLE, 0, 0);
        kit_perform_fx(0, KIT_PERFORM_WOBBLE, 0, 127);
        run(0, in, LEN);
        {
            int slow = 0;
            for (i = 2150; i < 2550; i++) slow += abs(out[i]);
            CHECK(slow > 4 * energy[1][1], "WOBBLE SPEED changes the cutoff cycle");
        }
        run(1, in, LEN);
        CHECK(!memcmp(out, in, LEN * sizeof *in), "WOBBLE affects only its selected track");
        kit_perform_fx(0, KIT_PERFORM_WOBBLE, 127, 0);
        run(0, in, LEN);
        CHECK(!memcmp(out, in, LEN * sizeof *in), "zero WOBBLE depth bypasses the filter");
    }

    {
        int32_t dry[KIT_BLOCK] = {8000};
        int32_t mix[KIT_BLOCK] = {0};
        kit_track_sends(0, 0, 0, 40, 20);
        kit__fx_mod(0, 0, -40, 90);
        kit__fx_begin();
        kit__fx_track(0, dry, mix);
        CHECK(kit__fx_rev_in()[0] > 6800, "positive wheel offset adds reverb");
        CHECK(kit_track_send_of(0, KIT_SEND_DELAY) == 40 && kit_track_send_of(0, KIT_SEND_REVERB) == 20,
              "wheel FX routes retain the base sends");
        CHECK(!kit__fx_sends(1), "wheel FX routing applies to the selected track only");
        kit__fx_mod(0, 0, 0, 0);
        kit_track_sends(0, 0, 0, 0, 0);
        CHECK(!kit__fx_sends(0), "zero wheel offsets restore dry routing");
    }

    kit_track_sends(0, 0, 127, 0, 0);
    memset(in, 0, sizeof in);
    for (i = 0; i < FS; i++) in[i] = (i / 100) & 1 ? 8000 : -8000;
    memset(out, 0, sizeof out);
    run(0, in, N);
    {
        int diff = 0, tail = 0;
        for (i = FS / 4; i < FS; i++) diff |= out[i] != in[i];
        for (i = N - FS / 2; i < N; i++) tail |= out[i];
        CHECK(diff, "CHORUS: a delayed, moving copy is added");
        CHECK(!tail, "CHORUS: it stops when its input does");
    }
    {
        /* D-273, D-286: each voicing of the network: silent until its shortest line (swept shorter by its depth), a longer tail at a larger SIZE,
         * and it dies away (the last samples truncate towards zero) */
        static const char *const NAME[4] = { "ROOM", "PLATE", "HALL", "SPRING" };
        static const int FIRST[4] = { 89 - 16, 149 - 24, 181 - 24, 211 - 10 };   /* the shortest line less its sweep */
        static int16_t tank[2966];
        for (int type = 0; type < 4; ++type) {
            int32_t early = 0, late[2] = {0, 0}, end = 0;
            for (int pass = 0; pass < 2; ++pass) {
                memset(tank, 0, sizeof tank);
                kit__fdn_voice(type);
                kit__fdn_clear();
                kit__fdn_shape(kit__fdn_tail_ms(pass ? 127 : 0));
                for (int n = 0; n < 4 * FS; ++n) {
                    int32_t y = kit__fdn_tick(tank, n == 0 ? 16000 : 0, 21300);
                    if (n < FIRST[type]) early |= y;
                    if (n >= 4 * FIRST[type] && n < FS / 4) late[pass] += y < 0 ? -y : y;   /* the tail after the build */
                    if (n >= 4 * FS - FS / 10) end |= y;
                }
            }
            CHECK(!early, "%s has no output before its first line", NAME[type]);
            CHECK(late[1] > late[0], "%s: SIZE makes the tail longer", NAME[type]);
            CHECK(!end, "%s dies away", NAME[type]);
        }
    }
    printf("fxbus: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
