/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1kit host backend: runs an app on a PC with no window, from a scripted input, and writes
 * what the FM-1 would show and play. Same input script syntax as fm1-live --bench, so one
 * factory scenario runs here (milliseconds) and in the emulator (the real firmware).
 *
 *   app-host ... --store FILE        the store, the sounds and the bank (kit_store_*, kit_sounds_*, kit_bank_*) from FILE at the start, back to it at the end
 *   app-host ... --one-core          kit_cores() says 1: the FM-1 after its second core was given up (D-247)
 *   app-host --list-sounds          every sound: engine, preset, their names (tab-separated)
 *   app-host --ms 3000 --keys '500:C4@100,900:C4^,1200:PLAY,1300:PLAY^,1500:e2:+3,0:pot:900' \
 *            --out DIR --snap 400,1000
 * writes DIR/audio.wav (44.1 kHz mono s16), DIR/lcd_<ms>.ppm and DIR/leds_<ms>.json at each snap,
 * DIR/log.txt (kit_log lines) and DIR/midi_out.txt (what the app sent out: ms and the message in hex).
 * T:mHEX in the script puts those MIDI bytes into the TRS jack, as in the emulator. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "kit_internal.h"

static uint16_t fb[KIT_W * KIT_H];
uint16_t *kit__fb = fb;
static uint16_t panel[KIT_W * KIT_H];           /* while a take holds the screen's first rows (#102): what the panel shows */
static int lent;
void kit__screen_lend(int rows) { if (rows) memcpy(panel, fb, sizeof panel); lent = rows; }

static uint32_t now_ms_;
static int pot = 900;                   /* where the emulator's MASTER pot rests (fm1-emu periph.rs) */
static uint8_t lights[41];
static uint32_t in_notes, in_buttons;
static int8_t in_enc[KIT_NENCS];
static uint8_t in_vel[KIT_NKEYS];
static FILE *logf, *midif;
static uint8_t flash[KIT_STORE_SECTORS + KIT_BANK_SECTORS][4096];  /* the store's sectors, then the bank's (--store FILE keeps them) */
static const char *store_path;
static int host_one_core;                      /* --one-core: kit_cores says 1 (D-247) */
static uint8_t padsf[KIT_PADS_SECTORS][4096];   /* the pads' chords (API 112), last in --store FILE */
static kit_color_t pad_rgb[KIT_NPADS];
static uint8_t xbtn_lv[KIT_NXBTNS];
static uint8_t smpf[65 * 4096];                 /* the sample slots (API 49), kept after the store and bank in --store FILE */
static int16_t *in_pcm;                         /* --input FILE: raw s16le mono 44.1 kHz, the input (as USB audio in) */
static long in_len, in_at = -1;
static long rec_from = -1, rec_to = -1;         /* --usb-rec A:B (ms): a computer records the FM-1 then (API 59) */
static FILE *usbwav;                            /* what the computer gets: DIR/usb.wav, with --usb-rec */
const uint8_t *kit__smp_base(void) { return smpf; }
void kit_on_sending(void (*fn)(int sent)) { (void)fn; }   /* API 60 (D-198): the host's screen is drawn at once */
int kit__smp_erase(int sector) { if (sector < 0 || sector >= 65) return -1; memset(smpf + sector * 4096, 0xFF, 4096); return 0; }
int kit__smp_write(int off, const void *src, int n)
{
    int i;
    if (off < 0 || n < 0 || off + n > (int)sizeof smpf) return -1;
    for (i = 0; i < n; i++) smpf[off + i] &= ((const uint8_t *)src)[i];
    return 0;
}
int kit__smp_save(int off, const void *src, int n) { return kit__smp_write(off, src, n); }

