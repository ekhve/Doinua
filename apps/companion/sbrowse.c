/* SPDX-License-Identifier: GPL-3.0-only */
/* The Sound Browser (ST-68, D-087), as the Sound Browser Lab the owner approved on 2026-11-21 (D-084: the lab is the
 * screen's contract). PRESETS on a track page opens the list over the page, on the track's sound (or its template's
 * group: CHORDS Keys, BASS Bass, MELODY Lead); PRESETS walks the sounds, on into the next group at the end; K1 jumps a
 * whole group, back to where it was in it, only while the list is open ("K1 GROUP" says so); the keys play the sound
 * meanwhile. It closes 2 s after the last turn or key, and while a key is held it stays open; HOME closes it, and so
 * does ALGORITHM (another track). The groups down the left with how many sounds each has, the sounds of the group on
 * the right, twelve at a time, the one chosen lit, "3 / 32" at the top.
 * The sounds are the owner's picks of the engines the firmware has (sb_data.h, tools/gen_browser.py), found by name at
 * start-up. The DRUMS track keeps its own PRESETS (kits, and My kit's pads, D-053). Differences from the lab: no green
 * dots (the lab marked the first sounds to be built; they are), DRUMS dim on the synth tracks (it is the drums track's), the
 * groups' names in the kit's smallest font (TINY, 10 px; the lab's are 8 px). */
#include "sb_data.h"

#define SB_OPEN_MS 2000u
static int16_t sb_snd[SB_NALL];                 /* each list sound as the app's sound index (sound_index), -1: missing */
static int sb_pos[SB_NGROUPS + 2];              /* where each group was left, including VOCODER and USER */
static uint16_t sb_factory_row[KIT_NTRACKS];    /* last selected catalog row + 1, including aliases */
static int sb_cur;                              /* the sound chosen in the list (an SB_ALL index); sb_open: it shows */
static uint32_t sb_at;                          /* the last turn or key */
#define SB_DRUMS (SB_NGROUPS - 1)
#define SB_USER SB_NGROUPS
#define SB_VOC (SB_NGROUPS + 1)                 /* VOCODER (#355, D-360), last: its sounds come after USER's (SB_V0..) */
#if FM1_FEAT_VOCODER
#define SB_NVOC 3                               /* (vocoderpage.c's VP_PRESETS) */
static int vp_usable(int k);
static void vp_start(int t, int k);
static void vp_stop(int t);
static int vp_on(int t);
static int vp_sound_of(void);
static const char *vp_preset_name(int k);
static const char *vp_preset_synth(int k);
#else
#define SB_NVOC 0
#endif
#define SB_U0 SB_NALL
#define SB_V0 (SB_NALL + sb_user_count)
static uint8_t sb_user_slots[255];
static int sb_user_count;

static inline int preset_workflow_recall(int t, unsigned slot);
static int preset_workflow_available(const preset_record_t *item);

static void sb_collect_users(void)
{
    preset_reader_t reader;
    preset_record_t item;
    sb_user_count = 0;
    if (companion_preset_status == COMPANION_PRESET_PENDING ||
        preset_catalog_open(&reader, companion_sounds, companion_sounds_size, 0) != PRESET_VALID) return;
    while (preset_catalog_next(&reader, &item) == PRESET_VALID)
        if (preset_workflow_available(&item) && engine_on(item.engine)) sb_user_slots[sb_user_count++] = item.slot;   /* D-251 */
}

/* the groups in their list order: VOCODER between GRAIN and INIT (the lab; #355, D-360; GRAIN before it, D-424), USER last */
static int sb_at_pos(int p) { return p < SB_NGROUPS - 2 ? p : p == SB_NGROUPS - 2 ? SB_VOC : p - 1; }
static int sb_pos_of(int g) { return g == SB_VOC ? SB_NGROUPS - 2 : g < SB_NGROUPS - 2 ? g : g + 1; }
static int sb_groups(void) { return SB_NGROUPS + 2; }   /* (VOCODER and USER: skipped while empty) */
static int sb_total(void) { return SB_V0 + SB_NVOC; }
static int sb_group_of(int i) { return i >= SB_V0 ? SB_VOC : i >= SB_U0 ? SB_USER : SB_ALL[i].group; }

static int sb_eq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }

