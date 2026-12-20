/* SPDX-License-Identifier: GPL-3.0-only */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "kit_internal.h"

static uint8_t sample_flash[KIT_SMP_RATE];
const uint8_t *kit__smp_base(void) { return sample_flash; }

static void encode_fixture(int fixture)
{
    kit_ima_t state = {0, 0};
    unsigned random = 17;
    for (int i = 0; i < KIT_SMP_RATE * 2; ++i) {
        double seconds = (double)i / KIT_SMP_RATE - .3;
        int target = 0;
        if (seconds >= 0 && seconds < (fixture == 5 ? 1.0 : .85)) {
            double phase = seconds * 6.283185307179586 * 220;
            if (fixture == 1) target = (int)(12000 * sin(phase));
            if (fixture == 2) target = (int)(12000 * sin(phase) * exp(-2.2 * seconds));
            if (fixture == 5) { /* synthetic piano from the owner's listening comparison */
                double envelope = fmin(1, seconds/.007) * fmin(1, (1-seconds)/.015);
                target = (int)(26000 * envelope * (.45*sin(phase)*exp(-2.2*seconds)
                       + .22*sin(2.003*phase)*exp(-4*seconds) + .13*sin(4.012*phase)*exp(-15*seconds)));
            }
            if (fixture == 3 && seconds < .06) target = (int)(8000 * sin(phase));
            if (fixture == 4) {
                random = random * 1664525u + 1013904223u;
                target = (int)((random >> 16) & 32767u) - 16384;
            }
        }
        /* Choose the nibble nearest the test signal using the real decoder. */
        int code = 0, error = 65536;
        for (int nibble = 0; nibble < 16; ++nibble) {
            kit_ima_t candidate = state;
            int delta = abs(kit__ima_decode(&candidate, nibble) - target);
            if (delta < error) {
                error = delta;
                code = nibble;
            }
        }
        kit__ima_decode(&state, code);
        if (i & 1) sample_flash[i / 2] |= (uint8_t)(code << 4);
        else sample_flash[i / 2] = (uint8_t)code;
    }
}


static int check_playback(int fade)
{
    enum { FIRST = 6600, LOOP_FIRST = 9000, LOOP_END = 11000, END = 14000 };
    const kit__loop_t loop = { LOOP_FIRST, LOOP_END, fade, KIT__LOOP_FORWARD };
    kit_ima_t initial, restart, decoded;
    kit__loop_forward_t reader;
    int16_t reference[END - FIRST];
    int16_t sample;
    encode_fixture(1);
    kit_smp_state_at(0, FIRST, &initial);
    if (!kit__smp_loop_restart(0, FIRST, END, &initial, &loop, &restart)) return 0;
    decoded = initial;
    for (int i = FIRST; i < END; ++i)
        reference[i - FIRST] = (int16_t)kit__ima_decode(&decoded, (sample_flash[i / 2] >> ((i & 1) * 4)) & 15);

    if (!kit__loop_forward_init(&reader, FIRST, END, &initial, &restart, &loop)) return 0;
    for (int i = FIRST; i < LOOP_END; ++i) {
        if (!kit__loop_forward_next(&reader, sample_flash, 1, &sample)) return 0;
        if (i < LOOP_END - fade && sample != reference[i - FIRST]) return 0;
        if (fade && i >= LOOP_END - fade) {
            int n = i - (LOOP_END - fade);
            int weight = (n + 1) * 4096 / fade;
            int expected = (reference[i - FIRST] * (4096 - weight) +
                            reference[LOOP_FIRST + n - FIRST] * weight) / 4096;
            if (sample != expected) return 0;
        }
    }
    for (int i = 0; i < KIT_SMP_RATE * 4; ++i)
        if (!kit__loop_forward_next(&reader, sample_flash, 1, &sample)) return 0;
    for (int i = 0; i < END - FIRST + fade; ++i)
        if (!kit__loop_forward_next(&reader, sample_flash, 0, &sample)) break;
    if (reader.pos != END || kit__loop_forward_next(&reader, sample_flash, 0, &sample)) return 0;

    if (!kit__loop_forward_init(&reader, FIRST, END, &initial, &restart, &loop)) return 0;
    for (int i = FIRST; i < END; ++i)
        if (!kit__loop_forward_next(&reader, sample_flash, 0, &sample) || sample != reference[i - FIRST]) return 0;
    return !kit__loop_forward_next(&reader, sample_flash, 0, &sample);
}

