/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit song, recorder and song player (D-031). Portable; the backends call kit__seq_poll from their main loop,
 * never from an interrupt. Ticks are worked out from the loop's start each time, and the loop's start advances by
 * the loop's exact length (an integer part and a remainder), so the song never drifts however late a poll is or how
 * many times it loops. Recording keeps the tick a note was played at and how long it was held, as played: nothing
 * quantises it. factory/unit/test_seq.c checks it.
 * D-246: kit__seq_poll runs in the audio interrupt (synth.c, every KIT_BLOCK samples); the calls below that change
 * the song or the player run between KIT_MAIN_IN and KIT_MAIN_OUT, and the bar events reach the app from the main
 * loop (kit__seq_main). */
#include "kit_internal.h"

static int at_n;
static void at_poll(uint32_t now);

static void kit_song_init_(kit_song_t *s, int bpm, int bars)
{
    int t;
    s->key_auto = 1;
    s->key_tonic = 0;
    s->key_minor = 0;
    s->bpm = (uint8_t)kit_tempo_clamp(bpm);
    s->bars = (uint8_t)(bars < 1 ? 1 : bars > KIT_SONG_MAX_BARS ? KIT_SONG_MAX_BARS : bars);
    for (t = 0; t < KIT_NTRACKS; t++)
        s->count[t] = 0;
    s->unpitched = 1u << KIT_TRACK_DRUMS;
}
void kit_song_init(kit_song_t *s, int bpm, int bars)
{
    KIT_MAIN_IN();
    kit_song_init_(s, bpm, bars);
    KIT_MAIN_OUT();
}

int kit_song_length(const kit_song_t *s) { return s->bars * KIT_TICKS_PER_BAR; }

static int kit_song_resize_(kit_song_t *s, int track, int n)
{
    int u, total = 0, from, to, end, i;
    if (track < 0 || track >= KIT_NTRACKS || n < 0 || n > KIT_SONG_MAX_NOTES) return -1;
    for (u = 0; u < KIT_NTRACKS; u++) total += s->count[u];
    if (total - s->count[track] + n > KIT_SONG_POOL_NOTES) return -1;
    from = (int)(kit_song_notes(s, track) - s->notes) + s->count[track];   /* the later tracks' first */
    to = from + n - s->count[track];
    end = total;                                /* the later tracks' notes are from..end */
    if (to > from) for (i = end - 1; i >= from; i--) s->notes[i + (to - from)] = s->notes[i];   /* (no memmove on the FM-1) */
    else if (to < from) for (i = from; i < end; i++) s->notes[i - (from - to)] = s->notes[i];
    for (i = from; i < to; i++) s->notes[i] = (kit_song_note_t){0, 0, 0, 0};
    s->count[track] = (uint8_t)n;
    return 0;
}
int kit_song_resize(kit_song_t *s, int track, int n)
{
    int r;
    KIT_MAIN_IN();
    r = kit_song_resize_(s, track, n);
    KIT_MAIN_OUT();
    return r;
}

static int kit_song_add_(kit_song_t *s, int track, int start, int len, int note, int vel)
{
    kit_song_note_t *v;
    int n, i;
    if (track < 0 || track >= KIT_NTRACKS || start < 0 || start >= kit_song_length(s) || note < 0 || note > 127)
        return -1;
    n = s->count[track];
    if (n >= KIT_SONG_MAX_NOTES)
        return -1;
    if (len < 1) len = 1;
    if (len > kit_song_length(s)) len = kit_song_length(s);
    if (kit_song_resize_(s, track, n + 1)) return -1;   /* room after the track's last (D-296) */
    v = kit_song_notes(s, track);
    for (i = n; i > 0 && v[i - 1].start > start; i--)          /* keep them by start; equal starts in the order added */
        v[i] = v[i - 1];
    v[i].start = (uint16_t)start;
    v[i].len = (uint16_t)len;
    v[i].note = (uint8_t)note;
    {   /* 1..127, and ENV's mark kept (API 52): the note plays the track's ENV key at its pitch */
        int e = vel >= 0 && (vel & KIT_VEL_ENV) && vel < 256 ? KIT_VEL_ENV : 0, v7 = e ? vel & 127 : vel;
        v[i].vel = (uint8_t)(e | (v7 < 1 ? 1 : v7 > 127 ? 127 : v7));
    }
    return 0;
}
int kit_song_add(kit_song_t *s, int track, int start, int len, int note, int vel)
{
    int r;
    KIT_MAIN_IN();
    r = kit_song_add_(s, track, start, len, note, vel);
    KIT_MAIN_OUT();
    return r;
}

int kit_song_add_chord(kit_song_t *s, int track, int bar, const uint8_t *notes, int n, int vel)
{
    int i;
    if (bar < 0 || bar >= s->bars)
        return -1;
    for (i = 0; i < n; i++)
        if (kit_song_add(s, track, bar * KIT_TICKS_PER_BAR, KIT_TICKS_PER_BAR, notes[i], vel))
            return -1;
    return 0;
}

static void kit_song_clear_(kit_song_t *s, int track)
{
    kit_song_resize_(s, track, 0);
}
void kit_song_clear(kit_song_t *s, int track)
{
    KIT_MAIN_IN();
    kit_song_clear_(s, track);
    KIT_MAIN_OUT();
}

