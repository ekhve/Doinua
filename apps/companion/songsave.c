/* SPDX-License-Identifier: GPL-3.0-only */
/* The song kept over power-off (ST-89, R-297, D-085): the sequences' notes, tempo, length and key, the song's order,
 * each track's sound, level, GRID and FEEL, the drums' pads, MY KIT 1-3, and each track's page settings, in fm1kit's bank
 * (kit_bank_*, API 112, #465). Two kinds of pieces, and only the changed ones are written:
 *
 *   0..95       a sequence's track (sequence * 6 + track): its notes, packed (kit_notes_pack); a sequence is one batch
 *   SG_REST..   everything else, one stream cut into pieces of KIT_BANK_PIECE, one batch
 *
 * The stream is tagged chunks, so a chunk the next firmware lays out differently is left out (its
 * defaults stay) and the notes, the precious part, always come back.
 *
 *   "FMSG" | version | chunks: tag (1) | length (2, little-endian) | data
 *
 * Kept while the producer mode shows: twice a second each piece's sum is made; when they have stayed the same for 3 s, the
 * song is stopped and nothing is held, the changed pieces go to the bank, a batch a frame, at least 10 s after the last
 * time. So a song is kept a few seconds after STOP; while it plays, it waits. The firmwares before API 112 kept the whole song as
 * one stream, its notes in chunks (SG_SEQ, 6 bytes a note): read, and kept anew as pieces at the next change. */
#define SG_VERSION 1
enum { SG_SEQ = 1, SG_ORDER, SG_TRACKS, SG_PADS, SG_MANS, SG_BASSES, SG_MELS, SG_DRPADS, SG_DRTRACKS, SG_CHORDS, SG_PAGES, SG_ARPS, SG_MYKITS, SG_DRMY, SG_DRFX, SG_USB, SG_SMP, SG_ENV, SG_MIX, SG_SPK, SG_DRFEEL, SG_SAMPLE_EDIT, SG_MOTION, SG_LOOP, SG_GRAIN, SG_CHAIN, SG_WIDTH, SG_KEYS, SG_SOUNDS, SG_HEADS, SG_SHUF };
/* Six tracks (#166, D-302): every chunk keeps tracks 1-4 exactly as before, so an older firmware and Learn read the
 * song as they always did; tracks 5 and 6 go in the same chunk's tag | SG_X, which they leave out (an unknown tag). */
#define SG_X 0x80
#define SG_T4 4                                 /* the tracks the old chunks hold */
static void mo_save(int ext);
static void mo_load(const uint8_t *d, int len, int ext);
static void mo_clear_all(void);
static void sg_copy(void *o, int size, const uint8_t *d, int len);
#define SG_TRK 6                                /* tracks a sequence in the bank, whatever the firmware has (D-302) */
#define SG_REST (KIT_NSEQS * SG_TRK)
#define SG_NREST 24
#define SG_NID (SG_REST + SG_NREST)
#define SG_BUF 4800                             /* the longest chunk read whole: an older song's drum keys, 4,752 B */
static uint8_t sg_buf[SG_BUF] KIT_BIG;          /* a chunk read, or a piece being made (and, after it, the one kept) */
static uint32_t sg_sum[SG_NID] KIT_BIG;         /* each piece as it was at the last look, */
static uint16_t sg_plen[SG_NID] KIT_BIG;        /* its length in the bank, */
static uint8_t sg_todo[SG_NID] KIT_BIG;         /* and whether it has changed since it was put there */
static uint32_t sg_now[SG_NREST] KIT_BIG;       /* the stream's pieces' sums, being made */
static int sg_over;
static uint32_t sg_at, sg_changed, sg_wrote;    /* the last look, change and write (ms) */
static uint8_t sg_waits, sg_flushing, sg_written;
static int sg_rc;                               /* the last write: 0 or KIT_BANK_ERR_* */
static int sg_notes_only;                      /* NEW SONG's undo: only the notes and the order are read */
static int sg_loaded;                           /* the song came back at power-on (for the log and the tests) */

/* the stream is made as often as needed and never held whole: sg_want -1: only its length and its pieces' sums (FNV-1a);
 * else that piece, into sg_buf */
static int sg_n, sg_want;
static int sg_used;                              /* of the stream: the motion, changed keys and sounds */
static void sg_poke(int at, int v) { if (at / KIT_BANK_PIECE == sg_want) sg_buf[at % KIT_BANK_PIECE] = (uint8_t)v; }
static void sg_u8(int v)
{
    int p = sg_n / KIT_BANK_PIECE;
    if (p >= SG_NREST) { sg_over = 1; return; }
    if (sg_want < 0) {
        uint32_t *h = &sg_now[p];
        if (sg_n % KIT_BANK_PIECE == 0) *h = 2166136261u;
        *h = (*h ^ (uint8_t)v) * 16777619u;
    } else sg_poke(sg_n, v);
    sg_n++;
}
static void sg_u16(int v) { sg_u8(v & 0xFF); sg_u8((v >> 8) & 0xFF); }
static int sg_open(int tag) { sg_u8(tag); sg_u16(0); return sg_n; }   /* the chunk's start (never 0: after the magic) */
static void sg_close(int start)                 /* its length, written back */
{
    int n = sg_n - start;
    if (sg_want < 0) sg_now[(start - 2) / KIT_BANK_PIECE] ^= (uint32_t)n * 2654435769u;
    sg_poke(start - 2, n); sg_poke(start - 1, n >> 8);
}
/* the song as it is kept: n bytes from `off` of the stream (the pieces, or an older firmware's record); how many there were */
static int sg_old;                              /* 1: an older firmware's */
static int sg_read(int off, uint8_t *d, int n)
{
    static uint8_t pc[KIT_BANK_PIECE] KIT_BIG;
    int got = 0;
    if (sg_old) return kit_bank_old(off, d, n);
    while (got < n) {
        int k = (off + got) / KIT_BANK_PIECE, in = (off + got) % KIT_BANK_PIECE, len = k < SG_NREST ? kit_bank_get(SG_REST + k, pc, (int)sizeof pc) : 0;
        if (in >= len) break;
        while (in < len && got < n) d[got++] = pc[in++];
    }
    return got;
}
static void sg_raw(int tag, const void *v, int n)
{
    const uint8_t *s = v;
    int c = sg_open(tag);
    int i;
    for (i = 0; i < n; i++) sg_u8(s[i]);
    sg_close(c);
}