static int kit__flash_read_any(int sector, int off, uint8_t *dst, int n)
{
    if (off < 0 || off + n > 4096) return -1;
    memcpy(dst, &flash[sector][off], (size_t)n);
    return 0;
}
int kit__flash_read(int sector, int off, uint8_t *dst, int n)
{
    if (sector < 0 || sector >= KIT_STORE_SECTORS || off < 0 || off + n > 4096) return -1;
    memcpy(dst, &flash[sector][off], (size_t)n);
    return 0;
}
int kit__flash_erase(int sector)
{
    if (sector < 0 || sector >= KIT_STORE_SECTORS) return -1;
    memset(flash[sector], 0xFF, 4096);
    return 0;
}
int kit__bank_read(int sector, int off, uint8_t *dst, int n)
{
    return sector < 0 || sector >= KIT_BANK_SECTORS ? -1 : kit__flash_read_any(KIT_STORE_SECTORS + sector, off, dst, n);
}
int kit__bank_erase(int sector)
{
    if (sector < 0 || sector >= KIT_BANK_SECTORS) return -1;
    memset(flash[KIT_STORE_SECTORS + sector], 0xFF, 4096);
    return 0;
}
int kit__bank_write_at(int sector, int off, const uint8_t *src, int n)
{
    int i;
    if (sector < 0 || sector >= KIT_BANK_SECTORS || off < 0 || off + n > 4096) return -1;
    for (i = 0; i < n; i++)
        flash[KIT_STORE_SECTORS + sector][off + i] &= src[i];
    return 0;
}
int kit__flash_write(int sector, int off, const uint8_t *src, int n)
{
    int i;
    if (sector < 0 || sector >= KIT_STORE_SECTORS || off < 0 || off + n > 4096) return -1;
    for (i = 0; i < n; i++)                     /* NOR flash: programming only clears bits */
        flash[sector][off + i] &= src[i];
    return 0;
}

/* API 112 (D-491): an SMK-37's pads, when the build has them (FM1_FEAT_PADS reaches the app only, so the app asks here) */
int kit_has_pads(void) { return *(const volatile int *)&app_board_smk37; }
__attribute__((weak)) const int app_board_smk37 = 0;
void kit__pad_light(int pad, kit_color_t c) { pad_rgb[pad] = c; }
void kit__xbtn_light(int b, int level) { xbtn_lv[b] = (uint8_t)level; }
int kit__pads_read(int s, int off, uint8_t *dst, int n)
{
    if (!kit_has_pads() || s < 0 || s >= KIT_PADS_SECTORS || off < 0 || off + n > 4096) return -1;
    memcpy(dst, &padsf[s][off], (size_t)n);
    return 0;
}
int kit__pads_erase(int s)
{
    if (!kit_has_pads() || s < 0 || s >= KIT_PADS_SECTORS) return -1;
    memset(padsf[s], 0xFF, 4096);
    return 0;
}
int kit__pads_write(int s, int off, const uint8_t *src, int n)
{
    int i;
    if (!kit_has_pads() || s < 0 || s >= KIT_PADS_SECTORS || off < 0 || off + n > 4096) return -1;
    for (i = 0; i < n; i++) padsf[s][off + i] &= src[i];
    return 0;
}

static uint8_t mo_last[3];
static int mo_n, ble_sim = -1, ble_want;         /* (T:BLE:0..4 in a script: what the radio would say) */
int kit_midi_last_out(uint8_t m[3]) { m[0] = mo_last[0]; m[1] = mo_last[1]; m[2] = mo_last[2]; return kit_has_pads() ? mo_n : 0; }
int kit_ble_state(void) { return !kit_has_pads() ? KIT_BLE_NONE : !ble_want ? KIT_BLE_OFF : ble_sim >= 0 ? ble_sim : KIT_BLE_WAITING; }
void kit_ble_enable(int on) { ble_want = on != 0; }
void kit__midi_send(uint8_t st, uint8_t d1, uint8_t d2)
{
    mo_last[0] = st; mo_last[1] = d1; mo_last[2] = d2; mo_n++;
    if (midif) fprintf(midif, "%u %02x%02x%02x\n", now_ms_, st, d1, d2);
}
void kit__midi_send_rt(uint8_t b)
{
    if (midif) fprintf(midif, "%u %02x\n", now_ms_, b);
}
static int usb_sim;                             /* an SMK-37's cable: T:USB:1 in a script; out at first, as in the emulator */
int kit_midi_connected(void) { return kit_has_pads() ? usb_sim : 1; }
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t k) { (void)k; }
int kit__pot(void) { return pot; }
static int battery_raw;                 /* no divider except when driven by a test script */
int kit_battery_raw(void) { return battery_raw; }
int kit_usb_audio_connected(void) { return kit_usb_recording(); }   /* API 48: no USB on the PC, but --usb-rec */
int kit_usb_recording(void) { return rec_from >= 0 && (long)now_ms_ >= rec_from && (long)now_ms_ < rec_to; }   /* API 59 */
uint32_t kit_ms(void) { return now_ms_; }
void kit__light_set(int id, int level) { if (id >= 0 && id < 41) lights[id] = (uint8_t)level; }
void kit_log(const char *s)
{
    if (logf) fprintf(logf, "%u %s\n", now_ms_, s);
}