static int32_t snd_low_of[KIT_NTRACKS];         /* the sound and catalogue row snd_low last looked up, + 1 (0: none yet) */
static int8_t snd_low_v[KIT_NTRACKS];
static int snd_low(int t)                       /* D-394: a sound of the Bass group plays an octave down, on any track */
{
    int i, row;
    int32_t key = (int32_t)snd[t] * 1024 + sb_factory_row[t] + 1;
    if (snd_low_of[t] == key) return snd_low_v[t];
    row = (int)sb_factory_row[t] - 1;
    snd_low_v[t] = 0;
    if (row >= 0 && row < SB_NALL && sb_snd[row] == snd[t]) snd_low_v[t] = SB_ALL[row].group == 0;
    else {
        for (i = 0; i < SB_NALL && sb_snd[i] != snd[t]; i++) ;
        if (i < SB_NALL) snd_low_v[t] = SB_ALL[i].group == 0;
        else {                                  /* not in the list (the BASS template's SQR BASS): a bass by its name */
            int e, p, k;
            const char *nm;
            sound_of(snd[t], &e, &p);
            nm = kit_preset_name(e, p);
            for (k = 0; nm && nm[k] && nm[k + 1] && nm[k + 2] && nm[k + 3]; k++)
                if ((nm[k] | 32) == 'b' && (nm[k + 1] | 32) == 'a' && (nm[k + 2] | 32) == 's' && (nm[k + 3] | 32) == 's') { snd_low_v[t] = 1; break; }
        }
    }
    snd_low_of[t] = key;
    return snd_low_v[t];
}

static uint8_t sb_ready;                        /* sb_init has run: sb_snd holds the list */
/* D-497: a list sound starts with its own reverb send (the owner, 2026-12-31: "I prefer to start from dry": basses
 * none, the others lower); pick_sound calls this before the song notes what the sound brings */
static uint8_t sb_bent[KIT_NTRACKS];            /* the track's bend range is its sound's own (D-506) */
static void sb_start_rev(int t)
{
    int i, row = (int)sb_factory_row[t] - 1;
    if (!sb_ready) return;
    if (row < 0 || row >= SB_NALL || sb_snd[row] != snd[t])
        for (row = 0; row < SB_NALL && sb_snd[row] != snd[t]; row++) ;
    i = row < SB_NALL ? SB_ALL[row].bend : 0;   /* D-506: its bend range too; the next sound goes back to 2 semitones */
    if (i || sb_bent[t]) kit_track_bend_range(t, i ? i : 2);
    sb_bent[t] = (uint8_t)i;
    if (row >= SB_NALL || SB_ALL[row].rev == 255) return;
    i = SB_ALL[row].rev;
    kit_track_sends(t, kit_track_send_of(t, KIT_SEND_DRIVE), kit_track_send_of(t, KIT_SEND_CHORUS),
                    kit_track_send_of(t, KIT_SEND_DELAY), i);
    {   char line[40];                          /* (factory/unit/test_browser_dry.sh reads it) */
        cat_int(cat(cat_int(cat(line, "companion: reverb "), t), " "), i);
        kit_log(line); }
}

static void sb_init(void)                       /* each picked sound's engine and preset, by name */
{
    int i, e, p;
    for (i = 0; i < SB_NALL; i++) {
        sb_snd[i] = -1;
        for (e = 0; e < kit_engine_count(); e++) {
            if (!sb_eq(kit_engine_name(e), SB_ENGINE[SB_ALL[i].engine])) continue;
            if (!engine_on(e)) break;           /* not in this build (D-251): not listed */
            if (SB_ALL[i].group == SB_INIT) {
                p = kit_init_preset(e);
                if (p >= 0 && sb_eq(kit_preset_name(e, p), SB_ALL[i].preset)) sb_snd[i] = (int16_t)sound_index(e, p);
            } else {
                for (p = 0; p < kit_preset_count(e); p++)
                    if (sb_eq(kit_preset_name(e, p), SB_ALL[i].preset)) { sb_snd[i] = (int16_t)sound_index(e, p); break; }
            }
            break;
        }
    }
    for (i = 0; i < SB_NGROUPS + 2; i++) sb_pos[i] = -1;
    for (i = 0; i < KIT_NTRACKS; i++) snd_low_of[i] = 0;   /* looked up again with the list known */
    sb_ready = 1;
}