/* D-271: leave both legacy chunks byte-compatible. Only keys with edits
 * cost extra song space, in a separate index + 12 byte record. */
#define SG_PAD_BYTES 44
static dr_pad_t *sg_key(int bank, int pad)
{
    return bank < KIT_NTRACKS ? &dr_pads[bank][pad] : &dr_mykit[bank-KIT_NTRACKS].pads[pad];
}
static void sg_raw_t(int tag, const void *v, int size)   /* a per-track array: tracks 1-4, then 5 and 6 (D-302) */
{
    int one = size / KIT_NTRACKS;
    sg_raw(tag, v, one * SG_T4);
    if (KIT_NTRACKS > SG_T4) sg_raw(tag | SG_X, (const uint8_t *)v + one * SG_T4, one * (KIT_NTRACKS - SG_T4));
}
/* a sample edit's key, numbered as older songs did: drums tracks 1-4, MY KIT 1-3, then tracks 5 and 6 (D-302) */
static dr_pad_t *sg_ekey(int e)
{
    int b = e / KIT_DRUM_PADS, p = e % KIT_DRUM_PADS;
    return b < SG_T4 ? &dr_pads[b][p] : b < SG_T4 + DR_NMY ? &dr_mykit[b - SG_T4].pads[p] : &dr_pads[b - DR_NMY][p];
}
/* The drum keys (D-480, #464): only those that differ from an untouched key, and of those only the bytes that differ:
 * | 0x80 | a MY KIT's number, or the track | the key | a bit a byte, SG_KEY_MASK bytes | the bytes |. A MY KIT has a head
 * first, | 0x80 | its number | 0xFF | its base kit |, which says that it is used. (Written whole, 44 B a key, they took 10.7 KB
 * of the 16 KB; songs kept that way still load: SG_DRPADS, SG_MYKITS.) */
#define SG_KEY_MASK ((SG_PAD_BYTES + 7) / 8)
static void sg_key_flat(dr_pad_t *d, int my, int p)   /* the key it is compared with */
{
    uint8_t *b = (uint8_t *)d;
    int k;
    for (k = 0; k < (int)sizeof *d; k++) b[k] = 0;
    d->src = (int8_t)p;
    dr_reset(d, p);
    d->kit = (int8_t)(my >= 0 ? dr_mykit[my].base : -1);
}
static void sg_keys(void)
{
    int b, p, k, c = sg_open(SG_KEYS);
    for (b = 0; b < KIT_NTRACKS + DR_NMY; b++) {
        int my = b - KIT_NTRACKS, who = my >= 0 ? 0x80 | my : b;
        if (my >= 0) {
            if (!dr_mykit[my].used) continue;
            sg_u8(who); sg_u8(0xFF); sg_u8(dr_mykit[my].base);
        }
        for (p = 0; p < KIT_DRUM_PADS; p++) {
            const uint8_t *v = (const uint8_t *)sg_key(b, p);
            uint8_t mask[SG_KEY_MASK] = { 0 };
            dr_pad_t flat;
            int any = 0;
            sg_key_flat(&flat, my, p);
            for (k = 0; k < SG_PAD_BYTES; k++)
                if (v[k] != ((const uint8_t *)&flat)[k]) { mask[k >> 3] |= (uint8_t)(1u << (k & 7)); any = 1; }
            if (!any) continue;
            sg_u8(who); sg_u8(p);
            for (k = 0; k < SG_KEY_MASK; k++) sg_u8(mask[k]);
            for (k = 0; k < SG_PAD_BYTES; k++) if (mask[k >> 3] >> (k & 7) & 1) sg_u8(v[k]);
        }
    }
    sg_close(c);
}
static __attribute__((noinline)) void sg_key_fix(dr_pad_t *v)   /* a key as read: older songs' FINE (D-149) and DECAY (D-242) */
{
    if (!dr_is_sample(v) || v->fine < -50 || v->fine > 50) v->fine = 0;
    dr_norm(v);
}
static __attribute__((noinline)) const uint8_t *sg_bank_old(dr_pad_t *v, const uint8_t *d)   /* a bank's keys kept whole (before D-480) */
{
    int q;
    for (q = 0; q < KIT_DRUM_PADS; q++, v++, d += SG_PAD_BYTES) {
        dr_reset(v, q);                         /* (no loop, a flat edit: their own chunks follow) */
        sg_copy(v, SG_PAD_BYTES, d, SG_PAD_BYTES);
        sg_key_fix(v);
    }
    return d;
}
static void sg_keys_in(int at, int end)         /* read a key at a time: many keys are longer than sg_buf */
{
    int b, p, k, i;
    for (b = 0; b < KIT_NTRACKS; b++) for (p = 0; p < KIT_DRUM_PADS; p++) sg_key_flat(&dr_pads[b][p], -1, p);
    for (b = 0; b < DR_NMY; b++) dr_mykit[b].used = 0;
    while (end - at >= 3) {
        uint8_t d[2 + SG_KEY_MASK + SG_PAD_BYTES] = { 0 };
        const uint8_t *mask = d + 2;
        int who, key, my;
        dr_pad_t v;
        sg_read(at, d, end - at < (int)sizeof d ? end - at : (int)sizeof d);
        who = d[0]; key = d[1]; my = who & 0x80 ? who & 0x7F : -1;
        if (my >= DR_NMY) return;
        if (key == 0xFF) {                      /* a MY KIT's head: its keys start untouched */
            if (my < 0) return;
            dr_mykit[my].used = 1; dr_mykit[my].base = d[2];
            for (p = 0; p < KIT_DRUM_PADS; p++) sg_key_flat(&dr_mykit[my].pads[p], my, p);
            at += 3;
            continue;
        }
        if (key >= KIT_DRUM_PADS) return;
        sg_key_flat(&v, my, key);
        for (k = 0, i = 2 + SG_KEY_MASK; k < SG_PAD_BYTES; k++) if (mask[k >> 3] >> (k & 7) & 1) ((uint8_t *)&v)[k] = d[i++];
        if (at + i > end) return;
        at += i;
        sg_key_fix(&v);
        if (my >= 0) dr_mykit[my].pads[key] = v;
        else if (who < KIT_NTRACKS) dr_pads[who][key] = v;   /* (Learn: tracks 5 and 6's are left out) */
    }
}