/* ---- the script ---- */
typedef struct { uint32_t t; int kind, id, down, vel, delta; uint8_t bytes[8]; } act_t;   /* kind 0 key/button, 1 enc, 2 pot, 3 MIDI */
static act_t acts[512];
static int nacts;

static const char *BTN[KIT_NBTNS] = { "OCTDN", "OCTUP", "FX", "SCL", "ENV", "LFO", "EDIT", "GLO",
                                      "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC" };

static int key_id(const char *n)      /* matrix id like the emulator: 0..13 buttons, 14..40 keys */
{
    char u[16];
    int i, base, acc = 0, oct, midi;
    const char *p;
    for (i = 0; n[i] && i < 15; i++) u[i] = (char)toupper((unsigned char)n[i]);
    u[i] = 0;
    for (i = 0; i < KIT_NBTNS; i++)
        if (!strcmp(u, BTN[i])) return i;
    if (u[0] == 'N' && isdigit((unsigned char)u[1])) { i = atoi(u + 1); return i < 27 ? 14 + i : -1; }
    if (u[0] == 'K' && isdigit((unsigned char)u[1])) { i = atoi(u + 1); return i < 41 ? i : -1; }
    switch (u[0]) {
    case 'C': base = 0; break; case 'D': base = 2; break; case 'E': base = 4; break;
    case 'F': base = 5; break; case 'G': base = 7; break; case 'A': base = 9; break;
    case 'B': base = 11; break; default: return -1;
    }
    p = u + 1;
    if (*p == '#') { acc = 1; p++; } else if (*p == 'B' && p[1]) { acc = -1; p++; }
    oct = atoi(p);
    midi = (oct + 1) * 12 + base + acc;
    return midi >= KIT_KEY0_NOTE && midi < KIT_KEY0_NOTE + 27 ? 14 + midi - KIT_KEY0_NOTE : -1;
}

/* API 112: an SMK-37's own controls, as ids from 100: P0..P15 the pads, CHORD REPEAT LEFT RIGHT, X48..X52 and X80..X84
 * the outer keys by MIDI note; T:F0:64 a fader, T:W0:8192 the pitch wheel (0..16383), T:W1:64 the mod wheel */
static int smk_id(const char *n)
{
    static const char *XB[KIT_NXBTNS] = { "CHORD", "REPEAT", "LEFT", "RIGHT" };
    int i;
    if (!kit_has_pads()) return -1;
    for (i = 0; i < KIT_NXBTNS; i++) if (!strcasecmp(n, XB[i])) return 120 + i;
    if ((n[0] == 'P' || n[0] == 'p') && isdigit((unsigned char)n[1])) { i = atoi(n + 1); return i < KIT_NPADS ? 100 + i : -1; }
    if ((n[0] == 'X' || n[0] == 'x') && isdigit((unsigned char)n[1])) { i = atoi(n + 1); return (i >= 48 && i <= 52) || (i >= 80 && i <= 84) ? 200 + i : -1; }
    return -1;
}

static int enc_id(const char *n)
{
    if (!strcasecmp(n, "SELECT")) return 0;
    if (!strcasecmp(n, "ALGO") || !strcasecmp(n, "ALGORITHM")) return 1;
    if (!strcasecmp(n, "PRESET") || !strcasecmp(n, "PRESETS")) return 6;
    if ((n[0] == 'K' || n[0] == 'k') && n[1] >= '1' && n[1] <= '4' && !n[2]) return 2 + n[1] - '1';
    if ((n[0] == 'e' || n[0] == 'E') && isdigit((unsigned char)n[1])) return atoi(n + 1) % KIT_NENCS;
    return -1;
}

