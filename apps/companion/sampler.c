/* SPDX-License-Identifier: GPL-3.0-only */
/* The sampler on the DRUMS track (ST-99, D-121, D-132), included by app.c after drumpage.c. LFO opens TAKE, again CHOP,
 * again TAKE; HOME closes. TAKE records the input (USB audio in) into the SAMPLE kit (fm1kit API 49): REC arms it
 * (on sound, or at once), REC again stops it, and it stops by itself when SAMPLE is full (9.6 s and more); a take that
 * replaces one that was played or chopped asks first. After a take the SAMPLE kit holds the whole take on F3 and
 * SLICES is 1 (no automatic chop). CHOP: K4 SLICES 1, 2, 4, 8, 16 or hits; the keys play the slices from F3 up;
 * SELECT the next; OCT+ splits the slice chosen (at where it plays, else its middle), OCT- joins it to the one before;
 * K1 and K2 its start and end, K3 the zoom. REC: put mode; then a key pressed twice copies the slice chosen onto that
 * key of the MY KIT K1 picks (K4 PUT: one, each slice from that key up, or GRAIN: G5, Grain's key, D-303); a MY KIT past its 7 s says it is full.
 * The take and its slices are kept with the song (songsave.c); MY KIT's sample data lives in its flash slot. */

#define SM_MAX 27
static const char *const SM_NAMES[7] = { "1", "2", "4", "8", "16", "hits", "random" };
static uint32_t sm_seed = 11;                   /* random's cuts (#472): PRESETS cuts again */
static const uint8_t SM_EQ[5] = { 1, 2, 4, 8, 16 };
typedef struct {
    int32_t len, endp;                          /* the take's samples (0: none); where the last slice ends */
    int32_t st[SM_MAX];                         /* each slice's start */
    uint8_t n, mode, cur, used;                 /* slices, K4's choice, the slice chosen, played or chopped since the take */
    uint8_t onsound, zoom;                      /* START: 1 on sound, 0 at once, 2 next bar (D-336) */
    int32_t fill[DR_NMY];                       /* MY KIT 1 and 2: bytes of their slot used (-1: not yet erased) */
} sm_t;
static sm_t sm = { 0, 0, { 0 }, 0, 0, 0, 0, 1, 0, { -1, -1 } };
static int sm_arm_shown, sm_from, sm_song;     /* FROM (D-336): 0 the USB input, 1 Doinua's own sound; sm_song: REC started the song for this take (R-940) */
static const char *const SM_START[3] = { "on sound", "at once", "next bar" };
#define SM_STI (sm.onsound == 2 ? 2 : !sm.onsound)   /* START's place on K2: on sound, at once, next bar */
static int sm_page = -1, sm_ask, sm_put, sm_put_each, sm_put_to = 1, sm_put_key = -1, sm_arming;
static int sm_put_done = -1, sm_put_kit;           /* #98: the key just stored on (as the lab), the MY KIT HOME then plays */
/* Grain from MY KIT (D-303, #286): each track chooses its Grain sample on Grain's SAMPLE page, its sound's own or any
 * MY KIT key holding a slice (gr_sel; grain_sync, app.c, tells the engine). PUT's K4 GRAIN puts the slice on G5, the
 * rightmost key, and gives it to the tracks playing a Grain sound. Learn has no Grain (GR_ON 0): K4 stays one or each. */
#define GR_KEY (KIT_DRUM_PADS - 1)
#define GR_ON (!(FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_GRAIN)))
#define SM_PUT_GRAIN 2
#define SM_PUT_KIT 3                            /* 12 sounds from the slice (ONE SOUND, #475): onesound.c */
#define SM_PUT_LAST (FM1_FEAT_ONESOUND ? SM_PUT_KIT : GR_ON ? SM_PUT_GRAIN : 1)
#define SM_GOLD KIT_RGB(245, 215, 110)
static const char *const SM_PUT_NAME[4] = { "one", "each", "GRAIN", "kit" };
static uint8_t gr_sel[18];                      /* each track's Grain sample (kept with the song): [t] 0 its sound's own, n MY KIT n;
                                                 * [6 + t] that kit's key + 1 (0: G5, else the last key holding a slice);
                                                 * [12 + t] #401: the span's last key + 1 (0: the key alone) */
static int sm_heard;                            /* PUT played a MY KIT key (#114): the track's kit before it, + 1 */
static uint8_t sm_rpk[220];                     /* #98: the take's wave as it comes in, a column's loudest, 0..255 */
static int sm_rcol, sm_hold;                     /* the columns drawn; the input's peak held 1.5 s (too loud, too quiet) */
static uint32_t sm_hold_at, sm_in_at, sm_ok_at;   /* R-1152: the input last heard (over -54 dBFS), last loud enough (over -12) */
#if FM1_FEAT_ONESOUND
static int os_event(const kit_event_t *e);
static void os_start(void), os_frame(void), draw_one_sound(void);
#else
#define os_event(e) 0
#define os_start() ((void)0)
#define os_frame() ((void)0)
#define draw_one_sound() ((void)0)
#endif
static int sm_askclear;                         /* #129: MY KIT n is full; clear it? (0: not asking) */
static int sm_fit, sm_askbeat, sm_beat_key, sm_beat_n;   /* FIT: off, speed, slices (R-446, R-447); the beat to write */
static const char *const SM_FIT[3] = { "off", "speed", "slices" };
static void undo_push(int t);                   /* reclayer.c */
static const uint32_t S12[13] = { 65536, 69433, 73562, 77936, 82570, 87480, 92682, 98193, 104032, 110218, 116772, 123715, 131072 };   /* a semitone up, Q16 (soundedit.c's too) */
static int sm_cents(int num, int den)           /* 1200 log2(num / den) in cents, num and den 1..1000 (32-bit, no float) */
{
    uint32_t r = (uint32_t)num * 65536u / (uint32_t)den;
    int oct = 0, s = 0;
    while (r >= 131072u) { r >>= 1; oct++; }
    while (r < 65536u) { r <<= 1; oct--; }
    while (s < 11 && r >= S12[s + 1]) s++;
    return oct * 1200 + s * 100 + (int)((r - S12[s]) * 100u / (S12[s + 1] - S12[s]));
}
static void sm_analyse(int slot, int start, int len, kit_ima_t st, int *root, int *key, int *bpm)
{   /* a take's or a slice's note in cents (-1: none, R-441), else its key and tempo (R-442, R-443); slow: once */
    kit_ima_t s0 = st;
    *root = kit_smp_root(slot, start, len, &s0);
    *key = -1; *bpm = 0;
    if (*root >= 0 && len >= KIT_SMP_RATE * 3 / 2) {   /* D-147 (the owner: A): one note only if it holds,
                                                         the same at two of its 1/4, 1/2, 3/4 */
        int q, same = 0;
        for (q = 1; q < 4; q++) {
            int at = len * q / 4, r;
            kit_smp_state_at(slot, start + at, &s0);
            r = kit_smp_root(slot, start + at, len - at, &s0);
            same += r >= 0 && (r + 50) / 100 == (*root + 50) / 100;
        }
        if (same < 2) *root = -1;
    }
    if (*root < 0 && len >= KIT_SMP_RATE * 3 / 2) {   /* no one pitch, 1.5 s or more: its key and tempo */
        s0 = st; *key = kit_smp_key(slot, start, len, &s0);
        s0 = st; *bpm = kit_smp_bpm(slot, start, len, &s0);
    }
}
static char *sm_pc(char *q, int k)              /* a key as the lab names it: k 0..11 " major", 12..23
                                                   " minor"; k = -1 - pc: the pitch class alone */
{
    int n = k < 0 ? -1 - k : k % 12;
    *q++ = "CCDEEFFGAABB"[n];
    if ((0x54Au >> n) & 1u) *q++ = "#b"[n == 3 || n == 8 || n == 10];
    *q = 0;
    return k < 0 ? q : cat(q, k >= 12 ? " minor" : " major");
}
static int sm_key = -1, sm_bpm = 0, sm_askkey;   /* sm_askkey: asking to make the take's key the song's (R-444) */            /* a loop's key (0..23: +12 minor, -1: none) and tempo (0: none), R-442, R-443 */
static int sm_root = -2;                        /* the take's note in cents (6900: A4), -1: none, -2: not looked for (R-441) */
static uint32_t sm_msg_until, sm_play_at;
static const char *sm_msg;
static uint8_t sm_peaks[220];
static int sm_peaks_ok;
enum { SMP_TAKE = 0, SMP_CHOP };

