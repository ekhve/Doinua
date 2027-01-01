/* SPDX-License-Identifier: GPL-3.0-only */
/* SHUFFLE (#472, D-498): the drums track's page after AUTO, included by app.c after reclayer.c. It plays the track's slices
 * in a new order, whichever kit the track has: SAMPLE's slices, or the sounds you recorded on MY KIT; the lit keys are in,
 * a key held puts it in or takes it out. PRESETS: another order, from the next bar; REC: what you hear goes into the
 * sequence, each pass in place of the one before. Nothing is kept until then. The order comes from a seed and the knobs,
 * so that WILD and TRICKS change the same order little by little. */
#define SH_STEPS 64                             /* 16ths: 4 bars at most (a track holds 120 notes) */
typedef struct { uint32_t flip; uint16_t seed; uint8_t make, wild, tricks, bars, kit, n; } sh_t;
static sh_t sh[KIT_NTRACKS] KIT_BIG;            /* kept with the song; flip: the keys put in or out by hand, for kit */
enum { SH_PLAIN = 0, SH_BACK, SH_UP, SH_AGAIN };
static struct { uint8_t pad1, len, how; } sh_ev[SH_STEPS] KIT_BIG;   /* at a slice's first 16th: its pad + 1, its 16ths */
static uint32_t sh_mine, sh_hold_at, sh_rnd_s;  /* sh_mine: the keys SHUFFLE plays instead of the song */
static int8_t sh_hold = -1, sh_now = -1, sh_at = -1;
static uint8_t sh_live, sh_due, sh_rec;
static const kit_color_t SH_COL[10] = { KIT_RGB(240, 110, 92), KIT_RGB(246, 173, 66), KIT_RGB(222, 206, 84), KIT_RGB(132, 212, 96),
    KIT_RGB(84, 208, 160), KIT_RGB(92, 200, 222), KIT_RGB(104, 150, 250), KIT_RGB(150, 122, 250), KIT_RGB(206, 112, 232), KIT_RGB(244, 120, 180) };