static int check_ping(int span)
{
    enum { FIRST = 6801, START = 8193, END = 11000, CAP = 48 };
    kit__loop_t loop = { START, START + span, 0, KIT__LOOP_PING_PONG };
    kit_ima_t initial, restart, state, seek[CAP];
    kit__ping_t voice[2];
    int16_t pcm[END - FIRST], sample;
    kit_smp_state_at(0, FIRST, &initial);
    if (!kit__smp_loop_restart(0, FIRST, END, &initial, &loop, &restart)) return 0;
    state = initial;
    for (int i = FIRST; i < END; ++i)
        pcm[i - FIRST] = (int16_t)kit__ima_decode(&state, (sample_flash[i/2] >> ((i & 1)*4)) & 15);
    int count = kit__ping_prepare(sample_flash, END, &loop, &restart, seek, CAP);
    if (count != (span + KIT__PING_BLOCK - 1) / KIT__PING_BLOCK ||
        kit__ping_prepare(sample_flash, END, &loop, &restart, seek, count - 1) ||
        kit__ping_init(voice, FIRST, END, &initial, &loop, seek, count - 1)) return 0;
    for (int v = 0; v < 2; ++v)
        if (!kit__ping_init(&voice[v], FIRST, END, &initial, &loop, seek, count)) return 0;

    /* Independent cursors at two rates, compared to a decoded triangle walk.
     * Release halfway back. Expect the low turn, then a straight run out. */
    int period = 2 * (span - 1);
    int exit_at = START + period * (KIT_SMP_RATE * 4 / period + 1);
    int release = exit_at - (span - 2) / 2 + (span == 2);
    int limit = exit_at + END - START;
    for (int tick = 0; tick < 2 * (limit - FIRST); ++tick) {
        for (int v = 0; v < 2; ++v) {
            if (v && (tick & 1)) continue;
            int at = FIRST + (tick >> v);
            if (at >= limit) continue;
            int source = at;
            if (at >= exit_at) source = START + at - exit_at;
            else if (at >= START) {
                int phase = (at - START) % period;
                source = START + (phase < span ? phase : period - phase);
            }
            if (!kit__ping_next(&voice[v], sample_flash, at < release, &sample) ||
                sample != pcm[source - FIRST]) return 0;
        }
    }
    for (int v = 0; v < 2; ++v)
        if (kit__ping_next(&voice[v], sample_flash, 0, &sample)) return 0;
    return 1;
}

static int check_pitch(int ping, unsigned step, int span)
{
    enum { FIRST = 7011, N = 2048 };
    const int END = 7077 + span + 79;
    int count = 1 + (span-1)/KIT__PING_BLOCK;
    kit__loop_t loop = { 7077, 7077 + span, ping ? 0 : 31, ping ? KIT__LOOP_PING_PONG : KIT__LOOP_FORWARD };
    kit_ima_t initial, seek[4];
    kit_smp_state_at(0, FIRST, &initial);
    kit__loop_plan_t plan;
    if (ping && kit__loop_prepare(&plan, 0, FIRST, END, &initial, &loop, seek, count-1)) return 0;
    if (!kit__loop_prepare(&plan, 0, FIRST, END, &initial, &loop, ping ? seek : NULL, count)) return 0;
    kit__loop_voice_t v, ref;
    if (!kit__loop_start(&v, &plan) || !kit__loop_start(&ref, &plan)) return 0;
    int16_t pcm[N * 2 + 2], out[37];
    for (int i = 0; i < N * 2 + 2; ++i) {
        int ok = ping ? kit__ping_next(&ref.reader.ping, sample_flash, 1, &pcm[i])
                      : kit__loop_forward_next(&ref.reader.forward, sample_flash, 1, &pcm[i]);
        if (!ok) return 0;
    }
    for (int i = 0; i < N;) {
        int n = N - i < 37 ? N - i : 37;
        if (kit__loop_render(&v, sample_flash, 1, step, out, n) != n) return 0;
        for (int j = 0; j < n; ++j, ++i) {
            unsigned pos = i * step, k = pos >> 16;
            double f = ((pos & 65535) >> 1) / 32768.0;
            if (out[j] != floor(pcm[k] * (1 - f) + pcm[k + 1] * f)) return 0;
        }
    }
    for (int i = 0; i < (span == 245 ? 50 : 120); ++i)
        if (kit__loop_render(&v, sample_flash, 0, step, out, 37) < 37)
            return kit__loop_render(&v, sample_flash, 0, step, out, 37) == 0 &&
                   kit__loop_start(&v, &plan) &&
                   kit__loop_render(&v, sample_flash, 1, 65536, out, 37) == 37 &&
                   !memcmp(out, pcm, sizeof out);
    return 0;
}