static void parse_script(const char *s)
{
    char buf[4096], *tok, *save;
    strncpy(buf, s, sizeof buf - 1);
    buf[sizeof buf - 1] = 0;
    for (tok = strtok_r(buf, ",", &save); tok && nacts < 512; tok = strtok_r(0, ",", &save)) {
        act_t a = { 0, 0, -1, 1, 100, 0 };
        char *c1 = strchr(tok, ':'), *name, *c2, *at;
        if (!c1) continue;
        *c1 = 0;
        a.t = (uint32_t)atoi(tok);
        name = c1 + 1;
        c2 = strchr(name, ':');
        if (c2) {                                   /* T:pot:V or T:eN:+K */
            *c2 = 0;
            if (!strcasecmp(name, "batt")) { a.kind = 4; a.delta = atoi(c2 + 1); acts[nacts++] = a; continue; }
            if (!strcasecmp(name, "ble")) { a.kind = 7; a.delta = atoi(c2 + 1) & 7; acts[nacts++] = a; continue; }
            if (!strcasecmp(name, "usb")) { a.kind = 8; a.delta = atoi(c2 + 1); acts[nacts++] = a; continue; }
            if (!strcasecmp(name, "pot")) { a.kind = 2; a.delta = atoi(c2 + 1); acts[nacts++] = a; continue; }
            if (kit_has_pads() && (toupper((unsigned char)name[0]) == 'F' || toupper((unsigned char)name[0]) == 'W') && isdigit((unsigned char)name[1])) {
                a.kind = toupper((unsigned char)name[0]) == 'F' ? 5 : 6; a.id = atoi(name + 1); a.delta = atoi(c2 + 1); acts[nacts++] = a; continue;
            }
            a.kind = 1;
            a.id = enc_id(name);
            a.delta = atoi(c2 + 1);
            if (a.id >= 0) acts[nacts++] = a;
            continue;
        }
        if ((name[0] == 'm' || name[0] == 'M') && isxdigit((unsigned char)name[1])) {   /* T:mHEX: MIDI into the jack */
            int k;
            for (k = 0; name[1 + 2 * k] && name[2 + 2 * k] && k < 8; k++) {
                char hx[3] = { name[1 + 2 * k], name[2 + 2 * k], 0 };
                a.bytes[k] = (uint8_t)strtol(hx, 0, 16);
            }
            a.kind = 3;
            a.delta = k;
            acts[nacts++] = a;
            continue;
        }
        if (name[strlen(name) - 1] == '^') { a.down = 0; name[strlen(name) - 1] = 0; }
        if ((at = strchr(name, '@'))) { *at = 0; a.vel = atoi(at + 1); }
        a.id = smk_id(name);
        if (a.id < 0) a.id = key_id(name);
        if (a.id >= 0) acts[nacts++] = a;
        else fprintf(stderr, "script: unknown key '%s'\n", name);
    }
}

static void apply(const act_t *a)
{
    if (a->kind == 4) { battery_raw = a->delta; return; }
    if (a->kind == 8) { usb_sim = a->delta; return; }
    if (a->kind == 7) { ble_sim = a->delta; return; }
    if (a->kind == 2) { pot = a->delta; return; }
    if (a->kind == 3) {
        int k;
        for (k = 0; k < a->delta; k++) kit__midi_byte(1, a->bytes[k]);
        return;
    }
    if (a->kind == 1) { in_enc[a->id] = (int8_t)(in_enc[a->id] + a->delta); return; }
    if (a->kind == 5) { kit__core_ext(KIT_EV_FADER, a->id, a->delta & 127, 0); return; }
    if (a->kind == 6) { kit__core_ext(KIT_EV_WHEEL, a->id, a->id ? a->delta & 127 : a->delta >> 7, a->id ? 0 : a->delta & 127); return; }
    if (a->id >= 200) { kit__core_ext(a->down ? KIT_EV_XKEY_DOWN : KIT_EV_XKEY_UP, a->id - 200, a->vel, 0); return; }
    if (a->id >= 120) { kit__core_ext(a->down ? KIT_EV_XBTN_DOWN : KIT_EV_XBTN_UP, a->id - 120, 0, 0); return; }
    if (a->id >= 100) { kit__core_ext(a->down ? KIT_EV_PAD_DOWN : KIT_EV_PAD_UP, a->id - 100, a->down ? a->vel : 0, 0); return; }
    if (a->id < 14) {
        if (a->down) in_buttons |= 1u << a->id; else in_buttons &= ~(1u << a->id);
    } else {
        if (a->down) {
            in_notes |= 1u << (a->id - 14);
            in_vel[a->id - 14] = (uint8_t)(a->vel < 1 ? 1 : a->vel > 127 ? 127 : a->vel);
        } else {
            in_notes &= ~(1u << (a->id - 14));
        }
    }
}