static int sh_rnd(int n) { sh_rnd_s = sh_rnd_s * 1103515245u + 12345u; return (int)((sh_rnd_s >> 16) & 0x7FFF) * n >> 15; }
static void sh_init(void)
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) { sh[t].flip = 0; sh[t].seed = (uint16_t)(7 + t); sh[t].make = 0; sh[t].wild = 40; sh[t].tricks = 20; sh[t].bars = 1; sh[t].kit = 255; sh[t].n = 0; }
}
static int sh_used(int t) { return sh[t].kit != 255; }   /* SHUFFLE was open on this track: dr_send keeps its slices ready both ways */
static int sh_page(void) { return is_drums() && drt[track].page == DR_SHUF; }
static uint32_t sh_in(void)                     /* the keys in the shuffle: the slices, but for those put in or out by hand */
{
    sh_t *s = &sh[track];
    uint32_t own = 0;
    int p, kit = dr_my[track] ? 100 + dr_my[track] : dr_kit(track), n = dr_my[track] == DR_SAMPLE ? sm.n : 0;
    for (p = 0; p < KIT_DRUM_PADS; p++) if (dr_is_sample(&dr_pads[track][p])) own |= 1u << p;
    if (s->kit != kit || s->n != n) { s->kit = (uint8_t)kit; s->n = (uint8_t)n; s->flip = 0; }
    return dr_my[track] == DR_SAMPLE ? own & ~s->flip : own ^ s->flip;   /* (SAMPLE's other keys are silent) */
}
static int sh_num(uint32_t in, int p)           /* a slice's number and colour: SAMPLE's own, else its place among the keys in */
{
    int i, n = 0;
    if (dr_my[track] == DR_SAMPLE) return p;
    for (i = 0; i < p; i++) n += in >> i & 1;
    return n;
}
static kit_color_t sh_col(int p) { return SH_COL[sh_num(sh_in(), p) % 10]; }
static void sh_make(void)
{
    const sh_t *s = &sh[track];
    uint32_t in = sh_in();
    int list[KIT_DRUM_PADS], n = 0, i, k = 0, at = 0, steps = 16 << s->bars, tuned = dr_my[track] == DR_SAMPLE && (sm_key >= 0 || sm_root >= 0);
    for (i = 0; i < SH_STEPS; i++) sh_ev[i].pad1 = 0;
    for (i = 0; i < KIT_DRUM_PADS; i++) if (in >> i & 1) list[n++] = i;
    sh_due = 0; sh_rnd_s = s->seed; dirty = 1;
    if (!n) return;
    while (at < steps) {
        int a = sh_rnd(100), b = sh_rnd(n), c = sh_rnd(100), d = sh_rnd(4), e = sh_rnd(3), top16 = at % 16 == 0, len = 2;   /* always as many draws: a knob moves the same order */
        const dr_pad_t *pad;
        if (top16) k = at * n / steps;          /* a bar starts on its own slice, so that a loop keeps its chords */
        else if (s->make || a < s->wild) k = b == k ? (b + 1) % n : b;
        else k = (k + 1) % n;
        pad = &dr_pads[track][list[k]];
        if (s->make) len = 1 + (d * (100 - s->wild) + 50) / 100;
        else if (dr_is_sample(pad)) len = (int)((pad->slen * (song.bpm / 2) + 82687) / 165375);   /* its own length, in 16ths */
        if (len < 1) len = 1;
        if (!s->make && len > 1 && d == 0 && a < s->wild) len /= 2;
        if (len > 16 - at % 16) len = 16 - at % 16;
        if (!(s->make && !top16 && c >= 100 - s->wild / 3)) {   /* a new beat leaves gaps too */
            sh_ev[at].pad1 = (uint8_t)(list[k] + 1);
            sh_ev[at].len = (uint8_t)len;
            sh_ev[at].how = (uint8_t)(top16 || c >= s->tricks ? SH_PLAIN : e == 0 && dr_is_sample(pad) ? SH_BACK : e == 1 && tuned ? SH_UP : SH_AGAIN);
        }
        at += len;
    }
}
static void sh_toggle(int p)
{
    if (dr_my[track] == DR_SAMPLE && !dr_is_sample(&dr_pads[track][p])) return;
    sh[track].flip ^= 1u << p;
    if (kit_seq_playing() && sh_live) sh_due = 1; else sh_make();
}
static void sh_go(void) { sh_live = 1; if (!kit_seq_playing()) sh_make(); else sh_due = 1; }
static void sh_open(void)                       /* the page opens: it plays, unless the keys already play a beat in the sequence */
{
    int i, first = !sh_used(track);
    uint32_t in = sh_in();
    for (i = 0; first && i < KIT_DRUM_PADS; i++) dr_send(track, i);
    sh_live = 1; sh_mine = 0; sh_rec = 0; sh_hold = sh_now = -1;
    for (i = 0; i < song.count[track]; i++) if (in >> kit_drum_pad_of(kit_song_notes(&song, track)[i].note) & 1) sh_live = 0;
    sh_make();
}
static uint32_t sh_erase(int *ahead) { if (sh_rec) *ahead = 7; return sh_rec ? sh_mine : 0; }   /* erase_poll: the pass before, ahead of what sh_poll queues */
static int sh_slot(int *tick)                   /* the slice on this tick of the order: its first 16th, and the ticks since; -1: none */
{
    int at = *tick % (96 << sh[track].bars), q = at / 6;
    while (q > 0 && !sh_ev[q].pad1) q--;
    *tick = at - q * 6;
    return sh_ev[q].pad1 && *tick < sh_ev[q].len * 6 ? q : -1;
}
static void sh_tick(int tick, uint32_t ms)      /* what this tick plays, at ms: queued, so a slow screen does not make it late */
{
    int off = tick, q, note;
    if (sh_due && tick % (16 * 6) == 0) sh_make();
    q = sh_slot(&off);
    if (q < 0 || (off && (sh_ev[q].how != SH_AGAIN || off % (sh_ev[q].len > 1 ? 6 : 3)))) return;
    note = sh_ev[q].pad1 - 1;
    if (!(sh_in() >> note & 1)) return;         /* taken out while it plays: silent at once */
    if (!dr_pads[track][note].grp) { dr_pads[track][note].grp = 4; dr_apply(track, note); }   /* a slice stops the one before: group D */
    note += sh_ev[q].how == SH_BACK ? KIT_DRUM_BACK : sh_ev[q].how == SH_UP ? KIT_DRUM_UP : KIT_DRUM_LO;
    kit_seq_note_at(track, note, 100, ms);
    kit_seq_note_at(track, note, 0, ms + 1);
    if (sh_rec && kit_song_add(&song, track, tick, 3, note, 100)) toast("Track full: BARS fewer");
}
#define SH_AHEAD 6                              /* ticks queued ahead: a 16th */
static void sh_poll(void)                       /* each frame */
{
    static int done = -1;                       /* the last tick queued */
    static int8_t t = -1;                       /* the track it plays on (-1: none) */
    int on = sh_page() && sm_page < 0 && !song_page && mode == MODE_PRODUCER, tick = kit_seq_playing() ? kit_seq_tick() : -1, len = kit_song_length(&song), q, off;
    if (on && sh_hold >= 0 && kit_key_held(sh_hold) && kit_ms() - sh_hold_at > 500u) { sh_toggle(sh_hold); sh_hold = -1; }
    if (sh_rec && (!armed || !on)) sh_live = 0;   /* REC off: the sequence plays it from here */
    if (!on || !sh_live || tick < 0 || t != track) {
        if (t >= 0) {
            kit_seq_note_at_flush(t); kit_seq_hush(t, 0);
            if (armed) kit_seq_record(track);
            dirty = 1;
        }
        t = -1; sh_mine = 0; sh_rec = 0; sh_now = sh_at = -1;
        if (!on || !sh_live || tick < 0) return;
        t = (int8_t)track; done = tick - 1;
    }
    sh_rec = (uint8_t)(armed != 0);
    if (sh_rec) kit_seq_record(-1);             /* written here, at its exact place */
    sh_mine |= sh_in();
    kit_seq_hush(track, sh_mine);
    erase_poll();
    if (done > tick + SH_AHEAD) done -= len;    /* round the loop */
    if (done < tick - 1) done = tick - 1;
    while (done < tick + SH_AHEAD) {
        done++;
        sh_tick(done % len, kit_ms() + (uint32_t)((done * 16 - kit_seq_tick_fine()) * 1250 / (song.bpm * 8)));
    }
    off = tick; q = sh_slot(&off);
    if (q >= 0 && !(sh_in() >> (sh_ev[q].pad1 - 1) & 1)) q = -1;
    if (q != sh_at) { sh_at = (int8_t)q; sh_now = (int8_t)(q < 0 ? -1 : sh_ev[q].pad1 - 1); dirty = 1; }
}
static int sh_event(const kit_event_t *e)
{
    sh_t *s = &sh[track];
    int v;
    if (e->type == KIT_EV_KEY_DOWN) {
        int note = KIT_DRUM_LO + e->id;
        sh_hold = (int8_t)e->id; sh_hold_at = kit_ms();
        kit_track_note_on(track, note, e->vel); kit_track_note_off(track, note);   /* heard, not recorded */
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_KEY_UP) { if (sh_hold == e->id) sh_hold = -1; dirty = 1; return 1; }
    if (e->type != KIT_EV_ENC) return 0;
    switch (e->id) {
    case KIT_ENC_PRESETS: s->seed = (uint16_t)(s->seed + e->delta * 977); break;
    case KIT_ENC_KNOB1: case KIT_ENC_SELECT: s->make ^= 1; break;
    case KIT_ENC_KNOB2: v = s->wild; knob_turn(&v, e->delta, 0, 100); s->wild = (uint8_t)v; break;
    case KIT_ENC_KNOB3: v = s->tricks; knob_turn(&v, e->delta, 0, 100); s->tricks = (uint8_t)v; break;
    case KIT_ENC_KNOB4: v = s->bars; clampi(&v, e->delta, 0, 2); s->bars = (uint8_t)v; break;
    default: return 0;
    }
    if (e->id == KIT_ENC_KNOB4) sh_make();      /* (another length: made anew at once) */
    sh_go();
    return 1;
}
static void sh_lights(void)                     /* the keys that are in, lit; the one that plays, breathing */
{
    uint32_t in = sh_in();
    int k;
    for (k = 0; k < KIT_NKEYS; k++) kit_key_light(k, k == sh_now ? KIT_LIGHT_BREATH : kit_key_held(k) || in >> k & 1 ? KIT_LIGHT_ON : KIT_LIGHT_OFF);
}
static void draw_drums_shuffle(void)
{
    const sh_t *s = &sh[track];
    uint32_t in = sh_in();
    int i, r, rows = s->bars ? 2 : 1, first = s->bars == 2 && sh_at >= 32 ? 32 : 0;
    char v[8];
    kit_clear(BG);
    top("SHUFFLE");
    card(0, "MAKE", s->make ? "new" : "shuffle", 0);
    cat(cat_int(v, s->wild), " %"); card(1, "WILD", v, 0);
    cat(cat_int(v, s->tricks), " %"); card(2, "TRICKS", v, 0);
    cat_int(v, 1 << s->bars); card(3, "BARS", v, 0);
    for (r = 0; r < rows; r++) {                /* a row a bar: the slices as they come, the one playing white */
        int y = 70 + r * 38;
        for (i = 0; i < 4; i++) kit_rect(8 + i * 56, y, 54, 34, CARD);
        for (i = 0; i < 16; i++) {
            int q = first + r * 16 + i, p = sh_ev[q].pad1 - 1, w = sh_ev[q].len * 14 - 2, num;
            if (p < 0 || !(in >> p & 1)) continue;
            num = sh_num(in, p);
            kit_round_rect(8 + i * 14, y, w, 34, 3, !sh_live ? CARD2 : sh_now >= 0 && sh_at == q ? FG : SH_COL[num % 10]);
            cat_int(v, num + 1);
            ctext(8 + i * 14 + w / 2, y + 17, v, KIT_FONT_XSMALL, sh_live ? BG : MUTED);
        }
    }
    if (!in) ctext(120, 104, dr_my[track] == DR_SAMPLE ? "LFO: record a SAMPLE first" : "Hold the keys to shuffle", KIT_FONT_XSMALL, FG);
    else if (!sh_live) ctext(120, 158, "PRESETS: a new shuffle", KIT_FONT_TINY, MUTED);
    else {
        kit_text(8, 152, "PLAY: hear it", KIT_FONT_TINY, KIT_ALIGN_LEFT, MUTED);
        ctext(120, 158, "PRESETS: another", KIT_FONT_TINY, MUTED);
        kit_text(232, 152, "REC: record", KIT_FONT_TINY, KIT_ALIGN_RIGHT, MUTED);
    }
    dr_beat_keyboard(170, 70, in, sh_now >= 0 ? 1u << sh_now : 0);
}