/* The sounds as edited (D-480, R-1074): what Sound Edit, FX and the vocoder changed on a track, as a USER sound keeps it
 * (presetpatch.c): | track | USER slot or 0 | engine | preset | length | bytes |. A track as its preset left it has none, so
 * a song without edits costs nothing and still follows a preset the next firmware improves. */
static inline int preset_patch_capture(int t, preset_record_t *item);
static inline int preset_patch_recall(int t, const preset_record_t *item);
static uint16_t sg_sound_sum[KIT_NTRACKS];      /* each track's sound when it was picked: another sum is an edit */
static int sg_sounds_at, sg_sounds_len;         /* where the chunk is in the stream, for song_restore; 0: none */
static int sg_sound_get(int t, preset_record_t *r) { return !snd_lacks(t) && preset_patch_capture(t, r); }
static uint16_t sg_sum_of(const preset_record_t *r)
{
    uint32_t h = 2166136261u;
    int i;
    h = (h ^ r->engine) * 16777619u; h = (h ^ r->base) * 16777619u;
    for (i = 0; i < r->data_len; i++) h = (h ^ r->data[i]) * 16777619u;
    return (uint16_t)(h ^ h >> 16);
}
static void sg_sound_picked(int t)              /* pick_sound: the sound as its preset has it */
{
    preset_record_t r;
    sg_sound_sum[t] = sg_sound_get(t, &r) ? sg_sum_of(&r) : 0;
}
static void sg_sounds(void)
{
    int t, i, c = 0;
    for (t = 0; t < KIT_NTRACKS; t++) {
        preset_record_t r;
        if (!sg_sound_get(t, &r) || (!preset_track_slot[t] && sg_sum_of(&r) == sg_sound_sum[t])) continue;
        if (!c) c = sg_open(SG_SOUNDS);
        sg_u8(t); sg_u8(preset_track_slot[t]); sg_u8(r.engine); sg_u8(r.base); sg_u8(r.data_len);
        for (i = 0; i < r.data_len; i++) sg_u8(r.data[i]);
    }
    if (c) sg_close(c);
}
static void sg_sounds_restore(void)             /* after the presets are picked, before MIX */
{
    const uint8_t *d = sg_buf, *de = d + sg_sounds_len;
    int i;
    if (!sg_sounds_at || sg_sounds_len > SG_BUF || sg_read(sg_sounds_at, sg_buf, sg_sounds_len) != sg_sounds_len) return;
    while (de - d >= 5 && de - d >= 5 + d[4]) {
        int t = d[0], slot = d[1];
        preset_record_t r = {0}, user;
        r.engine = d[2]; r.base = d[3]; r.data_len = d[4];
        if (r.data_len <= PRESET_DATA_MAX && t < KIT_NTRACKS && !snd_lacks(t) &&
            r.engine == kit_track_engine(t) && r.base == kit_track_preset(t)) {   /* else: this build plays another sound there */
            for (i = 0; i < r.data_len; i++) r.data[i] = d[5 + i];
            if (preset_patch_recall(t, &r) && slot &&
                companion_preset_find(sizeof set, slot, &user) == PRESET_VALID && user.engine == r.engine && user.base == r.base)
                preset_track_slot[t] = (uint8_t)slot;
        }
        d += 5 + d[4];
    }
    sg_sounds_at = 0;
}
static void sg_edits(void)
{
    static const kit_sample_edit_t flat = KIT_SAMPLE_DEFAULT;
    int start = 0;
    int e, k;
    for (e = 0; e < (KIT_NTRACKS + DR_NMY) * KIT_DRUM_PADS; e++) {
        {
            const dr_pad_t *key = sg_ekey(e);
            const uint8_t *bytes = (const uint8_t *)&key->edit;
            if (!dr_is_sample(key)) continue;
            for (k = 0; k < 12 && bytes[k] == ((const uint8_t *)&flat)[k]; k++) {}
            if (k == 12) continue;
            if (!start) start = sg_open(SG_SAMPLE_EDIT);
            sg_u8(e);
            for (k = 0; k < 12; k++) sg_u8(bytes[k]);
        }
    }
    if (start) sg_close(start);
}
/* SG_CHORDS' eight a track, in the order songs keep them (0: ph_lock, a byte) */
static int *const SG_CHORD_SET[8] = { play_helps, play_prog, 0, play_feel, play_trans, play_colour, man_arps, lights_offs };
/* the chunks that are a variable as it lies in memory: an array a track (tracks: 1-4, then 5 and 6 in tag | SG_X), or whole.
 * The pages' settings (ST-89), each track's ARP (ST-77), the kit, its feel kept over a kit change (#117) and its FX (ST-97),
 * ENV's key and note (ST-100, R-440); GLO USB AUDIO (ST-98) and its SPEAKER (#63), the take and its slices (ST-99, R-451),
 * each track's Grain sample (D-303) */
