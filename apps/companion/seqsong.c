/* SPDX-License-Identifier: GPL-3.0-only */
/* seqsong.c: the sequencer's SONG page (ST-85, D-081, R-274..R-282), as the owner tried it in the Sequencer Lab.
 * app.c includes it after chauto.c; its 16 sequences are app.c's seqs[] (the song being the one playing).
 *
 * SEQ tapped on a track opens its sequence (the track's page in this sequence), tapped again STEPS, again the track's
 * sequence; SEQ held opens SEQUENCE, tapped there SONG and back, held there the track's sequence again (D-266, the owner,
 * 2026-12-13); HOME goes back to the track. On SONG:
 *   - the 16 white keys are the 16 sequences (R-274): lit when they hold notes, dark when empty (R-280), the one
 *     playing full;
 *   - stopped, a lit key adds that sequence to the song after the cursor's block (R-275); playing, it plays that
 *     sequence from the next bar (R-276); a lit key held and a dark key pressed copies it there (R-277);
 *   - EDIT and a lit key ask "Delete sequence n?" (R-278); EDIT and the same key again within 3 s delete it and its
 *     blocks (R-279); EDIT tapped alone removes the cursor's block;
 *   - K1 the cursor, K2 the block's repeats (drawn as dashed copies, R-281), K3 moves the block, K4 the sequence it
 *     plays; PLAY plays the song from the cursor's block, each block its repeats, then the next, round to the top.
 * A new song is sequence 1, empty, as its only block (R-282). */

#define SQ_MAXB 64
static struct { uint8_t seq, reps; } sq_blocks[SQ_MAXB];
static int sq_nb, sq_cur;                       /* the blocks; the cursor */
static int rl_take;                             /* the REC layer's TAKE: 0 SEQ, 1 SONG (reclayer.c turns it) */
static int sq_view = -1;                        /* -1: the track pages; 0: SONG (ST-86..ST-88 add the others) */
static int sq_songplay, sq_pblock, sq_prep;     /* playing the song's order: the block playing, its repeat */
static int sq_queued = -1;                      /* a sequence pressed while playing (R-276) */
static int sq_del = -1;                         /* the sequence the delete question is about */
static uint32_t sq_del_at, sq_msg_until;
static const char *sq_msg;
static char sq_msgbuf[40];
static int sq_edit_used;
static int sq_add_key = -1;                    /* a lit key pressed: its block is added when it is let go, unless it copied */
/* MOTION (motion.c, #222): SCL on TRACK or STEPS; the knobs it can hold, which the sound pages record too (R-294) */
enum { MO_CUT, MO_RES, MO_DRV, MO_REV, MO_DLY, MO_VIB, MO_PAN, MO_LVL, MO_WORD, MO_NP };   /* (MO_WORD: the vocoder's, D-376) */
static int mo_open;
static int mo_shown(void);
static int mo_event(const kit_event_t *e);
static void mo_cards(void);
static void mo_overlay(int X0, int top, int XW, int H, int ws, int span);
static void mo_clear_seq(int seq);
static int mo_copy_seq(int from, int to);
static int mo_repeat(int seq, int t, int o, int l, int tag);
static int mo_track_from(int seq, int t, int o);
static int undo_push_repeat(int seq, int bars);
static void toast(const char *m);
static void rl_edit_taken(void);
static void undo_push(int t);
static int undo_top_tag(void);
static void mo_block(int seq, int t, int a, int b, int w, int copy, int tag);
static void st_drop(void);
static int st_selon, st_anchor = -1;
static uint32_t st_sel_at;
static void st_block(int w, int copy);
static int st_sa, st_sb;
static void st_move(int d);
static void mo_touched(int t, int p);
static int mo_of_send(int which);

static int sq_white_index(int key)              /* the 16 white keys F3..G5: sequences 0..15 (-1: a black key) */
{
    int k, w = 0;
    if (key < 0 || key >= KIT_NKEYS || !kit_is_white(KIT_KEY0_NOTE + key)) return -1;
    for (k = 0; k < key; k++) if (kit_is_white(KIT_KEY0_NOTE + k)) w++;
    return w < KIT_NSEQS ? w : -1;
}

static int sq_used(int s)
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) if (seqs[s].count[t]) return 1;
    return 0;
}

static void sq_say(const char *m) { sq_msg = m; sq_msg_until = kit_ms() + 1100; if (!sq_msg_until) sq_msg_until = 1; dirty = 1; }
static void sq_sayn(const char *a, int n, const char *b)   /* "sequence 3 deleted" */
{
    char *d = cat(sq_msgbuf, a);
    if (n >= 0) d = cat_int(d, n);
    cat(d, b);
    sq_say(sq_msgbuf);
}

/* ---- drawn as the Sequencer Lab draws them (its draw(): the owner's contract, D-084) */
#define SQ_ACC KIT_RGB(77, 141, 255)
#define SQ_ACCD KIT_RGB(29, 58, 110)
#define SQ_CARD KIT_RGB(22, 27, 36)
#define SQ_GRID KIT_RGB(28, 34, 48)
#define SQ_MUTE KIT_RGB(127, 135, 150)
#define SQ_USED KIT_RGB(42, 79, 143)
#define SQ_EMPTY KIT_RGB(17, 21, 29)
#define SQ_EMPTYT KIT_RGB(58, 65, 80)
static int sq_knob_i = -1;                      /* the knob turned last: its card lit for a moment */
static uint32_t sq_knob_until;
static void sq_turned(int id) { sq_knob_i = id - KIT_ENC_KNOB1; sq_knob_until = kit_ms() + 900; if (!sq_knob_until) sq_knob_until = 1; }

static kit_color_t sq_mix(kit_color_t c, kit_color_t b, int a)   /* c over b, a/100 of c */
{
    int r = (((c >> 11) & 31) * a + ((b >> 11) & 31) * (100 - a) + 50) / 100;
    int g = (((c >> 5) & 63) * a + ((b >> 5) & 63) * (100 - a) + 50) / 100;
    int bl = ((c & 31) * a + (b & 31) * (100 - a) + 50) / 100;
    return (kit_color_t)((r << 11) | (g << 5) | bl);
}

/* while the delete pop-up shows, the page under it is drawn dimmed (the lab's shade over it): from here on in this
 * file the drawing calls take their colour through SQD */
static int sq_dimmed;
#define SQD(c) (sq_dimmed ? sq_mix((c), BG, 40) : (c))
#define kit_rect(x, y, w, h, c) kit_rect(x, y, w, h, SQD(c))
#define kit_round_rect(x, y, w, h, r, c) kit_round_rect(x, y, w, h, r, SQD(c))
#define kit_rect_outline(x, y, w, h, t, c) kit_rect_outline(x, y, w, h, t, SQD(c))
#define kit_circle(x, y, r, c) kit_circle(x, y, r, SQD(c))
#define kit_text(x, y, s, f, a, c) kit_text(x, y, s, f, a, SQD(c))
#define ctext(x, y, s, f, c) ctext(x, y, s, f, SQD(c))

static void sq_tri(int x, int cy, int sz, int dir, kit_color_t c)   /* a filled triangle pointing left (-1) or right (1) */
{
    int i;
    for (i = 0; i <= sz; i++) {
        int h = dir > 0 ? sz - i : i;
        kit_rect(x + i, cy - h, 1, 2 * h + 1, c);
    }
}

/* the top line: the page, then the sequence and track; the tempo on the right, red with a dot while REC is on,
 * a triangle while playing; the track's colour along the top */
static void mix_flip(int t, int solo);          /* mixer.c: MIX's mute, which SEQUENCE's SCL shares (D-269) */
static int mix_heard(int t);
static int st_pos;                              /* STEPS' cursor (ticks), SEQUENCE's CURSOR too (D-269) */
static void sq_bar_text(char *d)                /* #221: the bar playing (stopped: the cursor's), of the bars: "2/4" */
{
    int t = kit_seq_playing() ? kit_seq_tick() : st_pos;
    cat_int(cat(cat_int(d, (t < 0 ? 0 : t) / KIT_TICKS_PER_BAR % song.bars + 1), "/"), song.bars);
}
static void sq_top(const char *page)
{
    char v[32], r[32], *d;
    int w, x, xl, wr, n;
    kit_rect(0, 0, KIT_W, 2, trk_col(track));
    w = sq_view == SQV_TRACK ? kit_text(6, 5, track_name(track), KIT_FONT_XSMALL, KIT_ALIGN_LEFT, trk_col(track))   /* the lab's TRACK */
                             : kit_text(6, 5, page, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, FG);
    x = kit_seq_playing() ? 224 : 234;
    if (kit_seq_playing()) sq_tri(228, 12, 4, 1, armed ? REC : SQ_MUTE);
    d = cat_int(cat(r, armed && rl_take ? "SONG " : ""), song.bpm);   /* REC: SONG says so (#375) */
    if ((sq_view == SQV_SEQ || sq_view == SQV_STEPS || sq_view == SQV_TRACK) && !is_drums()) {   /* the keys play notes here: their octave (the owner, 2026-11-21) */
        d = cat(d, octave > 0 ? "   Oct +" : "   Oct ");
        cat_int(d, octave);
    }
    wr = kit_text(x, 5, r, KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, armed ? REC : SQ_MUTE);
#if FM1_FEAT_PADS
    wr += 12;
    bt_icon(x - wr, 7);                         /* Bluetooth (D-492) */
#endif
    if (armed) { kit_circle(x - wr - 7, 12, 3, REC); wr += 12; }
    if (sq_view != SQV_SONG) {                  /* the sequence and track; the track's name shortened when it would touch the right side */
        xl = 6 + w + 10 > 72 ? 6 + w + 10 : 72;
        d = cat_int(cat(v, "SEQ "), cur_seq + 1);
        if (mo_shown()) cat(v, "MOTION");      /* MOTION on TRACK or STEPS (#222): it says so instead (the line is short) */
        else if (sq_view == SQV_TRACK || sq_view == SQV_SEQ) sq_bar_text(cat(d, "  "));   /* #221: the bar */
        else cat(cat(d, "  "), track_name(track));
        n = 0; while (v[n]) n++;
        while (n > 6 && xl + kit_text_width(v, KIT_FONT_XSMALL) > x - wr - 6) v[--n] = 0;
        kit_text(xl, 5, v, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, SQ_MUTE);
    }
}