static int32_t sm_end(int k) { return k + 1 < sm.n ? sm.st[k + 1] : sm.endp; }
static void sm_say(const char *m) { sm_msg = m; sm_msg_until = kit_ms() + 1500; dirty = 1; }
static void sm_kit_pads(int t)                  /* the SAMPLE kit: slice k on the key k from F3 up (R-448, R-450); the rest silent */
{
    kit_ima_t st[SM_MAX];
    int p, pos[SM_MAX];
    for (p = 0; p < sm.n; p++) pos[p] = sm.st[p];
    if (sm.len) kit_smp_states(KIT_SMP_SAMPLE, pos, sm.n, st);
    for (p = 0; p < KIT_DRUM_PADS; p++) {
        dr_pad_t *d = &dr_pads[t][p];
        d->kit = -1; d->src = (int8_t)p;
        dr_reset(d, p);
        d->grp = 0;
        if (sm.len && p < sm.n) {
            d->sslot = KIT_SMP_SAMPLE; d->sstart = sm.st[p]; d->slen = sm_end(p) - sm.st[p];
            d->spred = st[p].pred; d->sidx = st[p].idx;
            d->lo = 0; d->hi = sm.len; d->lpred = 0; d->lidx = 0;   /* TRIM may reach the whole take (R-427) */
            d->hold = 0; d->dec = DR_DEC_FULL; d->dfrom = DR_FROM_END;
            d->pp = 0;                          /* a sample starts without PUNCH (R-808) */
        } else { d->sslot = KIT_SMP_SAMPLE; d->sstart = 0; d->slen = 0; d->level = DR_LVL(0); }   /* no slice: a silent key */
        dr_apply(t, p);
    }
}
static void sm_slices(void)                     /* K4's choice: equal parts, or at the hits */
{
    int i, n;
    if (!sm.len) { sm.n = 0; return; }
    if (sm.mode == 5) n = kit_smp_hits(KIT_SMP_SAMPLE, sm.len, sm.st, SM_MAX);
    else if (sm.mode == 6) {                    /* random: on the beat's 16ths, 1 to a fifth of the take long, 16 slices at most */
        int bpm = sm_bpm ? sm_bpm : song.bpm, steps = (int)((sm.len * (bpm / 2) + 82687) / 165375), at = 0;
        if (steps < 8) steps = 8;
        for (n = 0; at < steps && n < 16; n++) {
            sm.st[n] = sm.len / steps * at;
            sm_seed = sm_seed * 1103515245u + 12345u;
            at += 1 + (int)((sm_seed >> 16) % (uint32_t)(steps / 5 + 1));
        }
    } else { n = SM_EQ[sm.mode]; for (i = 0; i < n; i++) sm.st[i] = sm.len / n * i; }
    sm.n = (uint8_t)(n < 1 ? 1 : n);
    sm.endp = sm.len;
    if (sm.cur >= sm.n) sm.cur = 0;
}
static void sm_refresh(void)                    /* the slices changed: the SAMPLE kit's keys, the drawing */
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) if (dr_my[t] == DR_SAMPLE) sm_kit_pads(t);
    sm_peaks_ok = 0;
    dirty = 1;
}
static void sm_view(int32_t *from, int32_t *to)   /* what CHOP shows: the take, or around the slice chosen when zoomed */
{
    int32_t span = sm.len >> sm.zoom, mid, a;
    if (!sm.zoom || !sm.n) { *from = 0; *to = sm.len; return; }
    mid = (sm.st[sm.cur] + sm_end(sm.cur)) / 2;
    a = mid - span / 2;
    if (a < 0) a = 0;
    if (a + span > sm.len) a = sm.len - span;
    *from = a; *to = a + span;
}
static void sm_play(int k)                      /* a slice, on the key it sits on (CHOP's keys play the SAMPLE kit's) */
{
    if (!sm.len || k < 0 || k >= sm.n) return;
    if (dr_my[track] != DR_SAMPLE) dr_load_kit(track, DR_SAMPLE);   /* PUT may have the MY KIT on the track (#114) */
    if (sm.zoom && k != sm.cur) sm_peaks_ok = 0;   /* zoomed: the view follows the slice, so its wave is drawn again (#98) */
    sm.cur = (uint8_t)k;
    sm.used = 1;
    sm_play_at = kit_ms();
    kit_track_note_on(track, KIT_DRUM_LO + k, 100);
    kit_track_note_off(track, KIT_DRUM_LO + k);
    dirty = 1;
}
static int sm_dot(int i)                        /* the key holds one of your slices in the MY KIT PUT goes to (#114, the lab's dot) */
{
    return dr_mykit[sm_put_to - 1].used && dr_is_sample(&dr_mykit[sm_put_to - 1].pads[i]);
}
static void sm_keys(int y, int h, int from, int n)   /* PUT's keys, F3 to G5, as the lab's strip: from..from+n-1 lit (#98) */
{
    static const uint8_t WHITE[12] = { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 };
    int i, wi = 0, ww = 220 / 16;               /* 16 white keys over 220 px: each from 10 + wi * 220 / 16 */
    for (i = 0; i < KIT_DRUM_PADS; i++)
        if (WHITE[(KIT_DRUM_LO + i) % 12]) {
            int lit = from >= 0 && i >= from && i < from + n, x0 = 10 + wi * 220 / 16, x1 = 10 + (wi + 1) * 220 / 16;
            kit_rect(x0, y, x1 - x0 - 1, h, lit ? KIT_RGB(239, 91, 91) : KIT_RGB(42, 49, 61));
            kit_text((x0 + x1) / 2, y + h - 13, kit_note_name(KIT_DRUM_LO + i, KIT_NAMES_LETTERS), KIT_FONT_TINY, KIT_ALIGN_CENTER, lit ? DE_INK : DE_DIM);
            if (sm_dot(i)) kit_circle((x0 + x1) / 2, y + h - 20, 2, DE_INK);
            wi++;
        }
    for (i = 0, wi = 0; i < KIT_DRUM_PADS; i++) {
        if (WHITE[(KIT_DRUM_LO + i) % 12]) { wi++; continue; }
        {   int lit = from >= 0 && i >= from && i < from + n;
            kit_rect(10 + wi * 220 / 16 - ww * 32 / 100, y, ww * 64 / 100, h * 58 / 100, lit ? KIT_RGB(163, 80, 143) : KIT_RGB(14, 18, 25));
            if (sm_dot(i)) kit_circle(10 + wi * 220 / 16, y + h * 58 / 100 - 8, 2, DE_INK); }
    }
}
static void sm_gold_key(int y, int h)           /* GRAIN: G5 marked in gold under its key, as the lab */
{
    int x0 = 10 + 15 * 220 / 16, x1 = 10 + 16 * 220 / 16;
    kit_rect(x0, y + h - 3, x1 - x0 - 1, 3, SM_GOLD);
}
static void sm_play_whole(void)                  /* PLAY on TAKE (#98): the whole take, on the last key while it is chopped */
{
    int p = KIT_DRUM_PADS - 1;
    dr_pad_t *d = &dr_pads[track][p];
    if (sm.n >= KIT_DRUM_PADS) { sm_play(0); return; }
    if (dr_my[track] != DR_SAMPLE) dr_load_kit(track, DR_SAMPLE);
    dr_reset(d, p);
    d->kit = -1; d->src = (int8_t)p; d->grp = 0;
    d->sslot = KIT_SMP_SAMPLE; d->sstart = 0; d->slen = sm.len; d->spred = 0; d->sidx = 0; d->pp = 0;   /* R-808 */
    d->lo = 0; d->hi = sm.len; d->lpred = 0; d->lidx = 0;
    d->hold = 0; d->dec = DR_DEC_FULL; d->dfrom = DR_FROM_END;
    dr_apply(track, p);
    kit_track_note_on(track, KIT_DRUM_LO + p, 100);
    kit_track_note_off(track, KIT_DRUM_LO + p);
    dirty = 1;
}
static void sm_open(int page)
{
    int t = track;
    if (sm_page < 0) { sm_was = dr_my[t] <= DR_NMY ? dr_my[t] : 0; sm_was_t = t; }   /* where closing goes back to (R-1056) */
    keys_let_go();                              /* the keys are this page's now (R-1159) */
    sm_page = page;
#if FM1_FEAT_ONESOUND
    os_on = 0;
#endif
    dr_ed = -1; dr_fxp = -1;
    kit_usb_audio_sampling(1);                  /* MONITOR when sampling (R-402) */
    if (page == SMP_CHOP && dr_my[t] != DR_SAMPLE && sm.len) dr_load_kit(t, DR_SAMPLE);   /* CHOP plays the SAMPLE kit */
    dirty = 1;
}
static void sm_close(void)
{
    sm_page = -1; sm_ask = 0; sm_askclear = 0; sm_askkey = 0; sm_put = 0; sm_put_key = -1; sm_put_done = -1;
#if FM1_FEAT_ONESOUND
    os_on = 0;
#endif
    kit_usb_audio_sampling(0);
    if (sm_put_kit) { if (is_drums() && dr_my[track] != sm_put_kit) dr_load_kit(track, sm_put_kit); }   /* the owner (#98): "I want
                                                    my kit with the samples i PUT on it" */
    else if (sm_was && sm_was_t == track && is_drums()) { if (dr_my[track] == DR_SAMPLE || sm_heard) dr_load_kit(track, sm_was); }   /* nothing
                                                    stored: the MY KIT it had; the take stays in SAMPLE (R-1056) */
    else if (sm_heard && is_drums() && dr_my[track] != sm_heard - 1) dr_load_kit(track, sm_heard - 1);   /* only heard: as it was */
    sm_put_kit = 0; sm_heard = 0; sm_was = 0;
    if (kit_take_state() == KIT_TAKE_ARMED || kit_take_state() == KIT_TAKE_RECORDING) kit_take_stop();
    dirty = 1;
}