/* ---- the song player ---- */
#define MAXOFF 32
static kit_song_t *song, *next_song;          /* the song playing; the one after this loop (API 29) */
static int playing, rec_track = -1, last_tick, last_bar;
static uint32_t loop_start, loop_rem;
static struct { uint8_t track, note; int16_t at;
#ifdef KIT_SOUND_SWITCH
    uint8_t ch, mnote;                          /* as it went out: its channel (0: it did not) and note (API 114) */
#endif
} offs[MAXOFF];                                 /* notes sounding: when they stop (ticks) */
static int noffs;
#ifdef KIT_SOUND_SWITCH                         /* the SMK-37's builds: the song out as MIDI (D-496) */
static uint8_t song_ch[KIT_NTRACKS];
void kit_seq_midi_out(int t, int ch) { if (t >= 0 && t < KIT_NTRACKS) song_ch[t] = (uint8_t)(ch < 1 || ch > 16 ? 0 : ch); }
int kit_drum_gm(int note)                       /* by key, F3..G5: drums.c's KEY_SOUND (kick1, hat1, snare1, open1, clap1 ...) */
{
    static const uint8_t GM[KIT_DRUM_PADS] = { 36, 42, 38, 46, 39, 70, 37, 45, 40, 47, 54, 50, 35, 42, 40, 46, 39, 44, 37, 36, 69, 38, 56, 35, 63, 75, 49 };
    return note >= KIT_DRUM_LO && note < KIT_DRUM_LO + KIT_DRUM_PADS ? GM[note - KIT_DRUM_LO] : note;
}
static int song_sends(int i)                    /* another note that sounds as offs[i] does out there, or -1 */
{
    int j;
    for (j = 0; j < noffs; j++) if (j != i && offs[j].ch == offs[i].ch && offs[j].mnote == offs[i].mnote) return j;
    return -1;
}
static void song_out_on(int i, int vel)         /* offs[i] starts */
{
    int t = offs[i].track, drums = kit_track_engine(t) == KIT_ENGINE_DRUMS && !(vel & KIT_VEL_ENV);
    offs[i].ch = kit_track_level_of(t) ? song_ch[t] : 0;
    offs[i].mnote = (uint8_t)(drums ? kit_drum_gm(offs[i].note) : offs[i].note);
    if (!offs[i].ch) return;
    if (song_sends(i) >= 0) kit_midi_note_off(offs[i].ch, offs[i].mnote);   /* struck again */
    kit_midi_note_on(offs[i].ch, offs[i].mnote, vel & 127);
}
static void song_out_off(int i)                 /* and ends: with the last of its kind */
{
    if (offs[i].ch && song_sends(i) < 0) kit_midi_note_off(offs[i].ch, offs[i].mnote);
    offs[i].ch = 0;
}
#else
void kit_seq_midi_out(int t, int ch) { (void)t; (void)ch; }
int kit_drum_gm(int note) { return note; }
#define song_out_on(i, vel) ((void)0)
#define song_out_off(i) ((void)0)
#endif
static struct { uint8_t note, vel; int16_t at; uint32_t loop; } held[16];   /* notes being recorded */
static int nheld;
static uint32_t loops;
#define MAXPRE 16
#define LOOP_EARLY 4                    /* ticks before the loop's end that count as its first step (2/3 of a 16th, R-679) */
static struct { uint8_t note, vel, up; uint32_t on, off; } pre[MAXPRE];   /* armed notes before the start (R-680) */
static int npre;
static void catch_early(uint32_t start, int counted);
static int cur_bpm;                     /* the tempo the loop's start was worked out for */
/* MIDI clock (API 17, D-044) */
static int follow, clk_out, ext_pos, clk_sent, stop_tick;   /* ext_pos: clocks into the loop; clk_sent: clocks sent */
static uint32_t clk_at[25];             /* when the last 25 clocks came in (a ring), for the tempo */
static int clk_n;
/* the metronome and the count-in (API 18, D-045) */
static int met_level, cnt_beats, cnt_done, cnt_level;
static uint32_t cnt_start;
static kit_song_t *cnt_song;
/* GRID and FEEL (API 22, D-051): applied as the song plays, never to what is recorded. Places are worked out in
 * sixteenths of a tick ("fine"), so a swing of 55 % (0.6 of a tick at a sixteenth note) is placed exactly. */
#define FINE 16
static uint16_t grid[KIT_NTRACKS];              /* sixteenths of a tick (API 30); 0: as played */
static uint8_t strength[KIT_NTRACKS] = { [0 ... KIT_NTRACKS - 1] = 100 };   /* how far a note moves to the grid, % (API 30) */
static uint8_t rgrid[KIT_NTRACKS];              /* API 46 (D-127): the grid a note is recorded on, ticks; 0: as played */
static kit_feel_t feel[KIT_NTRACKS][128];       /* by note (API 23: a drums track's pads each their own) */
static int last_fine;                           /* the fine place reached in this loop; -1 before its start */

static int tick_at(uint32_t now)                /* ticks since the loop's start (now is never before it) */
{
    uint32_t el = now - loop_start;
    if (follow)
        return ext_pos;
    return (int)(el * song->bpm * KIT_TICKS_PER_BEAT / 60000u);
}