/* ---- outputs ---- */
static void write_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    int i;
    if (!f) { perror(path); exit(1); }
    fprintf(f, "P6\n%d %d\n255\n", KIT_W, KIT_H);
    for (i = 0; i < KIT_W * KIT_H; i++) {
        uint16_t c = i < lent * KIT_W ? panel[i] : fb[i];   /* the panel keeps a take's rows as they were (#102) */
        unsigned char rgb[3] = { (unsigned char)((c >> 11) * 255 / 31), (unsigned char)(((c >> 5) & 63) * 255 / 63),
                                 (unsigned char)((c & 31) * 255 / 31) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void write_leds(const char *path)
{
    FILE *f = fopen(path, "w");
    int i;
    if (!f) { perror(path); exit(1); }
    fprintf(f, "{\"buttons\": [");
    for (i = 0; i < 14; i++) fprintf(f, "%s%d", i ? ", " : "", lights[i]);
    fprintf(f, "], \"keys\": [");
    for (i = 0; i < 27; i++) fprintf(f, "%s%d", i ? ", " : "", lights[14 + i]);
    if (kit_has_pads()) {
        fprintf(f, "], \"pads\": [");
        for (i = 0; i < KIT_NPADS; i++) fprintf(f, "%s%u", i ? ", " : "", pad_rgb[i]);
        fprintf(f, "], \"xbtns\": [");
        for (i = 0; i < KIT_NXBTNS; i++) fprintf(f, "%s%d", i ? ", " : "", xbtn_lv[i]);
    }
    fprintf(f, "]}\n");
    fclose(f);
}

static void put32(FILE *f, uint32_t v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); fputc((v >> 16) & 255, f); fputc(v >> 24, f); }
static void put16(FILE *f, uint32_t v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); }


/* API 94 (D-332): the computer's SysEx, as the emulator's FM1_USB_SEND ("MS:HEX;..." or "@file"): each F0..F7 message is
 * unpacked 8-to-7 and given to smx.c as device.c's ota_service would; the replies go to stdout as the emulator prints
 * them ("[ms] usb in: f0 .. f7") and to DIR/usb_sysex.txt */
static FILE *sxf;
static char *sx_env;
static void host_sysex(const uint8_t *w, int n)
{
    int i;
    printf("[%6u ms] usb in:", (unsigned)now_ms_);
    for (i = 0; i < n; i++) printf(" %02x", w[i]);
    printf("\n");
    if (sxf) { fprintf(sxf, "%u", (unsigned)now_ms_); for (i = 0; i < n; i++) fprintf(sxf, " %02x", w[i]); fprintf(sxf, "\n"); fflush(sxf); }
}
static void host_sysex_in(void)                 /* the messages due now */
{
    static char *p;
    if (!sx_env) return;
    if (!p) p = sx_env;
    while (*p) {
        char *q;
        unsigned long at = strtoul(p, &q, 10);
        static uint8_t w[2048], d[2048];
        int n = 0, i;
        uint32_t acc = 0, nb = 0, o = 0;
        if (q == p || *q != ':') { sx_env = 0; return; }
        if (at > now_ms_) return;
        q++;
        while (q[0] && q[1] && q[0] != ';' && n < (int)sizeof w) { char h[3] = { q[0], q[1], 0 }; w[n++] = (uint8_t)strtoul(h, 0, 16); q += 2; }
        p = *q == ';' ? q + 1 : q;
        if (n < 2 || w[0] != 0xF0 || w[n - 1] != 0xF7) continue;
        for (i = 1; i < n - 1; i++) {
            acc |= (uint32_t)(w[i] & 0x7F) << nb; nb += 7;
            if (nb >= 8) { if (o < sizeof d) d[o] = (uint8_t)acc; o++; acc >>= 8; nb -= 8; }
        }
        if (o <= sizeof d) kit__smx_frame(d, o);
    }
}