/* a knob's card, at the lab's place; a value with '|' shows a middle dot there, "<>" two arrows, "-" is quiet */
static void sq_card(int i, const char *label, const char *value)
{
    int x = 4 + i * 58, lit = sq_knob_i == i && sq_knob_until;
    exp_card(i, label, value, 0);
    kit_round_rect(x, 22, 54, 28, 5, lit ? SQ_ACCD : SQ_CARD);
    ctext(x + 27, 30, label, KIT_FONT_TINY, SQ_MUTE);
    if (value[0] == '<' && value[1] == '>') {
        sq_tri(x + 17, 42, 4, -1, SQ_ACC);
        sq_tri(x + 33, 42, 4, 1, SQ_ACC);
    } else {
        char a[16];
        const char *bar = value;
        int n = 0;
        while (*bar && *bar != '|') bar++;
        if (*bar) {                                 /* "beat 1|1/4": two parts and a dot */
            int wa, wb, x0;
            while (value + n < bar && n < 15) { a[n] = value[n]; n++; }
            a[n] = 0;
            wa = kit_text_width(a, KIT_FONT_XSMALL); wb = kit_text_width(bar + 1, KIT_FONT_XSMALL);
            x0 = x + 27 - (wa + 9 + wb) / 2;
            kit_text(x0, 42 - kit_font_height(KIT_FONT_XSMALL) / 2, a, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, SQ_ACC);
            kit_rect(x0 + wa + 3, 42, 2, 2, SQ_ACC);
            kit_text(x0 + wa + 9, 42 - kit_font_height(KIT_FONT_XSMALL) / 2, bar + 1, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, SQ_ACC);
        } else {
            ctext(x + 27, 42, value, KIT_FONT_XSMALL, value[0] == '-' && !value[1] ? SQ_MUTE : SQ_ACC);
        }
    }
}

static void sq_toast(void)                      /* the lab's message: a pill at the bottom, for a second */
{
    int w;
    if (!sq_msg_until || !sq_msg) return;
    w = kit_text_width(sq_msg, KIT_FONT_XSMALL) + 16;
    kit_round_rect(120 - w / 2, 214, w, 20, 6, SQ_ACCD);
    ctext(120, 224, sq_msg, KIT_FONT_XSMALL, FG);
}

static void sq_new_song(void)                   /* R-282: sequence 1, empty, the only block */
{
    sq_nb = 1; sq_cur = 0;
    sq_blocks[0].seq = 0; sq_blocks[0].reps = 1;
}

/* the song's settings (tempo, key, which tracks are drums) are the same in every sequence */
static void sq_sync(void)
{
    int i;
    for (i = 0; i < KIT_NSEQS; i++) {
        if (i == cur_seq) continue;
        seqs[i].bpm = song.bpm; seqs[i].key_auto = song.key_auto;
        seqs[i].key_tonic = song.key_tonic; seqs[i].key_minor = song.key_minor; seqs[i].unpitched = song.unpitched;
    }
}

static void sq_go(int s)                        /* the track pages show (and REC records) sequence s */
{
    if (s == cur_seq) return;
    sq_sync();
    cur_seq = s;
    dirty = 1;
}

/* PLAY on SONG: the song's order from the cursor's block */
static int sq_take_song(void);
static void sq_tk_begin(void);
static int sq_play_song(void)
{
    if ((sq_view != SQV_SONG && !sq_take_song()) || !sq_nb) return 0;   /* REC: SONG plays the song's order on any page (#375) */
    sq_songplay = 1; sq_pblock = sq_cur; sq_prep = 0; sq_queued = -1;
    sq_go(sq_blocks[sq_pblock].seq);
    if (sq_take_song()) sq_tk_begin();
    return 1;
}

/* each frame: follow the chain (the player moved on: a new block, or the sequence pressed), count the repeats (the
 * loop came round), and queue the next block during the last bar of the block's last repeat */
static kit_song_t *sq_last_p;
static int sq_last_tick = -1, sq_pending;       /* sq_pending: the next block is queued */
static int sq_tk_own;                           /* REC: SONG: this pass of the block has its own copy (#375) */
static void sq_tk_end(void);
/* #219 (D-282): LENGTH turned up to a multiple of what it was: when it settles, the new bars repeat the bars before, in
 * the tracks with nothing past the old end (notes kept past it come back instead); SAVE held undoes it */
static int8_t sq_len_seq = -1;
static uint8_t sq_len_from;
static uint32_t sq_len_at;
static void sq_len_turned(void)                 /* before LENGTH changes */
{
    if (sq_len_seq != cur_seq) { sq_len_seq = (int8_t)cur_seq; sq_len_from = song.bars; }
    sq_len_at = kit_ms();
}
static void sq_len_settle(uint32_t now)
{
    kit_song_t *q;
    int o, l, t, i, k, tag = 0, full = 0, n0[KIT_NTRACKS];
    if (sq_len_seq < 0 || now - sq_len_at < 600) return;
    q = &seqs[sq_len_seq];
    o = sq_len_from * KIT_TICKS_PER_BAR; l = q->bars * KIT_TICKS_PER_BAR;
    for (t = 0; t < KIT_NTRACKS; t++) n0[t] = q->count[t];
    if (l > o && l % o == 0) {
        for (t = 0; t < KIT_NTRACKS; t++) {
            int past = mo_track_from(sq_len_seq, t, o / 6);
            for (i = 0; i < n0[t]; i++) if (kit_song_notes(q, t)[i].start >= o) past = 1;
            if (past || (!n0[t] && !mo_track_from(sq_len_seq, t, 0))) continue;
            if (!tag) tag = undo_push_repeat(sq_len_seq, sq_len_from);
            kit_seq_hold(1);
            for (k = o; k < l; k += o)
                for (i = 0; i < n0[t]; i++) {
                    kit_song_note_t nt = kit_song_notes(q, t)[i];
                    if (kit_song_add(q, t, nt.start + k, nt.len, nt.note, nt.vel) < 0) full = 1;
                }
            kit_seq_hold(0);
            if (!mo_repeat(sq_len_seq, t, o / 6, l / 6, tag)) full = 1;
        }
        if (tag) {                              /* the sequencer's pill on its pages, else the toast (the SONG settings) */
            const char *m = full ? "bars repeated, not all fitted" : "bars repeated";
            if (sq_view >= 0) sq_say(m); else toast(m);
        }
    }
    sq_len_seq = -1;
    dirty = 1;
}

/* #219: a sequence copied, its notes, length, feel and motion; the copy becomes the one selected (R-277) */
static void sq_copy(int from, int to)
{
    int ok;
    kit_seq_hold(1); seqs[to] = seqs[from]; kit_seq_hold(0);
    ok = mo_copy_seq(from, to);
    cat_int(cat(cat_int(sq_msgbuf, from + 1), " copied to "), to + 1);
    if (!ok) cat(sq_msgbuf, ", motion full");
    sq_say(sq_msgbuf);
    if (kit_seq_playing()) { sq_queued = to; kit_seq_next(&seqs[to]); }   /* playing: from the next bar, as a tap (R-276) */
    else sq_go(to);
}

/* #375 (D-396): REC: SEQ / SONG (the owner, 2026-12-25: "REC: SEQ / SONG with sequence by default"). SONG: PLAY plays the
 * song's order on any page and the take follows it from block to block; the first note recorded in a pass of a block
 * gives that block its own copy of its sequence on a free key, and the player goes on in the copy at once
 * (kit_seq_swap), so the sequences made before stay as they were. SAVE held undoes the whole take: the song's blocks
 * back, the copies gone (playing, the song stops first). No free key: it says so and records into the sequence. */