static const struct { void *at; uint16_t size; uint8_t tag, tracks; } SG_PLAIN[] = {
    { pads, sizeof pads, SG_PADS, 1 },
    { mans, sizeof mans, SG_MANS, 1 },
    { basses, sizeof basses, SG_BASSES, 1 },
    { mels, sizeof mels, SG_MELS, 1 },
    { drt, sizeof drt, SG_DRTRACKS, 1 },
#if FM1_FEAT_SHUFFLE
    { sh, sizeof sh, SG_SHUF, 0 },
#endif
    { pages, sizeof pages, SG_PAGES, 1 },
    { arps, sizeof arps, SG_ARPS, 1 },
    { dr_my, sizeof dr_my, SG_DRMY, 1 },
    { dr_feelg, sizeof dr_feelg, SG_DRFEEL, 1 },
    { dr_kfx, sizeof dr_kfx, SG_DRFX, 1 },
    { ev_t, sizeof ev_t, SG_ENV, 1 },
    { &usb_set, sizeof usb_set, SG_USB, 0 },
    { &usb_spk, sizeof usb_spk, SG_SPK, 0 },
    { &sm, sizeof sm, SG_SMP, 0 },
    { gr_sel, sizeof gr_sel, SG_GRAIN, 0 },
};
#define SG_NPLAIN ((int)(sizeof SG_PLAIN / sizeof SG_PLAIN[0]))
static int sg_plain_of(int tag) { int i = SG_NPLAIN; while (--i >= 0 && SG_PLAIN[i].tag != tag) {} return i; }
static void sg_build(int want)                  /* the stream (sg_want above); its length in sg_n */
{
    int i, t, k;
    int c;
    sg_n = 0;
    sg_want = want;
    sg_over = 0;
    sg_u8('F'); sg_u8('M'); sg_u8('S'); sg_u8('G'); sg_u8(SG_VERSION);
    c = sg_open(SG_HEADS);                      /* the sequences, all but their notes */
    for (i = 0; i < KIT_NSEQS; i++) for (k = 0; k < 6; k++) sg_u8(((const uint8_t *)&seqs[i])[k]);
    sg_close(c);
    sg_used = -sg_n;
    mo_save(0);                                 /* MOTION (#222) */
    if (KIT_NTRACKS > SG_T4) mo_save(1);
    sg_used += sg_n;
    c = sg_open(SG_ORDER);
    sg_u8(cur_seq); sg_u8(sq_nb); sg_u8(sq_cur);
    for (i = 0; i < sq_nb; i++) { sg_u8(sq_blocks[i].seq); sg_u8(sq_blocks[i].reps); }
    sg_close(c);
    for (k = 0; k < (KIT_NTRACKS > SG_T4 ? 2 : 1); k++) {
        c = sg_open(k ? SG_TRACKS | SG_X : SG_TRACKS);
        for (t = k ? SG_T4 : 0; t < (k ? KIT_NTRACKS : SG_T4); t++) {
            int e, p;
            sound_of(snd[t], &e, &p);
            if (snd_lacks(t)) { e = snd_gone[t] >> 8; p = snd_gone[t] & 255; }   /* kept for the build that has it (R-655) */
            sg_u8(e); sg_u8(p); sg_u8(kit_track_level_of(t)); sg_u8(rl_grid[t]); sg_u8(rl_feel[t]);
        }
        sg_close(c);
    }
    for (i = 0; i < SG_NPLAIN; i++) {
        if (SG_PLAIN[i].tracks) sg_raw_t(SG_PLAIN[i].tag, SG_PLAIN[i].at, SG_PLAIN[i].size);
        else sg_raw(SG_PLAIN[i].tag, SG_PLAIN[i].at, SG_PLAIN[i].size);
    }
    i = sg_n;
    sg_keys();                                  /* the drum keys and MY KIT 1-3, kept with the song (R-390, D-127, D-480) */
    sg_used += sg_n - i;
    {
        int v[KIT_NTRACKS * 8];
        for (t = 0; t < KIT_NTRACKS; t++) {
            for (k = 0; k < 8; k++) v[t * 8 + k] = SG_CHORD_SET[k] ? SG_CHORD_SET[k][t] : ph_lock[t];
        }
        sg_raw_t(SG_CHORDS, v, (int)sizeof v);
    }
    { uint8_t cr[CH_REC]; ch_rec(cr); sg_raw(SG_CHAIN, cr, CH_REC); }   /* MIX FX CHAIN: pedals off, DUCK (D-340, R-950) */
    {
        mix_rec_t m;
        mix_record(&m);
        c = sg_open(SG_MIX);                    /* MIX: volumes, sends, CUSTOM; no mutes or solos (ST-102, R-490) */
        for (t = 0; t < SG_T4; t++) sg_u8(m.vol[t]);   /* (the four-track layout, MIX_REC_V2 bytes: D-302) */
        for (t = 0; t < SG_T4; t++) for (k = 0; k < 4; k++) sg_u8(m.sends[t][k]);
        for (k = 0; k < 4; k++) { sg_u8(m.cust[k][0]); sg_u8(m.cust[k][1]); }
        for (t = 0; t < SG_T4; t++) sg_u8(m.pan[t]);
        sg_close(c);
        if (KIT_NTRACKS > SG_T4) {
            c = sg_open(SG_MIX | SG_X);
            for (t = SG_T4; t < KIT_NTRACKS; t++) { sg_u8(m.vol[t]); for (k = 0; k < 4; k++) sg_u8(m.sends[t][k]); sg_u8(m.pan[t]); }
            sg_close(c);
        }
        sg_raw(SG_WIDTH, m.width, KIT_NTRACKS);  /* each track's WIDTH (D-416): a tag older firmwares leave out */
    }
    k = sg_n;
    sg_sounds();
    sg_edits();
    c = 0;
    for (i = 0; i < (KIT_NTRACKS+DR_NMY)*KIT_DRUM_PADS; i++) {
        const dr_pad_t *key = sg_ekey(i);   /* numbered as the sample edits: the same on four and six tracks */
        if (!dr_is_sample(key) || !key->loop.mode) continue;
        if (!c) c = sg_open(SG_LOOP);
        sg_u8(i); sg_u8(key->loop.mode); sg_u8(key->loop.start); sg_u8(key->loop.end); sg_u8(key->loop.fade);
    }
    if (c) sg_close(c);
    sg_used += sg_n - k;
}

static int sg_rd8(const uint8_t **p) { return *(*p)++; }
static int sg_rd16(const uint8_t **p) { int v = (*p)[0] | (*p)[1] << 8; *p += 2; return v; }
static void sg_copy(void *to, int size, const uint8_t *from, int n)
{
    uint8_t *d = to;
    int i;
    if (n != size) return;                      /* laid out differently by another firmware: the defaults stay */
    for (i = 0; i < n; i++) d[i] = from[i];
}