/* #129 step 2 (D-212): a full MY KIT packs the slices still on keys to its start, and the rest is free again. Every
 * drums key (MY KIT n's and each track's) that holds a part of the slot is a range of bytes (its TRIM reach, lo..hi);
 * the ranges, merged, move down in order, a 4 KB sector at a time: the sector's new bytes are gathered in the screen's
 * first rows (they come from that sector or later ones, not yet erased), the sector is erased and written. The screen
 * is drawn again after. */
static dr_pad_t *sm_pad_at(int i)               /* the drums keys, MY KIT 1-2's and each track's, as one list */
{
    if (i < DR_NMY * KIT_DRUM_PADS) return &dr_mykit[i / KIT_DRUM_PADS].pads[i % KIT_DRUM_PADS];
    i -= DR_NMY * KIT_DRUM_PADS;
    return i < KIT_NTRACKS * KIT_DRUM_PADS ? &dr_pads[i / KIT_DRUM_PADS][i % KIT_DRUM_PADS] : 0;
}
#define SM_NPADS ((DR_NMY + KIT_NTRACKS) * KIT_DRUM_PADS)
static void sm_range(const dr_pad_t *d, int32_t *b0, int32_t *b1)
{
    int32_t lo = d->hi > d->lo ? d->lo : d->sstart, hi = d->hi > d->lo ? d->hi : d->sstart + d->slen;
    *b0 = lo >> 1; *b1 = (hi + 1) >> 1;
}
static int sm_seg(int slot, int32_t pos, int32_t *s, int32_t *e)   /* the next merged range from pos; 0: none */
{
    int i, more = 1;
    int32_t b0, b1;
    *s = -1;
    for (i = 0; i < SM_NPADS; i++) {
        dr_pad_t *d = sm_pad_at(i);
        if (d->sslot != slot || d->slen <= 0) continue;
        sm_range(d, &b0, &b1);
        if (b1 > pos && (*s < 0 || (b0 > pos ? b0 : pos) < *s)) *s = b0 > pos ? b0 : pos;
    }
    if (*s < 0) return 0;
    *e = *s;
    while (more) {
        more = 0;
        for (i = 0; i < SM_NPADS; i++) {
            dr_pad_t *d = sm_pad_at(i);
            if (d->sslot != slot || d->slen <= 0) continue;
            sm_range(d, &b0, &b1);
            if (b0 <= *e && b1 > *e) { *e = b1; more = 1; }
        }
    }
    return 1;
}
static uint8_t *sm_buf(int i) { return (uint8_t *)kit_row(i / (KIT_W * 2)) + i % (KIT_W * 2); }   /* 4 KB in the screen's rows */
static int sm_pack(int n)                       /* the bytes used after packing */
{
    int slot = n == 1 ? KIT_SMP_KIT1 : KIT_SMP_KIT2, i, k, t;
    int32_t s, e, pos, dst, used = 0, old = sm.fill[n - 1], first = -1;
    const uint8_t *src = kit_smp_data(slot);
    for (pos = 0; sm_seg(slot, pos, &s, &e); pos = e) { if (first < 0 && s != used) first = used; used += e - s; }
    if (first < 0) first = used;                /* all in place: what is free after them */
    if (used >= old || !src) return old;        /* nothing to win */
    for (k = first / 4096; k * 4096 < old; k++) {
        int32_t from = k * 4096, to = from + 4096 < used ? from + 4096 : used;
        if (from < used) {                      /* gather the sector's new bytes */
            for (dst = 0, pos = 0; sm_seg(slot, pos, &s, &e); dst += e - s, pos = e) {
                int32_t a = dst > from ? dst : from, b = dst + (e - s) < to ? dst + (e - s) : to, x;
                for (x = a; x < b; x++) *sm_buf((int)(x - from)) = src[s + (x - dst)];
            }
        }
        kit_smp_erase_sector(slot, k);
        for (i = 0; from + i < to; i += 256) {
            uint8_t w[256];
            int m = to - from - i < 256 ? (int)(to - from - i) : 256, j;
            for (j = 0; j < m; j++) w[j] = *sm_buf(i + j);
            kit_smp_write(slot, (int)(from + i), w, m);
        }
    }
    for (dst = 0, pos = 0; sm_seg(slot, pos, &s, &e); dst += e - s) {   /* the keys follow their bytes */
        int32_t mv = (s - dst) * 2;
        for (i = 0; i < SM_NPADS; i++) {
            dr_pad_t *d = sm_pad_at(i);
            int32_t b0, b1;
            if (d->sslot != slot || d->slen <= 0) continue;
            sm_range(d, &b0, &b1);
            if (b0 >= s && b0 < e) { d->sstart -= mv; if (d->hi > d->lo) { d->lo -= mv; d->hi -= mv; } }
        }
        pos = dst + (e - s);                    /* the moved keys now end here: the next range is past it */
        if (pos < e) pos = e;
    }
    for (t = 0; t < KIT_NTRACKS; t++) for (k = 0; k < KIT_DRUM_PADS; k++) if (dr_pads[t][k].sslot == slot) dr_send(t, k);
    sm.fill[n - 1] = used;
    dirty = 1;                                  /* the screen's rows held the bytes */
    return used;
}

#if FM1_FEAT_SILENCE
/* #315 (D-320): a part of the key's sample silenced, fading out over fade samples before from and in after to; the keys
 * on that slot whose START or part begins in what was rewritten get their decoder's state again (as sm_pack moves them) */
static int si_apply(dr_pad_t *d, int from, int to, int fade)
{
    int slot = d->sslot, start = from - fade, e, i, t, k;
    kit_ima_t st;
    st.pred = d->lpred; st.idx = d->lidx;
    kit_smp_advance(slot, (int)d->lo, start, &st);   /* the state at the fade out's start: bytes before it stay */
    e = kit_smp_silence(slot, from, to, fade, &st, (int)d->hi);
    if (e < 0) return -1;
    for (i = 0; i < SM_NPADS; i++) {
        dr_pad_t *q = sm_pad_at(i);
        kit_ima_t s2;
        if (q->sslot != slot || q->slen <= 0) continue;
        if (q->hi > q->lo && q->lo >= start && q->lo < e) { s2 = st; kit_smp_advance(slot, start, (int)q->lo, &s2); q->lpred = s2.pred; q->lidx = s2.idx; }
        if (q->sstart >= start && q->sstart < e) { s2 = st; kit_smp_advance(slot, start, (int)q->sstart, &s2); q->spred = s2.pred; q->sidx = s2.idx; }
    }
    for (t = 0; t < KIT_NTRACKS; t++) for (k = 0; k < KIT_DRUM_PADS; k++) if (dr_pads[t][k].sslot == slot) dr_send(t, k);
    dirty = 1;                                  /* the screen's rows held the bytes */
    return e;
}
#endif