static int sb_usable(int i)
{
    if (i < 0 || i >= sb_total()) return 0;
#if FM1_FEAT_VOCODER
    if (i >= SB_V0) return set.role[track] != ROLE_DRUMS && vp_usable(i - SB_V0);   /* CHORDS, BASS, MELODY */
#endif
    return i >= SB_U0 || (sb_snd[i] >= 0 && SB_ALL[i].group != SB_DRUMS);
}
static int sb_count(int g)
{
    int i, n = 0;
    if (g == SB_USER) return sb_user_count;
    if (g == SB_VOC) { for (i = SB_V0; i < sb_total(); i++) n += sb_usable(i); return n; }
    for (i = 0; i < SB_NALL; i++) n += sb_usable(i) && SB_ALL[i].group == g;
    return n;
}
static int sb_first(int g)                      /* the group's sound where it was left, else its first; -1: none */
{
    int i;
    if (sb_usable(sb_pos[g]) && sb_group_of(sb_pos[g]) == g) return sb_pos[g];
    if (g == SB_USER) return sb_user_count ? SB_U0 : -1;
    if (g == SB_VOC) { for (i = SB_V0; i < sb_total(); i++) if (sb_usable(i)) return i; return -1; }
    for (i = 0; i < SB_NALL; i++) if (sb_usable(i) && SB_ALL[i].group == g) return i;
    return -1;
}
static int sb_home_group(void)                  /* the template's group (the lab: CHORDS Keys, BASS Bass, MELODY Lead) */
{
    int r = set.role[track];
    return r == ROLE_BASS ? 0 : r == ROLE_MELODY ? 1 : 2;
}
static int sb_find(void)                        /* the track's sound in the list, or -1 */
{
    int i, row = (int)sb_factory_row[track] - 1;
    if (preset_track_slot[track])
        for (i = 0; i < sb_user_count; ++i)
            if (sb_user_slots[i] == preset_track_slot[track]) return SB_U0 + i;
#if FM1_FEAT_VOCODER
    if (vp_on(track) && vp_sound_of() >= 0 && sb_usable(SB_V0 + vp_sound_of())) return SB_V0 + vp_sound_of();
#endif
    if (row >= 0 && sb_usable(row) && sb_snd[row] == snd[track]) return row;
    for (i = 0; i < SB_NALL; i++) if (sb_usable(i) && sb_snd[i] == snd[track]) return i;
    return -1;
}

static void sb_choose(int i)
{
    if (i >= SB_U0 && i < SB_V0) {
        unsigned slot = sb_user_slots[i - SB_U0];
        if (slot != preset_track_slot[track] && preset_workflow_recall(track, slot) != PRESET_VALID)
            return;
    }
#if FM1_FEAT_VOCODER
    else if (i >= SB_V0) vp_start(track, i - SB_V0);   /* a VOCODER sound (#355) */
#endif
    else {
#if FM1_FEAT_VOCODER
        vp_stop(track);                         /* any other sound: the vocoder lets go */
#endif
        if (snd[track] != sb_snd[i] || preset_track_slot[track]) {
            snd[track] = sb_snd[i];
            if (i < SB_NALL) sb_factory_row[track] = (uint16_t)(i + 1);   /* (its reverb: this row's, D-497) */
            pick_sound(track);
        }
    }
    sb_cur = i;
    if (i < SB_NALL) sb_factory_row[track] = (uint16_t)(i + 1);
    sb_pos[sb_group_of(i)] = i;
}

static void sb_show(void) { sb_open = 1; sb_at = kit_ms(); dirty = 1; }

static void sb_turn(int d)                      /* PRESETS: a sound at a time, on into the next group */
{
    int i, n, total;
    if (!sb_open) sb_collect_users();
    i = sb_find();
    total = sb_total();
    if (i < 0) {                                /* not a list sound (a template's own): the template's group */
        int g = sb_home_group(), k;
        for (k = 0; k < sb_groups() && (i = sb_first((g + k) % sb_groups())) < 0; k++) ;
        if (i < 0) return;
        sb_choose(i);
        sb_show();
        return;
    }
    while (d) {                                 /* each click a sound (a fast turn brings several) */
        int s = d > 0 ? 1 : -1;
        for (n = 0; n < total; n++) {
            i = (i + s + total) % total;
            if (sb_usable(i)) break;
        }
        d -= s;
    }
    sb_choose(i);
    sb_show();
}

static void sb_jump(int d)                      /* K1 while the list shows: a whole group */
{
    int p = sb_pos_of(sb_group_of(sb_cur)), k, i = -1, groups = sb_groups();
    while (d) {                                 /* each click a group, in the list's order */
        int s = d > 0 ? 1 : -1;
        for (k = 0, i = -1; k < groups && i < 0; k++) {
            p = (p + s + groups) % groups;
            i = sb_first(sb_at_pos(p));
        }
        d -= s;
    }
    if (i >= 0) sb_choose(i);
    sb_show();
}

