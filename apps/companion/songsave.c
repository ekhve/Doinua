/* SPDX-License-Identifier: GPL-3.0-only */
/* The song kept over power-off (ST-89, R-297, D-085): the sequences' notes, tempo, length and key, the song's order,
 * each track's sound, level, GRID and FEEL, the drums' pads, MY KIT 1-3, and each track's page settings, in fm1kit's bank
 * (kit_bank_*, API 31). Written as tagged chunks, so a chunk the next firmware lays out differently is left out (its
 * defaults stay) and the notes, the precious part, always come back.
 *
 *   "FMSG" | version | chunks: tag (1) | length (2, little-endian) | data
 *
 * Kept while the producer mode shows: twice a second the song is put into a record; when the record changes it goes
 * to the bank, which writes it to flash once it has stayed the same for 3 s while the song is stopped and nothing is
 * held (bank.c). So a song is kept a few seconds after STOP; while it plays, it waits. */
#define SG_VERSION 1
enum { SG_SEQ = 1, SG_ORDER, SG_TRACKS, SG_PADS, SG_MANS, SG_BASSES, SG_MELS, SG_DRPADS, SG_DRTRACKS, SG_CHORDS, SG_PAGES, SG_ARPS, SG_MYKITS, SG_DRMY, SG_DRFX, SG_USB, SG_SMP, SG_ENV, SG_MIX, SG_SPK, SG_DRFEEL, SG_SAMPLE_EDIT, SG_MOTION, SG_LOOP };
static void mo_save(void);
static void mo_load(const uint8_t *d, int len);
static void mo_clear_all(void);
static uint8_t sg_buf[KIT_BANK_MAX] KIT_BIG;
static int sg_len, sg_over;
static uint32_t sg_crc, sg_at;
static int sg_notes_only;                      /* NEW SONG's undo: only the notes and the order are read */
static int sg_loaded;                           /* the song came back at power-on (for the log and the tests) */