int main(int argc, char **argv)
{
    uint32_t total_ms = 3000, snaps[64], next_frame = 0, samples = 0;
    int nsnaps = 0, i, a = 0;
    const char *out = "work/host";
    char path[512];
    FILE *wav;
    int16_t blk[2 * KIT_BLOCK];                 /* L R (API 58) */
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--ms") && i + 1 < argc) total_ms = (uint32_t)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--keys") && i + 1 < argc) parse_script(argv[++i]);
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
        else if (!strcmp(argv[i], "--store") && i + 1 < argc) store_path = argv[++i];
        else if (!strcmp(argv[i], "--one-core")) host_one_core = 1;
        else if (!strcmp(argv[i], "--usb-rec") && i + 1 < argc) {   /* A:B ms: a computer records the FM-1 (API 59) */
            char *c = strchr(argv[++i], ':');
            rec_from = atol(argv[i]); rec_to = c ? atol(c + 1) : 1L << 30;
        }
        else if (!strcmp(argv[i], "--input") && i + 1 < argc) {   /* FILE[@MS]: the input from MS ms */
            char *f = argv[++i], *at = strchr(f, '@');
            FILE *fi;
            if (at) { *at = 0; in_at = (long)atoi(at + 1) * (KIT_FS / 1000); } else in_at = 0;
            fi = fopen(f, "rb");
            if (!fi) { perror(f); return 1; }
            fseek(fi, 0, SEEK_END); in_len = ftell(fi) / 2; fseek(fi, 0, SEEK_SET);
            in_pcm = malloc((size_t)in_len * 2);
            if (!in_pcm || fread(in_pcm, 2, (size_t)in_len, fi) != (size_t)in_len) { fprintf(stderr, "%s: cannot read\n", f); return 1; }
            fclose(fi);
        }
        else if (!strcmp(argv[i], "--list-sounds")) {   /* every engine's presets, in order: engine preset name */
            int e, p;
            for (e = 0; e < kit_engine_count(); e++)
                for (p = 0; p < kit_preset_count(e); p++)
                    printf("%d\t%d\t%s\t%s\n", e, p, kit_engine_name(e), kit_preset_name(e, p));
            return 0;
        }
        else if (!strcmp(argv[i], "--snap") && i + 1 < argc) {
            char *s = argv[++i], *tok, *save;
            for (tok = strtok_r(s, ",", &save); tok && nsnaps < 64; tok = strtok_r(0, ",", &save))
                snaps[nsnaps++] = (uint32_t)atoi(tok);
        } else { fprintf(stderr, "usage: %s [--ms N] [--keys SCRIPT] [--out DIR] [--snap MS,MS]\n", argv[0]); return 2; }
    }
    /* actions in time order (insertion sort: scripts are short) */
    for (i = 1; i < nacts; i++) {
        act_t k = acts[i];
        int j = i - 1;
        while (j >= 0 && acts[j].t > k.t) { acts[j + 1] = acts[j]; j--; }
        acts[j + 1] = k;
    }
    snprintf(path, sizeof path, "%s/log.txt", out);
    logf = fopen(path, "w");
    snprintf(path, sizeof path, "%s/midi_out.txt", out);
    midif = fopen(path, "w");
    snprintf(path, sizeof path, "%s/audio.wav", out);
    wav = fopen(path, "wb");
    if (!wav || !logf) { fprintf(stderr, "cannot write into %s (does it exist?)\n", out); return 1; }
    fwrite("RIFF\0\0\0\0WAVEfmt ", 1, 16, wav);
    put32(wav, 16); put16(wav, 1); put16(wav, 2); put32(wav, KIT_FS); put32(wav, KIT_FS * 4); put16(wav, 4); put16(wav, 16);   /* stereo (API 58) */
    fwrite("data\0\0\0\0", 1, 8, wav);
    if (rec_from >= 0) {
        snprintf(path, sizeof path, "%s/usb.wav", out);
        usbwav = fopen(path, "wb");
        if (usbwav) {
            fwrite("RIFF\0\0\0\0WAVEfmt ", 1, 16, usbwav);
            put32(usbwav, 16); put16(usbwav, 1); put16(usbwav, 2); put32(usbwav, KIT_FS); put32(usbwav, KIT_FS * 4); put16(usbwav, 4); put16(usbwav, 16);
            fwrite("data\0\0\0\0", 1, 8, usbwav);
        }
    }

    memset(flash, 0xFF, sizeof flash);
    memset(smpf, 0xFF, sizeof smpf);
    memset(padsf, 0xFF, sizeof padsf);
    if (store_path) {                           /* the store as the last run left it */
        FILE *f = fopen(store_path, "rb");
        if (f) {
            size_t got = fread(flash, 1, sizeof flash, f);   /* a file from before the bank: the store alone */
            if (got != sizeof flash && got != (size_t)KIT_STORE_SECTORS * 4096u) memset(flash, 0xFF, sizeof flash);
            if (got == sizeof flash && fread(smpf, 1, sizeof smpf, f) != sizeof smpf) memset(smpf, 0xFF, sizeof smpf);   /* before the samples */
            if (kit_has_pads() && fread(padsf, 1, sizeof padsf, f) != sizeof padsf) memset(padsf, 0xFF, sizeof padsf);   /* before the pads */
            fclose(f);
        }
    }
    kit__synth_init();
    kit__usb_sysex = host_sysex;
    kit__smx_clock = kit_ms;                /* API 94 */
    if ((sx_env = getenv("FM1_USB_SEND")) && *sx_env == '@') {   /* a file: the emulator's form */
        FILE *f = fopen(sx_env + 1, "rb");
        long len;
        sx_env = 0;
        if (f && !fseek(f, 0, SEEK_END) && (len = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) && (sx_env = malloc((size_t)len + 1))) {
            sx_env[fread(sx_env, 1, (size_t)len, f)] = 0;
        }
        if (f) fclose(f);
    }
    if (sx_env) { char pth[1024]; snprintf(pth, sizeof pth, "%s/usb_sysex.txt", out); sxf = fopen(pth, "w"); }
    app_init();
    while (now_ms_ < total_ms) {
        while (a < nacts && acts[a].t <= now_ms_) apply(&acts[a++]);
        kit__player_poll(now_ms_);
        kit__seq_main();                         /* (the song player itself runs in the render: D-246) */
        kit__store_poll(now_ms_);
        kit__bank_poll(now_ms_);
        host_sysex_in();
        kit__pads_poll(now_ms_);
        kit__smp_poll();
        if (now_ms_ >= next_frame) {             /* the main loop: ~100 passes a second */
            kit__core_poll(in_notes, in_buttons, in_enc, in_vel);
            memset(in_enc, 0, sizeof in_enc);
            app_frame(now_ms_);
            kit__dirty_y0 = KIT_H; kit__dirty_y1 = -1;
            next_frame = now_ms_ + 10;
        }
        for (i = 0; i < nsnaps; i++)
            if (snaps[i] == now_ms_) {
                snprintf(path, sizeof path, "%s/lcd_%u.ppm", out, snaps[i]);
                write_ppm(path);
                snprintf(path, sizeof path, "%s/leds_%u.json", out, snaps[i]);
                write_leds(path);
            }
        while ((uint64_t)samples * 1000u < (uint64_t)(now_ms_ + 1) * KIT_FS) {
            kit__render_at((uint32_t)((uint64_t)samples * 1000u / KIT_FS));
            kit__synth_render_st(blk, KIT_BLOCK);
            if (usbwav) {   /* the computer's copy, before the input joins it (device.c uac_tap), at the same ceiling */
                int16_t ub[2 * KIT_BLOCK];
                for (i = 0; i < 2 * KIT_BLOCK; i++) ub[i] = (int16_t)(kit_usb_recording() ? blk[i] / 2 : 0);
                fwrite(ub, 2, 2 * KIT_BLOCK, usbwav);
            }
            {   /* the input (--input): to the take and the meter, and heard at its level, as the FM-1 does with USB */
                int16_t inb[KIT_BLOCK];
                uint32_t g = kit__usb_in_gain();
                int32_t mg = kit__master_gain();   /* the monitor follows MASTER too (API 59, #63) */
                for (i = 0; i < KIT_BLOCK; i++) {
                    long k = (long)samples + i - in_at;
                    inb[i] = in_pcm && in_at >= 0 && k >= 0 && k < in_len ? in_pcm[k] : 0;
                    if (g) { int c; for (c = 0; c < 2; c++) { int32_t v = blk[2 * i + c] + (int32_t)((((inb[i] * 2 * (int32_t)g) >> 12) * mg) >> 10); blk[2 * i + c] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); } }
                }
                {   int32_t lv = (int32_t)kit__usb_in_level();   /* IN LEVEL on the take and the meter, as device.c (#98) */
                    for (i = 0; i < KIT_BLOCK; i++) { int32_t v = (inb[i] * lv) >> 12; inb[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
                }
                kit__audio_input(inb, KIT_BLOCK);
            }
            for (i = 0; i < 2 * KIT_BLOCK; i++) /* the device's -6 dBFS ceiling (device.c OUT_SHIFT 7 of 8) */
                blk[i] = (int16_t)(blk[i] / 2);
            {   /* SPEAKER off while the computer records (API 59): the FM-1's own output fades out, as device.c */
                static int32_t sg = 256;
                int32_t to = kit__hush || (!kit__usb_speaker() && kit_usb_recording()) ? 0 : 256;   /* D-203: a take saving */
                if (sg != 256 || to != 256)
                    for (i = 0; i < KIT_BLOCK; i++) {
                        int32_t gi = sg + (to - sg) * i / KIT_BLOCK;
                        blk[2 * i] = (int16_t)(blk[2 * i] * gi >> 8);
                        blk[2 * i + 1] = (int16_t)(blk[2 * i + 1] * gi >> 8);
                    }
                { static int z; z = kit__hush && !sg && !to ? z + 1 : 0; kit__hushed = z >= 2; }   /* D-203 */
                sg = to;
            }
            fwrite(blk, 2, 2 * KIT_BLOCK, wav);
            samples += KIT_BLOCK;
        }
        now_ms_++;
    }
    fflush(wav);
    fseek(wav, 4, SEEK_SET); put32(wav, 36 + samples * 4);
    fseek(wav, 40, SEEK_SET); put32(wav, samples * 4);
    if (usbwav) {
        fseek(usbwav, 4, SEEK_SET); put32(usbwav, 36 + samples * 4);
        fseek(usbwav, 40, SEEK_SET); put32(usbwav, samples * 4);
        fclose(usbwav);
    }
    fclose(wav);
    fclose(logf);
    if (midif) fclose(midif);
    if (store_path) {
        FILE *f = fopen(store_path, "wb");
        if (!f || fwrite(flash, 1, sizeof flash, f) != sizeof flash || fwrite(smpf, 1, sizeof smpf, f) != sizeof smpf ||
            (kit_has_pads() && fwrite(padsf, 1, sizeof padsf, f) != sizeof padsf)) { perror(store_path); return 1; }
        fclose(f);
    }
    return 0;
}