static int sb_event(const kit_event_t *e)
{
    if (mode != MODE_PRODUCER || picker || help || song_page || is_drums())
        return 0;
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_PRESETS) { sb_turn(e->delta); return 1; }
    if (!sb_open)
        return 0;
    if (e->type == KIT_EV_ENC && e->id == KIT_ENC_KNOB1) { sb_jump(e->delta); return 1; }
    if (e->type == KIT_EV_KEY_DOWN) sb_at = kit_ms();                  /* playing keeps it open; the key still plays */
    if ((e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_HOME) || (e->type == KIT_EV_ENC && e->id == KIT_ENC_ALGORITHM)) {
        sb_open = 0;
        dirty = 1;
        if (e->type == KIT_EV_BTN_DOWN) {
            home_long = 1;                     /* consume the rest of this HOME gesture too */
            return 1;
        }
        return 0;                              /* ALGORITHM still changes track */
    }
    return 0;
}

static void sb_frame(uint32_t now)
{
    int k;
    if (!sb_open) return;
    if (help) { sb_at = now; return; }          /* kept under GLO's help, its time again from the end (#95) */
    if (mode != MODE_PRODUCER || picker || song_page || is_drums()) { sb_open = 0; dirty = 1; return; }
    for (k = 0; k < KIT_NKEYS; k++) if (kit_key_held(k)) { sb_at = now; break; }   /* a key held keeps it open */
    if ((int32_t)(now - sb_at) >= (int32_t)SB_OPEN_MS) { sb_open = 0; dirty = 1; }
}

static void sb_fit(char *d, const char *s, int w, int font)   /* s, cut to w pixels */
{
    int n = 0;
    while (s[n] && n < 31) { d[n] = s[n]; n++; }
    d[n] = 0;
    while (n > 1 && kit_text_width(d, font) > w) d[--n] = 0;
}