static void sg_copy_t(void *to, int size, int tag, const uint8_t *from, int n)   /* a per-track array (D-302) */
{
    int one = size / KIT_NTRACKS;
    if (!(tag & SG_X)) sg_copy(to, one * SG_T4, from, n);
    else if (KIT_NTRACKS > SG_T4) sg_copy((uint8_t *)to + one * SG_T4, one * (KIT_NTRACKS - SG_T4), from, n);
}
static int sg_notes_in(kit_song_t *s, int t0, int t1, const uint8_t *q, const uint8_t *de)   /* tracks t0..t1-1's notes */
{
    int t, k, cnt[KIT_NTRACKS], tot = 0;
    for (t = t0; t < t1; t++) { cnt[t] = sg_rd8(&q); if (cnt[t] > KIT_SONG_MAX_NOTES) cnt[t] = 0; tot += cnt[t]; }
    for (t = t0; t < t1; t++) s->count[t] = 0;
    if (q + tot * 6 > de) return 0;
    for (t = t0; t < t1; t++) {
        if (kit_song_resize(s, t, cnt[t])) { q += cnt[t] * 6; continue; }   /* more than the sequence holds: left out */
        for (k = 0; k < cnt[t]; k++) {
            kit_song_note_t *v = &kit_song_notes(s, t)[k];
            v->start = (uint16_t)sg_rd16(&q); v->len = (uint16_t)sg_rd16(&q); v->note = (uint8_t)sg_rd8(&q); v->vel = (uint8_t)sg_rd8(&q);
        }
    }
    return 1;
}
static void sg_track_in(int t, const uint8_t **q)   /* a track's sound, level, GRID and FEEL */
{
    int e = sg_rd8(q), pr = sg_rd8(q), lv = sg_rd8(q), g = sg_rd8(q), f = sg_rd8(q);
    snd_gone[t] = 0;
    if (e < kit_engine_count() && (pr < kit_preset_count(e) || pr == kit_init_preset(e))) {
        if (engine_on(e)) snd[t] = sound_index(e, pr);
        else { snd[t] = SND_LACKS; snd_gone[t] = (uint16_t)(e << 8 | pr); }   /* a Basic sound instead (R-656) */
    }
    kit_track_level(t, lv);
    if (g < RL_NGRIDS) rl_grid[t] = (uint8_t)g;
    if (f < RL_NFEELS) rl_feel[t] = (uint8_t)f;
}
static void sg_chords_in(const uint8_t *d, int t0, int len)   /* tracks t0..'s chord pages, as SG_CHORD_SET has them */
{
    int t, k, v[8];
    if (len != (t0 ? KIT_NTRACKS - SG_T4 : SG_T4) * (int)sizeof v) return;
    for (t = t0; len; t++, d += sizeof v, len -= (int)sizeof v) {
        sg_copy(v, (int)sizeof v, d, (int)sizeof v);
        /* HELP must keep the selection restored from either track bank. */
        ph_chosen[t] = 1;
        play_step[t] = v[0] == PH_PADS ? -1 : 0;
        ph_source[t] = ph_now_on[t] = ph_pad_oct[t] = 0;
        ph_lock[t] = v[2];
        for (k = 0; k < 8; k++) if (SG_CHORD_SET[k]) SG_CHORD_SET[k][t] = v[k];
    }
}