static int check_turns(void)
{
    const int first = KIT_SMP_RATE * 3 / 10;
    kit_ima_t state;
    kit__loop_t loop;
    encode_fixture(5);
    kit_smp_state_at(0, first, &state);
    if (!kit__smp_loop_find(0,first,first+KIT_SMP_RATE,&state,&loop) ||
        loop.mode != KIT__LOOP_PING_PONG) return 0;
    int previous = 0;
    for (int i = first; i < loop.end; ++i) {
        int sample = kit__ima_decode(&state,(sample_flash[i/2] >> ((i&1)*4)) & 15);
        /* Reversing the adjacent pair doubles its slope discontinuity.
         * The coarse search left 123 and 43 counts at the two turns. */
        if ((i == loop.first+1 || i == loop.end-1) && abs(sample-previous) > 16) return 0;
        previous = sample;
    }
    return 1;
}

int main(void)
{
    if (!check_turns()) { fprintf(stderr,"piano reversal failed\n"); return 1; }
    const int from = KIT_SMP_RATE / 10;
    const int to = KIT_SMP_RATE * 3 / 2;
    const int expected[] = {0, KIT__LOOP_FORWARD, KIT__LOOP_PING_PONG, 0, 0};
    for (int fixture = 0; fixture < 5; ++fixture) {
        kit_ima_t initial;
        kit__loop_t loop;
        encode_fixture(fixture);
        kit_smp_state_at(0, from, &initial);
        int found = kit__smp_loop_find(0, from, to, &initial, &loop);
        printf("fixture %d: mode %d, loop %d..%d, fade %d\n",
               fixture, loop.mode, loop.first, loop.end, loop.fade);
        if (found != (expected[fixture] != 0) || loop.mode != expected[fixture]) return 1;
        if (found && (loop.first < KIT_SMP_RATE * 4 / 10 ||
                     loop.end > KIT_SMP_RATE * 115 / 100 || loop.first >= loop.end ||
                     loop.fade < 0 || loop.fade * 2 >= loop.end - loop.first)) return 1;
    }
    const kit_ima_t invalid = {0, 89};
    const kit_ima_t initial = {0, 0};
    kit__loop_t loop;
    if (kit__smp_loop_find(0, -1, to, &initial, &loop) ||
        kit__smp_loop_find(0, from, kit_smp_bytes(0) * 2 + 1, &initial, &loop) ||
        kit__smp_loop_find(0, from, from + 10, &initial, &loop) ||
        kit__smp_loop_find(0, from, to, &invalid, &loop) ||
        kit__smp_loop_find(0, from, to, &initial, NULL)) return 1;
    const kit__loop_t before_trim = { from - 1, from + 100, 0, KIT__LOOP_FORWARD };
    const kit__loop_t bad_fade = { from, from + 10, 6, KIT__LOOP_FORWARD };
    kit_ima_t restart = { 123, 42 };
    if (kit__smp_loop_restart(0, from, to, &initial, &before_trim, &restart) ||
        kit__smp_loop_restart(0, from, to, &initial, &bad_fade, &restart) ||
        kit__smp_loop_restart(0, from, to, &invalid, &bad_fade, &restart) ||
        restart.pred != 123 || restart.idx != 42) return 1;
    const int fades[] = { 0, 1, 167, 168, 1000 };
    for (unsigned i = 0; i < sizeof fades / sizeof fades[0]; ++i)
        if (!check_playback(fades[i])) {
            fprintf(stderr, "forward playback failed at fade %d\n", fades[i]);
            return 1;
        }
    encode_fixture(2);
    const int spans[] = { 2, 63, 64, 65, 130, 255, 256, 257, 2001, 2807 };
    for (unsigned i = 0; i < sizeof spans / sizeof spans[0]; ++i)
        if (!check_ping(spans[i])) { fprintf(stderr, "ping failed at span %d\n", spans[i]); return 1; }
    const unsigned steps[] = {32768, 65536, 98193, 131072};
    for (int ping = 0; ping <= 1; ++ping)
        for (unsigned i = 0; i < sizeof steps / sizeof steps[0]; ++i)
            if (!check_pitch(ping, steps[i], 245) || !check_pitch(ping, steps[i], 982)) { fprintf(stderr, "pitch failed %d %u\n", ping, steps[i]); return 1; }
    printf("pitched loop voice: %zu bytes\n", sizeof(kit__loop_voice_t));
    printf("sample loop analysis, Forward and Ping-pong ok, %zu bytes per cursor\n", sizeof(kit__ping_t));
    return 0;
}