static int sq_tk_on, sq_tk_undo, sq_tk_nb, sq_tk_cur;
static uint16_t sq_tk_copies;                   /* the sequences the take made, a bit each */
static struct { uint8_t seq, reps; } sq_tk_blocks[SQ_MAXB];
static void rec_snap_end(void);
static void toast(const char *m);
static int sq_take_song(void) { return rl_take && armed; }
static void sq_tk_begin(void)
{
    int i;
    sq_tk_on = 1; sq_tk_own = 0; sq_tk_copies = 0; sq_tk_undo = 0;
    sq_tk_nb = sq_nb; sq_tk_cur = sq_cur;
    for (i = 0; i < sq_nb; i++) { sq_tk_blocks[i].seq = sq_blocks[i].seq; sq_tk_blocks[i].reps = sq_blocks[i].reps; }
    rec_snap_end();                             /* the take's undo is the song's (sq_tk_undo_pop), not one track's */
}
static void sq_tk_end(void) { if (sq_tk_on && sq_tk_copies) sq_tk_undo = 1; sq_tk_on = 0; }
static void sq_tk_rec_on(void)                  /* REC turned on while the song plays, TAKE: SONG: from the block playing */
{
    int b;
    if (!sq_take_song() || !kit_seq_playing() || !sq_nb) return;
    if (!sq_songplay) {
        for (b = 0; b < sq_nb && sq_blocks[b].seq != cur_seq; b++) ;
        if (b == sq_nb) return;                 /* the sequence playing is not in the song */
        sq_songplay = 1; sq_pblock = b; sq_prep = 0; sq_queued = -1; sq_pending = 0;
    }
    sq_tk_begin();
}
static int sq_free_seq(void)                    /* an empty sequence no block plays, or -1 */
{
    int s, b;
    for (s = 0; s < KIT_NSEQS; s++) {
        if (sq_used(s)) continue;
        for (b = 0; b < sq_nb && sq_blocks[b].seq != s; b++) ;
        if (b == sq_nb) return s;
    }
    return -1;
}
static void sq_tk_note(int t)                   /* before a note recorded into track t: the pass's own copy */
{
    int s, from = cur_seq, b = sq_pblock, before, after, add, k;
    if (!sq_tk_on || sq_tk_own || t != track || !sq_songplay || !kit_seq_playing() || b < 0 || b >= sq_nb) return;
    sq_tk_own = 1;
    before = sq_prep; after = sq_blocks[b].reps - sq_prep - 1;
    if (after < 0) after = 0;
    add = (before > 0) + (after > 0);
    s = sq_free_seq();
    if (s < 0 || sq_nb + add > SQ_MAXB) {        /* said on any page: the take is often played on the track's own */
        sq_sayn("no free sequence: into ", from + 1, "");
        if (sq_view < 0) toast(sq_msgbuf);
        return;
    }
    kit_seq_hold(1); seqs[s] = seqs[from]; kit_seq_hold(0);
    mo_copy_seq(from, s);
    for (k = sq_nb - 1; k > b; k--) sq_blocks[k + add] = sq_blocks[k];   /* the block: its passes before, this one, after */
    sq_nb += add;
    if (before > 0) { sq_blocks[b].seq = (uint8_t)from; sq_blocks[b].reps = (uint8_t)before; b++; }
    sq_blocks[b].seq = (uint8_t)s; sq_blocks[b].reps = 1;
    if (after > 0) { sq_blocks[b + 1].seq = (uint8_t)from; sq_blocks[b + 1].reps = (uint8_t)after; }
    if (sq_cur > sq_pblock) sq_cur += add; else if (sq_cur == sq_pblock) sq_cur = b;
    sq_pblock = b; sq_prep = 0;
    sq_tk_copies |= (uint16_t)(1u << s);
    kit_seq_swap(&seqs[s]);                     /* on in the copy, at the same place */
    cur_seq = s;
    sq_last_p = &seqs[s];                       /* (not a new start) */
    cat(cat_int(cat(cat_int(sq_msgbuf, from + 1), " copied to "), s + 1), " for the take");
    if (sq_view >= 0) sq_say(sq_msgbuf); else toast(sq_msgbuf);
    dirty = 1;
}
static int sq_tk_undo_pop(void)                 /* SAVE held after a SONG take: the song as it was before it */
{
    int i, s;
    if (!(sq_tk_on ? sq_tk_copies : sq_tk_undo)) return 0;
    if (kit_seq_playing()) song_stop();         /* (the copies go: nothing plays them) */
    kit_seq_hold(1);
    for (s = 0; s < KIT_NSEQS; s++)
        if (sq_tk_copies >> s & 1u) { kit_song_init(&seqs[s], seqs[sq_tk_blocks[0].seq].bpm, SONG_BARS); mo_clear_seq(s); }
    sq_nb = sq_tk_nb; sq_cur = sq_tk_cur;
    for (i = 0; i < sq_nb; i++) { sq_blocks[i].seq = sq_tk_blocks[i].seq; sq_blocks[i].reps = sq_tk_blocks[i].reps; }
    kit_seq_hold(0);
    cur_seq = sq_blocks[sq_cur].seq;
    sq_tk_copies = 0; sq_tk_undo = 0; sq_tk_on = 0;
    sq_say("take undone");
    dirty = 1;
    return 1;
}

static void sq_poll(uint32_t now)
{
    kit_song_t *p = kit_seq_song();
    int tick = kit_seq_tick();
    sq_len_settle(now);
    if (st_selon && st_anchor < 0 && !kit_btn_held(KIT_BTN_EDIT) && now - st_sel_at > 5000) st_drop();   /* #253: 5 s of nothing */
    if (sq_msg_until && (int32_t)(now - sq_msg_until) >= 0) { sq_msg_until = 0; dirty = 1; }
    if (sq_del >= 0 && now - sq_del_at > 3000) { sq_del = -1; dirty = 1; }
    if (!p) { sq_songplay = 0; sq_queued = -1; sq_pending = 0; sq_last_p = 0; sq_last_tick = -1; sq_tk_end(); return; }
    if (sq_last_p && (p != sq_last_p || tick < sq_last_tick)) {   /* a new start: a block, a repeat or a sequence */
        if (sq_queued >= 0) { sq_queued = -1; sq_songplay = 0; }
        else if (sq_songplay && sq_pending) { sq_pblock = (sq_pblock + 1) % sq_nb; sq_prep = 0; }
        else if (sq_songplay) sq_prep++;
        sq_pending = 0;
        sq_tk_own = 0;                          /* a new pass: a SONG take's next note makes its own copy (#375) */
        if (p >= seqs && p < seqs + KIT_NSEQS) sq_go((int)(p - seqs));
        dirty = 1;
    }
    if ((sq_view == SQV_SEQ || sq_view == SQV_TRACK) && tick / 6 != sq_last_tick / 6) dirty = 1;   /* the playhead, a 16th at a time */
    sq_last_p = p;
    sq_last_tick = tick;
    if (sq_songplay && sq_queued < 0 && !sq_pending && sq_nb && tick / KIT_TICKS_PER_BAR == song.bars - 1
        && sq_prep + 1 >= sq_blocks[sq_pblock].reps) {
        kit_seq_next(&seqs[sq_blocks[(sq_pblock + 1) % sq_nb].seq]);
        sq_pending = 1;
    }
}

static void sq_key_down(int key)
{
    int s = sq_white_index(key), k, held = -1;
    if (s < 0) return;
    if (kit_btn_held(KIT_BTN_EDIT)) {           /* EDIT + a sequence: delete, after a second press (R-278, R-279) */
        sq_edit_used = 1;
        if (!sq_used(s)) return;
        if (sq_del == s && kit_ms() - sq_del_at < 3000) {
            int b;
            kit_song_init(&seqs[s], song.bpm, SONG_BARS);
            mo_clear_seq(s);
            for (b = sq_nb - 1; b >= 0; b--)
                if (sq_blocks[b].seq == s) { for (k = b + 1; k < sq_nb; k++) sq_blocks[k - 1] = sq_blocks[k]; sq_nb--; }
            if (!sq_nb) sq_new_song();
            if (sq_cur >= sq_nb) sq_cur = sq_nb - 1;
            sq_del = -1;
            sq_sayn("sequence ", s + 1, " deleted");
            sq_sync();
            cur_seq = sq_blocks[sq_cur].seq;      /* the cursor's block's sequence, not the one deleted */
        } else {
            sq_del = s; sq_del_at = kit_ms(); dirty = 1;
        }
        return;
    }
    for (k = 0; k < KIT_NKEYS; k++)             /* a lit sequence held */
        if (k != key && kit_key_held(k) && sq_white_index(k) >= 0 && sq_used(sq_white_index(k))) held = sq_white_index(k);
    if (!sq_used(s)) {                          /* a dark key: a held sequence copies itself there (R-277) */
        if (held >= 0) { sq_copy(held, s); sq_add_key = -1; }
        else sq_say("empty: record it on SEQUENCE");
        return;
    }
    if (held >= 0) return;
    if (kit_seq_playing()) {                    /* playing: from the next bar (R-276) */
        sq_queued = s;
        kit_seq_next(&seqs[s]);
        sq_sayn("next: ", s + 1, "");
        return;
    }
    sq_add_key = key;                           /* stopped: added when let go (unless a copy took it) */
    dirty = 1;
}

static void sq_key_up(int key)                  /* R-275: the lit key let go adds its sequence after the cursor's block */
{
    int s = sq_white_index(key), k;
    if (key != sq_add_key || s < 0) return;
    sq_add_key = -1;
    if (sq_nb < SQ_MAXB && !kit_seq_playing()) {
        for (k = sq_nb; k > sq_cur + 1; k--) sq_blocks[k] = sq_blocks[k - 1];
        sq_blocks[sq_cur + 1].seq = (uint8_t)s; sq_blocks[sq_cur + 1].reps = 1;
        sq_nb++; sq_cur++;
        sq_go(s);
    }
    dirty = 1;
}

static void sq_edit_up(void)                    /* EDIT tapped alone: the cursor's block goes */
{
    int k;
    if (!sq_edit_used && sq_nb > 1) {
        for (k = sq_cur + 1; k < sq_nb; k++) sq_blocks[k - 1] = sq_blocks[k];
        sq_nb--;
        if (sq_cur >= sq_nb) sq_cur = sq_nb - 1;
        sq_say("block removed");
    }
    sq_edit_used = 0;
}

static void sq_knob(int id, int d)
{
    if (!sq_nb) return;
    if (id >= KIT_ENC_KNOB1 && id <= KIT_ENC_KNOB4) sq_turned(id);
    if (id == KIT_ENC_KNOB1 || id == KIT_ENC_SELECT) { clampi(&sq_cur, d, 0, sq_nb - 1); if (!kit_seq_playing()) sq_go(sq_blocks[sq_cur].seq); }
    if (id == KIT_ENC_KNOB2) { int r = sq_blocks[sq_cur].reps; clampi(&r, d, 1, 16); sq_blocks[sq_cur].reps = (uint8_t)r; }
    if (id == KIT_ENC_KNOB3) {
        int to = sq_cur + (d > 0 ? 1 : -1);
        if (to >= 0 && to < sq_nb) { uint8_t a = sq_blocks[to].seq, r = sq_blocks[to].reps; sq_blocks[to] = sq_blocks[sq_cur]; sq_blocks[sq_cur].seq = a; sq_blocks[sq_cur].reps = r; sq_cur = to; }
    }
    if (id == KIT_ENC_KNOB4) { int v = sq_blocks[sq_cur].seq; clampi(&v, d, 0, KIT_NSEQS - 1); sq_blocks[sq_cur].seq = (uint8_t)v; if (!kit_seq_playing()) sq_go(v); }
    dirty = 1;
}