static uint8_t *sg_p;
static int sg_room(int n) { return (int)(sg_p - sg_buf) + n <= KIT_BANK_MAX; }
static void sg_u8(int v) { if (sg_room(1)) *sg_p++ = (uint8_t)v; else sg_over = 1; }
static void sg_u16(int v) { sg_u8(v & 0xFF); sg_u8((v >> 8) & 0xFF); }
static uint8_t *sg_open(int tag) { sg_u8(tag); sg_u16(0); return sg_p; }
static void sg_close(uint8_t *start) { int n = (int)(sg_p - start); start[-2] = (uint8_t)n; start[-1] = (uint8_t)(n >> 8); }
static void sg_raw(int tag, const void *v, int n)
{
    const uint8_t *s = v;
    uint8_t *c = sg_open(tag);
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
static void sg_keys(int my)
{
    int b, p, k;
    uint8_t *start = sg_open(my ? SG_MYKITS : SG_DRPADS);
    for (b = 0; b < (my ? DR_NMY : KIT_NTRACKS); b++) {
        if (my) { sg_u8(dr_mykit[b].used); sg_u8(dr_mykit[b].base); sg_u16(0); }
        for (p = 0; p < KIT_DRUM_PADS; p++) {
            const uint8_t *bytes = (const uint8_t *)sg_key(my ? KIT_NTRACKS+b : b, p);
            for (k = 0; k < SG_PAD_BYTES; k++) sg_u8(bytes[k]);
        }
    }
    sg_close(start);
}
static void sg_edits(void)
{
    static const kit_sample_edit_t flat = KIT_SAMPLE_DEFAULT;
    uint8_t *start = 0;
    int b, p, k;
    for (b = 0; b < KIT_NTRACKS + DR_NMY; b++) {
        for (p = 0; p < KIT_DRUM_PADS; p++) {
            const dr_pad_t *key = sg_key(b, p);
            const uint8_t *bytes = (const uint8_t *)&key->edit;
            if (!dr_is_sample(key)) continue;
            for (k = 0; k < 12 && bytes[k] == ((const uint8_t *)&flat)[k]; k++) {}
            if (k == 12) continue;
            if (!start) start = sg_open(SG_SAMPLE_EDIT);
            sg_u8(b * KIT_DRUM_PADS + p);
            for (k = 0; k < 12; k++) sg_u8(bytes[k]);
        }
    }
    if (start) sg_close(start);
}
static int sg_build(void)                       /* the song into sg_buf; its length (0 when it does not fit) */
{
    int i, t, k;
    uint8_t *c;
    sg_p = sg_buf;
    sg_over = 0;
    sg_u8('F'); sg_u8('M'); sg_u8('S'); sg_u8('G'); sg_u8(SG_VERSION);
    for (i = 0; i < KIT_NSEQS; i++) {
        const kit_song_t *q = &seqs[i];
        int used = 0;
        for (t = 0; t < KIT_NTRACKS; t++) used += q->count[t];
        if (!used && q->bpm == seqs[0].bpm && q->bars == SONG_BARS && q->key_auto) continue;   /* untouched: left out */
        c = sg_open(SG_SEQ);
        sg_u8(i); sg_u8(q->key_auto); sg_u8(q->key_tonic); sg_u8(q->key_minor); sg_u8(q->bpm); sg_u8(q->bars); sg_u8(q->unpitched);
        for (t = 0; t < KIT_NTRACKS; t++) sg_u8(q->count[t]);
        for (t = 0; t < KIT_NTRACKS; t++)
            for (k = 0; k < q->count[t]; k++) {
                const kit_song_note_t *v = &kit_song_notes(q, t)[k];
                sg_u16(v->start); sg_u16(v->len); sg_u8(v->note); sg_u8(v->vel);
            }
        sg_close(c);
    }
    mo_save();                                  /* MOTION (#222) */
    c = sg_open(SG_ORDER);
    sg_u8(cur_seq); sg_u8(sq_nb); sg_u8(sq_cur);
    for (i = 0; i < sq_nb; i++) { sg_u8(sq_blocks[i].seq); sg_u8(sq_blocks[i].reps); }
    sg_close(c);
    c = sg_open(SG_TRACKS);
    for (t = 0; t < KIT_NTRACKS; t++) {
        int e, p;
        sound_of(snd[t], &e, &p);
        if (snd_lacks(t)) { e = snd_gone[t] >> 8; p = snd_gone[t] & 255; }   /* kept for the build that has it (R-655) */
        sg_u8(e); sg_u8(p); sg_u8(kit_track_level_of(t)); sg_u8(rl_grid[t]); sg_u8(rl_feel[t]);
    }
    sg_close(c);
    sg_raw(SG_PADS, pads, (int)sizeof pads);
    sg_raw(SG_MANS, mans, (int)sizeof mans);
    sg_raw(SG_BASSES, basses, (int)sizeof basses);
    sg_raw(SG_MELS, mels, (int)sizeof mels);
    sg_keys(0);
    sg_raw(SG_DRTRACKS, drt, (int)sizeof drt);
    {
        int v[KIT_NTRACKS * 8];
        for (t = 0; t < KIT_NTRACKS; t++) {
            v[t * 8 + 0] = play_helps[t]; v[t * 8 + 1] = play_prog[t]; v[t * 8 + 2] = ph_lock[t]; v[t * 8 + 3] = play_feel[t];
            v[t * 8 + 4] = play_trans[t]; v[t * 8 + 5] = play_colour[t]; v[t * 8 + 6] = man_arps[t]; v[t * 8 + 7] = lights_offs[t];
        }
        sg_raw(SG_CHORDS, v, (int)sizeof v);
    }
    sg_raw(SG_PAGES, pages, (int)sizeof pages);
    sg_raw(SG_ARPS, arps, (int)sizeof arps);    /* each track's ARP (ST-77) */
    sg_keys(1);   /* MY KIT 1-3, kept with the song (R-390, D-127) */
    sg_raw(SG_DRMY, dr_my, (int)sizeof dr_my);
    sg_raw(SG_DRFEEL, dr_feelg, (int)sizeof dr_feelg);   /* the feel kept over a kit change (#117) */
    sg_raw(SG_DRFX, dr_kfx, (int)sizeof dr_kfx);   /* the kit's FX (ST-97) */
    sg_raw(SG_USB, &usb_set, (int)sizeof usb_set);   /* GLO USB AUDIO (ST-98) */
    sg_raw(SG_SPK, &usb_spk, (int)sizeof usb_spk);   /* its SPEAKER (#63) */
    sg_raw(SG_SMP, &sm, (int)sizeof sm);         /* the take and its slices, MY KIT's sample space (ST-99, R-451) */
    sg_raw(SG_ENV, ev_t, (int)sizeof ev_t);      /* each drums track's ENV key and its note (ST-100, R-440) */
    {
        mix_rec_t m;
        mix_record(&m);
        sg_raw(SG_MIX, &m, (int)sizeof m);      /* MIX: volumes, sends, CUSTOM; no mutes or solos (ST-102, R-490) */
    }
    sg_edits();
    c = 0;
    for (i = 0; i < (KIT_NTRACKS+DR_NMY)*KIT_DRUM_PADS; i++) {
        const dr_pad_t *key = sg_key(i/KIT_DRUM_PADS,i%KIT_DRUM_PADS);
        if (!dr_is_sample(key) || !key->loop.mode) continue;
        if (!c) c = sg_open(SG_LOOP);
        sg_u8(i); sg_u8(key->loop.mode); sg_u8(key->loop.start); sg_u8(key->loop.end); sg_u8(key->loop.fade);
    }
    if (c) sg_close(c);
    return sg_over ? 0 : (int)(sg_p - sg_buf);
}

static int sg_get(const uint8_t **p, const uint8_t *end, int n) { if (*p + n > end) return -1; *p += n; return 0; }
static int sg_rd8(const uint8_t **p) { return *(*p)++; }
static int sg_rd16(const uint8_t **p) { int v = (*p)[0] | (*p)[1] << 8; *p += 2; return v; }
static void sg_copy(void *to, int size, const uint8_t *from, int n)
{
    uint8_t *d = to;
    int i;
    if (n != size) return;                      /* laid out differently by another firmware: the defaults stay */
    for (i = 0; i < n; i++) d[i] = from[i];
}

static int sg_parse_(const uint8_t *b, int n)
{
    const uint8_t *p = b + 5, *end = b + n;
    int t, k;
    if (n < 5 || b[0] != 'F' || b[1] != 'M' || b[2] != 'S' || b[3] != 'G' || b[4] != SG_VERSION)
        return 0;
    while (p + 3 <= end) {
        int tag = p[0], len = p[1] | p[2] << 8;
        const uint8_t *d = p + 3, *q = d, *de = d + len;
        if (de > end) break;
        if (sg_notes_only && tag != SG_SEQ && tag != SG_ORDER && tag != SG_MOTION) goto next;
        if (tag == SG_SEQ && len >= 7 + KIT_NTRACKS) {
            int i = sg_rd8(&q), cnt[KIT_NTRACKS], tot = 0;
            kit_song_t *s;
            if (i >= KIT_NSEQS) goto next;
            s = &seqs[i];
            s->key_auto = (uint8_t)sg_rd8(&q); s->key_tonic = (uint8_t)sg_rd8(&q); s->key_minor = (uint8_t)sg_rd8(&q);
            s->bpm = (uint8_t)kit_tempo_clamp(sg_rd8(&q));
            s->bars = (uint8_t)sg_rd8(&q);
            if (s->bars < 1 || s->bars > KIT_SONG_MAX_BARS) s->bars = SONG_BARS;
            s->unpitched = (uint8_t)sg_rd8(&q);
            for (t = 0; t < KIT_NTRACKS; t++) { cnt[t] = sg_rd8(&q); if (cnt[t] > KIT_SONG_MAX_NOTES) cnt[t] = 0; tot += cnt[t]; }
            if (q + tot * 6 > de) { for (t = 0; t < KIT_NTRACKS; t++) s->count[t] = 0; goto next; }
            for (t = 0; t < KIT_NTRACKS; t++) s->count[t] = 0;
            for (t = 0; t < KIT_NTRACKS; t++) {
                if (kit_song_resize(s, t, cnt[t])) { q += cnt[t] * 6; continue; }   /* more than the sequence holds: left out */
                for (k = 0; k < cnt[t]; k++) {
                    kit_song_note_t *v = &kit_song_notes(s, t)[k];
                    v->start = (uint16_t)sg_rd16(&q); v->len = (uint16_t)sg_rd16(&q); v->note = (uint8_t)sg_rd8(&q); v->vel = (uint8_t)sg_rd8(&q);
                }
            }
        } else if (tag == SG_MOTION) { mo_load(d, len);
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
        } else if (tag == SG_TRACKS && len >= KIT_NTRACKS * 5) {
            for (t = 0; t < KIT_NTRACKS; t++) {
                int e = sg_rd8(&q), pr = sg_rd8(&q), lv = sg_rd8(&q), g = sg_rd8(&q), f = sg_rd8(&q);
                snd_gone[t] = 0;
                if (e < kit_engine_count() && (pr < kit_preset_count(e) || pr == kit_init_preset(e))) {
                    if (engine_on(e)) snd[t] = sound_index(e, pr);
                    else { snd[t] = SND_LACKS; snd_gone[t] = (uint16_t)(e << 8 | pr); }   /* a Basic sound instead (R-656) */
                }
                kit_track_level(t, lv);
                if (g < RL_NGRIDS) rl_grid[t] = (uint8_t)g;
                if (f < RL_NFEELS) rl_feel[t] = (uint8_t)f;
            }
        } else if (tag == SG_PADS) sg_copy(pads, (int)sizeof pads, d, len);
        else if (tag == SG_MANS) sg_copy(mans, (int)sizeof mans, d, len);
        else if (tag == SG_BASSES) sg_copy(basses, (int)sizeof basses, d, len);
        else if (tag == SG_MELS) sg_copy(mels, (int)sizeof mels, d, len);
        else if (tag == SG_DRPADS) {
            int t, q;
            if (len != KIT_NTRACKS * KIT_DRUM_PADS * SG_PAD_BYTES) goto next;
            for (t = 0; t < KIT_NTRACKS; t++)
                for (q = 0; q < KIT_DRUM_PADS; q++, d += SG_PAD_BYTES) {
                    sg_copy(&dr_pads[t][q], SG_PAD_BYTES, d, SG_PAD_BYTES);
                    dr_pads[t][q].loop = (kit_sample_loop_t){0};
                    dr_pads[t][q].edit = (kit_sample_edit_t)KIT_SAMPLE_DEFAULT;
                }
            for (t = 0; t < KIT_NTRACKS; t++)   /* fine (D-149) was padding in older songs */
                for (q = 0; q < KIT_DRUM_PADS; q++) { if (!dr_is_sample(&dr_pads[t][q]) || dr_pads[t][q].fine < -50 || dr_pads[t][q].fine > 50) dr_pads[t][q].fine = 0;
                                                    dr_norm(&dr_pads[t][q]); }   /* D-242: DECAY's old steps */
        }
        else if (tag == SG_DRTRACKS) sg_copy(drt, (int)sizeof drt, d, len);
        else if (tag == SG_PAGES) sg_copy(pages, (int)sizeof pages, d, len);
        else if (tag == SG_ARPS) sg_copy(arps, (int)sizeof arps, d, len);
        else if (tag == SG_MYKITS) {            /* MY KIT 1-3 (R-390) */
            int m, q;
            if (len != DR_NMY * (4 + KIT_DRUM_PADS * SG_PAD_BYTES)) goto next;
            for (m = 0; m < DR_NMY; m++) {
                dr_mykit[m].used = d[0]; dr_mykit[m].base = d[1]; d += 4;
                for (q = 0; q < KIT_DRUM_PADS; q++, d += SG_PAD_BYTES) {
                    sg_copy(&dr_mykit[m].pads[q], SG_PAD_BYTES, d, SG_PAD_BYTES);
                    dr_mykit[m].pads[q].loop = (kit_sample_loop_t){0};
                    dr_mykit[m].pads[q].edit = (kit_sample_edit_t)KIT_SAMPLE_DEFAULT;
                }
            }
            for (m = 0; m < DR_NMY; m++)
                for (q = 0; q < KIT_DRUM_PADS; q++) { if (!dr_is_sample(&dr_mykit[m].pads[q]) || dr_mykit[m].pads[q].fine < -50 || dr_mykit[m].pads[q].fine > 50) dr_mykit[m].pads[q].fine = 0;
                                                    dr_norm(&dr_mykit[m].pads[q]); }
        }
        else if (tag == SG_LOOP && len % 5 == 0) {
            for (; d < de; d += 5)
                if (*d < (KIT_NTRACKS+DR_NMY)*KIT_DRUM_PADS && d[1] <= KIT_LOOP_PING &&
                    d[2] < d[3] && d[3] <= 100 && d[4] <= 100)
                    sg_key(*d/KIT_DRUM_PADS,*d%KIT_DRUM_PADS)->loop = (kit_sample_loop_t){d[1],d[2],d[3],d[4]};
        }
        else if (tag == SG_SAMPLE_EDIT && len % 13 == 0) {
            for (; d < de; d += 13) {
                kit_sample_edit_t a;
                if (*d >= (KIT_NTRACKS + DR_NMY) * KIT_DRUM_PADS) continue;
                sg_copy(&a, 12, d+1, 12);
                if (a.type <= 3 && a.cutoff <= 30 && a.resonance <= 100 && a.env >= -100 && a.env <= 100 &&
                    a.low >= -12 && a.low <= 12 && a.mid >= -12 && a.mid <= 12 && a.high >= -12 && a.high <= 12 &&
                    a.freq <= 20 && a.width <= 100 && a.delay >= 5 && a.delay <= 35 && a.detune <= 15 && a.mix <= 100)
                    sg_key(*d / KIT_DRUM_PADS, *d % KIT_DRUM_PADS)->edit = a;
            }
        }
        else if (tag == SG_DRMY) sg_copy(dr_my, (int)sizeof dr_my, d, len);
        else if (tag == SG_DRFEEL) sg_copy(dr_feelg, (int)sizeof dr_feelg, d, len);
        else if (tag == SG_DRFX) sg_copy(dr_kfx, (int)sizeof dr_kfx, d, len);
        else if (tag == SG_USB) sg_copy(&usb_set, (int)sizeof usb_set, d, len);
        else if (tag == SG_SPK) sg_copy(&usb_spk, (int)sizeof usb_spk, d, len);
        else if (tag == SG_SMP) sg_copy(&sm, (int)sizeof sm, d, len);
        else if (tag == SG_ENV) sg_copy(ev_t, (int)sizeof ev_t, d, len);
        else if (tag == SG_MIX && (len == (int)sizeof mix_loaded || len == MIX_REC_V1)) {   /* ST-102's, or with the pans */
            for (t = 0; t < KIT_NTRACKS; t++) mix_loaded.pan[t] = 0;
            { int i; for (i = 0; i < len; i++) ((uint8_t *)&mix_loaded)[i] = d[i]; }
            mix_have_loaded = 1;
        }
        else if (tag == SG_CHORDS && len == KIT_NTRACKS * 8 * (int)sizeof(int)) {
            int v[KIT_NTRACKS * 8];
            sg_copy(v, (int)sizeof v, d, len);
            for (t = 0; t < KIT_NTRACKS; t++) {
                play_helps[t] = v[t * 8 + 0]; play_prog[t] = v[t * 8 + 1]; ph_lock[t] = v[t * 8 + 2]; play_feel[t] = v[t * 8 + 3];
                /* A restored selection is already chosen. HELP must not replace it with a demo. */
                ph_chosen[t] = 1;
                play_step[t] = play_helps[t] == PH_PADS ? -1 : 0;
                ph_source[t] = ph_now_on[t] = ph_pad_oct[t] = 0;
                play_trans[t] = v[t * 8 + 4]; play_colour[t] = v[t * 8 + 5]; man_arps[t] = v[t * 8 + 6]; lights_offs[t] = v[t * 8 + 7];
            }
        }
    next:
        (void)sg_get;
        p = de;
    }
    return 1;
}
static int sg_parse(const uint8_t *b, int n)    /* 1 when a song was taken from b */
{
    int r;
    kit_seq_hold(1);                            /* (the player plays in the interrupt: D-246) */
    r = sg_parse_(b, n);
    kit_seq_hold(0);
    return r;
}

static uint32_t sg_sum(const uint8_t *b, int n)  /* FNV-1a: has the record changed */
{
    uint32_t h = 2166136261u;
    int i;
    for (i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

/* power-on: the song as it was kept, on top of app_init's defaults; then the player and the sounds follow it */
static void song_restore(void)
{
    int n = kit_bank_load(sg_buf, KIT_BANK_MAX), t, p;
    if (n <= 0 || !sg_parse(sg_buf, n))
        return;
    for (t = 0; t < KIT_NTRACKS; t++) {
        pick_sound(t);
        rl_apply(t);
        if (t == KIT_TRACK_DRUMS || set.role[t] == ROLE_DRUMS) {
            for (p = 0; p < KIT_DRUM_PADS; p++) dr_send(t, p);   /* as kept: nothing new to keep */
            kit_drum_fx(t, &dr_kfx[t].f);       /* the kit's FX as kept (ST-97) */
        }
    }
    ev_restore();                               /* ENV's keys, for the notes recorded with it (ST-100) */
    mix_restore();                              /* MIX as kept, after the sounds' own sends (R-490, R-491) */
    kit_usb_audio(usb_set.mon, usb_set.lvl);    /* GLO USB AUDIO as kept */
    kit_usb_speaker(usb_spk);
    update_key();
    sg_len = sg_build();
    sg_crc = sg_sum(sg_buf, sg_len);            /* what was loaded is what is kept: no write until it changes */
    sg_loaded = 1;
    kit_log("companion: song kept, loaded");
}

/* every frame in the producer mode: the record queued when the song has changed */
static void song_keep(uint32_t now)
{
    uint32_t c;
    if (ns_undo) return;                        /* NEW SONG can still be undone: the song before it stays kept */
    if ((int32_t)(now - sg_at) < 500) return;
    sg_at = now;
    sg_len = sg_build();
    if (!sg_len) return;                        /* too big for the bank: the last kept song stays (D-085) */
    c = sg_sum(sg_buf, sg_len);
    if (c == sg_crc) return;
    sg_crc = c;
    kit_bank_save(sg_buf, sg_len);
}

/* NEW SONG (ST-105, D-189, D-216): on GLO TRACKS, SAVE held clears the notes of every sequence and the song's order (R-502,
 * R-503); the sounds, templates, tempo, key and MIX stay (R-504). The song before it stays in sg_buf, and in the bank,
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
}

static void ns_new(void)
{
    uint32_t c;
    sg_len = sg_build();
    if (!sg_len) return;                        /* too big to keep: it could not come back, so it stays (D-085) */
    c = sg_sum(sg_buf, sg_len);
    if (c != sg_crc) { sg_crc = c; kit_bank_save(sg_buf, sg_len); }   /* the song as it is now is the one kept */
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
    sg_parse(sg_buf, sg_len);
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