static int fine_at(uint32_t now)                /* fine places since the loop's start: el * bpm * 24 * 16 / 60000 */
{
    if (follow)
        return ext_pos * FINE;
    return (int)((now - loop_start) * song->bpm * 8u / 1250u);   /* 8 bars at 40 BPM: 48 s x 40 x 8, within 32 bits */
}

static uint32_t feel_hash(int a, int b)         /* a number in 0..2^16 for a step and a pitch class (the looseness) */
{
    uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (h ^ (h >> 16)) & 0xFFFFu;
}

static int place_note(const kit_song_t *s, int track, const kit_song_note_t *v);
int kit_seq_place(const kit_song_t *s, int track, int i) { return place_note(s, track, &kit_song_notes(s, track)[i]); }
static int place_note(const kit_song_t *s, int track, const kit_song_note_t *v)   /* note v of the track */
{
    int len = kit_song_length(s), g = grid[track], st = v->start, pos, at = v->start * FINE, to;
    const kit_feel_t *f;
    if (!g)
        return st * FINE;                       /* as played */
    to = (at + g / 2) / g * g;                  /* the nearest grid place (fine) */
    pos = at + (to - at) * strength[track] / 100;   /* STRENGTH: that far toward it (API 30) */
    st = to / FINE;                             /* the grid place's tick, for the feel */
    if (st >= len)
        st -= len;
    f = &feel[track][v->note & 127];
    if (st % 6 == 0 && (st / 6) % 2 == 1 && f->swing > 50)   /* an off-sixteenth: swung late */
        pos += (f->swing * 2 - 100) * 6 * FINE / 100;
    if (f->shift_ms)
        pos += f->shift_ms * s->bpm * 8 / 1250;
    if (f->loose_ms)
        pos += ((int)feel_hash(st / 6, v->note % 12) - 32768) * f->loose_ms / 32768 * s->bpm * 8 / 1250;
    pos %= len * FINE;
    if (pos < 0)
        pos += len * FINE;
    return pos;
}

static void kit_seq_quantize_(int track, int fine, int strength_pct)
{
    if (track < 0 || track >= KIT_NTRACKS)
        return;
    grid[track] = (uint16_t)(fine < 0 ? 0 : fine > KIT_TICKS_PER_BAR * FINE ? KIT_TICKS_PER_BAR * FINE : fine);
    strength[track] = (uint8_t)(strength_pct < 0 ? 0 : strength_pct > 100 ? 100 : strength_pct);
}
void kit_seq_quantize(int track, int fine, int strength_pct)
{
    KIT_MAIN_IN();
    kit_seq_quantize_(track, fine, strength_pct);
    KIT_MAIN_OUT();
}

void kit_seq_grid(int track, int ticks) { kit_seq_quantize(track, ticks * FINE, 100); }
static void kit_seq_rec_grid_(int track, int ticks)
{
    if (track >= 0 && track < KIT_NTRACKS)
        rgrid[track] = (uint8_t)(ticks < 0 ? 0 : ticks > KIT_TICKS_PER_BAR ? KIT_TICKS_PER_BAR : ticks);
}
void kit_seq_rec_grid(int track, int ticks)
{
    KIT_MAIN_IN();
    kit_seq_rec_grid_(track, ticks);
    KIT_MAIN_OUT();
}

static kit_feel_t feel_clamp(kit_feel_t f)
{
    if (f.swing < 50) f.swing = 50;
    if (f.swing > 75) f.swing = 75;
    if (f.shift_ms > 40) f.shift_ms = 40;
    if (f.shift_ms < -40) f.shift_ms = -40;
    if (f.loose_ms > 30) f.loose_ms = 30;
    return f;
}

static void kit_seq_feel_(int track, const kit_feel_t *by_pc)
{
    int n;
    kit_feel_t straight = { 50, 0, 0 };
    if (track < 0 || track >= KIT_NTRACKS)
        return;
    for (n = 0; n < 128; n++)
        feel[track][n] = feel_clamp(by_pc ? by_pc[n % 12] : straight);
}
void kit_seq_feel(int track, const kit_feel_t *by_pc)
{
    KIT_MAIN_IN();
    kit_seq_feel_(track, by_pc);
    KIT_MAIN_OUT();
}

static void kit_seq_feel_note_(int track, int note, kit_feel_t f)
{
    if (track >= 0 && track < KIT_NTRACKS && note >= 0 && note < 128)
        feel[track][note] = feel_clamp(f);
}
void kit_seq_feel_note(int track, int note, kit_feel_t f)
{
    KIT_MAIN_IN();
    kit_seq_feel_note_(track, note, f);
    KIT_MAIN_OUT();
}

static void sound_off_all(void)
{
    int i;
    for (i = 0; i < noffs; i++) {
        kit_track_note_off(offs[i].track, offs[i].note);
        song_out_off(i);
    }
    noffs = 0;
}