static void sq_lights(void)
{
    int k;
    for (k = 0; k < KIT_NKEYS; k++) {
        int s = sq_white_index(k), lv = KIT_LIGHT_OFF;
        if (s >= 0 && sq_used(s)) lv = s == cur_seq || s == sq_queued ? KIT_LIGHT_ON : KIT_LIGHT_HALF;   /* R-280, as the lab */
        if (kit_key_held(k)) lv = KIT_LIGHT_ON;
        kit_key_light(k, lv);
    }
    kit_btn_light(KIT_BTN_SEQ, KIT_LIGHT_ON);
    kit_btn_light(KIT_BTN_ARP, KIT_LIGHT_OFF);
    kit_btn_light(KIT_BTN_EDIT, sq_del >= 0 ? KIT_LIGHT_ON : KIT_LIGHT_OFF);
}

static void sq_dashed(int x, int y, int w, int h, kit_color_t c)   /* a repeat: a dashed outline */
{
    int i;
    for (i = 0; i < w; i += 4) { kit_rect(x + i, y, 2, 1, c); kit_rect(x + i, y + h - 1, 2, 1, c); }
    for (i = 0; i < h; i += 4) { kit_rect(x, y + i, 1, 2, c); kit_rect(x + w - 1, y + i, 1, 2, c); }
}

#if KIT_NTRACKS == 6
#define SQ_LP 12                                /* six lanes, 12 px apart; the keys lower (#166) */
#define SQ_NEXT_Y 107
#define SQ_KEYS_Y 118
#else
#define SQ_LP 13
#define SQ_NEXT_Y 95
#define SQ_KEYS_Y 108
#endif
static void sq_draw(void)                       /* the lab's SONG: blocks a bar wide, a lane per track, the 16 keys */
{
    char v[40], *d;
    int i, t, Y = 56, LX = 40, W = 194, bars = 0, BW, x, cx = 0, cw = 0, scroll;
    kit_clear(BG);
    sq_dimmed = sq_del >= 0;
    sq_top("SONG");
    cat_int(v, sq_nb ? sq_cur + 1 : 0);
    sq_card(0, "CURSOR", sq_nb ? v : "-");
    cat_int(cat(v, "x"), sq_nb ? sq_blocks[sq_cur].reps : 0);
    sq_card(1, "REPEATS", sq_nb ? v : "-");
    sq_card(2, "MOVE", "<>");
    cat_int(v, sq_nb ? sq_blocks[sq_cur].seq + 1 : 0);
    sq_card(3, "SEQUENCE", sq_nb ? v : "-");
    for (i = 0; i < sq_nb; i++) bars += seqs[sq_blocks[i].seq].bars * sq_blocks[i].reps;
    if (!bars) bars = 1;
    BW = W / bars; if (BW < 6) BW = 6; if (BW > 48) BW = 48;   /* big while the song is short, 6 px a bar when long */
    for (i = 0, x = 0; i < sq_nb; i++) {
        int w = seqs[sq_blocks[i].seq].bars * sq_blocks[i].reps * BW;
        if (i == sq_cur) { cx = x; cw = w; }
        x += w;
    }
    scroll = cx + cw - W + 20; if (scroll > x - W) scroll = x - W; if (scroll < 0) scroll = 0;
    for (i = 0, x = 0; i < sq_nb; i++) {        /* the blocks, repeats as dashed copies (R-281), and their lanes */
        int sq = sq_blocks[i].seq, reps = sq_blocks[i].reps, w = seqs[sq].bars * reps * BW, one = w / reps, r;
        int X = LX + x - scroll, on = i == sq_cur, pl = sq_songplay && i == sq_pblock && kit_seq_playing();
        x += w;
        if (X < LX || X + w > LX + W + 2) continue;   /* (only whole blocks: the song scrolls to the cursor) */
        kit_round_rect(X + 1, Y + 2, w - 2, 22, 4, pl ? SQ_ACC : on ? SQ_ACCD : SQ_CARD);
        if (on) kit_rect_outline(X + 1, Y + 2, w - 2, 22, 1, SQ_ACC);
        for (r = 0; r < reps; r++) {
            cat_int(v, sq + 1);
            ctext(X + r * one + one / 2, Y + 13, v, r ? KIT_FONT_TINY : KIT_FONT_XSMALL, r ? SQ_MUTE : FG);
            if (r) { int yy; for (yy = Y + 4; yy < Y + 30 + KIT_NTRACKS * SQ_LP; yy += 4) kit_rect(X + r * one, yy, 1, 2, SQ_MUTE); }
        }
        if ((sq_tk_on || sq_tk_undo) && (sq_tk_copies >> sq & 1u)) kit_circle(X + w - 6, Y + 6, 2, REC);   /* a SONG take's copy (#375) */
        for (t = 0; t < KIT_NTRACKS; t++)
            kit_rect(X + 1, Y + 30 + t * SQ_LP, w - 2, SQ_LP - 4, seqs[sq].count[t] ? sq_mix(trk_col(t), BG, 80) : SQ_GRID);
    }
    for (t = 0; t < KIT_NTRACKS; t++) {          /* the legend: each lane is a track, by its template */
        char n[8];
        const char *nm = KIT_NTRACKS > 4 ? track_short(t) : track_name(t);
        int k;
        for (k = 0; k < (KIT_NTRACKS > 4 ? 7 : 5) && nm[k]; k++) n[k] = nm[k];   /* four lanes: five letters clear the bars */
        n[k] = 0;
        kit_text(4, Y + 30 + t * SQ_LP + (SQ_LP - 4) / 2 - kit_font_height(KIT_FONT_TINY) / 2, n, KIT_FONT_TINY, KIT_ALIGN_LEFT, trk_col(t));
    }
    if (scroll > 0) sq_tri(LX - 8, Y + 13, 3, -1, SQ_MUTE);
    if (x - scroll > W) sq_tri(232, Y + 13, 3, 1, SQ_MUTE);
    if (sq_del < 0 && kit_seq_playing() && sq_queued >= 0) {
        cat_int(cat(v, "next: "), sq_queued + 1);
        kit_text(8, Y + SQ_NEXT_Y - kit_font_height(KIT_FONT_XSMALL) / 2, v, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, SQ_ACC);
    } else if (sq_del < 0 && kit_seq_playing() && sq_tk_on) {   /* #375: the take follows the song */
        kit_circle(11, Y + SQ_NEXT_Y, 3, REC);
        kit_text(19, Y + SQ_NEXT_Y - kit_font_height(KIT_FONT_XSMALL) / 2, "REC SONG: the take follows the song", KIT_FONT_XSMALL, KIT_ALIGN_LEFT, REC);
    }
    for (i = 0; i < KIT_NSEQS; i++) {            /* the sequence keys, two rows of eight: lit when they hold notes (R-280) */
        int bx = 6 + (i % 8) * 286 / 10, by = Y + SQ_KEYS_Y + (i / 8) * 22, u = sq_used(i), c = i == cur_seq;
        kit_round_rect(bx, by, 26, 18, 3, c && u ? SQ_ACC : u ? SQ_USED : SQ_EMPTY);
        cat_int(v, i + 1);
        ctext(bx + 13, by + 9, v, KIT_FONT_TINY, u ? FG : SQ_EMPTYT);
    }
    if (sq_del >= 0) {                          /* R-278: a pop-up over the song, for attention (the owner, 2026-11-20) */
        sq_dimmed = 0;                          /* (the page under it was drawn dimmed) */
        kit_round_rect(14, 82, 212, 52, 8, REC);
        d = cat_int(cat(v, "Delete sequence "), sq_del + 1);
        cat(d, "?");
        ctext(120, 101, v, KIT_FONT_SMALL, FG);
        d = cat_int(cat(v, "EDIT + "), sq_del + 1);
        cat(d, " again: delete");
        ctext(120, 122, v, KIT_FONT_XSMALL, FG);
    }
    sq_toast();
}

static void sq_seq_knob(int id, int d);
static void sq_track_knob(int id, int d);
static void sq_focus_key(int key);
static uint16_t dr_hand;                        /* drum keys played by hand, counted: the drum rows scroll only for those (#218) */
static const char *dr_name(int t, int p);
static void st_key_down(int key, int vel);
static void st_knob(int id, int d);
static void st_edit_down(void);
static void st_edit_up(void);
static void st_open(void);

/* SEQ tapped and held (D-266): sq_goto shows a page, sq_seq_frame acts on a hold */
static uint32_t sq_seq_at;
static int sq_seq_down, sq_seq_long;
static void sq_goto(int v)
{
    if (v == SQV_STEPS && sq_view != SQV_STEPS) st_open();
    if (v != SQV_STEPS) st_drop();
    sq_view = v;
    chord_release();
    kit_track_notes_off(track);
    dirty = 1;
}
static void sq_seq_frame(uint32_t now)
{
    if (!sq_seq_down || sq_seq_long || !kit_btn_held(KIT_BTN_SEQ) || now - sq_seq_at < HOLD_MS) return;
    sq_seq_long = 1;
    if (mode != MODE_PRODUCER || picker || song_page || rl_open || rl_ask) return;
    sq_goto(sq_view == SQV_SEQ || sq_view == SQV_SONG ? SQV_TRACK : SQV_SEQ);
}