/* the second core (D-247): none here, the jobs run on the one (the same samples); kit_cores says what the FM-1 says:
 * 1 for an app on one core, 2 for one with app_cores = 2 unless --one-core (its fallback, as fm1-emu --flaky-core1) */
int kit__tracks_test(void)                      /* D-362: FM1_TRACKS_SPLIT=1 plans tracks for a second core, 2 all it may take */
{
    static int v = -1;
    if (v < 0) { const char *e = getenv("FM1_TRACKS_SPLIT"); v = e ? atoi(e) : 0; }
    return v;
}
int kit__core2_on(void) { return 0; }
int kit__core2_run(kit_job_fn fn, uint32_t arg) { (void)fn; (void)arg; return 0; }
int kit__core2_wait(void) { return 0; }
void kit__core_sync(void) {}
int kit_cores(void) { return *(const volatile int *)&app_cores < 2 || host_one_core ? 1 : 2; }
__attribute__((weak)) const int app_cores = 1;  /* an app without its own: one core (fm1kit.h) */
__attribute__((weak)) const int app_cache_ways = 0;   /* D-436: the host has no cache to lend */
int kit_cache_ram(void)                         /* API 110: as an FM-1 that takes it reports it (the screens match) */
{
    int w = *(const volatile int *)&app_cache_ways;
    return w <= 0 ? 0 : (w > 7 ? 7 : w) * 4096;
}
int kit_cpu_load(void) { return kit_voices_load(); }   /* API 109: the host has no real time: the estimate */
uint32_t kit_audio_late(void) { return 0; }   /* API 105: the host never plays late */