static void start_at(kit_song_t *s, int tick)   /* play from tick of the loop */
{
    uint32_t now = kit_ms();
    kit_seq_stop();
    song = s;
    next_song = 0;
    if (tick < 0 || tick >= kit_song_length(s))
        tick = 0;
    playing = 1;
    loop_start = now - (uint32_t)tick * 60000u / ((uint32_t)s->bpm * KIT_TICKS_PER_BEAT);
    loop_rem = 0;
    loops = 0;
    cur_bpm = s->bpm;
    ext_pos = tick;
    clk_sent = tick;
    last_tick = tick - 1;
    last_fine = tick * FINE - 1;
    last_bar = -1;
    if (clk_out && !follow)
        kit__midi_send_rt(tick ? 0xFBu : 0xFAu);   /* Start, or Continue */
    kit__seq_poll(now);
}

static void kit_seq_play_(kit_song_t *s)
{
    start_at(s, 0);
    if (!follow) catch_early(loop_start, 0);
}
void kit_seq_play(kit_song_t *s)
{
    KIT_MAIN_IN();
    kit_seq_play_(s);
    KIT_MAIN_OUT();
}
void kit_seq_play_at(kit_song_t *s, int tick)   /* API 79 (D-269): from a tick of the loop; 0 as kit_seq_play */
{
    int len = s->bars * KIT_TICKS_PER_BAR;
    KIT_MAIN_IN();
    if (tick <= 0 || tick >= len) kit_seq_play_(s);
    else start_at(s, tick);
    KIT_MAIN_OUT();
}
static void kit_seq_next_(kit_song_t *s) { if (playing) next_song = s; }
void kit_seq_next(kit_song_t *s)
{
    KIT_MAIN_IN();
    kit_seq_next_(s);
    KIT_MAIN_OUT();
}
kit_song_t *kit_seq_song(void) { return playing ? song : 0; }
void kit_seq_swap(kit_song_t *s)                /* API 98 (D-396): the same place, another song as long */
{
    KIT_MAIN_IN();
    if (playing && s && song && kit_song_length(s) == kit_song_length(song)) song = s;
    KIT_MAIN_OUT();
}
void kit_seq_metronome(int level) { met_level = level < 0 ? 0 : level > 10 ? 10 : level; }
int kit_seq_counting(void) { return cnt_beats ? cnt_beats - cnt_done : 0; }

static void kit_seq_count_in_(kit_song_t *s, int bars, int level)
{
    kit_seq_stop();
    cnt_song = s;
    cnt_beats = (bars < 1 ? 1 : bars > 2 ? 2 : bars) * KIT_BEATS_PER_BAR;
    cnt_done = 0;
    cnt_level = level < 1 ? 1 : level > 10 ? 10 : level;
    cnt_start = kit_ms();
    kit__seq_poll(cnt_start);
}
void kit_seq_count_in(kit_song_t *s, int bars, int level)
{
    KIT_MAIN_IN();
    kit_seq_count_in_(s, bars, level);
    KIT_MAIN_OUT();
}

static void metro(int from, int to)             /* a click on each beat in ticks (from, to]; a take waiting for the bar starts (D-336) */
{
    int t;
    for (t = from + 1; t <= to; t++)
        if (t % KIT_TICKS_PER_BEAT == 0) {
            if (t % KIT_TICKS_PER_BAR == 0) kit__take_bar();
            if (met_level) kit_click(t % KIT_TICKS_PER_BAR == 0, met_level);
        }
}
static void kit_seq_resume_(kit_song_t *s) { npre = 0; start_at(s, stop_tick); }
void kit_seq_resume(kit_song_t *s)
{
    KIT_MAIN_IN();
    kit_seq_resume_(s);
    KIT_MAIN_OUT();
}
static void kit_seq_follow_(int on) { follow = on != 0; }
void kit_seq_follow(int on)
{
    KIT_MAIN_IN();
    kit_seq_follow_(on);
    KIT_MAIN_OUT();
}
int kit_seq_following(void) { return follow; }
void kit_seq_clock_out(int on) { clk_out = on != 0; }

static void kit__seq_clock_(uint32_t now)
{
    clk_at[clk_n % 25] = now;
    clk_n++;
    if (playing && follow)
        ext_pos++;                              /* (the interrupt's next block plays to it) */
}
void kit__seq_clock(uint32_t now)
{
    KIT_MAIN_IN();
    kit__seq_clock_(now);
    KIT_MAIN_OUT();
}

int kit_seq_clock_bpm(void)
{
    uint32_t last, beat;
    if (clk_n < 25)
        return 0;
    last = clk_at[(clk_n - 1) % 25];
    if (kit_ms() - last > 1000u)
        return 0;
    beat = last - clk_at[clk_n % 25];          /* 24 clocks: a beat */
    return beat ? (int)((60000u + beat / 2u) / beat) : 0;
}

static void kit_seq_stop_(void)
{
    int i;
    cnt_beats = 0;                              /* a count-in stops too */
    next_song = 0;
    if (!playing)
        return;
    stop_tick = last_tick < 0 ? 0 : last_tick;
    if (clk_out && !follow)
        kit__midi_send_rt(0xFCu);
    sound_off_all();
    for (i = 0; i < nheld; i++)
        kit_track_note_off(rec_track, held[i].note);
    nheld = 0;
    playing = 0;
}
void kit_seq_stop(void)
{
    KIT_MAIN_IN();
    kit_seq_stop_();
    KIT_MAIN_OUT();
}