/* the sequencer's pages own the keys, the knobs (not ALGORITHM or PRESETS), EDIT and SEQ; the rest goes on as usual */
static int sq_event(const kit_event_t *e)
{
    if (mode != MODE_PRODUCER || picker || song_page || rl_open || rl_ask) return 0;   /* the REC layer's buttons stay its own */
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_SEQ && sq_view == SQV_STEPS && st_selon && kit_btn_held(KIT_BTN_EDIT)) {   /* #253 */
        sq_edit_used = 1;
        st_block(st_sb - st_sa, 1);
        sq_seq_down = 0;
        return 1;
    }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_SEQ && sq_view == SQV_SEQ && kit_btn_held(KIT_BTN_EDIT)) {   /* #219 (D-282) */
        int to;
        for (to = 0; to < KIT_NSEQS && sq_used(to); to++) ;
        rl_edit_taken();
        if (to == KIT_NSEQS) sq_say("no empty sequence");
        else sq_copy(cur_seq, to);
        sq_seq_down = 0;
        return 1;
    }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_SEQ) { sq_seq_at = kit_ms(); sq_seq_down = 1; sq_seq_long = 0; return 1; }
    if (e->type == KIT_EV_BTN_UP && e->id == KIT_BTN_SEQ) {   /* tapped (a hold acted at HOLD_MS: sq_seq_frame) */
        if (sq_seq_down && !sq_seq_long)
            sq_goto(sq_view < 0 || sq_view == SQV_STEPS ? SQV_TRACK : sq_view == SQV_TRACK ? SQV_STEPS : sq_view == SQV_SEQ ? SQV_SONG : SQV_SEQ);
        sq_seq_down = 0;
        return 1;
    }
    if (sq_view < 0) return 0;
    if ((sq_view == SQV_TRACK || sq_view == SQV_STEPS) && mo_event(e)) return 1;   /* MOTION (#222) */
    if (sq_view == SQV_TRACK) {                 /* the track's sequence: its knobs; the keys, REC, EDIT, SAVE as on the track */
        if (e->type == KIT_EV_ENC && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) { sq_track_knob(e->id, e->delta); return 1; }
        if (e->type == KIT_EV_KEY_DOWN) sq_focus_key(e->id);   /* the piano follows the key played (and the drums' page plays it) */
        return 0;
    }
    if (sq_view == SQV_STEPS) {                 /* STEPS: the keys write at the cursor; the knobs and EDIT are its own */
        if (e->type == KIT_EV_KEY_DOWN) { st_key_down(e->id, e->vel); return 1; }
        if (e->type == KIT_EV_KEY_UP) { dirty = 1; return 1; }  /* refresh LEDs after EDIT + key */
        if (e->type == KIT_EV_ENC && ((e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) || e->id == KIT_ENC_SELECT)) { st_knob(e->id, e->delta); return 1; }
        if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_EDIT) { st_edit_down(); return 1; }
        if (e->type == KIT_EV_BTN_UP && e->id == KIT_BTN_EDIT) { st_edit_up(); return 1; }
        return 0;
    }
    if (sq_view == SQV_SEQ) {                   /* SEQUENCE: the knobs are its own; the keys, REC, EDIT, SAVE as on the track */
        if (e->type == KIT_EV_ENC && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) { sq_seq_knob(e->id, e->delta); return 1; }
        if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_SCL) {   /* SCL: mute the track, MIX's own mute (D-269) */
            mix_flip(track, 0);
            sq_say(mix_heard(track) ? "on" : "muted");
            return 1;
        }
        if (e->type == KIT_EV_BTN_UP && e->id == KIT_BTN_SCL) return 1;
        return 0;
    }
    switch (e->type) {
    case KIT_EV_KEY_DOWN: sq_key_down(e->id); dirty = 1; return 1;
    case KIT_EV_KEY_UP: sq_key_up(e->id); dirty = 1; return 1;
    case KIT_EV_ENC:
        if (e->id == KIT_ENC_ALGORITHM || e->id == KIT_ENC_PRESETS) return 0;
        sq_knob(e->id, e->delta);
        return 1;
    case KIT_EV_BTN_DOWN: if (e->id == KIT_BTN_EDIT) { sq_edit_used = 0; dirty = 1; return 1; } return 0;
    case KIT_EV_BTN_UP: if (e->id == KIT_BTN_EDIT) { sq_edit_up(); dirty = 1; return 1; } return 0;
    default: return 0;
    }
}

/* ---- SEQUENCE (ST-86, D-082, R-283..R-288): the sequence's four tracks, the track's QUANTIZE, SWING, STRENGTH, the
 * sequence's LENGTH. The keys, REC, EDIT and SAVE work as on the track's pages: REC records as played (R-283), SAVE held
 * undoes the take (R-285), EDIT + REC clears the track (R-286), SAVE held brings it back (R-287); only the playback
 * moves, by QUANTIZE and STRENGTH (R-284). */