/* a MY KIT key playing a part of its slot, as a new sample key: PUT (sm_copy) and the computer (usbkit.c, #324) */
static void sm_keyset(dr_pad_t *d, int slot, int32_t start, int32_t len, const kit_ima_t *st)
{
    d->sslot = (int8_t)slot; d->sstart = start; d->slen = len; d->spred = st->pred; d->sidx = st->idx;
    d->lo = start; d->hi = start + len; d->lpred = st->pred; d->lidx = st->idx;   /* the take may go: TRIM keeps to the copy (R-427) */
    d->rev = 0; d->gq = 256; d->fine = 0; d->pp = 0;   /* a sample starts without PUNCH (R-808) */
    d->edit = (kit_sample_edit_t)KIT_SAMPLE_DEFAULT;
    d->loop = (kit_sample_loop_t){0};
    d->level = DR_LVL(80); d->hold = 0; d->dec = DR_DEC_FULL; d->dfrom = DR_FROM_END;
}

/* a slice copied onto a key of MY KIT n (R-419, R-421, R-423): its ADPCM appended to that kit's slot */
static void sm_mystart(int n)                   /* an unsaved MY KIT n starts as Dusty (PUT, and a load from the computer) */
{
    int p;
    if (dr_mykit[n - 1].used) return;
    dr_mykit[n - 1].used = 1; dr_mykit[n - 1].base = 0;
    for (p = 0; p < KIT_DRUM_PADS; p++) { dr_pad_t *q = &dr_mykit[n - 1].pads[p]; dr_reset(q, p); q->kit = 0; q->src = (int8_t)p; }
}
static int sm_copy(int k, int n, int key)
{
    int slot = n == 1 ? KIT_SMP_KIT1 : KIT_SMP_KIT2, cap = kit_smp_bytes(slot);
    int32_t a = sm.st[k], b = sm_end(k), from = a >> 1, nbytes = ((b + 1) >> 1) - from, at;
    kit_ima_t st;
    dr_pad_t *d;
    if (sm.fill[n - 1] < 0) { kit_smp_erase(slot); sm.fill[n - 1] = 0; }   /* the slot's first use: erased */
    if (sm.fill[n - 1] + nbytes > cap && sm_pack(n) + nbytes > cap) return 0;   /* full, even packed: the kit stays as it was */
    at = sm.fill[n - 1];
    {
        uint8_t buf[256];
        const uint8_t *src = kit_smp_data(KIT_SMP_SAMPLE);
        int32_t i;
        for (i = 0; i < nbytes; i += 256) {     /* through RAM: the flash cannot be written from the flash */
            int32_t m = nbytes - i < 256 ? nbytes - i : 256, j;
            for (j = 0; j < m; j++) buf[j] = src[from + i + j];
            kit_smp_write(slot, at + i, buf, m);
        }
    }
    sm.fill[n - 1] += nbytes;
    kit_smp_state_at(KIT_SMP_SAMPLE, a, &st);
    sm_mystart(n);
    d = &dr_mykit[n - 1].pads[key];
    sm_keyset(d, slot, at * 2 + (a & 1), b - a, &st);
    if (sm_fit == 1 && sm_bpm) {                /* FIT speed: it plays at the song's tempo, its pitch moves with it (R-446) */
        int c = sm_cents(song.bpm, sm_bpm), tn = (c + (c >= 0 ? 50 : -50)) / 100;
        tn = tn < -12 ? -12 : tn > 12 ? 12 : tn;
        d->tune = (int8_t)tn; c -= tn * 100;
        d->fine = (int8_t)(c < -50 ? -50 : c > 50 ? 50 : c);
    }
    {
        int t;
        for (t = 0; t < KIT_NTRACKS; t++) if (dr_my[t] == n) { dr_pads[t][key] = *d; if (d->kit == dr_kit(t)) dr_pads[t][key].kit = -1; dr_apply(t, key); }
    }
    return 1;
}

static void sm_tracks(int n, int p)             /* the tracks playing MY KIT n get its key p as it is now */
{
    int t;
    const dr_pad_t *d = &dr_mykit[n - 1].pads[p];
    for (t = 0; t < KIT_NTRACKS; t++)
        if (dr_my[t] == n) { dr_pads[t][p] = *d; if (d->kit == dr_kit(t)) dr_pads[t][p].kit = -1; dr_send(t, p); }
}
static void sm_unkey(int n, int p, int end)     /* MY KIT n's slice keys from p to end get their kit sound again (#129, #324) */
{
    int slot = n == 1 ? KIT_SMP_KIT1 : KIT_SMP_KIT2;
    for (; p < end; p++) {
        dr_pad_t *d = &dr_mykit[n - 1].pads[p];
        if (d->sslot != slot) continue;
        dr_reset(d, p);
        d->kit = (int8_t)dr_mykit[n - 1].base; d->src = (int8_t)p;
        sm_tracks(n, p);
    }
}
static void sm_clear(int n)                     /* #129: MY KIT n's samples erased; its slice keys get their kit sound again */
{
    kit_smp_erase(n == 1 ? KIT_SMP_KIT1 : KIT_SMP_KIT2);   /* the sound stops a moment (fm1kit API 49) */
    sm.fill[n - 1] = 0;
    sm_unkey(n, 0, KIT_DRUM_PADS);
    sm_say(n == 1 ? "MY KIT 1 is clear" : "MY KIT 2 is clear");
}

