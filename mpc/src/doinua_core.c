/* SPDX-License-Identifier: GPL-3.0-only */
/* Doinua's synth engines inside an MPC plug-in: the PC backend (fm1kit/src/host.c) without its main, and the few calls a
 * plug-in needs. One copy of this state is one synth; plugin.cpp gives each plug-in its own copy of the library. */
#define main doinua_host_main
#include "host.c"
#undef main
#include "doinua_core.h"
void app_init(void) {}
void app_frame(uint32_t ms) { (void)ms; }
void app_event(const kit_event_t *e) { (void)e; }

static uint64_t rendered;
void dc_init(void)
{
    static int once;
    if (!once) { once = 1; memset(flash, 0xFF, sizeof flash); memset(smpf, 0xFF, sizeof smpf); kit__synth_init(); }
    pot = 1023;
    kit_volume_limit(100);
    kit_volume(100);
    kit_track_volume(0, -9);                    /* five notes stay below the engines' own limiter; sounds.inc brings each back up */
    kit_track_notes_off(0);
}
void dc_sound(int engine, int preset) { kit_track_sound(0, engine, preset); }
void dc_reverb(int send) { kit_track_sends(0, kit_track_send_of(0, KIT_SEND_DRIVE), kit_track_send_of(0, KIT_SEND_CHORUS), kit_track_send_of(0, KIT_SEND_DELAY), send); }
void dc_on(int note, int vel) { kit_track_note_on(0, note, vel); }
void dc_off(int note) { kit_track_note_off(0, note); }
unsigned dc_lost(void) { return kit_notes_lost(); }
void dc_render(int16_t *lr)                     /* DC_BLOCK stereo frames */
{
    now_ms_ = (uint32_t)(rendered * 1000u / KIT_FS);
    kit__render_at(now_ms_);
    kit__synth_render_st(lr, DC_BLOCK);
    rendered += DC_BLOCK;
}
