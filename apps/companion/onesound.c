/* SPDX-License-Identifier: GPL-3.0-only */
/* ONE SOUND (#475, D-499): a whole kit from one slice, included by app.c after sampler.c. CHOP's PUT with K4 on kit makes 12
 * sounds from the slice chosen (kit_smp_drum) on F3 to E4 of a MY KIT; this page then plays them and makes others. A
 * sound comes from a number: the kit's and the key's, so that turning back gives the one before. They are made in the
 * main loop, one a frame, once the knob rests: the flash is written, and the sound stops a moment for each. */
enum { OS_N = 12, OS_REST = 250 };
static const char *const OS_ROLE[OS_N] = { "KICK", "HAT", "SNARE", "OPEN HAT", "CLAP", "SHAKER", "RIM", "ORIGINAL", "GHOST", "SHORT NOTE", "LONG NOTE", "BASS" };
static kit_smp_drum_t os_src = { 0, 0, 0, { 0, 0 }, 40, 50, 15, 0 };
static int16_t os_kit, os_ver[OS_N];
static uint16_t os_todo;                        /* the sounds still to make, a bit a key */
static uint32_t os_at;

static void os_make(int k)
{
    int n = sm_put_to, slot = n == 1 ? KIT_SMP_KIT1 : KIT_SMP_KIT2, cap = kit_smp_bytes(slot), need, len;
    uint32_t seed = (uint32_t)(os_kit * 64 + os_ver[k]);
    dr_pad_t *d = &dr_mykit[n - 1].pads[k];
    const kit_ima_t st = { 0, 0 };
    need = kit_smp_drum(&os_src, k, seed, -1, 0) / 2;
    sm_unkey(n, k, k + 1);                      /* what it had is free to pack */
    if (sm.fill[n - 1] + need > cap && sm_pack(n) + need > cap) { os_todo = 0; os_on = 0; sm_askclear = n; return; }
    len = kit_smp_drum(&os_src, k, seed, slot, sm.fill[n - 1]);
    sm_keyset(d, slot, sm.fill[n - 1] * 2, len, &st);
    sm.fill[n - 1] += len / 2;
    sm_tracks(n, k);
}
static void os_start(void)                      /* PUT, a key pressed twice: the 12 keys from the slice chosen */
{
    int a = sm.st[sm.cur], n = sm_put_to, slot = n == 1 ? KIT_SMP_KIT1 : KIT_SMP_KIT2, i;
    if (sm_end(sm.cur) - a < 1024) { sm_say("Too short: K2 END"); return; }
    if (sm.fill[n - 1] < 0) { kit_smp_erase(slot); sm.fill[n - 1] = 0; }
    sm_mystart(n);
    os_src.slot = KIT_SMP_SAMPLE; os_src.start = a; os_src.len = sm_end(sm.cur) - a;
    kit_smp_state_at(KIT_SMP_SAMPLE, a, &os_src.st);
    os_src.tonic = (uint8_t)(((pads[track].tonic % 12) + 12) % 12);
    os_kit = 0;
    for (i = 0; i < OS_N; i++) os_ver[i] = 0;
    os_todo = (1 << OS_N) - 1; os_at = kit_ms();
    os_cur = 0; os_on = 1; sm_put_kit = n; sm_put_key = -1;
    if (dr_my[track] != n) dr_load_kit(track, n);
    dirty = 1;
}
static void os_play(int k)
{
    kit_track_note_on(track, KIT_DRUM_LO + k, 100);
    kit_track_note_off(track, KIT_DRUM_LO + k);
    dirty = 1;
}
static void os_frame(void)
{
    int k = 0;
    if (!os_todo || kit_ms() - os_at < OS_REST) return;
    if (kit_take_state() == KIT_TAKE_ARMED || kit_take_state() == KIT_TAKE_RECORDING) { os_todo = 0; return; }
    if (os_todo == (1 << OS_N) - 1) { sm_unkey(sm_put_to, 0, OS_N); sm_pack(sm_put_to); }   /* a whole kit: the last one's space first */
    while (!(os_todo >> k & 1)) k++;
    os_todo &= (uint16_t)~(1u << k);
    os_make(k);
    if (!os_todo && os_on) os_play(os_cur);     /* made: heard */
    dirty = 1;
}
static int os_event(const kit_event_t *e)
{
    int v;
    uint8_t *knob = e->id == KIT_ENC_KNOB1 ? &os_src.wild : e->id == KIT_ENC_KNOB2 ? &os_src.size : &os_src.dirt;
    if (e->type == KIT_EV_KEY_DOWN) { if (e->id < OS_N) os_cur = e->id; os_play(e->id); return 1; }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_PLAY) { os_play(os_cur); return 1; }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_REC) { if (!os_todo) os_on = 0; dirty = 1; return 1; }   /* back to PUT */
    if (e->type != KIT_EV_ENC) return e->type == KIT_EV_KEY_UP;
    if (e->id == KIT_ENC_PRESETS) {
        if (kit_key_held(os_cur)) { os_ver[os_cur] += e->delta; os_todo |= (uint16_t)(1u << os_cur); }
        else { os_kit += e->delta; os_todo = (1 << OS_N) - 1; }
        os_at = kit_ms();
    } else if (e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB3) { v = *knob; knob_turn(&v, e->delta, 0, 100); *knob = (uint8_t)v; }
    else return e->id != KIT_ENC_ALGORITHM;
    dirty = 1;
    return 1;
}
static void draw_one_sound(void)
{
    const dr_pad_t *d = &dr_mykit[sm_put_to - 1].pads[os_cur];
    kit_color_t col = dr_part_col(os_cur);
    char v[24];
    int x, i, left = 0, ready = !(os_todo >> os_cur & 1) && dr_is_sample(d);
    kit_clear(BG);
    top("ONE SOUND");
    cat_int(v, os_src.wild); card(0, "WILD", v, 0);
    cat_int(v, os_src.size); card(1, "SIZE", v, 0);
    cat_int(v, os_src.dirt); card(2, "DIRT", v, 0);
    kit_text(8, 72, OS_ROLE[os_cur], KIT_FONT_LARGE, KIT_ALIGN_LEFT, col);
    if (ready) {
        const kit_ima_t st = { d->spred, d->sidx };
        kit_smp_scan(d->sslot, d->sstart, d->sstart + d->slen, &st, sm_peaks, 220);
        sm_peaks_ok = 0;
    }
    for (x = 0; x < 220; x++) { int h = ready ? sm_peaks[x] * 22 / 255 : 0; kit_rect(10 + x, 124 - h, 1, 2 * h + 1, ready ? col : LINE); }
    for (i = 0; i < OS_N; i++) left += os_todo >> i & 1;
    if (left) { cat(cat_int(cat(v, "Making it: "), left), " to go"); ctext(120, 158, v, KIT_FONT_TINY, FG); }
    else {
        kit_text(8, 152, "PRESETS: a new kit", KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
        kit_text(232, 152, "hold a key: only that one", KIT_FONT_TINY, KIT_ALIGN_RIGHT, MUTED);
    }
    dr_beat_keyboard(170, 70, (1u << OS_N) - 1, 1u << os_cur);
}