static void sg_notes_of(int i)                  /* sequence i's notes, from its pieces */
{
    static kit_song_note_t v[KIT_SONG_MAX_NOTES] KIT_BIG;
    kit_song_t *s = &seqs[i];
    int t, k, n;
    for (t = 0; t < KIT_NTRACKS; t++) s->count[t] = 0;
    for (t = 0; t < KIT_NTRACKS; t++) {
        n = kit_bank_get(i * SG_TRK + t, sg_buf, KIT_BANK_PIECE);
        if (n > 0) n = kit_notes_unpack(sg_buf, n, v);
        if (n > 0 && !kit_song_resize(s, t, n)) for (k = 0; k < n; k++) kit_song_notes(s, t)[k] = v[k];
    }
}
static int sg_parse_(void)
{
    uint8_t *b = sg_buf;
    int t, i, at = 5;
    if (sg_read(0, b, 5) != 5 || b[0] != 'F' || b[1] != 'M' || b[2] != 'S' || b[3] != 'G' || b[4] != SG_VERSION)
        return 0;
    if (!sg_notes_only) for (t = 0; t < (int)sizeof gr_sel; t++) gr_sel[t] = 0;   /* a song without them: the sounds' own */
    if (!sg_notes_only) ch_reset();             /* a song without FX CHAIN: nothing off, no DUCK */
    while (sg_read(at, b, 3) == 3) {
        int tag = b[0], len = b[1] | b[2] << 8;
        const uint8_t *d = b, *q = d, *de = d + len;
        if (tag == SG_KEYS) { if (!sg_notes_only) sg_keys_in(at + 3, at + 3 + len); goto next; }
        if (len > SG_BUF) goto next;
        if (sg_read(at + 3, b, len) != len) break;
        if (sg_notes_only && (tag & ~SG_X) != SG_SEQ && tag != SG_HEADS && tag != SG_ORDER && (tag & ~SG_X) != SG_MOTION) goto next;
        if (tag == SG_SEQ && len >= 7 + SG_T4) {
            int i = sg_rd8(&q);
            kit_song_t *s;
            if (i >= KIT_NSEQS) goto next;
            s = &seqs[i];
            s->key_auto = (uint8_t)sg_rd8(&q); s->key_tonic = (uint8_t)sg_rd8(&q); s->key_minor = (uint8_t)sg_rd8(&q);
            s->bpm = (uint8_t)kit_tempo_clamp(sg_rd8(&q));
            s->bars = (uint8_t)sg_rd8(&q);
            if (s->bars < 1 || s->bars > KIT_SONG_MAX_BARS) s->bars = SONG_BARS;
            s->unpitched = (uint8_t)sg_rd8(&q);
            for (t = SG_T4; t < KIT_NTRACKS; t++) s->count[t] = 0;   /* tracks 5 and 6: empty unless their chunk follows */
            sg_notes_in(s, 0, SG_T4, q, de);
        } else if (tag == (SG_SEQ | SG_X) && KIT_NTRACKS > SG_T4 && len >= 1 + KIT_NTRACKS - SG_T4) {
            int i = sg_rd8(&q);
            if (i < KIT_NSEQS) sg_notes_in(&seqs[i], SG_T4, KIT_NTRACKS, q, de);
        } else if (tag == SG_HEADS && len == KIT_NSEQS * 6) {
            for (i = 0; i < KIT_NSEQS; i++, d += 6) {
                kit_song_t *s = &seqs[i];
                for (t = 0; t < 6; t++) ((uint8_t *)s)[t] = d[t];
                s->bpm = (uint8_t)kit_tempo_clamp(s->bpm);
                if (s->bars < 1 || s->bars > KIT_SONG_MAX_BARS) s->bars = SONG_BARS;
            }
        } else if ((tag & ~SG_X) == SG_MOTION) { mo_load(d, len, tag & SG_X);
        } else if (tag == SG_ORDER && len >= 3) {
            int c = sg_rd8(&q), nb = sg_rd8(&q), cur = sg_rd8(&q), i;
            if (nb < 1 || nb > SQ_MAXB || len < 3 + nb * 2) goto next;
            for (i = 0; i < nb; i++) {
                int s = sg_rd8(&q), r = sg_rd8(&q);
                sq_blocks[i].seq = (uint8_t)(s < KIT_NSEQS ? s : 0);
                sq_blocks[i].reps = (uint8_t)(r < 1 ? 1 : r);
            }
            sq_nb = nb;
            sq_cur = cur < nb ? cur : 0;
            cur_seq = c < KIT_NSEQS ? c : 0;
        } else if (tag == SG_TRACKS && len >= SG_T4 * 5) {
            for (t = 0; t < SG_T4; t++) sg_track_in(t, &q);
        } else if (tag == (SG_TRACKS | SG_X) && len >= (KIT_NTRACKS - SG_T4) * 5) {
            for (t = SG_T4; t < KIT_NTRACKS; t++) sg_track_in(t, &q);
        } else if ((i = sg_plain_of(tag & ~SG_X)) >= 0 && (SG_PLAIN[i].tracks || !(tag & SG_X))) {
            if (SG_PLAIN[i].tracks) sg_copy_t(SG_PLAIN[i].at, SG_PLAIN[i].size, tag, d, len);
            else sg_copy(SG_PLAIN[i].at, SG_PLAIN[i].size, d, len);
        } else if (tag == SG_DRPADS && len == SG_T4 * KIT_DRUM_PADS * SG_PAD_BYTES) { for (t = 0; t < SG_T4; t++) d = sg_bank_old(dr_pads[t], d); }
        else if (tag == (SG_DRPADS | SG_X) && KIT_NTRACKS > SG_T4 && len == (KIT_NTRACKS - SG_T4) * KIT_DRUM_PADS * SG_PAD_BYTES)
            { for (t = SG_T4; t < KIT_NTRACKS; t++) d = sg_bank_old(dr_pads[t], d); }
        else if (tag == SG_MYKITS) {            /* MY KIT 1-3 (R-390) */
            int m;
            if (len != DR_NMY * (4 + KIT_DRUM_PADS * SG_PAD_BYTES)) goto next;
            for (m = 0; m < DR_NMY; m++) {
                dr_mykit[m].used = d[0]; dr_mykit[m].base = d[1];
                d = sg_bank_old(dr_mykit[m].pads, d + 4);
            }
        }
        else if (tag == SG_SOUNDS) { sg_sounds_at = at + 3; sg_sounds_len = len; }
        else if (tag == SG_LOOP && len % 5 == 0) {
            for (; d < de; d += 5)
                if (*d < (KIT_NTRACKS+DR_NMY)*KIT_DRUM_PADS && d[1] <= KIT_LOOP_PING &&
                    d[2] < d[3] && d[3] <= 100 && d[4] <= 100)
                    sg_ekey(*d)->loop = (kit_sample_loop_t){d[1],d[2],d[3],d[4]};
        }
        else if (tag == SG_SAMPLE_EDIT && len % 13 == 0) {
            for (; d < de; d += 13) {
                kit_sample_edit_t a;
                if (*d >= (KIT_NTRACKS + DR_NMY) * KIT_DRUM_PADS) continue;   /* (Learn: tracks 5 and 6's keys left out) */
                sg_copy(&a, 12, d+1, 12);
                if (a.type <= 3 && a.cutoff <= 30 && a.resonance <= 100 && a.env >= -100 && a.env <= 100 &&
                    a.low >= -12 && a.low <= 12 && a.mid >= -12 && a.mid <= 12 && a.high >= -12 && a.high <= 12 &&
                    a.freq <= 20 && a.width <= 100 && a.delay >= 5 && a.delay <= 35 && a.detune <= 15 && a.mix <= 100)
                    sg_ekey(*d)->edit = a;
            }
        }
        else if (tag == SG_CHAIN && len == CH_REC && !sg_notes_only) ch_unrec(d);
        else if (tag == SG_WIDTH && len == KIT_NTRACKS && mix_have_loaded) sg_copy(mix_loaded.width, KIT_NTRACKS, d, len);
        else if (tag == SG_MIX && (len == MIX_REC_V2 || len == MIX_REC_V1)) {   /* ST-102's, or with the pans; tracks 1-4 */
            int k;
            if (!mix_have_loaded) mix_record(&mix_loaded);   /* tracks 5 and 6 as they are, unless their chunk follows */
            for (t = 0; t < KIT_NTRACKS; t++) mix_loaded.width[t] = 0;   /* a song from before WIDTH: none */
            for (t = 0; t < SG_T4; t++) { mix_loaded.vol[t] = (int8_t)sg_rd8(&q); mix_loaded.pan[t] = 0; }
            for (t = 0; t < SG_T4; t++) for (k = 0; k < 4; k++) mix_loaded.sends[t][k] = (uint8_t)sg_rd8(&q);
            for (k = 0; k < 4; k++) { mix_loaded.cust[k][0] = (uint8_t)sg_rd8(&q); mix_loaded.cust[k][1] = (uint8_t)sg_rd8(&q); }
            if (len == MIX_REC_V2) for (t = 0; t < SG_T4; t++) mix_loaded.pan[t] = (int8_t)sg_rd8(&q);
            mix_have_loaded = 1;
        }
        else if (tag == (SG_MIX | SG_X) && KIT_NTRACKS > SG_T4 && len == (KIT_NTRACKS - SG_T4) * 6 && mix_have_loaded) {
            int k;
            for (t = SG_T4; t < KIT_NTRACKS; t++) {
                mix_loaded.vol[t] = (int8_t)sg_rd8(&q);
                for (k = 0; k < 4; k++) mix_loaded.sends[t][k] = (uint8_t)sg_rd8(&q);
                mix_loaded.pan[t] = (int8_t)sg_rd8(&q);
            }
        }
        else if ((tag & ~SG_X) == SG_CHORDS) sg_chords_in(d, tag & SG_X ? SG_T4 : 0, len);
    next:
        at += 3 + len;
    }
    return 1;
}
static int sg_parse(void)                       /* the song as it is kept; 1 when there was one */
{
    int r, i;
    sg_old = kit_bank_old(0, sg_buf, 5) == 5;
    kit_seq_hold(1);                            /* (the player plays in the interrupt: D-246) */
    r = sg_parse_();
    if (r && !sg_old) for (i = 0; i < KIT_NSEQS; i++) sg_notes_of(i);
    kit_seq_hold(0);
    return r;
}

