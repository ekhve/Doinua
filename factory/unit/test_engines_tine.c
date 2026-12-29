/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "kit_internal.h"

uint32_t kit__lock(void) { return 0; }             /* the bus's lock (fxbus.c, D-093) */
void kit__unlock(uint32_t k) { (void)k; }
int kit__track_pitch(int track) { (void)track; return 0; }
int kit__track_bend_raw(int track) { (void)track; return 0; }
#include "kit_sine_here.h"
void kit_track_voice(int t, int mode, int ms, int slide)
{ (void)t; (void)mode; (void)ms; (void)slide; }

/* #415. Exercise the shipping host's voice slots, pitch range, release and edits. */
#include <assert.h>
#include <stdlib.h>
#define TI (KIT_ENGINE_TINE - 2)
static int render(int t, int blocks)
{
    int peak = 0;
    while (blocks--) {
        int32_t buf[KIT_BLOCK] = {0};
        kit__eng_render_part(t, buf, KIT_BLOCK);
        for (int i = 0; i < KIT_BLOCK; i++)
            if (abs(buf[i]) > peak) peak = abs(buf[i]);
    }
    return peak;
}
int main(void)
{
    int peak = 0, tail = 0;
    assert(kit__eng_npresets(TI) == 14);
    assert(!strcmp(kit__eng_preset_name(TI, 13), "Reed Room"));
    for (int p = -1; p < 14; p++) {
        kit__eng_select(0, TI, p < 0 ? KIT__INIT_PRESET : p);
        for (int k = 0; k < 128; k++) {
            kit__eng_note_on(0, k, 100);
            int a = render(0, 420);
            if (k >= 24 && k <= 96) assert(a > 200);
            if (a > peak) peak = a;
            kit__eng_note_off(0, k);
            int n = 0;
            while (kit__eng_nactive(0) && n < 441000 / KIT_BLOCK) {
                int b = render(0, 1);
                if (b > peak) peak = b;
                n++;
            }
            assert(!kit__eng_nactive(0) && !render(0, 1));
            if (n > tail) tail = n;
        }
    }
    assert(peak < 60000);
    kit__eng_select(0, TI, 0);
    kit__eng_select(1, TI, 12);
    for (int i = 0; i < 8; i++) {
        kit_native_control_t d;
        assert(kit_track_native(0, i, 100));
        assert(kit_track_native_of(0, i, &d) && d.value == 100);
        assert(kit_track_native_of(1, i, &d) && d.value != 100);
    }
    for (int n = 60; n < 68; n++) {
        kit__eng_note_on(0, n, 127);
        kit__eng_note_on(1, n, 127);
        assert(render(0, 20) < 60000 && render(1, 20) < 60000);
    }
    assert(kit__eng_nactive(0) == 4 && kit__eng_nactive(1) == 4);
    kit__eng_select(0, -1, 0);
    assert(!render(0, 1) && render(1, 20));
    printf("Tine: 14 presets + Init, peak %d, longest release %d frames\n", peak, tail * KIT_BLOCK);
}