static int sm_event(const kit_event_t *e)
{
    int v;
    if (!is_drums() || song_page || help) return 0;
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_LFO) {   /* TAKE, CHOP in turn (R-405) */
        sm_open(sm_page == SMP_TAKE ? SMP_CHOP : SMP_TAKE);
        return 1;
    }
    if (sm_page < 0) return 0;
    if (e->type == KIT_EV_BTN_UP && (e->id == KIT_BTN_LFO || e->id == KIT_BTN_REC || e->id == KIT_BTN_HOME || e->id == KIT_BTN_PLAY)) return 1;
    if (sm_ask) {                               /* replace the take? REC: yes; any other: no (R-410) */
        if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_REC) { sm_ask = 0; sm_arming = 1; dirty = 1; return 1; }
        if (e->type == KIT_EV_BTN_DOWN || e->type == KIT_EV_ENC) { sm_ask = 0; dirty = 1; return 1; }
    }
    if (sm_askkey) {                            /* the take's key to the song? PLAY: yes; any other: no (R-444) */
        if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_PLAY) { kit_song_lock_key(&song, sm_key % 12, sm_key >= 12); update_key(); }
        if (e->type == KIT_EV_BTN_DOWN || e->type == KIT_EV_ENC) { sm_askkey = 0; dirty = 1; return 1; }
        if (e->type == KIT_EV_KEY_DOWN) return 1;
    }
    if (sm_askclear) {                          /* #129: PLAY clears the full MY KIT; anything else keeps it */
        if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_PLAY) { if (sm_askclear > DR_NMY) os_start(); else sm_clear(sm_askclear); }   /* (or the 12 keys replaced) */
        if (e->type == KIT_EV_BTN_DOWN || e->type == KIT_EV_ENC) { sm_askclear = 0; dirty = 1; return 1; }
        if (e->type == KIT_EV_KEY_DOWN || e->type == KIT_EV_KEY_UP || e->type == KIT_EV_BTN_UP) return 1;
    }
    if (sm_askbeat) {                           /* the loop as a beat, its first bar at the song's tempo? PLAY: yes (R-447) */
        if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_PLAY) {
            int j, n = 0, tpb = KIT_TICKS_PER_BEAT;
            undo_push(track);
            if (dr_my[track] != sm_put_to) dr_load_kit(track, sm_put_to);   /* the hits play the kit they were put on */
            for (j = 0; j < sm_beat_n; j++) {   /* each hit where it falls in the loop, as the lab's writeBeat */
                int32_t ms = sm.st[j] * 1000 / KIT_SMP_RATE, at = ms * sm_bpm * tpb / 60000;
                if (ms * sm_bpm * 100 / 60000 >= 398) continue;   /* past the first bar (3.98 beats) */
                if (kit_song_add(&song, track, (int)at, tpb / 4, KIT_DRUM_LO + sm_beat_key + j, 100)) break;
                n++;
            }
            {   static char m[40]; char *q = cat_int(m, n); q = cat(q, " hits at "); cat(cat_int(q, song.bpm), " BPM: PLAY"); sm_say(m); }
        }
        if (e->type == KIT_EV_BTN_DOWN || e->type == KIT_EV_ENC) { sm_askbeat = 0; dirty = 1; return 1; }
        if (e->type == KIT_EV_KEY_DOWN) return 1;
    }
    if (os_on && os_event(e)) return 1;
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_PLAY) {   /* as the lab: the take on TAKE, the slice chosen on CHOP (#98) */
        int s = kit_take_state();
        if (sm.len && !sm_arming && s != KIT_TAKE_ARMED && s != KIT_TAKE_RECORDING) {
            if (sm_page == SMP_CHOP || sm.n == 1) sm_play(sm_page == SMP_CHOP ? sm.cur : 0);
            else sm_play_whole();
        }
        return 1;
    }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_HOME) { sm_close(); return 1; }
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_ALGORITHM) { sm_close(); return 0; }
    if (sm_page == SMP_TAKE) {
        if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_REC) {
            int s = kit_take_state();
            if (s == KIT_TAKE_ARMED || s == KIT_TAKE_RECORDING) kit_take_stop();   /* R-408 */
            else if (sm.len && sm.used) sm_ask = 1;
            else sm_arming = 1;                 /* armed at the next frame, once the screen says so (it keeps it) */
            dirty = 1;
            return 1;
        }
        if (e->type == KIT_EV_ENC && e->id == KIT_ENC_KNOB1) { v = usb_set.lvl;   /* K1, K2: the first knobs (the owner, 2026-11-29, D-143) */ clampi(&v, e->delta, -12, 24); usb_set.lvl = (int8_t)v; kit_usb_audio(usb_set.mon, usb_set.lvl); dirty = 1; return 1; }
        if (e->type == KIT_EV_ENC && e->id == KIT_ENC_KNOB2) { v = SM_STI; clampi(&v, e->delta, 0, 2); sm.onsound = (uint8_t)(v == 2 ? 2 : !v); dirty = 1; return 1; }
        if (e->type == KIT_EV_ENC && e->id == KIT_ENC_KNOB4 && !sm_arming && kit_take_state() != KIT_TAKE_ARMED
            && kit_take_state() != KIT_TAKE_RECORDING) { sm_from = e->delta > 0; kit_take_source(sm_from); dirty = 1; return 1; }   /* R-935 */
        if (e->type == KIT_EV_ENC && e->id == KIT_ENC_KNOB3) { v = sm_fit; clampi(&v, e->delta, 0, 2); sm_fit = v; dirty = 1; return 1; }   /* FIT (R-446, R-447) */
        if (e->type == KIT_EV_ENC && e->id == KIT_ENC_SELECT && sm.len && sm_root == -1 && sm_key >= 0 && !sm_arming
            && kit_take_state() != KIT_TAKE_ARMED && kit_take_state() != KIT_TAKE_RECORDING) { sm_askkey = 1; dirty = 1; return 1; }   /* R-444 */
        if (e->type == KIT_EV_KEY_DOWN && sm.len) { if (dr_my[track] != DR_SAMPLE) dr_load_kit(track, DR_SAMPLE); return 0; }
        return e->type == KIT_EV_ENC;
    }
    /* CHOP */
    if (FM1_FEAT_SHUFFLE && e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_SCL && sm.len) {   /* SHUFFLE with these slices (#472) */
        sm_put = 0; sm_close();
        if (dr_my[track] != DR_SAMPLE) {        /* a track with notes asks before its kit changes (#117) */
            int i = kit_preset_count(KIT_ENGINE_DRUMS) + DR_NMY;
            if (dr_has_notes(track)) dr_ask = i; else dr_kit_to(track, i);
        }
        drt[track].page = DR_SHUF; sh_open();
        return 1;
    }
    if (!sm.len) return e->type == KIT_EV_ENC || e->type == KIT_EV_KEY_DOWN || e->type == KIT_EV_KEY_UP;
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_REC) { sm_put = !sm_put; sm_put_key = -1; sm_put_done = -1; dirty = 1; return 1; }   /* R-418 */
    if (e->type == KIT_EV_KEY_DOWN) {
        if (!sm_put) { sm_play(e->id); return 1; }   /* R-413 */
        if (sm_put_each == SM_PUT_GRAIN && e->id != GR_KEY) return 1;   /* GRAIN: G5 only (D-303) */
        if (sm_put_key != e->id) {              /* the key shown, and what it has now heard (R-420, #114) */
            sm_put_key = e->id; sm_put_done = -1; dirty = 1;
            if (!sm_heard) sm_heard = dr_my[track] + 1;
            if (dr_my[track] != sm_put_to) dr_load_kit(track, sm_put_to);
            kit_track_note_on(track, KIT_DRUM_LO + e->id, e->vel);
            kit_track_note_off(track, KIT_DRUM_LO + e->id);
            return 1;
        }
        if (FM1_FEAT_ONESOUND && sm_put_each == SM_PUT_KIT) {   /* 12 sounds from it; the player's own there: asked first */
            int k;
            for (k = 0; k < 12 && !sm_dot(k); k++) { }
            if (k < 12) { sm_askclear = DR_NMY + 1; sm_msg_until = 0; dirty = 1; } else os_start();
            return 1;
        }
        {   /* pressed again: copied (R-419, R-421) */
            int ok = 1, k;
            if (sm_put_each == 1) { for (k = 0; k < sm.n && e->id + k < KIT_DRUM_PADS && ok; k++) ok = sm_copy(k, sm_put_to, e->id + k); }
            else ok = sm_copy(sm.cur, sm_put_to, e->id);
            if (ok && sm_put_each == SM_PUT_GRAIN) {   /* to the tracks playing a Grain sound (D-303) */
                int t;
                for (t = 0; t < KIT_NTRACKS; t++) if (kit_track_engine(t) == KIT_ENGINE_GRAIN && t < 6) { gr_sel[t] = (uint8_t)sm_put_to; gr_sel[6 + t] = GR_KEY + 1; gr_sel[12 + t] = 0; }
            }
            if (ok) { sm_put_done = e->id; sm_put_kit = sm_put_to; dirty = 1; }   /* "Stored on F4", as the lab (#98) */
            else { sm_askclear = sm_put_to; sm_msg_until = 0; dirty = 1; }   /* full: clear it? (#129) */
            if (sm_put_each == 1 && sm_fit == 2 && sm_bpm && k > 0) {   /* FIT slices: write the loop as a beat? (R-447) */
                sm_askbeat = 1; sm_beat_key = e->id; sm_beat_n = ok ? k : k - 1; sm_msg_until = 0;
            }
            sm_put_key = -1;
        }
        return 1;
    }
    if (e->type == KIT_EV_KEY_UP) return 1;
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_SELECT) { v = sm.cur; wrap(&v, e->delta > 0 ? 1 : -1, sm.n); sm_put_key = -1; sm_put_done = -1; sm_play(v); return 1; }   /* R-414 */
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_OCT_UP) {   /* split (R-415, R-417) */
        int k = sm.cur, i;
        int32_t at = sm.st[k] + (int32_t)(kit_ms() - sm_play_at) * 22;   /* where it plays */
        if (sm.n >= SM_MAX) { sm_say("27 slices at most"); return 1; }
        if (kit_ms() - sm_play_at > 3000u || at <= sm.st[k] + 512 || at >= sm_end(k) - 512) at = (sm.st[k] + sm_end(k)) / 2;
        for (i = sm.n; i > k + 1; i--) sm.st[i] = sm.st[i - 1];
        sm.st[k + 1] = at;
        sm.n++;
        sm.cur = (uint8_t)(k + 1);                                       /* the new cut's slice: OCT- joins it back (R-1155, the lab) */
        sm.used = 1;
        sm_refresh();
        return 1;
    }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_OCT_DOWN) {   /* join to the one before (R-416) */
        int k = sm.cur, i;
        if (k == 0 || sm.n < 2) return 1;
        for (i = k; i < sm.n - 1; i++) sm.st[i] = sm.st[i + 1];
        sm.n--;
        sm.cur = (uint8_t)(k - 1);
        sm.used = 1;
        sm_refresh();
        return 1;
    }
    if (!sm_put && sm.len && sm.mode == 6 && e->type == KIT_EV_ENC && e->id == KIT_ENC_PRESETS) { sm_slices(); sm.used = 1; sm_refresh(); return 1; }
    if (sm_put && e->type == KIT_EV_ENC && e->id == KIT_ENC_PRESETS) {   /* the MY KIT slices go to (R-1057); its key is heard first */
        v = sm_put_to; clampi(&v, e->delta, 1, DR_NMY);
        if (v != sm_put_to) { sm_put_to = v; sm_put_key = -1; sm_put_done = -1; }
        dirty = 1;
        return 1;
    }
    if (e->type == KIT_EV_ENC && e->id >= KIT_ENC_KNOB1 && e->id <= KIT_ENC_KNOB4) {
        if (sm_put && e->id == KIT_ENC_KNOB4) { v = sm_put_each; clampi(&v, e->delta, 0, SM_PUT_LAST); sm_put_each = v; sm_put_key = -1; sm_put_done = -1; dirty = 1; return 1; }   /* one, each, GRAIN (D-303) */
        if (e->id == KIT_ENC_KNOB4) { v = sm.mode; clampi(&v, e->delta, 0, 6); sm.mode = (uint8_t)v; sm_slices(); }   /* R-412 */
        else if (e->id == KIT_ENC_KNOB3) { v = sm.zoom; clampi(&v, e->delta, 0, 5); sm.zoom = (uint8_t)v; }
        else {                                  /* K1 the start, K2 the end of the slice chosen */
            int32_t f, t2, step;
            int k = sm.cur;
            sm_put_done = -1;                   /* PUT: what was stored is no longer this slice */
            sm_view(&f, &t2);
            step = (t2 - f) / 110 + 1;
            if (e->id == KIT_ENC_KNOB1) {
                int32_t lo = k ? sm.st[k - 1] + 64 : 0, hi = sm_end(k) - 64, x = sm.st[k] + e->delta * step;
                sm.st[k] = x < lo ? lo : x > hi ? hi : x;
            } else {
                int32_t lo = sm.st[k] + 64, hi = k + 1 < sm.n ? sm_end(k + 1) - 64 : sm.len, x = sm_end(k) + e->delta * step;
                x = x < lo ? lo : x > hi ? hi : x;
                if (k + 1 < sm.n) sm.st[k + 1] = x; else sm.endp = x;
            }
        }
        sm.used = 1;
        sm_refresh();
        return 1;
    }
    return 0;
}