int kit_seq_playing(void) { return playing; }
int kit_seq_tick_fine(void) { return playing ? (last_fine < 0 ? 0 : last_fine) : -1; }
int kit_seq_tick(void) { return playing ? (last_tick < 0 ? 0 : last_tick) : -1; }
static void kit_seq_record_(int track) { rec_track = track >= 0 && track < KIT_NTRACKS ? track : -1; npre = 0; }
void kit_seq_hold(int on) { if (on) KIT_MAIN_IN(); else KIT_MAIN_OUT(); }
void kit_seq_record(int track)
{
    KIT_MAIN_IN();
    kit_seq_record_(track);
    KIT_MAIN_OUT();
}

kit__timing_t kit__timing;
static uint32_t poll_now;                       /* the poll's time, for the notes' lateness (kit__timing) */
/* the notes of track t placed in fine places (from, to] of the song, started now; GLITCH (D-313): read from off fine
 * places away (the loop's wrap included), moved by tr semitones, each at most cap fine places long (0: as written) */
static void start_track(int t, int from, int to, int off, int tr, int cap)
{
    int i, len = kit_song_length(song), L = len * FINE;
    /* How far kit_seq_place can move a note from its own place, at most (fine): half its grid (STRENGTH only less),
     * a swing of 75 % (48), SHIFT 40 ms and LOOSE 30 ms (feel_clamp's limits), and a little for the roundings. A note
     * further than that from (from, to] is not placed at all: the same notes start, at a fraction of the divisions
     * (it was every note of every track on every block, #303's check, D-311). */
    int reach = 48 + 70 * song->bpm * 8 / 1250 + 4;
    int sf = from + off, st = to + off;         /* the window the notes are read from */
    int d = reach + (grid[t] ? grid[t] / 2 + 1 : 0), lo, hi;
    const kit_song_note_t *nv = kit_song_notes(song, t);
    if (off) {
        while (sf >= L - 1) { sf -= L; st -= L; }
        while (sf < -1) { sf += L; st += L; }
    }
    lo = sf - d; hi = st + d;
    for (i = 0; i < song->count[t]; i++) {
        const kit_song_note_t *v = &nv[i];
        int pos, at, note;
        if (v->start >= len)
            continue;                           /* beyond the end: kept, not played */
        at = v->start * FINE;
        if (!(at > lo && at <= hi) && !(at - L > lo && at - L <= hi) && !(at + L > lo && at + L <= hi))
            continue;                           /* it cannot land in (from, to] */
        pos = place_note(song, t, v);
        if (off && st >= L && pos + L > sf && pos + L <= st) pos += L;   /* read across the loop's end */
        if (pos <= sf || pos > st)
            continue;
        pos -= off;                             /* where it plays */
        if (!follow) {                          /* how late it starts: its exact time is pos x 1250 / (bpm x 8) ms */
            int32_t late = (int32_t)(poll_now - loop_start - (uint32_t)pos * 1250u / ((uint32_t)song->bpm * 8u));
            if (late < 0) late = 0;
            if ((uint32_t)late > kit__timing.late_max) kit__timing.late_max = (uint32_t)late;
            kit__timing.late_sum += (uint32_t)late;
            kit__timing.late_n++;
        }
        note = v->note + tr;
        if (note < 0 || note > 127) note = v->note;
        kit__bg = 1;                            /* the song's notes: live playing keeps its voices first (D-047) */
        kit_track_note_on(t, (uint8_t)note, v->vel);
        kit__bg = 0;
        if (noffs < MAXOFF) {
            int nl = v->len, end;
            if (cap && nl * FINE > cap) nl = cap / FINE > 0 ? cap / FINE : 1;
            end = pos / FINE + nl;
            offs[noffs].track = (uint8_t)t;
            offs[noffs].note = (uint8_t)note;
            offs[noffs].at = (int16_t)(end > len ? len : end);
            noffs++;
            song_out_on(noffs - 1, v->vel);     /* (only what will be let go) */
        }
    }
}

static void start_notes(int from, int to)       /* the notes placed in fine places (from, to] of this loop */
{
    int t, L = kit_song_length(song) * FINE;
    for (t = 0; t < KIT_NTRACKS; t++) {
        int a = from + 1;
        while (a <= to) {                       /* GLITCH: the window in pieces that each read from one place */
            int off, tr, cap, e = kit__gl_map(t, a, L, &off, &tr, &cap);
            if (e < 0) { start_track(t, a - 1, to, 0, 0, 0); break; }
            if (e > to) e = to;
            if (e < a) e = a;
            start_track(t, a - 1, e, off, tr, cap);
            a = e + 1;
        }
    }
}

/* GLITCH (D-313): where the song is, in fine places of its loop (-1: stopped), its tempo and its loop's length */
int kit__seq_fine(int *bpm, int *L)
{
    if (!playing || !song) return -1;
    *bpm = song->bpm;
    *L = kit_song_length(song) * FINE;
    return last_fine < 0 ? 0 : last_fine;
}