static int sb_name_word(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

static void sb_factory_name(char *d, const char *s)
{
    static const char *const acronyms[] = {
        "8BIT", "ARP", "CZ", "EP", "FM", "FX", "II", "III", "LD", "LFO", "MIDI", "NES", "PD", "PWM", "SEQ", "VA"
    };
    int n = 0, start = 0;
    while (n < 31 && s[n]) { d[n] = s[n]; ++n; }
    d[n] = 0;
    while (d[start]) {
        char next;
        int i, end, acronym = 0;
        if (!sb_name_word(d[start])) {
            ++start;
            continue;
        }
        for (end = start; sb_name_word(d[end]); ++end)
            if (d[end] >= 'a' && d[end] <= 'z') d[end] -= 'a' - 'A';
        next = d[end];
        d[end] = 0;
        for (i = 0; i < (int)(sizeof acronyms / sizeof acronyms[0]); ++i)
            if (sb_eq(d + start, acronyms[i])) {
                acronym = 1;
                break;
            }
        d[end] = next;
        if (!acronym)
            for (i = start + 1; i < end; ++i)
                if (d[i] >= 'A' && d[i] <= 'Z') d[i] += 'a' - 'A';
        start = end;
    }
}

static void sb_fit_factory(char *d, const char *s, int w, int font)
{
    sb_factory_name(d, s);
    sb_fit(d, d, w, font);
}

#define SB_BG KIT_RGB(14, 18, 26)
#define SB_SEL_D KIT_RGB(29, 58, 110)
#define SB_VOC_COL KIT_RGB(199, 155, 255)       /* VOCODER's colour (the lab's) */
static void sb_draw(void)                       /* the lab's list, over the page under the top line */
{
    int g = sb_group_of(sb_cur), k, r, i, n = 0, at = 0, first, y, rows[SB_NALL], nr = 0;
    int cnt[SB_NGROUPS + 2], nrows = 0, row = 0;
    for (k = 0; k < SB_NGROUPS + 2; k++) cnt[k] = k == SB_USER ? sb_user_count : sb_count(k);   /* (each once a frame) */
    for (k = 0; k < SB_NGROUPS + 2; k++) nrows += k == SB_DRUMS || cnt[k];   /* the rows drawn below */
    int group_step = nrows > 14 ? 13 : nrows > 13 ? 14 : nrows > 12 ? 15 : 16;   /* (15 rows: VOCODER, GRAIN and USER) */
    char s[40], *d;
    kit_rect(0, 22, 240, 218, KIT_RGB(10, 13, 19));
    kit_round_rect(3, 25, 234, 212, 8, ACC);
    kit_round_rect(4, 26, 232, 210, 7, SB_BG);
    for (int p = 0; p < sb_groups(); p++) {     /* the groups down the left, how many each has (DRUMS: the kits, for the
                                                 * drums track; dim here, as a synth track does not play them) */
        int on, c = 0;
        k = sb_at_pos(p);
        on = k == g;
        if (k != SB_DRUMS && !cnt[k]) continue;   /* (not here: no row; Learn has no Grain sound, so no GRAIN row, D-424) */
        if (k == SB_DRUMS) { for (i = 0; i < SB_NALL; i++) c += sb_snd[i] >= 0 && SB_ALL[i].group == SB_DRUMS; }
        else c = cnt[k];
        if (k == SB_DRUMS) { y = 35 + row++ * group_step; ch_text(10, y, SB_SHORT[k], KIT_FONT_TINY, KIT_ALIGN_LEFT, LINE); cat_int(s, c);
                             ch_text(66, y, s, KIT_FONT_TINY, KIT_ALIGN_RIGHT, LINE); continue; }
        y = 35 + row++ * group_step;
        if (on) kit_round_rect(6, y - 8, 64, 16, 4, SB_SEL_D);
        ch_text(10, y, k == SB_USER ? "USER" : k == SB_VOC ? "VOCODER" : SB_SHORT[k], KIT_FONT_TINY, KIT_ALIGN_LEFT,
                on ? FG : k == SB_VOC ? SB_VOC_COL : c ? MUTED : LINE);
        cat_int(s, c);
        ch_text(66, y, s, KIT_FONT_TINY, KIT_ALIGN_RIGHT, on ? KIT_RGB(207, 224, 255) : KIT_RGB(74, 82, 99));
    }
    kit_rect(73, 30, 1, 202, KIT_RGB(34, 41, 54));
    kit_round_rect(6, 223, 64, 11, 3, CARD);
    ch_small(38, 228, "K1 GROUP", ACC);
    if (g == SB_USER) { n = nr = sb_user_count; at = sb_cur - SB_U0; }
    else if (g == SB_VOC) { for (i = SB_V0; i < sb_total(); i++) if (sb_usable(i)) { if (i == sb_cur) at = n; rows[nr++] = i; n++; } }
    else for (i = 0; i < SB_NALL; i++) if (sb_usable(i) && SB_ALL[i].group == g) { if (i == sb_cur) at = n; rows[nr++] = i; n++; }
    d = s; { const char *t = g == SB_USER ? "USER" : g == SB_VOC ? "VOCODER" : SB_GROUP[g]; while (*t) { *d++ = (char)(*t >= 'a' && *t <= 'z' ? *t - 32 : *t); t++; } *d = 0; }
    ch_text(80, 36, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, ACC);
    d = cat_int(s, at + 1); d = cat(d, " / "); cat_int(d, n);
    ch_text(230, 36, s, KIT_FONT_TINY, KIT_ALIGN_RIGHT, MUTED);
    first = at - 5;                             /* twelve rows, the one chosen near the middle */
    if (first > nr - 12) first = nr - 12;
    if (first < 0) first = 0;
    for (r = 0; r < 12 && first + r < nr; r++) {
        int on = first + r == at;
        y = 52 + r * 15;
        if (on) kit_round_rect(77, y - 7, 156, 14, 3, ACC);
        if (g == SB_USER) {
            preset_record_t item;
            char name[PRESET_NAME_MAX + 1];
            if (companion_preset_find(sizeof set, sb_user_slots[first + r], &item) != PRESET_VALID) continue;
            for (i = 0; i < item.name_len; ++i) name[i] = (char)item.name[i];
            name[i] = 0;
            sb_fit(s, name, 136, KIT_FONT_TINY);
        }
#if FM1_FEAT_VOCODER
        else if (g == SB_VOC) sb_fit(s, vp_preset_name(rows[first + r] - SB_V0), 136, KIT_FONT_TINY);
#endif
        else sb_fit_factory(s, SB_ALL[rows[first + r]].name, 136, KIT_FONT_TINY);
        ch_text(89, y, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, on ? KIT_WHITE : FG);
    }
#if FM1_FEAT_VOCODER
    if (g == SB_VOC && sb_cur >= SB_V0) {       /* the sound's synth and sample, as the lab (the owner, 2026-12-25) */
        char l1[40];
        kit_rect(77, 168, 156, 1, KIT_RGB(34, 41, 54));
        cat(cat(l1, "Synth: "), vp_preset_synth(sb_cur - SB_V0));
        ch_text(82, 176, l1, KIT_FONT_TINY, KIT_ALIGN_LEFT, FG);
        ch_text(82, 189, "Sample: AHHH", KIT_FONT_TINY, KIT_ALIGN_LEFT, FG);   /* one colour (the owner) */
    }
#endif
    for (k = 0; k < 3; k++) {                   /* more above, more below */
        if (first > 0) kit_rect(155 - k, 42 + k, 2 * k + 1, 1, MUTED);
        if (first + 12 < nr) kit_rect(155 - k, 235 - k, 2 * k + 1, 1, MUTED);
    }
}

static void dl_name(char *s, int g, int i)      /* a sound of the drum sound list: a MY KIT's slice by its key, a kit's by name */
{
    if (g < DR_NMY) {
        int j = dl_mypad(g, i), n = KIT_DRUM_LO + j;
        char *q = j < 12 ? cat(s, DR_ROLE[j]) : cat_int(cat(s, kit_note_name(n, KIT_NAMES_LETTERS)), kit_octave(n));
        cat(q, " - your sample");
    } else {
        int k, src;
        dr_list_at((g - DR_NMY) * KIT_DRUM_PADS + i, &k, &src);
        sb_fit_factory(s, kit_drum_name(k, src), 136, KIT_FONT_TINY);
    }
}
static void dl_group_name(char *s, int g)       /* MY KIT 1, DUSTY, 808 ... in capitals */
{
    const char *t = g < DR_NMY ? (g ? "MY KIT 2" : "MY KIT 1") : kit_drum_kit_name(g - DR_NMY);
    while (*t) { *s++ = (char)(*t >= 'a' && *t <= 'z' ? *t - 32 : *t); t++; }
    *s = 0;
}
static void dl_draw(void)                       /* the drum sound list (#121, R-634), drawn as sb_draw draws the sound browser */
{
    int k, r, y = 35, n = dl_count(dl_g), first;
    char s[40], *d;
    kit_rect(0, 22, 240, 218, KIT_RGB(10, 13, 19));
    kit_round_rect(3, 25, 234, 212, 8, ACC);
    kit_round_rect(4, 26, 232, 210, 7, SB_BG);
    for (k = 0; k < dl_ngroups(); k++) {        /* the groups down the left (a MY KIT without slices left out), how many each has */
        int on = k == dl_g, c = dl_count(k);
        if (!c) continue;
        if (on) kit_round_rect(6, y - 8, 64, 16, 4, SB_SEL_D);
        dl_group_name(s, k);
        ch_text(10, y, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, on ? FG : MUTED);
        cat_int(s, c);
        ch_text(66, y, s, KIT_FONT_TINY, KIT_ALIGN_RIGHT, on ? KIT_RGB(207, 224, 255) : KIT_RGB(74, 82, 99));
        y += 16;
    }
    kit_rect(73, 30, 1, 202, KIT_RGB(34, 41, 54));
    kit_round_rect(6, 223, 64, 11, 3, CARD);
    ch_small(38, 228, "K1 GROUP", ACC);
    dl_group_name(s, dl_g);
    ch_text(80, 36, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, ACC);
    d = cat_int(s, dl_i + 1); d = cat(d, " / "); cat_int(d, n);
    ch_text(230, 36, s, KIT_FONT_TINY, KIT_ALIGN_RIGHT, MUTED);
    first = dl_i - 5;                           /* twelve rows, the one chosen near the middle */
    if (first > n - 12) first = n - 12;
    if (first < 0) first = 0;
    for (r = 0; r < 12 && first + r < n; r++) {
        int on = first + r == dl_i;
        y = 52 + r * 15;
        if (on) kit_round_rect(77, y - 7, 156, 14, 3, ACC);
        s[0] = 0;
        dl_name(s, dl_g, first + r);
        ch_text(89, y, s, KIT_FONT_TINY, KIT_ALIGN_LEFT, on ? KIT_WHITE : FG);
    }
    for (k = 0; k < 3; k++) {                   /* more above, more below */
        if (first > 0) kit_rect(155 - k, 42 + k, 2 * k + 1, 1, MUTED);
        if (first + 12 < n) kit_rect(155 - k, 235 - k, 2 * k + 1, 1, MUTED);
    }
}