static void sm_frame(void)
{
    int s = kit_take_state();
    static int last_s = -1;
    os_frame();
    {   int pk, now = (int)kit_ms();               /* the input's peak, held 1.5 s, as the lab's (#98) */
        kit_input_level(&pk);
        if (pk >= 65) sm_in_at = (uint32_t)now;
        if (pk >= 8192) sm_ok_at = (uint32_t)now;
        if (pk > sm_hold || now - (int)sm_hold_at > 1500) { sm_hold = pk; sm_hold_at = (uint32_t)now; }
    }
    if (s == KIT_TAKE_RECORDING) {             /* the take's wave as it comes in, a column at a time (#98) */
        int c = (int)(kit_take_samples() / ((kit_smp_bytes(KIT_SMP_SAMPLE) * 2) / 220 + 1)), pk, v;
        kit_input_level(&pk);
        v = pk >> 7;
        if (c > 219) c = 219;
        for (; sm_rcol <= c; sm_rcol++) if (v > sm_rpk[sm_rcol]) sm_rpk[sm_rcol] = (uint8_t)(v > 255 ? 255 : v);
        sm_rcol = c;
    }
    if (sm_arming && sm_arm_shown) {            /* drawn "recording" on the frame before: the screen's top keeps it (D-203) */
        int c;
        for (c = 0; c < 220; c++) sm_rpk[c] = 0;
        sm_rcol = 0;
        sm_arming = 0; sm_arm_shown = 0;
        sm_song = sm_from && !kit_seq_playing();   /* Doinua with the song stopped: REC plays it from the top (R-940) */
        kit_take_arm(sm_song || (sm.onsound == 2 && kit_seq_playing()) ? KIT_TAKE_ON_BAR : sm.onsound == 1 ? 656 : 0);   /* -34 dBFS (R-407); the bar (R-939) */
        if (sm_song) kit_seq_play(&song);       /* after the arm: its first bar line starts the take */
        dirty = 1;
    }
    if (sm_song && s >= KIT_TAKE_ENDING) { sm_song = 0; song_stop(); }   /* the take ends: so does the song it started (R-941) */
    if (s == KIT_TAKE_DONE && last_s != KIT_TAKE_DONE) {   /* a take: the whole of it on F3, SLICES 1 (R-448, R-449) */
        sm.len = kit_take_samples();
        sm_root = -2;                           /* its note: found when TAKE next shows it */
        sm.mode = 0; sm.cur = 0; sm.used = 0; sm.zoom = 0;
        sm_slices();
        if (sm_page >= 0 ? dr_my[track] != DR_SAMPLE : is_drums() && !dr_my[track]) dr_load_kit(track, DR_SAMPLE);   /* closed
                                                    while it recorded: a MY KIT stays (R-1056) */
        sm_refresh();
    }
    if (sm_page >= 0 && (s == KIT_TAKE_ARMED || s == KIT_TAKE_RECORDING)) dirty = 1;   /* the meter and the time */
    if (sm_page == SMP_TAKE) dirty = 1;          /* the input's meter */
    if (sm_msg_until && (int32_t)(kit_ms() - sm_msg_until) >= 0) { sm_msg_until = 0; dirty = 1; }
    last_s = s;
}

/* drawn as the Sound Edit pages and the lab (D-084): SAMPLE and the page on top, two segments, the panel, the dials */
/* CHOP may have left a zoomed range in the shared peak buffer. */
static void sm_cache_wave(int32_t from, int32_t to)
{
    static int32_t cached_from, cached_to;
    if (sm_peaks_ok && cached_from == from && cached_to == to) return;
    kit_smp_peaks(KIT_SMP_SAMPLE, from, to, sm_peaks, 220);
    cached_from = from;
    cached_to = to;
    sm_peaks_ok = 1;
}

static void sm_play_map(int selected)
{
    int i, x, left = -1, right = -1;
    if (!sm.len || !sm.n) {
        kit_text(10, 170, "LFO opens TAKE", KIT_FONT_SMALL, KIT_ALIGN_LEFT, MUTED);
        return;
    }
    sm_cache_wave(0, sm.len);
    kit_rect(10, 142, 220, 70, DE_BG);
    if (selected < sm.n) {
        left = sm.st[selected] * 220 / sm.len;
        right = sm_end(selected) * 220 / sm.len;
        if (right <= left) right = left + 1;
        kit_rect(10 + left, 142, right - left, 70, KIT_RGB(64, 49, 28));
    }
    for (x = 0; x < 220; ++x) {
        int h = sm_peaks[x] * 35 / 255;
        if (h < 1) h = 1;
        kit_rect(10 + x, 177 - h, 1, 2 * h, x >= left && x < right ? ACC : MUTED);
    }
    for (i = 0; i < sm.n; ++i) {
        int a = sm.st[i] * 220 / sm.len, b = sm_end(i) * 220 / sm.len;
        int n = KIT_DRUM_LO + i, mid = (a + b) / 2;
        char key[12];
        if (a) kit_rect(10 + a, 142, 1, 70, i == selected ? ACC : FG);
        /* Keep the selected key readable even for tightly packed hits. */
        if (i != selected && (b - a < 24 || (left >= 0 && mid > (left + right) / 2 - 24 &&
                                             mid < (left + right) / 2 + 24))) continue;
        cat_int(cat(key, kit_note_name(n, KIT_NAMES_LETTERS)), kit_octave(n));
        if (mid < 5) mid = 5;
        if (mid > 215) mid = 215;
        kit_text(10 + mid, 217, key, KIT_FONT_TINY, KIT_ALIGN_CENTER, i == selected ? FG : MUTED);
    }
}