static const char *const SQ_QN[8] = { "off", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/64" };
static const uint16_t SQ_QF[8] = { 0, 384, 192, 128, 96, 64, 48, 24 };   /* in sixteenths of a tick (API 30) */
static const uint8_t SQ_SW[7] = { 50, 54, 58, 62, 66, 70, 75 };
static uint8_t sq_q[KIT_NTRACKS], sq_sw[KIT_NTRACKS], sq_str[KIT_NTRACKS] = PER_TRACK(100, 100, 100, 100, 100, 100);   /* STRENGTH 0..100 % (#225, D-374; was 0..10) */

/* FEEL and SEQUENCE both set the player. Remember which set it last
 * so drum note repeat can leave swung sixteenths to playback. */
static uint8_t sq_feel_active[KIT_NTRACKS];
static void sq_apply(int t)
{
    kit_feel_t f[12];
    int i;
    sq_feel_active[t] = 1;
    kit_seq_quantize(t, SQ_QF[sq_q[t]], sq_str[t]);
    for (i = 0; i < 12; i++) { f[i].swing = SQ_SW[sq_sw[t]]; f[i].shift_ms = 0; f[i].loose_ms = 0; }
    kit_seq_feel(t, sq_sw[t] ? f : 0);
}

static void sq_seq_knob(int id, int d)
{
    int v;
    sq_turned(id);
    if (id == KIT_ENC_KNOB1) { v = sq_q[track]; clampi(&v, d, 0, 7); sq_q[track] = (uint8_t)v; sq_apply(track); }
    if (id == KIT_ENC_KNOB2) { v = sq_sw[track]; clampi(&v, d, 0, 6); sq_sw[track] = (uint8_t)v; sq_apply(track); }
    if (id == KIT_ENC_KNOB3) { v = sq_str[track]; knob_turn(&v, d, 0, 100); sq_str[track] = (uint8_t)v; sq_apply(track); }
    if (id == KIT_ENC_KNOB4) {                  /* CURSOR, a beat a click: where PLAY starts and STEPS opens (D-269) */
        v = st_pos / KIT_TICKS_PER_BEAT; clampi(&v, d, 0, song.bars * KIT_BEATS_PER_BAR - 1); st_pos = v * KIT_TICKS_PER_BEAT;
    }
    dirty = 1;
}


static int sq_play_from(void) { return sq_view == SQV_SEQ ? st_pos : 0; }   /* D-269: SEQUENCE plays from its CURSOR */
/* SEQUENCE (#221, D-269), as the lab v6 draws it: a row a track, its name in its colour and its notes (or MUTED), a dot lit
 * while a note of it starts in the 16th playing, the notes as long as they are (no pitch), the track picked on the knobs' blue; the
 * CURSOR dashed, the playhead. K1 QUANTIZE, K2 SWING, K3 STRENGTH, K4 CURSOR. */
static void sq_seq_draw(void)
{
    char v[16];
    int i, t, len = song.bars * KIT_TICKS_PER_BAR, top = 58, H = 180, rh = H / KIT_NTRACKS, X0 = 60, XW = 174;   /* to the bottom: the help is GLO held (the owner) */
    int now = kit_seq_playing() ? kit_seq_tick() / 6 * 6 : -1;
    kit_clear(BG);
    sq_top("SEQUENCE");
    sq_card(0, "QUANTIZE", SQ_QN[sq_q[track]]);
    if (sq_sw[track]) cat(cat_int(v, SQ_SW[sq_sw[track]]), "%");
    else cat(v, "off");                         /* 50 %: straight (R-639, D-241) */
    sq_card(1, "SWING", v);
    cat(cat_int(v, sq_str[track]), "%");
    sq_card(2, "STRENGTH", v);
    cat_int(cat(cat_int(cat(v, "bar "), st_pos / KIT_TICKS_PER_BAR + 1), "|"), st_pos % KIT_TICKS_PER_BAR / KIT_TICKS_PER_BEAT + 1);
    sq_card(3, "CURSOR", v);
    kit_round_rect(2, top + track * rh + 1, 236, rh - 2, 5, sq_mix(SQ_ACC, BG, 22));   /* the track picked: the knobs' blue (the owner, not a green frame) */
    for (i = 0; i <= song.bars * 4; i++)        /* the beats; the bars brighter */
        kit_rect(X0 + i * XW / (song.bars * 4), top, 1, H, i % 4 ? KIT_RGB(35, 43, 60) : KIT_RGB(52, 64, 90));
    for (t = 0; t < KIT_NTRACKS; t++) {
        int y0 = top + t * rh, heard = mix_heard(t), hit = 0;
        kit_color_t col = trk_col(t);
        for (i = 0; i < song.count[t]; i++) {
            const kit_song_note_t *n = &kit_song_notes(&song, t)[i];
            int at = kit_seq_place(&song, t, i) / 16, x = X0 + at * XW / len, w = n->len * XW / len - 1;
            if (at / 6 * 6 == now) hit = 1;
            if (w < 2) w = 2;
            if (x + w > X0 + XW) w = X0 + XW - x;
            if (w > 0) kit_round_rect(x, y0 + 8, w, rh - 16, 2, sq_mix(col, BG, heard ? 35 + 65 * n->vel / 127 : 25));
        }
        kit_text(8, y0 + rh / 2 - 10, KIT_NTRACKS > 4 ? track_short(t) : track_name(t), KIT_FONT_TINY, KIT_ALIGN_LEFT, heard ? col : SQ_MUTE);
        if (!heard) cat(v, "MUTED");
        else if (song.count[t]) cat(cat_int(v, song.count[t]), song.count[t] > 1 ? " notes" : " note");
        else cat(v, "empty");
        kit_text(8, y0 + rh / 2 + 1, v, KIT_FONT_TINY, KIT_ALIGN_LEFT, heard ? SQ_MUTE : REC);
        kit_circle(53, y0 + rh / 2, 3, hit && heard ? col : KIT_RGB(42, 49, 66));
    }
    for (i = top; i < top + H; i += 6) kit_rect(X0 + st_pos * XW / len, i, 2, 3, KIT_RGB(242, 175, 70));   /* the CURSOR */
    if (now >= 0) kit_rect(X0 + now * XW / len, top, 2, H, FG);   /* the playhead, at the start of its 1/16 step (#178) */
    sq_toast();
}

/* ---- the track's sequence (D-266, R-725..R-738), as the Sequencer Lab's TRACK draws it: for CHORDS, BASS and MELODY
 * one piano down the left to the bottom, its C keys named, the sequence's notes across it; it follows the key played when that is
 * outside it (R-736) and moves with OCT (R-737); K1 SWING, K2 STRENGTH, K3 QUANTIZE, K4 LENGTH (R-738). DRUMS: the
 * DRUMS PLAY page with the sequence's name (drumpage.c's draw_drums_seq): K1 LEVEL, K2 TUNE, K3 QUANTIZE, K4 LENGTH. */
#define SQ_ROWS 20                               /* to the bottom of the screen (the owner, 2026-12-14) */
#define SQ_RH 8
static int16_t sq_lo[KIT_NTRACKS] = PER_TRACK(-1, -1, -1, -1, -1, -1), sq_focus[KIT_NTRACKS] = PER_TRACK(-1, -1, -1, -1, -1, -1);   /* the lowest row; the key played */
static int8_t sq_oct[KIT_NTRACKS];
static void dr_seq_knob(int id, int d);        /* drumpage.c: LEVEL, TUNE of the key played last */
static void sq_focus_key(int key) { if (!is_drums()) sq_focus[track] = (int16_t)key_note(key); }
static void sq_track_knob(int id, int d)
{
    int v;
    if (is_drums() && id <= KIT_ENC_KNOB2) { dr_seq_knob(id, d); dirty = 1; return; }
    sq_turned(id);
    if (id == KIT_ENC_KNOB1) { v = sq_sw[track]; clampi(&v, d, 0, 6); sq_sw[track] = (uint8_t)v; sq_apply(track); }
    if (id == KIT_ENC_KNOB2) { v = sq_str[track]; knob_turn(&v, d, 0, 100); sq_str[track] = (uint8_t)v; sq_apply(track); }
    if (id == KIT_ENC_KNOB3) { v = sq_q[track]; clampi(&v, d, 0, 7); sq_q[track] = (uint8_t)v; sq_apply(track); }
    if (id == KIT_ENC_KNOB4) { v = song.bars; clampi(&v, d, 1, KIT_SONG_MAX_BARS); sq_len_turned(); kit_song_set_bars(&song, v); }
    dirty = 1;
}
static void sq_rows(void)                       /* the rows shown: SQ_ROWS semitones from sq_lo[track] */
{
    int t = track, lo = sq_lo[t], f = sq_focus[t], i;
    if (lo < 0) {                               /* first shown: around its notes, or the middle of the keys */
        int a = 127, b = 0;
        for (i = 0; i < song.count[t]; i++) { int n = kit_song_notes(&song, t)[i].note; if (n < a) a = n; if (n > b) b = n; }
        lo = (a <= b ? (a + b) / 2 : key_note(KIT_NKEYS / 2)) - SQ_ROWS / 2;
        sq_oct[t] = (int8_t)octave;
    }
    if (octave != sq_oct[t]) {                  /* OCT: the piano moves an octave (R-737) */
        lo += 12 * (octave - sq_oct[t]);
        if (f >= 0) f += 12 * (octave - sq_oct[t]);
        sq_oct[t] = (int8_t)octave;
    }
    if (f >= 0 && f < lo + 1) lo = f - 4;       /* a key played outside it: it scrolls there (R-736) */
    if (f >= 0 && f > lo + SQ_ROWS - 2) lo = f - SQ_ROWS + 5;
    if (lo < 0) lo = 0;
    if (lo > 127 - SQ_ROWS) lo = 127 - SQ_ROWS;
    sq_lo[t] = (int16_t)lo;
    sq_focus[t] = (int16_t)f;
}
static void sq_track_draw(void)
{
    char v[16];
    const int top = 70, PW = 24, X0 = 28, XW = 208, H = SQ_ROWS * SQ_RH;
    int i, r, t = track, len = song.bars * KIT_TICKS_PER_BAR, lo, hi;
    kit_clear(BG);
    sq_top("");
    if (mo_shown()) mo_cards();                 /* MOTION: K1..K4 the track's four knobs (#222) */
    else {
        if (sq_sw[t]) cat(cat_int(v, SQ_SW[sq_sw[t]]), "%");
        else cat(v, "off");                     /* 50 %: straight (R-639) */
        sq_card(0, "SWING", v);
        cat(cat_int(v, sq_str[t]), "%");
        sq_card(1, "STRENGTH", v);
        sq_card(2, "QUANTIZE", SQ_QN[sq_q[t]]);
        cat(cat_int(v, song.bars), song.bars > 1 ? " bars" : " bar");
        sq_card(3, "LENGTH", v);
    }
    if (!mix_heard(track)) kit_text(234, 55, "MUTED", KIT_FONT_TINY, KIT_ALIGN_RIGHT, REC);   /* R-745: MIX's mute, SCL on SEQUENCE */
    sq_rows();
    lo = sq_lo[t]; hi = lo + SQ_ROWS;
    sq_dimmed = mo_shown();                     /* MOTION: the notes dimmed under its lines (the lab v10) */
    kit_rect(X0, top, XW, H, KIT_RGB(13, 17, 25));
    for (r = 0; r < SQ_ROWS; r++) {             /* the rows: a semitone each, the black keys' darker; then the beats */
        int n = hi - 1 - r, y = top + r * SQ_RH;
        if (!kit_is_white(n)) kit_rect(X0, y, XW, SQ_RH, KIT_RGB(8, 11, 16));
        kit_rect(X0, y + SQ_RH - 1, XW, 1, KIT_RGB(22, 28, 40));
    }
    for (i = 0; i <= song.bars * 4; i++)
        kit_rect(X0 + i * (XW - 1) / (song.bars * 4), top, 1, H, i % 4 ? KIT_RGB(35, 43, 60) : KIT_RGB(52, 64, 90));
    sq_dimmed = 0;
    for (r = 0; r < SQ_ROWS; r++) {             /* the piano down the left, its C keys named; the keys held lit */
        int n = hi - 1 - r, y = top + r * SQ_RH, k = n - KIT_KEY0_NOTE - oct12(), held = k >= 0 && k < KIT_NKEYS && kit_key_held(k);
        if (kit_is_white(n)) kit_rect(2, y, PW - 2, SQ_RH - 1, held ? SQ_ACC : KIT_RGB(215, 219, 227));
        else kit_rect(2, y, PW * 62 / 100, SQ_RH - 1, held ? SQ_ACC : KIT_RGB(27, 30, 36));
        if (n % 12 == 0) {
            cat_int(cat(v, "C"), n / 12 - 1);
            kit_text(PW - 2, y + SQ_RH / 2 - kit_font_height(KIT_FONT_TINY) / 2, v, KIT_FONT_TINY, KIT_ALIGN_RIGHT, held ? FG : KIT_RGB(32, 37, 46));
        }
    }
    sq_dimmed = mo_shown();
    for (i = 0; i < song.count[t]; i++) {       /* the notes where they play, their velocity their strength */
        const kit_song_note_t *n = &kit_song_notes(&song, t)[i];
        int at = kit_seq_place(&song, t, i) / 16, x, w;
        if (n->note < lo || n->note >= hi) continue;
        x = X0 + at * XW / len;
        w = n->len * XW / len - 1;
        if (w < 2) w = 2;
        if (x >= X0 + XW) continue;
        if (x + w > X0 + XW) w = X0 + XW - x;
        kit_round_rect(x, top + (hi - 1 - n->note) * SQ_RH + 1, w, SQ_RH - 2, 2, sq_mix(trk_col(t), BG, 40 + 60 * (n->vel & 127) / 127));
    }
    sq_dimmed = 0;
    if (mo_shown()) mo_overlay(X0, top, XW, H, 0, len);   /* its lines, the playhead, the moves left */
    else if (kit_seq_playing())                 /* the playhead, a 1/16 step at a time (#178) */
        kit_rect(X0 + kit_seq_tick() / 6 * 6 * XW / len, top, 2, H, KIT_RGB(60, 207, 122));
    sq_toast();
}

/* ---- STEPS (ST-87, #217, R-758..R-773, as the Sequencer Lab v8 draws it): TRACK zoomed in, sixteen steps of the grid around
 * the cursor; CHORDS, BASS, MELODY twelve semitones around the key played last, DRUMS nine keys in keyboard order (R-772).
 * Playing, it opens at the bar playing and follows it until you edit (R-758..R-760); stopped, where you left it (R-761).
 * K1 GRID (each track its own, R-763; the notes keep their timing, R-767), K2 STEP (SELECT too; a rest, R-765), K3 LENGTH and
 * K4 VELOCITY of the selected note: the key played last at the cursor, or the first (R-768..R-771). REC off: the keys only
 * sound (R-290); REC on and stopped, the keys held together write one step and it moves on when the last is let go (R-534,
 * R-766). EDIT + a key removes that key's note at the cursor (R-292); EDIT tapped clears the step (R-773). The grids are
 * whole ticks (24 a beat), so STEPS stops at 1/32 (SEQUENCE's QUANTIZE goes to 1/64). */
static const char *const ST_GN[6] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
static const uint8_t ST_GT[6] = { 24, 12, 8, 6, 4, 3 };
static int8_t st_git[KIT_NTRACKS] = PER_TRACK(3, 3, 3, 3, 3, 3);   /* each track's grid (R-763) */
#define st_gi (st_git[track])
static int st_follow, st_held;                  /* following the bar playing (R-759); keys writing a step held (R-766) */
static uint32_t st_edit_at;
static struct { uint8_t note, track, recording, step; } st_sound[KIT_NKEYS]; /* note + 1 (0: none) */
static int dr_last[KIT_NTRACKS];                /* drumpage.c: the key played last */
static void dr_step_label(int t, int k, int y, int h, int focus);   /* drumpage.c: a drum row's name in its colour */
static const char *dr_title(int t, int p);

static int st_note(int key) { return is_drums() ? KIT_DRUM_LO + key : key_note(key); }
static int st_focus(void) { return is_drums() ? KIT_DRUM_LO + dr_last[track] : sq_focus[track] >= 0 ? sq_focus[track] : key_note(KIT_NKEYS / 2); }
static void st_snap(void) { st_pos = st_pos / ST_GT[st_gi] * ST_GT[st_gi]; }   /* the step the cursor falls in (R-762) */

static int st_at_cursor(int t, int i)           /* note i of track t starts in the cursor's step */
{
    int st = kit_song_notes(&song, t)[i].start;
    return st >= st_pos && st < st_pos + ST_GT[st_gi];
}

static int st_sel(void)                         /* the selected note: the key played last at the cursor, else the first (R-768) */
{
    int i, first = -1, f = st_focus();
    for (i = 0; i < song.count[track]; i++) {
        if (!st_at_cursor(track, i)) continue;
        if (kit_song_notes(&song, track)[i].note == f) return i;
        if (first < 0) first = i;
    }
    return first;
}

static void st_remove(int t, int i)
{
    int k;
    kit_seq_hold(1);                            /* (the player plays in the interrupt: D-246) */
    for (k = i + 1; k < song.count[t]; k++) kit_song_notes(&song, t)[k - 1] = kit_song_notes(&song, t)[k];
    kit_song_resize(&song, t, song.count[t] - 1);
    kit_seq_hold(0);
}

/* #253 (the owner, 2026-12-17: option A): EDIT held and K2 turned selects steps from the cursor; EDIT let go, the selection
 * stays. Then K2 moves it, EDIT tapped erases it, EDIT + SEQ copies it right after itself; SAVE held undoes it; a key, SEQ,
 * another page or 5 s of nothing drops it. In ticks: [st_sa, st_sb). */
static int st_snapped;
static void st_drop(void) { if (st_selon) dirty = 1; st_selon = 0; st_anchor = -1; st_snapped = 0; }
static int st_stepno(int tk) { return tk % KIT_TICKS_PER_BAR / ST_GT[st_gi] + 1; }
static void st_say_range(const char *pre, int a, int b, const char *post)
{
    char *d = cat(sq_msgbuf, pre);
    if (b - a > ST_GT[st_gi]) d = cat_int(cat(cat_int(cat(d, "steps "), st_stepno(a)), "-"), st_stepno(b - ST_GT[st_gi]));
    else d = cat_int(cat(d, "step "), st_stepno(a));
    cat(d, post);
    sq_say(sq_msgbuf);
}
static void st_cut(int t, int a, int b)         /* the notes starting in [a, b) go */
{
    int i, j = 0;
    for (i = 0; i < song.count[t]; i++) { int s0 = kit_song_notes(&song, t)[i].start; if (s0 < a || s0 >= b) kit_song_notes(&song, t)[j++] = kit_song_notes(&song, t)[i]; }
    kit_song_resize(&song, t, j);
}
static void st_extend(int d)                    /* EDIT held + K2: from where it began to the cursor */
{
    st_snap();
    if (st_anchor < 0) { st_anchor = st_pos; st_snapped = 0; }
    st_move(d);
    st_sa = st_anchor < st_pos ? st_anchor : st_pos;
    st_sb = (st_anchor > st_pos ? st_anchor : st_pos) + ST_GT[st_gi];
    st_selon = 1; st_sel_at = kit_ms();
}
static void st_block(int w, int copy)           /* the selection moved by w ticks, or copied there; the selection follows */
{
    static kit_song_note_t tmp[KIT_SONG_MAX_NOTES] KIT_BIG;   /* (in the RAM pool, not the stack) */
    int i, n = 0, len = song.bars * KIT_TICKS_PER_BAR, a = st_sa + w, b = st_sb + w, full = 0;
    if (b > len) b = len;
    if (a < 0 || a >= len) { sq_say(a < 0 ? "the start" : "the end of the sequence"); return; }
    if (!st_snapped || copy) { undo_push(track); st_snapped = !copy; }   /* a move: one undo step however far it goes; a copy its own */
    for (i = 0; i < song.count[track]; i++) {
        kit_song_note_t nt = kit_song_notes(&song, track)[i];
        if (nt.start >= st_sa && nt.start < st_sb && nt.start + w < b) { nt.start = (uint16_t)(nt.start + w); tmp[n++] = nt; }
    }
    kit_seq_hold(1);
    if (!copy) st_cut(track, st_sa, st_sb);
    st_cut(track, a, b);
    for (i = 0; i < n; i++) if (kit_song_add(&song, track, tmp[i].start, tmp[i].len, tmp[i].note, tmp[i].vel) < 0) full = 1;
    kit_seq_hold(0);
    if (w % 6 == 0 && st_sa % 6 == 0) mo_block(cur_seq, track, st_sa / 6, (st_sb + 5) / 6, w / 6, copy, undo_top_tag());   /* its MOTION too */
    st_sa = a; st_sb = b; st_pos = a; st_sel_at = kit_ms(); st_follow = 0;
    if (copy) st_say_range(full ? "full: copied to " : "copied to ", a, b, "");
    update_key();
    dirty = 1;
}
static void st_erase(void)                      /* EDIT tapped with a selection */
{
    int n = (st_sb - st_sa) / ST_GT[st_gi];
    undo_push(track);
    kit_seq_hold(1); st_cut(track, st_sa, st_sb); kit_seq_hold(0);
    cat(cat_int(sq_msgbuf, n), n > 1 ? " steps cleared" : " step cleared");
    sq_say(sq_msgbuf);
    st_drop();
    update_key();
}

static void st_open(void) { st_follow = kit_seq_playing(); st_held = 0; st_drop(); }   /* R-758, R-761 */

static void st_key_down(int key, int vel)
{
    int n = st_note(key), i;
    st_snap();
    if (!kit_btn_held(KIT_BTN_EDIT)) st_drop();   /* a key drops the selection (#253) */
    if (is_drums()) dr_last[track] = key; else sq_focus[track] = (int16_t)n;   /* the key played last: the selected note (R-768) */
    if (kit_btn_held(KIT_BTN_EDIT)) {           /* EDIT + key: that key's note at the cursor goes (R-292) */
        int any = 0;
        sq_edit_used = 1;
        st_follow = 0;
        for (i = song.count[track] - 1; i >= 0; i--)
            if (kit_song_notes(&song, track)[i].note == n && st_at_cursor(track, i)) { st_remove(track, i); any = 1; }
        sq_say(any ? "removed" : "nothing there");
        dirty = 1;
        return;
    }
    st_sound[key].note = (uint8_t)(n + 1);
    st_sound[key].track = (uint8_t)track;
    st_sound[key].recording = armed && kit_seq_playing();
    st_sound[key].step = 0;
    if (st_sound[key].recording)
        kit_seq_note_on(track, n, vel);
    else
        kit_track_note_on(track, n, vel);
    if (armed && !kit_seq_playing() && !kit_seq_counting()) { /* write at the cursor only when stopped (REC off: the overlay says so) */
        for (i = song.count[track] - 1; i >= 0; i--)   /* (the same key there again: replaced) */
            if (kit_song_notes(&song, track)[i].note == n && st_at_cursor(track, i)) st_remove(track, i);
        kit_song_add(&song, track, st_pos, ST_GT[st_gi], n, vel);
        st_sound[key].step = 1;
        st_held++;
        st_follow = 0;
        update_key();
    }
    dirty = 1;
}

static void st_move(int d)                      /* K2 STEP: a step of the grid, round the sequence (R-765) */
{
    int len = song.bars * KIT_TICKS_PER_BAR;
    st_snap();
    st_pos = (st_pos + d * ST_GT[st_gi]) % len;
    if (st_pos < 0) st_pos += len;
    st_snap();
    st_follow = 0;
}

static int st_key_up(int key)
{
    if (!st_sound[key].note) return 0;
    int t = st_sound[key].track, note = st_sound[key].note - 1;
    if (st_sound[key].recording)
        kit_seq_note_off(t, note);
    else
        kit_track_note_off(t, note);
    st_sound[key].note = 0;
    if (st_sound[key].step && st_held > 0 && --st_held == 0 && sq_view == SQV_STEPS && t == track) st_move(1);   /* the last let go: on (R-766) */
    st_sound[key].step = 0;
    dirty = 1;
    return 1;
}

static void st_release_keys(void)
{
    for (int key = 0; key < KIT_NKEYS; key++)
        st_key_up(key);
    st_held = 0;
}

static void st_edit_down(void) { sq_edit_used = 0; st_edit_at = kit_ms(); st_anchor = -1; }
static void st_edit_up(void)                    /* EDIT tapped: the step is cleared, the rest of a chord too (R-773) */
{
    int i, any = 0;
    if (st_anchor >= 0) { st_anchor = -1; st_snapped = 0; st_say_range("", st_sa, st_sb, " selected"); dirty = 1; return; }   /* #253 */
    if (!sq_edit_used && kit_ms() - st_edit_at >= HOLD_MS && !st_selon) {   /* held, not turned: the cursor's step */
        st_snap(); st_sa = st_pos; st_sb = st_pos + ST_GT[st_gi]; st_selon = 1; st_snapped = 0; st_sel_at = kit_ms();
        st_say_range("", st_sa, st_sb, " selected"); dirty = 1; return;
    }
    if (sq_edit_used || kit_ms() - st_edit_at >= HOLD_MS) return;
    if (st_selon) { st_erase(); return; }
    st_snap();
    for (i = song.count[track] - 1; i >= 0; i--) if (st_at_cursor(track, i)) { st_remove(track, i); any = 1; }
    st_follow = 0;
    sq_say(any ? "step cleared" : "nothing there");
    dirty = 1;
}

static void st_knob(int id, int d)
{
    int i, v;
    if (id >= KIT_ENC_KNOB1 && id <= KIT_ENC_KNOB4) sq_turned(id);
    st_follow = 0;                              /* an edit: the cursor and the bar shown stay (R-760) */
    if (id == KIT_ENC_KNOB1) { v = st_gi; clampi(&v, d, 0, 5); st_gi = (int8_t)v; st_snap(); st_drop(); }   /* the notes keep their timing (R-767) */
    if (id == KIT_ENC_KNOB2 || id == KIT_ENC_SELECT) {
        if (kit_btn_held(KIT_BTN_EDIT)) { sq_edit_used = 1; st_extend(d); }   /* #253: EDIT held: select */
        else if (st_selon) st_block(d * ST_GT[st_gi], 0);   /* a selection: it moves */
        else st_move(d);
    }
    st_snap();
    i = st_sel();
    if (i >= 0 && id == KIT_ENC_KNOB3) {        /* the selected note alone (R-769), in steps of the grid */
        v = kit_song_notes(&song, track)[i].len / ST_GT[st_gi];
        clampi(&v, d, 1, 64);
        kit_song_notes(&song, track)[i].len = (uint16_t)(v * ST_GT[st_gi]);
    }
    if (i >= 0 && id == KIT_ENC_KNOB4) {
        v = kit_song_notes(&song, track)[i].vel & 127;
        clampi(&v, d * 5, 5, 127);
        kit_song_notes(&song, track)[i].vel = (uint8_t)((kit_song_notes(&song, track)[i].vel & KIT_VEL_ENV) | v);   /* ENV's mark kept (ST-100) */
    }
    dirty = 1;
}

static void st_lights(void)                     /* the keys of the notes at the cursor (R-293), what is held */
{
    int k, i;
    for (k = 0; k < KIT_NKEYS; k++) {
        int lv = kit_key_held(k) ? KIT_LIGHT_ON : is_drums() ? KIT_LIGHT_DIM : KIT_LIGHT_OFF, n = st_note(k);   /* the drums' sounds dim, as the lab */
        for (i = 0; i < song.count[track]; i++) if (kit_song_notes(&song, track)[i].note == n && st_at_cursor(track, i)) lv = KIT_LIGHT_ON;
        kit_key_light(k, lv);
    }
    kit_btn_light(KIT_BTN_ARP, KIT_LIGHT_OFF);
    kit_btn_light(KIT_BTN_EDIT, KIT_LIGHT_OFF);
}

static char *st_place(char *d)                  /* the cursor's place: bar.beat.part of the grid (R-764) */
{
    int bar = st_pos / KIT_TICKS_PER_BAR, q = st_pos - bar * KIT_TICKS_PER_BAR, beat = q / KIT_TICKS_PER_BEAT;
    int per = KIT_TICKS_PER_BEAT / ST_GT[st_gi];
    d = cat_int(cat(cat_int(d, bar + 1), "."), beat + 1);
    if (per > 1) d = cat_int(cat(d, "."), (q - beat * KIT_TICKS_PER_BEAT) / ST_GT[st_gi] + 1);
    return d;
}

static void st_draw(void)                       /* the lab v8's STEPS */
{
    char v[48], *d;
    const int top = 70, drums = is_drums(), PW = drums ? 44 : 24, X0 = 4 + PW, XW = 236 - X0, NR = drums ? 9 : 12;
    const int RH = drums ? 18 : 14, H = NR * RH,   /* to the bottom of the screen (the owner, 2026-12-17) */
               g = ST_GT[st_gi], span = 16 * g;
    int i, r, ws, sel, f = st_focus(), lo, cx, cw = XW / 16;
    if (st_follow && kit_seq_playing()) st_pos = kit_seq_tick() / KIT_TICKS_PER_BAR * KIT_TICKS_PER_BAR;   /* the bar playing (R-758, R-759) */
    st_snap();
    ws = st_pos / span * span;
    sel = st_sel();
    kit_clear(BG);
    sq_top("STEPS");
    if (mo_shown()) mo_cards();                 /* MOTION (#222) */
    else {
    sq_card(0, "GRID", ST_GN[st_gi]);
    st_place(v);
    sq_card(1, "STEP", v);
    if (sel >= 0) {                             /* the selected note's length in steps of the grid, its velocity (R-770) */
        int l10 = kit_song_notes(&song, track)[sel].len * 10 / g;
        d = cat_int(v, l10 / 10);
        if (l10 % 10) d = cat_int(cat(d, "."), l10 % 10);
        cat(cat(d, " x "), ST_GN[st_gi]);
        sq_card(2, "LENGTH", v);
        cat_int(v, kit_song_notes(&song, track)[sel].vel & 127);
        sq_card(3, "VELOCITY", v);
    } else {
        sq_card(2, "LENGTH", "-");
        sq_card(3, "VELOCITY", "-");
    }
    }
    if (drums) { lo = dr_last[track] - 4; if (lo > KIT_DRUM_PADS - NR) lo = KIT_DRUM_PADS - NR; if (lo < 0) lo = 0; lo += KIT_DRUM_LO; }
    else lo = f - 5;                            /* row r: drums lo + r (keyboard order, top down); notes lo + NR - 1 - r */
    sq_dimmed = mo_shown();                     /* MOTION: the notes dimmed under its lines */
    kit_rect(X0, top, XW, H, KIT_RGB(13, 17, 25));
    for (i = 0; i < 16; i++) kit_rect(X0 + i * XW / 16, top, XW / 16 + 1, H, i / 4 % 2 ? KIT_RGB(18, 24, 38) : KIT_RGB(15, 20, 32));   /* the steps, a beat's worth shaded */
    for (r = 0; r < NR; r++) {
        int n = drums ? lo + r : lo + NR - 1 - r, y = top + r * RH;
        sq_dimmed = mo_shown();
        if (!drums && !kit_is_white(n)) kit_rect(X0, y, XW, RH, KIT_RGB(8, 11, 16));
        kit_rect(X0, y + RH - 1, XW, 1, KIT_RGB(22, 28, 40));
        sq_dimmed = 0;
        if (drums) dr_step_label(track, n - KIT_DRUM_LO, y, RH, n == f);
        else {
            int k = n - KIT_KEY0_NOTE - oct12(), held = k >= 0 && k < KIT_NKEYS && kit_key_held(k);
            if (kit_is_white(n)) kit_rect(2, y, PW - 2, RH - 1, held ? SQ_ACC : n == f ? KIT_RGB(185, 200, 230) : KIT_RGB(215, 219, 227));
            else kit_rect(2, y, PW * 62 / 100, RH - 1, held ? SQ_ACC : KIT_RGB(27, 30, 36));
            if (n % 12 == 0) {
                cat_int(cat(v, "C"), n / 12 - 1);
                kit_text(PW - 2, y + RH / 2 - kit_font_height(KIT_FONT_TINY) / 2, v, KIT_FONT_TINY, KIT_ALIGN_RIGHT, held ? FG : KIT_RGB(32, 37, 46));
            }
        }
    }
    sq_dimmed = mo_shown();
    for (i = 0; i <= 16; i += 4) kit_rect(X0 + i * XW / 16 - (i == 16), top, 1, H, (ws + i * g) % KIT_TICKS_PER_BAR ? KIT_RGB(35, 43, 60) : KIT_RGB(52, 64, 90));
    if (st_selon) {                             /* #253: the selection, a blue band over its steps (the lab) */
        int a = st_sa > ws ? st_sa : ws, b = st_sb < ws + span ? st_sb : ws + span;
        if (b > a) { int x0 = X0 + (a - ws) * XW / span, x1 = X0 + (b - ws) * XW / span; kit_rect(x0, top, x1 - x0, H, KIT_RGB(31, 52, 92)); }
    }
    for (i = 0; i < song.count[track]; i++) {   /* the notes where they were written, their velocity their strength */
        const kit_song_note_t *n = &kit_song_notes(&song, track)[i];
        int x, w, y, rr = drums ? n->note - lo : lo + NR - 1 - n->note;
        if (rr < 0 || rr >= NR || n->start + n->len <= ws || n->start >= ws + span) continue;
        x = X0 + (n->start - ws) * XW / span;
        w = drums ? (cw < RH ? cw : RH) - 2 : n->len * XW / span - 1;
        if (w < 2) w = 2;
        if (x < X0) { w -= X0 - x; x = X0; }
        if (x + w > X0 + XW) w = X0 + XW - x;
        y = top + rr * RH;
        kit_round_rect(x + 1, y + 1, w, RH - 3, 2, sq_mix(trk_col(track), BG, 40 + 60 * (n->vel & 127) / 127));
        if (i == sel) kit_rect_outline(x, y, w + 2, RH - 1, 1, FG);   /* the selected note (R-771) */
    }
    cx = X0 + (st_pos - ws) * XW / span;        /* the cursor's step, outlined */
    kit_rect_outline(cx, top, cw + 1, H, 1, FG);
    if (st_selon) {
        int a = st_sa > ws ? st_sa : ws, b = st_sb < ws + span ? st_sb : ws + span;
        if (b > a) { int x0 = X0 + (a - ws) * XW / span, x1 = X0 + (b - ws) * XW / span; kit_rect_outline(x0, top, x1 - x0 + 1, H, 2, SQ_ACC); }
    }
    sq_dimmed = 0;
    if (mo_shown()) mo_overlay(X0, top, XW, H, ws, span);   /* MOTION (#222) */
    else if (kit_seq_playing()) { int ph = kit_seq_tick() / 6 * 6; if (ph >= ws && ph < ws + span) kit_rect(X0 + (ph - ws) * XW / span, top, 2, H, KIT_RGB(60, 207, 122)); }
    if (!armed && !mo_shown()) {                /* REC off: a small overlay in the corner (the owner, 2026-12-17) */
        kit_round_rect(166, top + H - 17, 68, 14, 4, KIT_RGB(10, 13, 19));
        kit_text(200, top + H - 15, "REC to write", KIT_FONT_TINY, KIT_ALIGN_CENTER, REC);
    }
    sq_toast();
}
#undef st_gi
#undef kit_rect
#undef kit_round_rect
#undef kit_rect_outline
#undef kit_circle
#undef kit_text
#undef ctext
