/* SPDX-License-Identifier: GPL-3.0-only */
/* lights: a test build for the owner to choose the keys' light levels (not the product; not merged).
 *   K1 HALF: lit 1 frame in N (N 1..16; 1 is as bright as ON). Doinua uses N 8 today.
 *   K2 DIM: the glow's pulse a frame, 500..4000 ns (Doinua: 3200).
 *   K3 VIEW: LADDER (off, DIM, HALF, BREATH, ON, again and again), MELODY (C major: the tonic ON, the scale HALF),
 *            ALL HALF, ALL DIM, ALL ON.
 *   A key held lights ON and plays. */
#include "fm1kit.h"

enum { V_LADDER, V_MELODY, V_HALF, V_DIM, V_ON, V_N };
static const char *const VIEW[V_N] = { "LADDER", "MELODY (C major)", "ALL HALF", "ALL DIM", "ALL ON" };
static const int LADDER[5] = { KIT_LIGHT_OFF, KIT_LIGHT_DIM, KIT_LIGHT_HALF, KIT_LIGHT_BREATH, KIT_LIGHT_ON };
static const char *const LADDER_NAME[5] = { "off", "DIM", "HALF", "BREATH", "ON" };
static int mid_n = 8, dim_ns = 3200, view = V_LADDER, dirty = 1;
static uint8_t held[KIT_NKEYS];

static char *put(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *num(char *p, int v)
{
    char t[12];
    int n = 0;
    if (v < 0) { *p++ = '-'; v = -v; }
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) *p++ = t[--n];
    *p = 0;
    return p;
}

static void lights(void)
{
    int k;
    for (k = 0; k < KIT_NKEYS; k++) {
        int note = KIT_KEY0_NOTE + k, lv;
        if (view == V_LADDER) lv = LADDER[k % 5];
        else if (view == V_MELODY) lv = note % 12 == 0 ? KIT_LIGHT_ON : kit_scale_has(&KIT_SCALES[0], 0, note) ? KIT_LIGHT_HALF : KIT_LIGHT_OFF;
        else lv = view == V_HALF ? KIT_LIGHT_HALF : view == V_DIM ? KIT_LIGHT_DIM : KIT_LIGHT_ON;
        kit_key_light(k, held[k] ? KIT_LIGHT_ON : lv);
    }
}

static void draw(void)
{
    char line[48], *p;
    int glow10 = dim_ns * 1000 / 95000;          /* the glow, tenths of a percent of ON (a lit LED ~95 us a frame) */
    int half10 = 1000 / mid_n + glow10;
    kit_clear(KIT_RGB(14, 16, 23));
    kit_text(120, 8, "LIGHT TEST", KIT_FONT_MEDIUM, KIT_ALIGN_CENTER, KIT_RGB(255, 255, 255));
    p = put(line, "K1 HALF: 1 in "); p = num(p, mid_n); p = put(p, "  ~"); p = num(p, half10 / 10); p = put(p, ".");
    p = num(p, half10 % 10); put(p, " %");
    kit_text(10, 50, line, KIT_FONT_SMALL, KIT_ALIGN_LEFT, KIT_RGB(255, 209, 102));
    p = put(line, "K2 DIM: "); p = num(p, dim_ns); p = put(p, " ns  ~"); p = num(p, glow10 / 10); p = put(p, ".");
    p = num(p, glow10 % 10); put(p, " %");
    kit_text(10, 80, line, KIT_FONT_SMALL, KIT_ALIGN_LEFT, KIT_RGB(111, 183, 255));
    p = put(line, "K3 VIEW: "); put(p, VIEW[view]);
    kit_text(10, 110, line, KIT_FONT_SMALL, KIT_ALIGN_LEFT, KIT_RGB(126, 224, 138));
    if (view == V_LADDER) {
        int i;
        p = line;
        for (i = 0; i < 5; i++) { p = put(p, LADDER_NAME[i]); if (i < 4) p = put(p, " > "); }
        kit_text(10, 140, "from the left key:", KIT_FONT_TINY, KIT_ALIGN_LEFT, KIT_RGB(154, 163, 181));
        kit_text(10, 156, line, KIT_FONT_TINY, KIT_ALIGN_LEFT, KIT_RGB(154, 163, 181));
    }
    kit_text(10, 190, "Doinua today: HALF 1 in 8, DIM 3200 ns", KIT_FONT_TINY, KIT_ALIGN_LEFT, KIT_RGB(154, 163, 181));
    kit_text(10, 208, "Tell Claude the N and the ns you like", KIT_FONT_TINY, KIT_ALIGN_LEFT, KIT_RGB(154, 163, 181));
}

void app_init(void)
{
    kit_volume_limit(85);
    kit_volume(70);
    kit_light_tune(mid_n, dim_ns);
    lights();
}

void app_event(const kit_event_t *e)
{
    if (e->type == KIT_EV_KEY_DOWN && e->id >= 0 && e->id < KIT_NKEYS) {
        held[e->id] = 1;
        kit_note_on(KIT_KEY0_NOTE + e->id, e->vel);
    } else if (e->type == KIT_EV_KEY_UP && e->id >= 0 && e->id < KIT_NKEYS) {
        held[e->id] = 0;
        kit_note_off(KIT_KEY0_NOTE + e->id);
    } else if (e->type == KIT_EV_ENC && e->id == KIT_ENC_KNOB1) {
        mid_n -= e->delta;                       /* clockwise: brighter */
        mid_n = mid_n < 1 ? 1 : mid_n > 16 ? 16 : mid_n;
        kit_light_tune(mid_n, dim_ns);
    } else if (e->type == KIT_EV_ENC && e->id == KIT_ENC_KNOB2) {
        dim_ns += e->delta * 250;
        dim_ns = dim_ns < 500 ? 500 : dim_ns > 4000 ? 4000 : dim_ns;
        kit_light_tune(mid_n, dim_ns);
    } else if (e->type == KIT_EV_ENC && e->id == KIT_ENC_KNOB3) {
        view = ((view + e->delta) % V_N + V_N) % V_N;
    } else return;
    lights();
    dirty = 1;
}

void app_frame(uint32_t now_ms)
{
    (void)now_ms;
    if (!dirty) return;
    dirty = 0;
    draw();
}