static void stop_notes(int upto)                /* the notes due to stop at or before tick upto */
{
    int i = 0;
    while (i < noffs)
        if (offs[i].at <= upto) {
            kit_track_note_off(offs[i].track, offs[i].note);
            song_out_off(i);
            offs[i] = offs[--noffs];
        } else {
            i++;
        }
}

static volatile int16_t bar_pend = -1;           /* a bar reached in the interrupt, for the app (-1: none) */
static void bar_event(int tick)
{
    int bar = tick / KIT_TICKS_PER_BAR;
    if (bar != last_bar) {
        kit_event_t e;
        e.type = KIT_EV_SEQ_BAR;
        e.id = (uint8_t)bar;
        e.vel = 0;
        e.delta = bar == 0;
        last_bar = bar;
        bar_pend = (int16_t)(bar | (bar == 0 ? 0x4000 : 0));   /* (the app's, from the main loop: kit__seq_main) */
        (void)e;
    }
}

void kit__seq_main(void)
{
    int16_t b = bar_pend;
    if (b >= 0) {
        kit_event_t e;
        bar_pend = -1;
        e.type = KIT_EV_SEQ_BAR;
        e.id = (uint8_t)(b & 0xFF);
        e.vel = 0;
        e.delta = (b & 0x4000) != 0;
        app_event(&e);
    }
}

static void send_clocks(int upto)               /* clock out: a clock for each tick reached */
{
    if (!clk_out || follow)
        return;
    while (clk_sent <= upto) {
        kit__midi_send_rt(0xF8u);
        clk_sent++;
    }
}

void kit__seq_poll(uint32_t now)
{
    int len, tick;
    poll_now = now;
    if (at_n) at_poll(now);
    if (playing && !follow) {
        if (kit__timing.last_poll && now - kit__timing.last_poll > kit__timing.gap_max)
            kit__timing.gap_max = now - kit__timing.last_poll;
        kit__timing.last_poll = now;
    } else
        kit__timing.last_poll = 0;
    if (cnt_beats) {                            /* counting in: a click a beat, then the song from the top */
        uint32_t beat = 60000u / cnt_song->bpm;
        while (cnt_done < cnt_beats && now - cnt_start >= (uint32_t)cnt_done * beat) {
            kit_click(cnt_done % KIT_BEATS_PER_BAR == 0, cnt_level);
            cnt_done++;
        }
        if (now - cnt_start < (uint32_t)cnt_beats * beat)
            return;
        cnt_beats = 0;
        start_at(cnt_song, 0);
        loop_start = cnt_start + (uint32_t)cnt_done * beat;   /* on the beat, not on the poll */
        if (!follow) catch_early(loop_start, 1);
        return;
    }
    if (playing && follow) {                    /* following a MIDI clock: a tick a clock, never by time */
        len = kit_song_length(song);
        while (ext_pos >= len) {
            metro(last_tick, len - 1);
            start_notes(last_fine, len * FINE - 1);
            stop_notes(len);
            sound_off_all();
            loops++;
            last_tick = -1;
            last_fine = -1;
            last_bar = -1;
            ext_pos -= len;
        }
        if (ext_pos > last_tick) {
            metro(last_tick, ext_pos);
            stop_notes(ext_pos);
            start_notes(last_fine, ext_pos * FINE);
            last_tick = ext_pos;
            last_fine = ext_pos * FINE;
            bar_event(ext_pos);
        }
        return;
    }
    if (!playing || (int32_t)(now - loop_start) < 0)
        return;
    if (song->bpm != cur_bpm) {             /* a new tempo: the same place in the bar now, at the new pace from here */
        uint32_t el = now - loop_start;
        loop_start = now - el * (uint32_t)cur_bpm / song->bpm;
        loop_rem = 0;
        cur_bpm = song->bpm;
    }
    len = kit_song_length(song);
    tick = tick_at(now);
    for (;;) {                                  /* the end of the loop (or, with a next song, of the bar): finish it */
        int end = len;
        uint32_t total;
        if (next_song) {                        /* the chain (API 29): the next song on the next bar line */
            end = ((last_tick < 0 ? 0 : last_tick) / KIT_TICKS_PER_BAR + 1) * KIT_TICKS_PER_BAR;
            if (end > len) end = len;
        }
        if (tick < end) break;
        total = (uint32_t)(end / KIT_TICKS_PER_BAR) * KIT_BEATS_PER_BAR * 60000u;
        send_clocks(end - 1);
        clk_sent = 0;
        metro(last_tick, end - 1);
        start_notes(last_fine, end * FINE - 1);
        stop_notes(end);
        sound_off_all();
        loop_rem += total;                      /* the loop's exact length: no drift */
        loop_start += loop_rem / song->bpm;
        loop_rem %= song->bpm;
        loops++;
        last_tick = -1;
        last_fine = -1;
        last_bar = -1;
        if (next_song) {                        /* the chain (API 29): the next song from its top */
            song = next_song;
            next_song = 0;
            len = kit_song_length(song);
            if (song->bpm != cur_bpm) { loop_rem = 0; cur_bpm = song->bpm; }
        }
        tick = tick_at(now);
    }
    send_clocks(tick);
    {
        int fine = fine_at(now);
        if (fine >= len * FINE)
            fine = len * FINE - 1;
        if (tick > last_tick || last_tick < 0) {
            metro(last_tick, tick);
            stop_notes(tick);
            last_tick = tick;
            bar_event(tick);
        }
        if (fine > last_fine) {
            start_notes(last_fine, fine);       /* (after a loop's start last_fine is -1: place 0 is included) */
            last_fine = fine;
        }
    }
}