static int sg_piece(int id)                     /* a piece as it is now, into sg_buf; its length */
{
    int n;
    if (id < SG_REST) {
        const kit_song_t *s = &seqs[id / SG_TRK];
        int t = id % SG_TRK;
        return t < KIT_NTRACKS && s->count[t] ? kit_notes_pack(kit_song_notes(s, t), s->count[t], sg_buf, KIT_BANK_PIECE) : 0;
    }
    sg_build(id - SG_REST);
    n = sg_n - (id - SG_REST) * KIT_BANK_PIECE;
    return n < 0 ? 0 : n > KIT_BANK_PIECE ? KIT_BANK_PIECE : n;
}

/* how much of the bank the song takes (KIT_BANK_ROOM's count: the biggest batch twice), and without anything in it */
static int sg_all, sg_none;
static void sg_count(void)
{
    int i, b = 0, most = 0;
    sg_all = 0;
    for (i = 0; i < SG_NID; i++) {
        if (i <= SG_REST && i % SG_TRK == 0) b = 0;
        if (i < SG_REST || sg_plen[i]) b += sg_plen[i] + KIT_BANK_HEAD;
        if (b > most) most = b;
        if (i == SG_NID - 1 || (i < SG_REST && i % SG_TRK == SG_TRK - 1)) sg_all += b;
    }
    sg_all += most;
    sg_none = SG_REST * KIT_BANK_HEAD + 2 * (sg_n - sg_used + (sg_n + KIT_BANK_PIECE - 1) / KIT_BANK_PIECE * KIT_BANK_HEAD);
}

/* each piece's sum: what changed since the last look is to be put; 1 when something did */
#define SG_BIG_MS 4000
static uint32_t sg_big_until;                   /* the card that says so, over any page */
static int sg_look(void)
{
    int i, k, n, ch = 0, big;
    sg_build(-1);
    n = sg_over ? SG_NREST * KIT_BANK_PIECE : sg_n;
    for (i = 0; i < SG_NID; i++) {
        uint32_t h = 2166136261u;
        if (i >= SG_REST) { k = (i - SG_REST) * KIT_BANK_PIECE; h = k < n ? sg_now[i - SG_REST] : 0; }
        else if (i % SG_TRK < KIT_NTRACKS) {
            const kit_song_t *s = &seqs[i / SG_TRK];
            const uint8_t *v = (const uint8_t *)kit_song_notes(s, i % SG_TRK);
            for (k = s->count[i % SG_TRK] * (int)sizeof(kit_song_note_t); k > 0; k--) h = (h ^ *v++) * 16777619u;
        }
        if (h == sg_sum[i]) continue;
        sg_sum[i] = h; sg_todo[i] = 1; ch = 1;
        sg_plen[i] = (uint16_t)sg_piece(i);
    }
    if (!ch) return 0;
    if (KIT_NTRACKS < SG_TRK) for (i = 0; i < SG_REST; i++) if (i % SG_TRK >= KIT_NTRACKS) sg_todo[i] = 1;   /* Learn keeps its four */
    sg_count();
    big = sg_over || sg_all > KIT_BANK_ROOM;
    if (big != sg_big) { sg_big = big; sg_big_until = big ? kit_ms() + SG_BIG_MS : 0; dirty = 1; }
    sg_waits = 1;
    sg_changed = kit_ms();
    return 1;
}

/* the next batch that changed, into the bank; 1: there may be more, 0: all is kept (or sg_rc says why not) */
static int sg_put(void)
{
    int i, k, id, n, last = -1;
    for (i = 0; i < SG_NID && !sg_todo[i]; i++) {}
    if (i == SG_NID) {
        sg_rc = kit_bank_moved();
        sg_waits = sg_flushing = sg_rc < 0;
        sg_flushing = 0;
        return 0;
    }
    k = i < SG_REST ? i / SG_TRK * SG_TRK : SG_REST;
    n = i < SG_REST ? SG_TRK : SG_NREST;
    for (id = k; id < k + n; id++) {            /* changed, and changed back: nothing to put */
        int j, len;
        uint8_t *was = sg_buf + KIT_BANK_PIECE;
        if (!sg_todo[id]) continue;
        len = sg_piece(id);
        if (kit_bank_get(id, was, KIT_BANK_PIECE) == len) {
            for (j = 0; j < len && was[j] == sg_buf[j]; j++) {}
            if (j == len) { sg_todo[id] = 0; continue; }
        }
        last = id;
    }
    for (id = k; id <= last; id++) {
        if (!sg_todo[id]) continue;
        i = sg_piece(id);
        sg_rc = kit_bank_put(id, sg_buf, i, id == last);
        if (sg_rc < 0) {                        /* the batch is not kept; moving an older song starts again */
            if (kit_bank_old(0, sg_buf, 1)) for (i = 0; i < SG_NID; i++) sg_todo[i] = 1;
            sg_flushing = 0;
            return 0;
        }
    }
    for (id = k; id <= last; id++) sg_todo[id] = 0;
    return 1;
}