static void sm_wave(int32_t from, int32_t to, int y, int h, kit_color_t col)
{
    int x;
    sm_cache_wave(from, to);
    for (x = 0; x < 220; x++) { int v = sm_peaks[x] * (h / 2) / 255; if (v < 1) v = 1; kit_rect(10 + x, y + h / 2 - v, 1, 2 * v, col); }
}
static void draw_take_strip(int top, int st, kit_color_t col)   /* #102: while a take holds the screen's first rows,
                                                                   the rows below: the input now, then the take as it comes in */
{
    int x, h = KIT_H - top, mid = top + h / 2, lvl = kit_input_level(0);
    kit_rect(0, top, KIT_W, h, DE_BG);
    if (st == KIT_TAKE_ENDING) { kit_text(KIT_W / 2, top, "SAVING", KIT_FONT_TINY, KIT_ALIGN_CENTER, col); return; }   /* D-203 */
    if (st == KIT_TAKE_RECORDING || st == KIT_TAKE_DONE || st == KIT_TAKE_ENDING) {
        for (x = 0; x <= sm_rcol && x < 220; x++) { int v = sm_rpk[x] * (h / 2) / 255; if (v < 1) v = 1; kit_rect(10 + x, mid - v, 1, 2 * v, col); }
        kit_rect(10 + (sm_rcol < 219 ? sm_rcol : 219), top, 1, h, DE_INK);   /* where it is: 10 s across */
    } else {                                    /* waiting for sound: the input's level */
        x = lvl * 220 / 32767;
        kit_rect(10, mid - 1, x < 2 ? 2 : x, 3, KIT_RGB(60, 207, 122));
    }
}
static int fx_dial_up;                          /* soundfx.c */
static int sm_quiet(void)                       /* the input plays, and its last 3 s never reached -12 dBFS (an ending's fade is no fault) */
{
    uint32_t now = kit_ms();
    return sm_in_at && now - sm_in_at < 1500u && (!sm_ok_at || now - sm_ok_at > 3000u);
}
static void draw_sampler(void)
{
    static const char *const LB[2][4] = { { "IN LEVEL", "START", "FIT", "FROM" }, { "START", "END", "ZOOM", "SLICES" } };
    static const char *const PUTLB[4] = { "", "", "", "PUT" };
    kit_color_t col = sm_page == SMP_TAKE ? KIT_RGB(239, 91, 91) : KIT_RGB(255, 158, 203);
    char val[4][12], s[32];
    int i, pct[4] = { 0, 0, 0, 0 }, on[4] = { 0, 1, 1, 0 }, st = kit_take_state();
    if (os_on) { draw_one_sound(); return; }
    if (kit_screen_top()) { draw_take_strip(kit_screen_top(), st, col); return; }   /* #102: the take holds the rest */
    kit_clear(DE_BG);
    kit_text(6, 4, "SAMPLE", KIT_FONT_SMALL, KIT_ALIGN_LEFT, DE_INK);
    kit_text(234, 7, sm_page == SMP_TAKE ? "TAKE" : sm_put ? "CHOP: PUT" : "CHOP", KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, col);
    for (i = 0; i < 2; i++) kit_rect(6 + 114 * i, 25, 110, 3, i == sm_page ? col : DE_GRID);
    /* A take keeps this picture and draws its wave in the rows at the bottom: the knobs sit above them (R-1153) */
    fx_dial_up = sm_page == SMP_TAKE && (sm_arming || st == KIT_TAKE_ARMED || st == KIT_TAKE_RECORDING) ? 12 : 0;
    kit_rect_outline(4, 34, 232, 120 - fx_dial_up, 1, DE_GRID);
    for (i = 0; i < 4; i++) val[i][0] = 0;
    if (sm_page == SMP_TAKE) {
        int lvl, pk, x;
        lvl = kit_input_level(&pk);
        if (sm_arming) { cat(cat(s, sm.onsound == 2 && kit_seq_playing() ? "NEXT BAR" : sm.onsound == 1 && !sm_from ? "ON SOUND" : "RECORDING"), ". REC: stop"); sm_arm_shown = 1; }   /* kept while it records */   /* #102: stays while it records */
        else if (st == KIT_TAKE_RECORDING) s[0] = 0;
        else cat(s, sm.len ? "REC: A NEW TAKE" : "REC: RECORD");
        if (st == KIT_TAKE_RECORDING) {         /* the seconds, to a tenth */
            int ds = kit_take_samples() / 2205;
            char *q = cat_int(s, ds / 10); q = cat(q, "."); q = cat_int(q, ds % 10); cat(q, " s");
        }
        kit_text(10, 40, s, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, sm_arming || st == KIT_TAKE_ARMED || st == KIT_TAKE_RECORDING ? col : DE_DIM);
        if (sm.len && sm_root == -2) {          /* the take's note, when it has one pitch (R-441): its first second, once */
            kit_ima_t st0;
            st0.pred = 0; st0.idx = 0;
            sm_analyse(KIT_SMP_SAMPLE, 0, (int)sm.len, st0, &sm_root, &sm_key, &sm_bpm);
            dr_an.slot = -1;                    /* EDIT SOUND looks again (R-445) */
        }
        kit_rect(10, 62, 220, 8, DE_GRID);       /* the input's meter: level, peak, marks at -6 and -1 dBFS (R-406) */
        x = lvl * 220 / 32767;
        kit_rect(10, 62, x < 2 ? 2 : x, 8, pk > 29204 ? col : KIT_RGB(60, 207, 122));
        kit_rect(10 + 110, 59, 1, 14, DE_INK);
        kit_rect(10 + 196, 59, 1, 14, DE_INK);
        kit_rect(10 + pk * 220 / 32767 - 1, 60, 2, 12, pk > 29204 ? col : DE_INK);
        if (sm.len && sm_root >= 0 && st != KIT_TAKE_ARMED && st != KIT_TAKE_RECORDING && !sm_arming) {   /* R-441 */
            int n = (sm_root + 50) / 100, c = sm_root - n * 100;
            char *q = sm_pc(cat(s, "NOTE "), -1 - ((n % 12) + 12) % 12);
            q = cat_int(q, kit_octave(n));
            if (c) { q = cat(q, c > 0 ? " +" : " "); q = cat(cat_int(q, c), "c"); }
            cat(q, " (found)");                     /* as the lab: NOTE A3 +1c (found) */
            kit_text(10, 74, s, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, KIT_RGB(60, 207, 122));
        } else if (sm.len && sm_root == -1 && st != KIT_TAKE_ARMED && st != KIT_TAKE_RECORDING && !sm_arming) {
            char *q = s;                        /* R-442, R-443: the key and tempo it found, as the lab */
            if (sm_key >= 0) {
                q = sm_pc(cat(q, "KEY "), sm_key);
                if (sm_bpm) cat(cat_int(cat(q, ", "), sm_bpm), " BPM");
                kit_text(230, 40, "SELECT: song key", KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, DE_DIM);   /* R-444 */
            } else if (sm_bpm) cat(cat_int(cat(cat_int(q, sm_bpm), " BPM (found), K3 FIT to "), song.bpm), "");   /* as the lab */
            else cat(q, "no clear note or key");
            kit_text(10, 74, s, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, sm_key >= 0 || sm_bpm ? KIT_RGB(60, 207, 122) : DE_DIM);
        }
        if (sm_hold > 29204 || sm_quiet())      /* as the lab: the level to aim for, while something plays (#98, R-1152) */
            kit_text(230, 74, sm_hold > 29204 ? "too loud" : "too quiet", KIT_FONT_XSMALL, KIT_ALIGN_RIGHT,
                     sm_hold > 29204 ? col : KIT_RGB(240, 168, 60));
        if (st == KIT_TAKE_RECORDING) {         /* the wave as it comes in, as the lab (#98) */
            int x;
            for (x = 0; x <= sm_rcol && x < 220; x++) { int v = sm_rpk[x] * 33 / 255; if (v < 1) v = 1; kit_rect(10 + x, 82 + 33 - v, 1, 2 * v, col); }
        } else if (sm.len) sm_wave(0, sm.len, 82, 66, DE_INK);
        {                                       /* dimmed with FROM Doinua: IN LEVEL is the input's */
            char *q = val[0];
            if (usb_set.lvl > 0) q = cat(q, "+");
            cat(cat_int(q, usb_set.lvl), " dB");
            pct[0] = (usb_set.lvl + 12) * 100 / 36;
        }
        cat(val[1], SM_START[SM_STI]);
        pct[1] = SM_STI * 50;
        cat(val[3], sm_from ? "Doinua" : "USB in"); pct[3] = sm_from * 100;   /* R-935 */
        cat(val[2], SM_FIT[sm_fit]); pct[2] = sm_fit * 50;
        on[0] = !sm_from; on[1] = 1; on[2] = sm_fit > 0; on[3] = 1;
        if (sm_askkey) {                        /* R-444, as the lab: the song's key now, the take's, PLAY or HOME */
            int t, m;
            char *q;
            kit_round_rect(15, 79, 210, 92, 9, col);
            kit_round_rect(16, 80, 208, 90, 8, KIT_RGB(10, 13, 19));
            t = pads[track].tonic; m = pads[track].minor;   /* the key the tracks use now */
            sm_pc(cat(s, "The song is in "), ((t % 12) + 12) % 12 + 12 * m);
            kit_text(120, 92, s, KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
            q = cat(sm_pc(cat(s, "Song key -> "), sm_key), "?");
            kit_text(120, 114, s, KIT_FONT_SMALL, KIT_ALIGN_CENTER, DE_INK);
            kit_text(120, 146, "PLAY: yes, HOME: no", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
            (void)q;
        }
        if (sm_ask) {
            kit_round_rect(14, 80, 212, 60, 8, KIT_RGB(90, 30, 34));
            kit_text(120, 92, "Replace SAMPLE?", KIT_FONT_SMALL, KIT_ALIGN_CENTER, DE_INK);
            kit_text(120, 118, "REC: yes   any other: no", KIT_FONT_TINY, KIT_ALIGN_CENTER, DE_INK);
        }
    } else if (!sm.len) {
        kit_text(120, 88, "No take yet: LFO for TAKE", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
        on[1] = on[2] = 0;
    } else {
        int32_t f, t2;
        int wh = 108;               /* PUT: the wave above the keys, as the lab (#98) */
        sm_view(&f, &t2);
        {   /* the slice chosen, lit; the wave; each slice's line and number */
            int32_t a = sm.st[sm.cur], b = sm_end(sm.cur);
            int xa = 10 + (int)((a - f) / ((t2 - f) / 220 + 1)), xb = 10 + (int)((b - f) / ((t2 - f) / 220 + 1));
            if (xa < 10) xa = 10;
            if (xb > 230) xb = 230;
            if (xb > xa) kit_rect(xa, 38, xb - xa, wh + 4, sm_put ? KIT_RGB(80, 30, 34) : KIT_RGB(60, 34, 56));
        }
        sm_wave(f, t2, 40, wh, col);
        for (i = 0; i < sm.n; i++) {
            int32_t a = sm.st[i];
            int xx;
            if (a < f || a > t2) continue;
            xx = 10 + (int)((a - f) / ((t2 - f) / 220 + 1));
            kit_rect(xx, 38, 1, wh + 4, i == sm.cur ? DE_INK : DE_DIM);
            { char nb[4]; cat_int(nb, i + 1); kit_text(xx + 2, 38, nb, KIT_FONT_TINY, KIT_ALIGN_LEFT, i == sm.cur ? DE_INK : DE_DIM); }
        }
        if (sm_put) {                           /* as the lab (#98): what goes, the keys, the key shown or stored (R-420) */
            int k = sm_put_done >= 0 ? sm_put_done : sm_put_key, note = KIT_DRUM_LO + (k < 0 ? 0 : k), gr = sm_put_each == SM_PUT_GRAIN, one = sm_put_each == SM_PUT_KIT;
            char *q;
            q = sm_put_each == 1 ? cat(cat_int(cat(s, "ALL "), sm.n), " SLICES -> ") : cat(cat_int(cat(s, "SLICE "), sm.cur + 1), " -> ");
            if (k >= 0) { q = cat_int(cat(q, kit_note_name(note, KIT_NAMES_LETTERS)), kit_octave(note)); if (k < 12) cat(cat(q, " "), DR_ROLE[k]); }
            if (one) cat(s, "12 sounds from this");
            if (k >= 0 && !sm_askbeat && !sm_askclear && !sm_msg_until) {   /* the owner (#98): the pop-up only once a key is pressed; one pop-up at a time */
                kit_round_rect(20, 104, 200, 44, 8, gr ? SM_GOLD : col);
                kit_round_rect(21, 105, 198, 42, 7, DE_BG);
                kit_text(120, 110, s, KIT_FONT_SMALL, KIT_ALIGN_CENTER, DE_INK);
                q = s;
                if (sm_put_done >= 0) { q = cat_int(cat(cat(q, "Stored on "), kit_note_name(note, KIT_NAMES_LETTERS)), kit_octave(note)); if (gr) cat(q, " for Grain"); }
                else if (one) cat(q, "Press a key again to make them");
                else cat(cat_int(cat(cat(q, "Press "), kit_note_name(note, KIT_NAMES_LETTERS)), kit_octave(note)), " again to store");
                kit_text(120, 131, s, KIT_FONT_XSMALL, KIT_ALIGN_CENTER, sm_put_done >= 0 ? KIT_RGB(60, 207, 122) : DE_DIM);
            }
            q = sm_put_each == 1 ? cat(cat_int(cat(s, "ALL "), sm.n), " SLICES") : cat(cat_int(cat(s, "SLICE "), sm.cur + 1), gr ? ": press G5" : one ? ": a whole kit" : ": press a key");
            kit_text(10, 158, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, DE_INK);
            cat(cat(s, " - PUT: "), SM_PUT_NAME[sm_put_each]);
            kit_text(230, 158, s, KIT_FONT_TINY, KIT_ALIGN_RIGHT, gr ? SM_GOLD : DE_DIM);
            i = 230 - kit_text_width(s, KIT_FONT_TINY);
            cat_int(cat(s, "MY KIT "), sm_put_to);
            kit_text(i, 158, s, KIT_FONT_TINY, KIT_ALIGN_RIGHT, DE_INK);   /* where it goes, lit: PRESETS picks it (R-1057) */
            sm_keys(172, 64, one ? 0 : k, one ? 12 : sm_put_each == 1 ? sm.n : 1);
            if (gr) sm_gold_key(172, 64);
        }
        {
            int32_t a = sm.st[sm.cur], b = sm_end(sm.cur), ds;
            char *q;
            ds = a / 2205; q = cat_int(val[0], ds / 10); q = cat(q, "."); cat(cat_int(q, ds % 10), " s");
            ds = b / 2205; q = cat_int(val[1], ds / 10); q = cat(q, "."); cat(cat_int(q, ds % 10), " s");
            pct[0] = (int)(a / (sm.len / 100 + 1)); pct[1] = (int)(b / (sm.len / 100 + 1));
        }
        cat_int(cat(val[2], "x"), 1 << sm.zoom); pct[2] = sm.zoom * 20;
        cat(val[3], SM_NAMES[sm.mode]); pct[3] = sm.mode * 100 / 6; on[3] = 1;
        if (sm_put) {
            val[3][0] = 0; cat(val[3], SM_PUT_NAME[sm_put_each]); pct[3] = sm_put_each * 100 / SM_PUT_LAST;
        }
        on[0] = 1;
    }
    for (i = 0; i < 4 && !(sm_put && sm_page == SMP_CHOP && sm.len); i++) {   /* PUT: the keys instead (#98) */
        const char *lb = sm_put && sm_page == SMP_CHOP && PUTLB[i][0] ? PUTLB[i] : LB[sm_page][i];
        if (lb[0]) fx_dial(30 + i * 60, lb, val[i], pct[i], on[i] ? DE_KNOB_COL[i] : DE_DIM);
    }
    fx_dial_up = 0;
    if (sm_askclear) {                          /* #129: as the beat's question */
        kit_round_rect(15, 39, 210, 98, 9, col);
        kit_round_rect(16, 40, 208, 96, 8, KIT_RGB(10, 13, 19));
        kit_text(120, 52, sm_askclear > DR_NMY ? "It has sounds of yours" : sm_askclear == 1 ? "MY KIT 1 is full" : "MY KIT 2 is full", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
        kit_text(120, 76, sm_askclear > DR_NMY ? "Replace its 12 keys?" : "Clear its samples?", KIT_FONT_SMALL, KIT_ALIGN_CENTER, DE_INK);
        kit_text(120, 96, sm_askclear > DR_NMY ? "F3 to E4; the others stay" : "Its keys get their kit sounds", KIT_FONT_TINY, KIT_ALIGN_CENTER, DE_DIM);
        kit_text(120, 116, "PLAY: yes, HOME: no", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
    }
    if (sm_askbeat) {                           /* R-447, as the lab: the take's tempo to the song's, PLAY or HOME */
        char *q;
        kit_round_rect(15, 39, 210, 98, 9, col);
        kit_round_rect(16, 40, 208, 96, 8, KIT_RGB(10, 13, 19));
        q = cat(cat_int(s, sm_bpm), " BPM -> "); cat(cat_int(q, song.bpm), " BPM");
        kit_text(120, 52, s, KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
        kit_text(120, 76, "Write the loop as a beat?", KIT_FONT_SMALL, KIT_ALIGN_CENTER, DE_INK);
        kit_text(120, 108, "PLAY: yes, HOME: no", KIT_FONT_XSMALL, KIT_ALIGN_CENTER, DE_DIM);
    }
    if (!sm_msg_until && !sm_put && sm_page == SMP_CHOP && sm.len && sm.mode == 6) {
        kit_round_rect(51, 132, 138, 18, 9, col);
        kit_round_rect(52, 133, 136, 16, 8, DE_BG);
        kit_text(120, 136, "PRESETS: cut it again", KIT_FONT_TINY, KIT_ALIGN_CENTER, DE_INK);
    }
    if (sm_msg_until) {
        int w = kit_text_width(sm_msg, KIT_FONT_TINY) + 40;
        kit_round_rect(120 - w / 2, 136, w, 18, 9, col);
        kit_round_rect(121 - w / 2, 137, w - 2, 16, 8, DE_BG);
        kit_text(120, 140, sm_msg, KIT_FONT_TINY, KIT_ALIGN_CENTER, DE_INK);
    }
}