/* ---- recording ---- */
static void kit_seq_note_on_(int track, int note, int vel)
{
    kit_track_note_on(track, note, vel);
    if (playing && track == rec_track && nheld < 16) {
        int i;
        for (i = 0; i < nheld; i++)
            if (held[i].note == note)
                return;
        held[nheld].note = (uint8_t)note;
        held[nheld].vel = (uint8_t)vel;
        int len = kit_song_length(song), f = fine_at(kit_ms());
        held[nheld].at = (int16_t)(f / FINE);
        held[nheld].loop = loops;
        if (rgrid[track]) {                     /* recorded on the nearest grid place (R-371) */
            int g = rgrid[track];
            held[nheld].at = (int16_t)((held[nheld].at + g / 2) / g * g);
        }
        if (len * FINE - f < LOOP_EARLY * FINE || held[nheld].at >= len) {   /* under 2/3 of a 16th before the end: */
            held[nheld].at = 0;                 /* the next loop's first step (R-679, D-260; was R-288) */
            held[nheld].loop = loops + 1;
        }
        nheld++;
    } else if (!playing && !follow && track == rec_track) {   /* armed, not playing yet: kept for the start (R-680) */
        int i, n = 0;
        uint32_t now = kit_ms();
        for (i = 0; i < npre; i++)              /* keep only what may still count: held, or let go lately */
            if (pre[i].note != note && (!pre[i].up || now - pre[i].on < 4000u))
                pre[n++] = pre[i];
        npre = n;
        if (npre == MAXPRE) {                   /* full: the oldest goes */
            for (i = 1; i < npre; i++) pre[i - 1] = pre[i];
            npre--;
        }
        pre[npre].note = (uint8_t)note;
        pre[npre].vel = (uint8_t)vel;
        pre[npre].up = 0;
        pre[npre].on = now;
        pre[npre].off = now;
        npre++;
    }
}

static void catch_early(uint32_t start, int counted)   /* the notes played just before the start, on its first step (R-680) */
{
    int i, len = kit_song_length(song);
    uint32_t win = 30000u / (uint32_t)song->bpm;   /* an 8th */
    for (i = 0; i < npre; i++) {
        int32_t before = (int32_t)(start - pre[i].on);
        int at = 0, dur;
        if (before > (int32_t)win && (counted || pre[i].up))
            continue;                           /* too early: not on the first step */
        if (before < 0) {                       /* after the start, before the first poll */
            at = (int)((uint32_t)-before * song->bpm * KIT_TICKS_PER_BEAT / 60000u);
            if (at >= len) continue;
        }
        if (!pre[i].up && nheld < 16) {         /* still held: recorded when let go */
            held[nheld].note = pre[i].note;
            held[nheld].vel = pre[i].vel;
            held[nheld].at = (int16_t)at;
            held[nheld].loop = loops;
            nheld++;
        } else if (pre[i].up) {
            dur = (int)((pre[i].off - pre[i].on) * song->bpm * KIT_TICKS_PER_BEAT / 60000u);
            kit_song_add(song, rec_track, at, dur < 1 ? 1 : dur, pre[i].note, pre[i].vel);
        }
    }
    npre = 0;
}
void kit_seq_note_on(int track, int note, int vel)
{
    KIT_MAIN_IN();
    kit_seq_note_on_(track, note, vel);
    KIT_MAIN_OUT();
}

static void kit_seq_note_off_(int track, int note)
{
    int i;
    kit_track_note_off(track, note);
    if (track != rec_track)
        return;
    for (i = 0; i < npre; i++)
        if (pre[i].note == note && !pre[i].up) {
            pre[i].up = 1;
            pre[i].off = kit_ms();
        }
    for (i = 0; i < nheld; i++)
        if (held[i].note == note) {
            int len = kit_song_length(song);
            int now = tick_at(kit_ms()), start = held[i].at;
            int dur = (int)(loops - held[i].loop) * len + now - start;   /* held over the loop's end: still its length */
            if (dur < 1) dur = 1;                 /* let go before the loop it was moved to began */
            if (start >= len) start = len - 1;
            kit_song_add(song, track, start, dur, note, held[i].vel);
            held[i] = held[--nheld];
            return;
        }
}
void kit_seq_note_off(int track, int note)
{
    KIT_MAIN_IN();
    kit_seq_note_off_(track, note);
    KIT_MAIN_OUT();
}

/* API 108 (D-450): a live note at a set time. The main loop (an arpeggio) queues its next note a step ahead; the
 * song player's poll in the audio interrupt plays it in the block it falls in, as kit_seq_note_on/off would then, so
 * a slow screen frame no longer makes it late. Kept in the order queued; vel 0 lets go. */