/* power-on: the song as it was kept, on top of app_init's defaults; then the player and the sounds follow it */
static void song_restore(void)
{
    int t, p;
    arp_t kept[KIT_NTRACKS];
    sg_sounds_at = 0;
    if (!sg_parse())
        return;
    for (t = 0; t < KIT_NTRACKS; t++) kept[t] = arps[t];
    for (t = 0; t < KIT_NTRACKS; t++) pick_sound(t);
    sg_sounds_restore();
    for (t = 0; t < KIT_NTRACKS; t++) {
        ar_kept(t, &kept[t]);                   /* (a preset with an ARP brings its own: the song's stands) */
        rl_apply(t);
        if (t == KIT_TRACK_DRUMS || set.role[t] == ROLE_DRUMS) {
            for (p = 0; p < KIT_DRUM_PADS; p++) dr_send(t, p);   /* as kept: nothing new to keep */
            dr_kfx_send(t);                     /* the kit's FX as kept (ST-97), 0..100 (D-374) */
        }
    }
    ev_restore();                               /* ENV's keys, for the notes recorded with it (ST-100) */
    mix_restore();                              /* MIX as kept, after the sounds' own sends (R-490, R-491) */
    kit_usb_audio(usb_set.mon, usb_set.lvl);    /* GLO USB AUDIO as kept */
    kit_usb_speaker(usb_spk);
    update_key();
    sg_look();
    if (!sg_old) for (p = 0; p < SG_NID; p++) sg_todo[p] = 0;   /* what was loaded is what is kept: no write until it changes */
    sg_waits = 0;
    sg_loaded = 1;
    kit_log("companion: song kept, loaded");
}

/* TRACKS' last line (R-1075): 0 kept, 1 not yet (queued, or its write failed), 2 too big */
static int song_kept_state(void) { return sg_big ? 2 : ns_undo || sg_waits || sg_rc < 0 ? 1 : 0; }
static int song_full_pct(void)                  /* how much of the room the notes, motion, changed keys and sounds take */
{
    return (sg_all - sg_none) * 100 / (KIT_BANK_ROOM - sg_none);
}
static void song_big_draw(void)                 /* over any page, 4 s: when it grows too big, and at each STOP (R-1076) */
{
    if (!sg_big_until) return;
    kit_round_rect(12, 88, 216, 52, 8, REC);
    ctext(120, 105, "Song full: not saved", KIT_FONT_SMALL, FG);
    ctext(120, 125, "Remove notes or a sequence", KIT_FONT_XSMALL, FG);
}

/* every frame in the producer mode: the record queued when the song has changed */
static void song_keep(uint32_t now)
{
    static uint8_t shown, played;
    int st = song_kept_state();
    if (st != shown) { shown = (uint8_t)st; if (song_page && song_sub == SUB_TRACKS) dirty = 1; }
    if (kit_seq_playing()) played = 1;
    else if (played) { played = 0; if (sg_big) { sg_big_until = now + SG_BIG_MS; dirty = 1; } }   /* STOP: said again (R-1076) */
    if (sg_big_until && (int32_t)(now - sg_big_until) >= 0) { sg_big_until = 0; dirty = 1; }
    if (ns_undo) return;                        /* NEW SONG can still be undone: the song before it stays kept */
    if ((int32_t)(now - sg_at) >= 500) { sg_at = now; sg_look(); }
    if (!sg_waits || sg_big) { sg_flushing = 0; return; }   /* too big: the last kept song stays (D-085), and it is said (R-1076) */
    if ((int32_t)(now - sg_changed) < 3000 || (!sg_flushing && sg_written && (int32_t)(now - sg_wrote) < 10000) || !kit_bank_quiet()) return;
    sg_flushing = sg_written = 1;
    sg_wrote = now;
    sg_put();
}

/* NEW SONG (ST-105, D-189, D-216): on GLO TRACKS, SAVE held clears the notes of every sequence and the song's order (R-502,
 * R-503); the sounds, templates, tempo, key and MIX stay (R-504). The song before it stays in the bank
 * while TRACKS shows: SAVE held again brings it back (R-505); leaving TRACKS keeps the new one (R-506). */
static int ns_held;                             /* SAVE went down on TRACKS and has not acted yet */
static uint32_t ns_at;

static void ns_clear(void)                      /* every sequence's notes gone, nothing sounding, the undo steps too */
{
    int i, t;
    kit_seq_stop();
    bar = -1;
    for (t = 0; t < KIT_NTRACKS; t++) kit_track_notes_off(t);
    for (i = 0; i < KIT_NSEQS; i++)
        for (t = 0; t < KIT_NTRACKS; t++) kit_song_clear(&seqs[i], t);
    nundo = 0; nredo = 0; rec_snap = -1;        /* a track's undo must not bring back a note of the old song */
    mo_clear_all();                             /* and its motion (#222) */
    ch_reset();                                 /* and FX CHAIN's switches and DUCK (D-340) */
}

static void ns_new(void)
{
    sg_look();
    if (sg_big) return;                         /* too big to keep: it could not come back, so it stays (D-085) */
    kit_seq_stop();
    while (sg_waits && sg_put()) {}             /* the song as it is now is the one kept */
    if (sg_waits) return;
    ns_clear();
    sq_new_song();
    cur_seq = 0;
    update_key();
    ns_undo = 1;
    ns_msg_until = 0;
    kit_log("companion: new song");
}

static void ns_back(void)
{
    ns_clear();
    sg_notes_only = 1;
    sg_parse();
    sg_notes_only = 0;
    update_key();
    ns_undo = 0;
    ns_msg_until = kit_ms() + 2000;
    kit_log("companion: new song undone");
}

static int ns_event(const kit_event_t *e)       /* TRACKS' SAVE: down starts the hold; up ends it */
{
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_SAVE) { ns_held = 1; ns_at = kit_ms(); return 1; }
    if (e->type == KIT_EV_BTN_UP && e->id == KIT_BTN_SAVE) { ns_held = 0; return 1; }
    return 0;
}

static void ns_frame(uint32_t now)
{
    if (ns_undo && !(song_page && song_sub == SUB_TRACKS && !mix_open)) ns_undo = 0;   /* TRACKS left: kept (R-506) */
    if (ns_held && kit_btn_held(KIT_BTN_SAVE) && now - ns_at >= HOLD_MS) {
        ns_held = 0;
        if (ns_undo) ns_back(); else ns_new();
        dirty = 1;
    }
    if (ns_msg_until && (int32_t)(now - ns_msg_until) >= 0) { ns_msg_until = 0; dirty = 1; }
}