#define AT_MAX 24
static struct { uint32_t ms; uint8_t track, note, vel; } at_q[AT_MAX];
static void at_play(int i)
{
    if (at_q[i].vel) kit_seq_note_on_(at_q[i].track, at_q[i].note, at_q[i].vel);
    else kit_seq_note_off_(at_q[i].track, at_q[i].note);
}
static void at_poll(uint32_t now)               /* the interrupt: what is due, in order */
{
    int i, n = 0;
    for (i = 0; i < at_n; i++)
        if ((int32_t)(now - at_q[i].ms) >= 0) at_play(i);
        else at_q[n++] = at_q[i];
    at_n = n;
}
int kit_seq_note_at(int track, int note, int vel, uint32_t ms)
{
    if (track < 0 || track >= KIT_NTRACKS || note < 0 || note > 127 || vel < 0 || vel > 255) return 0;
    KIT_MAIN_IN();
    int ok = at_n < AT_MAX;
    if (ok) {
        at_q[at_n].ms = ms;
        at_q[at_n].track = (uint8_t)track;
        at_q[at_n].note = (uint8_t)note;
        at_q[at_n].vel = (uint8_t)vel;
        at_n++;
    }
    KIT_MAIN_OUT();
    return ok;
}
void kit_seq_note_at_flush(int track)
{
    int i, n = 0;
    KIT_MAIN_IN();
    for (i = 0; i < at_n; i++)
        if (at_q[i].track != track) at_q[n++] = at_q[i];
        else if (!at_q[i].vel) at_play(i);      /* a let-go: now; a note not started yet: never */
    at_n = n;
    KIT_MAIN_OUT();
}

/* ---- the song's settings (D-032) ---- */
int kit_song_key(const kit_song_t *s, int *tonic, int *minor)
{
    uint8_t tracks[KIT_NTRACKS];                /* the pitched tracks (D-046), as before: the bass and melody first */
    static const uint8_t ORDER[KIT_NTRACKS] = { KIT_TRACK_BASS, KIT_TRACK_MELODY, KIT_TRACK_CHORDS, KIT_TRACK_DRUMS, KIT_TRACK_5, KIT_TRACK_6 };
    kit_note_ev_t ev[64];
    kit_key_cand_t c[1];
    int idx[KIT_NTRACKS] = { 0 }, n = 0, amb = 1, len = kit_song_length(s), nt = 0, k;
    for (k = 0; k < KIT_NTRACKS; k++)
        if (!(s->unpitched >> ORDER[k] & 1u)) tracks[nt++] = ORDER[k];
    uint16_t heard;
    if (!s->key_auto) {
        *tonic = s->key_tonic;
        *minor = s->key_minor;
        return 1;
    }
    while (n < 64) {                        /* the notes in the order they are played: by start, across the tracks */
        int best = -1;
        for (k = 0; k < nt; k++) {
            int t = tracks[k];
            while (idx[k] < s->count[t] && kit_song_notes(s, t)[idx[k]].start >= len) idx[k]++;   /* beyond the end: not played */
            if (idx[k] < s->count[t] && (best < 0 || kit_song_notes(s, t)[idx[k]].start < kit_song_notes(s, tracks[best])[idx[best]].start))
                best = k;
        }
        if (best < 0)
            break;
        ev[n].note = kit_song_notes(s, tracks[best])[idx[best]].note;
        ev[n].len = kit_song_notes(s, tracks[best])[idx[best]].len;
        n++;
        idx[best]++;
    }
    if (kit_keys_for_notes(ev, n, c, 1, &amb, &heard) == 0) {
        *tonic = s->key_tonic;
        *minor = s->key_minor;
        return 0;
    }
    *tonic = c[0].tonic;
    *minor = c[0].minor;
    return !amb;
}

void kit_song_lock_key(kit_song_t *s, int tonic, int minor)
{
    s->key_auto = 0;
    s->key_tonic = (uint8_t)(((tonic % 12) + 12) % 12);
    s->key_minor = (uint8_t)(minor != 0);
}

void kit_song_auto_key(kit_song_t *s) { s->key_auto = 1; }

static void kit_song_transpose_(kit_song_t *s, int semis)
{
    int t, i;
    for (t = 0; t < KIT_NTRACKS; t++) {
        if (s->unpitched >> t & 1u)
            continue;
        for (i = 0; i < s->count[t]; i++) {
            int n = kit_song_notes(s, t)[i].note + semis;
            kit_song_notes(s, t)[i].note = (uint8_t)(n < 0 ? 0 : n > 127 ? 127 : n);
        }
    }
    s->key_tonic = (uint8_t)((((s->key_tonic + semis) % 12) + 12) % 12);
}
void kit_song_transpose(kit_song_t *s, int semis)
{
    KIT_MAIN_IN();
    kit_song_transpose_(s, semis);
    KIT_MAIN_OUT();
}

void kit_song_set_tempo(kit_song_t *s, int bpm) { s->bpm = (uint8_t)kit_tempo_clamp(bpm); }

static void kit_song_set_bars_(kit_song_t *s, int bars)
{
    s->bars = (uint8_t)(bars < 1 ? 1 : bars > KIT_SONG_MAX_BARS ? KIT_SONG_MAX_BARS : bars);
}
void kit_song_set_bars(kit_song_t *s, int bars)
{
    KIT_MAIN_IN();
    kit_song_set_bars_(s, bars);
    KIT_MAIN_OUT();
}
