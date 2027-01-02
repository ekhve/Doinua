/* SPDX-License-Identifier: GPL-3.0-only */
/* Ocarina, the Game mode's fifth game (ST-112, D-504), included by app.c after train.c. A forest girl of our own sits on her
 * stump with a small blue ocarina; Argi, a little light, hovers beside her. The forest is a pale pencil sketch: the big
 * note over her head is the next one, each note played runs a little more watercolour into the forest from her stump,
 * and the song's end paints it all. It waits for the child. Easy: any key; Key: the lit one, the letter in the note. A
 * wrong key in Key: Argi turns red and says nuh-uh; two in a row: a sneeze, a bubble or an acorn, in turn. PLAY: the
 * song plays itself. K1 the mode, K2 how fast PLAY is, K3 the song, K4 the music. REC on a MY SONG teaches it with its
 * rhythm; the MY SONGs are the unicorn's (a song taught in one game is there in the other). The picture is drawn from
 * shapes (ocarina_art.h, tools/ocarina/), painted here: see "the painting". */

#include "ocarina_art.h"

#define Z_STEP 50
#define Z_BAND0 5                               /* the rows the notes pass over: their background is kept (z_back) */
#define Z_BANDN 57
#define Z_NX 112                                /* where the note to play is */
#define Z_AX 31                                 /* Argi */
#define Z_AY 92
#define Z_NP 8
enum { ZG_NONE = 0, ZG_SCOLD, ZG_SNEEZE, ZG_BUBBLE, ZG_ACORN };

/* ---- the songs: a byte a note, its pitch F3..G5 and its length: pitch + 27 x (length - 1), so a plain pitch (a song
 * the unicorn learned) is a note one beat long; u_pitch ---- */
static const uint8_t Z_L4[8] = { 2, 4, 6, 8, 12, 16, 1, 3 };   /* the lengths, in quarters of a beat */
#define ZN(note, k) (uint8_t)((note) + 27 * ((k) - 1))
static int z_len4(int b) { return Z_L4[(b - 26) / 27 & 7]; }
static const uint8_t Z_SONG[] = {              /* its own, written for the game */
    ZN(60,0), ZN(64,0), 67, 64, 67, ZN(69,2), ZN(67,0), ZN(64,3), ZN(62,0), ZN(64,0), 65, 62, 65, ZN(67,2), ZN(64,0), ZN(62,3),
    ZN(60,0), ZN(64,0), 67, 64, 67, ZN(72,2), ZN(71,0), ZN(69,3), 67, 65, 64, 62, ZN(60,4) };
/* the unicorn's songs she plays too, and their rhythm: each note's length, from the start again when it runs out */
static const struct { uint8_t which; const char *len; } Z_USES[4] = {
    { 0, "1111113" }, { 2, "11111111113113000011000011113113" }, { 3, "221021010400000000000010104" }, { 4, "111111111111203" } };
#define Z_BUILT 5
#define Z_NALL (Z_BUILT + MY_SONGS)

typedef struct { int32_t x, y, vx, vy; int16_t life; uint8_t c, kind; } z_bit_t;   /* px x 256; kind 0 a spark, 1 a leaf, 2 the acorn */
static struct {
    int on, mode, speed, tune;                  /* K1, K2 (-1 slow, 0, 1 quick), K3 (K4, the music, is the unicorn's: U.quiet) */
    uint32_t q, t;
    int idx, misses, ngag;
    int32_t slide;                              /* how far the notes still have to move, px x 256 */
    int32_t idle, blow, party, title, gt;       /* ms: with no key; her note still sounding; since the end; the name's; the gag's */
    int gag, hi;                                /* hi: the note she plays (which finger is up) */
    int off_n; uint32_t off_at;                 /* the flute's note to let go */
    int arp; uint32_t arp_at;
    int teach, tn; uint32_t t_last, t_down;     /* teaching: the notes so far are in U.tbuf */
    int listen, lseg, lfrom, lend, lnext, ltick;   /* PLAY: the sequence playing, its first note, the next one's, the one's after that */
    uint8_t pq_n[8]; uint32_t pq_q[8]; int npq; /* the keys played, each taken at its step */
    /* what the screen shows */
    int tx0, tx1, ty, ty0, ty1;                 /* the part of her being painted again, and its next row */
    int sweep, more, lit, pose, argi, band, bub, zz;  /* sweep: the next row to paint; more: then once again; lit: how far the colour has run */
} Z;
static struct { z_bit_t now, was; } z_fly[Z_NP] KIT_BIG;   /* the bits flying about, and where they were drawn */
static kit_color_t z_back[Z_BANDN][KIT_W] KIT_BIG;   /* the forest behind the notes */
static uint16_t z_gap[MY_SONG_MAX] KIT_BIG;     /* teaching: how long each note was, ms */

static int z_my(void) { return Z.tune >= Z_BUILT ? Z.tune - Z_BUILT : -1; }
static int z_count(void) { return z_my() >= 0 ? set.my_len[z_my()] : Z.tune ? U_SONGS[Z_USES[Z.tune - 1].which].len : (int)sizeof Z_SONG; }
static int z_byte(int k)
{
    const char *l;
    int n = 0;
    if (z_my() >= 0) return set.my_song[z_my()][k];
    if (!Z.tune) return Z_SONG[k];
    for (l = Z_USES[Z.tune - 1].len; l[n]; n++) ;
    return U_SONGS[Z_USES[Z.tune - 1].which].n[k] + 27 * (l[k % n] - '1');
}
static int z_note(int k) { return u_pitch(z_byte(k)); }
static int z_beat(void)                         /* a beat, ms: 480, or as the song was taught (kept after its last note) */
{
    int m = z_my(), b = m >= 0 && set.my_len[m] < MY_SONG_MAX ? set.my_song[m][MY_SONG_MAX - 1] * 8 : 480;
    return b < 240 || b > 1000 ? 480 : b;
}
static const char *z_name(void)
{
    static const char *const MY[MY_SONGS] = { "MY SONG 1", "MY SONG 2", "MY SONG 3", "MY SONG 4" };
    return z_my() >= 0 ? MY[z_my()] : Z.tune ? U_SONGS[Z_USES[Z.tune - 1].which].name : "OCARINA SONG";
}

/* ---- the painting: watercolour and pencil. Everything is drawn only inside the box z_x0..z_y1, so that a part of the
 * screen can be painted again without the rest ---- */
static int z_x0, z_y0, z_x1 = KIT_W - 1, z_y1 = KIT_H - 1;
static int z_wet, z_sid, z_lit, z_la = 16;      /* painting (not flat); which shape; how far the colour has run; the lines' strength */
static kit_color_t z_pale;
static void z_mix(kit_color_t *p, kit_color_t c, int a)   /* a 0..16 */
{
    uint32_t d = *p, b = 16 - a;
    *p = (kit_color_t)(((((d >> 11) * b + (c >> 11) * a) >> 4) << 11) | (((((d >> 5) & 63) * b + ((c >> 5) & 63) * a) >> 4) << 5) | (((d & 31) * b + (c & 31) * a) >> 4));
}
static void z_put(int x, int y, kit_color_t c, int a) { kit_color_t *r; if (x >= z_x0 && x <= z_x1 && y >= z_y0 && y <= z_y1 && (r = kit_row(y))) z_mix(r + x, c, a); }
static void z_box(int x, int y, int w, int h, kit_color_t c) { int i, j; for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) z_put(i, j, c, 16); }
static uint32_t z_hash(uint32_t h) { h = (h + 7) * 2654435u; h ^= h >> 11; h *= 40503u; h ^= h >> 13; return (h >> 5) & 15; }
static int z_cloud(int x, int y, int s)         /* a slow cloudy pattern, 0..15: 16 dots share their two sides, kept */
{
    static struct { int key, a, b; } keep[2];
    int w = s == 3 && z_lit < 256, key = ((x >> 4) | y << 4 | s << 12) + 1, fx = x & 15;
    if (keep[w].key != key) {
        uint32_t h = (uint32_t)((x >> 4) + (y >> 4) * 64 + s * 4096);
        int fy = y & 15;
        keep[w].key = key;
        keep[w].a = (int)z_hash(h) * (16 - fy) + (int)z_hash(h + 64) * fy; keep[w].b = (int)z_hash(h + 1) * (16 - fy) + (int)z_hash(h + 65) * fy;
    }
    return (keep[w].a * (16 - fx) + keep[w].b * fx) >> 8;
}
static kit_color_t z_paint(kit_color_t c, int x, int y)
{
    int k = (z_cloud(x, y, z_sid < 0 ? 5 : z_sid) * 3 - 12) / 2;
    if (z_sid < 0) k = (k + 24) / 4;            /* her skin: nearly even */
    if (z_lit < 256) {                          /* the colour runs in from the stump, cloud by cloud */
        int dx = x - 120, dy = y - 200, a = z_lit * 2 - ((dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy)) / 2 - z_cloud(x, y, 3) * 5;
        if (a <= 0) c = z_pale; else if (a < 32) { kit_color_t q = z_pale; z_mix(&q, c, a >> 1); c = q; }
    }
    if (k > 8) z_mix(&c, KIT_RGB(255, 250, 236), k > 18 ? 9 : (k - 8) * 9 / 10);
    else if (k < 7) z_mix(&c, (kit_color_t)((c >> 1) & 0x7BEF), k < 0 ? 4 : (7 - k) * 4 / 7);
    if (z_sid >= 0 && !((x * 7 + y * 13 + (x * y >> 2)) & 7)) z_mix(&c, KIT_RGB(255, 250, 236), 1);   /* the paper's grain */
    return c;
}
static void z_fill(const int16_t *p, int n, kit_color_t c)   /* points in 1/16 px; soft edges: 4 lines a row */
{
    int i, y, s, y0 = 9999, y1 = -9999, x;
    uint8_t cov[KIT_W + 1];
    for (i = 0; i < n; i++) { if (p[2 * i + 1] < y0) y0 = p[2 * i + 1]; if (p[2 * i + 1] > y1) y1 = p[2 * i + 1]; }
    y0 >>= 4; y1 >>= 4;
    if (y0 < z_y0) y0 = z_y0;
    if (y1 > z_y1) y1 = z_y1;
    for (x = 0; x <= KIT_W; x++) cov[x] = 0;
    for (y = y0; y <= y1; y++) {
        int lo = KIT_W, hi = -1;
        kit_color_t *row = kit_row(y);
        for (s = 0; s < 4; s++) {
            int yy = y * 16 + 2 + s * 4, xs[12], m = 0, j, k;
            for (i = 0, j = n - 1; i < n; j = i++) {
                int ya = p[2 * j + 1], yb = p[2 * i + 1];
                if ((ya <= yy) != (yb <= yy) && m < 12) {
                    int xx = p[2 * j] + (p[2 * i] - p[2 * j]) * (yy - ya) / (yb - ya);
                    for (k = m++; k > 0 && xs[k - 1] > xx; k--) xs[k] = xs[k - 1];
                    xs[k] = xx;
                }
            }
            for (i = 0; i + 1 < m; i += 2) {
                int a = (xs[i] + 2) >> 2, b = (xs[i + 1] + 2) >> 2;
                if (a < z_x0 * 4) a = z_x0 * 4;
                if (b > z_x1 * 4 + 4) b = z_x1 * 4 + 4;
                if (a >= b) continue;
                if (a >> 2 < lo) lo = a >> 2;
                if ((b - 1) >> 2 > hi) hi = (b - 1) >> 2;
                for (x = a >> 2; x <= (b - 1) >> 2; x++) { int l = x * 4 < a ? a : x * 4, r = x * 4 + 4 > b ? b : x * 4 + 4; cov[x] = (uint8_t)(cov[x] + r - l); }
            }
        }
        for (x = lo; x <= hi; x++)
            if (cov[x]) {
                kit_color_t q = z_wet ? z_paint(c, x, y) : c;
                if (cov[x] > 15) row[x] = q; else z_mix(row + x, q, cov[x]);
                cov[x] = 0;
            }
    }
}
static void z_line(int x0, int y0, int x1, int y1, kit_color_t c)   /* soft, a pixel wide, in 1/16 px */
{
    int dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, st = ay > ax, n = ((st ? ay : ax) + 15) >> 4, i;
    for (i = 0; i < n; i++) {
        int x = x0 + dx * i / n, y = y0 + dy * i / n, f = (st ? x : y) & 15;
        if (st) { z_put(x >> 4, (y + 8) >> 4, c, (16 - f) * z_la >> 4); z_put((x >> 4) + 1, (y + 8) >> 4, c, f * z_la >> 4); }
        else { z_put((x + 8) >> 4, y >> 4, c, (16 - f) * z_la >> 4); z_put((x + 8) >> 4, (y >> 4) + 1, c, f * z_la >> 4); }
    }
}
static void z_disc(int cx, int cy, int r, kit_color_t c, int soft)   /* r in 1/8 px; soft: a glow */
{
    int x, y, R = (r >> 3) + 1, r2 = r * r, inv = (14 << 16) / r2;
    for (y = -R; y <= R; y++) {
        int h;
        if (cy + y < z_y0 || cy + y > z_y1) continue;
        for (h = R; h > 0 && (h * h + y * y) * 64 >= r2 + 2 * r + 64; h--) ;   /* only what it covers */
        for (x = -h; x <= h; x++) {
            int d = (x * x + y * y) * 64, a = soft ? (d >= r2 ? 0 : (r2 - d) * inv >> 16) : d + 9 * r < r2 ? 16 : (r2 - d) / (r + r / 8 + 1) + 8;
            if (a > 0) z_put(cx + x, cy + y, c, a > 16 ? 16 : a);
        }
    }
}
static kit_color_t z_grey(kit_color_t c)        /* the pencil sketch: nearly paper */
{
    int l = ((c >> 11) * 2 + ((c >> 5) & 63) * 3 / 2 + (c & 31)) / 6;
    return (kit_color_t)(((24 + l / 4) << 11) | ((48 + l / 2) << 5) | (22 + l / 4));
}
static int z_up = -1, z_ux, z_uy;               /* the finger that is lifted: its three shapes, moved (1/16 px) */
static void z_shapes(const uint8_t *p, int lit) /* lit: how far the colour has run, 999 all of it */
{
    int k;
    z_lit = lit;
    for (k = 0; *p != 255; k++) {
        int kind = p[0] >> 6, n = p[1], i, q, m = 0, mv = z_up >= 0 && k >= z_up && k < z_up + 3, mx = mv ? z_ux : 0, my = mv ? z_uy : 0;
        int x0 = 999, x1 = 0, y0 = 999, y1 = 0;
        kit_color_t c = Z_PAL[p[0] & 63], ink = Z_PAL[0];
        int16_t v[17 * 8];
        z_sid = k & 7; z_wet = 1; z_pale = z_grey(c);
        if ((p[0] & 63) == Z_SKIN) { z_sid = -1; ink = KIT_RGB(138, 79, 54); }
        if (lit < 120) ink = KIT_RGB(150, 138, 140);
        if (kind == 3) { z_disc(p[1], p[2], p[3], c, p[3] > 60); p += 4; continue; }
        p += 2;
        for (i = 0; i < n; i++) { int a = p[2 * i], b = p[2 * i + 1]; if (a < x0) x0 = a; if (a > x1) x1 = a; if (b < y0) y0 = b; if (b > y1) y1 = b; }
        if (x0 > z_x1 + 6 || x1 < z_x0 - 6 || y0 > z_y1 + 6 || y1 < z_y0 - 6) { p += 2 * n; continue; }   /* not in the box (6: a lifted finger) */
        for (i = 0; i < n; i++) {               /* the curve through the middles of its sides */
            const uint8_t *a = p + 2 * ((i + n - 1) % n), *b = p + 2 * i, *e = p + 2 * ((i + 1) % n);
            if (kind == 2 && (i == 0 || i == n - 1)) { v[m++] = (int16_t)(b[0] * 16 + mx); v[m++] = (int16_t)(b[1] * 16 + my); continue; }
            for (q = 0; q < 4; q++) {
                int w0 = (4 - q) * (4 - q), w1 = 2 * q * (4 - q), w2 = q * q;
                v[m++] = (int16_t)((a[0] + b[0]) * w0 / 2 + b[0] * w1 + (b[0] + e[0]) * w2 / 2 + mx);
                v[m++] = (int16_t)((a[1] + b[1]) * w0 / 2 + b[1] * w1 + (b[1] + e[1]) * w2 / 2 + my);
            }
        }
        p += 2 * n; m /= 2;
        if (kind < 2) z_fill(v, m, c);
        if (kind < 2 && lit > 250 && m > 20) {  /* the paint is darker where it dried, at its edge */
            kit_color_t dk = c;
            int o;
            z_mix(&dk, KIT_RGB(40, 30, 50), 6); z_la = 5;
            for (o = -12; o < 13; o += 24) for (i = 0; i < m; i++) { int j = i ? i - 1 : m - 1; z_line(v[2 * j] + o, v[2 * j + 1] + 6, v[2 * i] + o, v[2 * i + 1] + 6, dk); }
        }
        z_la = 13;
        if (kind != 1) for (i = kind == 2; i < m; i++) { int j = i ? i - 1 : m - 1; z_line(v[2 * j], v[2 * j + 1], v[2 * i], v[2 * i + 1], kind == 2 ? c : ink); }
        z_la = 16;
    }
    z_wet = 0;
}
static void z_star(int x, int y, kit_color_t c) { z_box(x - 4, y, 9, 1, c); z_box(x, y - 4, 1, 9, c); z_box(x - 1, y - 2, 3, 5, c); z_box(x - 2, y - 1, 5, 3, c); }
static void z_light(int cross)                  /* Argi: wings of light; cross: red, frowning */
{
    static const int8_t W[4][6] = { { -2, -4, -20, -22, -5, -26 }, { 2, -4, 20, -22, 5, -26 }, { -3, 3, -17, 12, -14, 17 }, { 3, 3, 17, 12, 14, 17 } };
    int i, j, x = Z_AX + (cross ? (Z.argi & 1 ? 3 : -3) : 0), y = Z_AY - (cross ? 2 : Z.argi & 7);
    z_disc(x, y, 30 * 8, cross ? KIT_RGB(240, 69, 46) : KIT_RGB(127, 220, 240), 1);
    z_disc(x, y, 20 * 8, cross ? KIT_RGB(255, 190, 150) : KIT_RGB(216, 251, 255), 1);
    for (i = 0; i < 4; i++) {
        int16_t v[6];
        for (j = 0; j < 6; j++) v[j] = (int16_t)((W[i][j] + (j & 1 ? y : x)) * 16);
        z_fill(v, 3, cross ? KIT_RGB(255, 217, 196) : KIT_RGB(242, 253, 255));
        for (j = 0; j < 3; j++) { int k = (j + 1) % 3; z_line(v[2 * j], v[2 * j + 1], v[2 * k], v[2 * k + 1], cross ? KIT_RGB(224, 64, 44) : KIT_RGB(88, 169, 196)); }
    }
    z_disc(x, y, 10 * 8, cross ? KIT_RGB(255, 240, 216) : KIT_WHITE, 0);
    if (cross) for (i = -1; i < 2; i += 2) { z_disc(x + i * 4, y, 14, Z_PAL[0], 0); z_line((x + i * 8) * 16, (y - 6) * 16, (x + i * 2) * 16, (y - 3) * 16, Z_PAL[0]); z_line((x + i * 4) * 16, (y + 7) * 16, x * 16, (y + 4) * 16, Z_PAL[0]); }
    for (i = 0; i < 6; i++) { int px = x - 8 + i * 37 % 17, py = y + 18 + i * 3; kit_color_t c = i & 1 ? KIT_RGB(111, 207, 230) : KIT_RGB(191, 242, 251); z_box(px - 1, py, 3, 1, c); z_box(px, py - 1, 1, 3, c); }
}
#define Z_STARS 20
static int z_her(int i) { int x = 12 + i * 89 % 218, y = 14 + i * 53 % 205; return x > 66 && x < 174 && y > 62; }   /* a star on her: not drawn */
static void z_part(int x0, int y0, int x1, int y1)   /* paint this part of the picture again, all but the notes */
{
    int i, pose = Z.pose;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > KIT_W - 1) x1 = KIT_W - 1;
    if (y1 > KIT_H - 1) y1 = KIT_H - 1;
    if (x0 > x1 || y0 > y1) return;
    z_x0 = x0; z_y0 = y0; z_x1 = x1; z_y1 = y1;
    z_box(x0, y0, x1 - x0 + 1, y1 - y0 + 1, Z.lit < 60 ? KIT_RGB(251, 245, 230) : KIT_RGB(216, 228, 172));
    z_shapes(Z_FOREST, Z.lit);
    if (Z.lit > 255)                            /* all painted: light falls between the trees */
        for (i = y0; i <= y1 && i < 190; i++) {
            int x, k;
            for (k = 0; k < 2; k++) { int a = k ? 222 - i * 46 / 190 : 176 - i * 80 / 190, b = k ? 240 - i * 26 / 190 : 206 - i * 56 / 190; for (x = a; x < b; x++) z_put(x, i, KIT_RGB(255, 250, 215), (190 - i) / 26); }
        }
    if (x1 > 45 && x0 < 195 && y1 > 60) {       /* Izar: pose 0 waiting, 1 playing, 2.. playing with a finger lifted; + 16 eyes shut */
        int f = (pose & 15) - 2;
        z_shapes(Z_BASE, 999); z_shapes(pose & 16 ? Z_SHUT : Z_OPEN, 999);
        if (f >= 0) { z_up = f < 4 ? 15 + 3 * f : 29 + 3 * (f - 4); z_ux = f < 4 ? -16 : 80; z_uy = f < 4 ? -80 : 32; }
        z_shapes(pose & 15 ? Z_PLAY : Z_IDLE, 999);
        z_up = -1;
    }
    if (Z.party) for (i = 0; i < Z_STARS; i++) if ((Z.party / 500 + i) % 3 && !z_her(i)) z_star(12 + i * 89 % 218, 14 + i * 53 % 205, i % 3 ? i % 3 == 1 ? KIT_RGB(255, 111, 159) : KIT_RGB(77, 140, 255) : KIT_RGB(244, 181, 46));
    if (x0 < 66 && y1 > 60 && y0 < 128) z_light(Z.gag && Z.gt < 1100);
    if (Z.bub > 0) {                            /* the bubble */
        int y = 152 - Z.bub * 34 / 30;
        z_disc(184, y, Z.bub * 8, KIT_RGB(191, 232, 251), 1); z_disc(184 - Z.bub * 2 / 5, y - Z.bub * 2 / 5, Z.bub + 8, KIT_WHITE, 0);
        for (i = 0; i < 32; i++) z_line(184 * 16 + d_sin(i * 32) * Z.bub / 64, y * 16 + d_sin(i * 32 + 256) * Z.bub / 64, 184 * 16 + d_sin(i * 32 + 32) * Z.bub / 64, y * 16 + d_sin(i * 32 + 288) * Z.bub / 64, KIT_RGB(77, 159, 208));
    }
    for (i = 0; i < Z_NP; i++)
        if (z_fly[i].now.life > 0) { int x = z_fly[i].now.x >> 8, y = z_fly[i].now.y >> 8; if (z_fly[i].now.kind > 1) { z_disc(x, y, 50, KIT_RGB(192, 138, 62), 0); z_box(x - 6, y - 6, 13, 4, KIT_RGB(122, 81, 54)); z_box(x, y - 8, 1, 2, Z_PAL[0]); } else if (z_fly[i].now.kind) { z_disc(x, y, 30, U_COL[z_fly[i].now.c], 0); z_disc(x + 2, y - 2, 18, U_COL[z_fly[i].now.c], 0); } else z_star(x, y, U_COL[z_fly[i].now.c]); }
}
static void z_word(int x, int y, const char *s, int font, kit_color_t c)   /* a word with the paper's edge round it */
{
    int i;
    for (i = 0; i < 8; i++) kit_text(x + "\0\2\4\0\4\0\2\4"[i] - 2, y + "\0\0\0\2\2\4\4\4"[i] - 2, s, font, KIT_ALIGN_CENTER, KIT_RGB(251, 245, 230));
    kit_text(x, y, s, font, KIT_ALIGN_CENTER, c);
}
static int z_room(int k)                        /* from note k to the next, px: the song's rhythm */
{
    int g = z_len4(z_byte(k)) * z_beat() / 64, d = k - Z.idx, lo = d == 0 ? 48 : d == 1 ? 34 : 27;
    return g < lo ? lo : g > 78 ? 78 : g;
}
static void z_drop(int x, int n, int k, int len4)   /* a note: k 0 the one to play, 1 the one after it, 2 the rest */
{
    static const uint8_t R[3] = { 23, 16, 10 }, FT[3] = { KIT_FONT_LARGE, KIT_FONT_MEDIUM, KIT_FONT_SMALL };
    int y = 37 - (n - 53) * 8 / 26, i;
    if (x < -24 || x > KIT_W + 24) return;
    for (i = 1; len4 > 6 && i < 2 + len4 / 4; i++) z_disc(x + R[k] + i * 5, y, 14, U_COL[n % 12], 0);   /* a long one trails dots */
    z_disc(x, y, R[k] * 8 + 8, Z_PAL[0], 0); z_disc(x, y, R[k] * 8, U_COL[n % 12], 0);
    if (Z.mode || Z.teach) kit_text(x - (n % 12 == 10 ? 3 : 0), y - kit_font_height(FT[k]) / 2, n % 12 == 10 ? "Bb" : U_NAMES[U_WHITE[n % 12]], FT[k], KIT_ALIGN_CENTER, KIT_RGB(44, 32, 36));
}
static void z_band(void)                        /* the notes over her head, on the forest kept behind them */
{
    int y, i, x, at[6], n = 0;
    for (y = 0; y < Z_BANDN; y++) { kit_color_t *r = kit_row(Z_BAND0 + y); for (x = 0; x < KIT_W; x++) r[x] = z_back[y][x]; }
    z_x0 = 0; z_x1 = KIT_W - 1; z_y0 = Z_BAND0; z_y1 = Z_BAND0 + Z_BANDN - 1;
    if (Z.teach) {
        for (i = Z.tn > 4 ? Z.tn - 4 : 0; i < Z.tn; i++) { int b = Z.tn - 1 - i; z_drop(Z_NX - (b ? 14 + b * 26 : 0), U.tbuf[i], b ? 2 : 0, 0); }
        if (!Z.tn) z_word(120, 24, "Teach me!", KIT_FONT_MEDIUM, Z_PAL[0]);
        z_disc(226, 16, 44, KIT_RGB(224, 58, 58), 0);
    } else if (!z_count()) { z_word(70, 24, "Teach me!", KIT_FONT_MEDIUM, Z_PAL[0]); z_word(186, 27, "press REC", KIT_FONT_SMALL, KIT_RGB(192, 58, 52)); }
    else if (!Z.party) {
        for (i = Z.idx, x = Z_NX + (Z.slide >> 8); i < z_count() && x < KIT_W + 24 && n < 6; i++) { at[n++] = x; x += z_room(i); }
        while (n--) z_drop(at[n], z_note(Z.idx + n), n > 2 ? 2 : n, z_len4(z_byte(Z.idx + n)));
    }
    if (Z.gag == ZG_SCOLD && Z.gt < 1100) z_word(46, 36, "Nuh-uh!", KIT_FONT_SMALL, KIT_RGB(200, 50, 31));
    if (Z.gag == ZG_SNEEZE && Z.gt > 600) z_word(52, 36, "Atchoo!", KIT_FONT_SMALL, Z_PAL[0]);
}

/* ---- sound: a flute, the unicorn's pad and bass under it ---- */
static void z_hush(void) { if (Z.off_at) kit_track_note_off(A_MEL, Z.off_n); Z.off_at = 0; }
static void z_flute(int n, int ms) { z_hush(); kit_track_note_on(A_MEL, n, 100); Z.off_n = n; Z.off_at = Z.t + (uint32_t)ms; }
static void z_show(int n, int ms)               /* she plays note n: a finger goes up, the colour runs on */
{
    Z.hi = n; Z.blow = ms; Z.idle = 0;
    if (z_count() && !Z.teach) { Z.slide += z_room(Z.idx) << 8; Z.idx++; Z.lit = 30 + Z.idx * 85 / z_count(); if (Z.sweep >= KIT_H) Z.sweep = 0; else Z.more = 1; }
    Z.band = 1;
}
static void z_sing(int b) { int ms = z_len4(b) * z_beat() / 4; z_flute(u_pitch(b), ms * 9 / 10); u_pad(u_pitch(b)); z_show(u_pitch(b), ms); }

static void z_reset(void)                       /* the song from its first note, the forest a sketch again */
{
    Z.idx = Z.misses = 0; Z.slide = 0; Z.idle = Z.blow = Z.party = 0; Z.gag = ZG_NONE; Z.bub = 0; Z.arp = -1;
    Z.lit = 0; Z.sweep = 0; Z.more = 0; Z.band = 1;
}
static void z_key(void) { u_key_of(z_my()); }
static void z_listen(int on);
static void z_enter(void)
{
    int t;
    for (t = 0; t < KIT_NTRACKS; t++) { A.saved_e[t] = kit_track_engine(t); A.saved_p[t] = kit_track_preset(t); }   /* (one game at a time) */
    kit_seq_stop();
    kit_track_sound(A_MEL, 5, 3);               /* Organ wheel: SOFT FLUTE */
    kit_track_sound(KIT_TRACK_DRUMS, KIT_ENGINE_DRUMS, 0);
    kit_track_sound(KIT_TRACK_CHORDS, 1, 1);    /* Analog: SOFT PAD */
    kit_track_sound(KIT_TRACK_BASS, 1, 7);      /* Analog: SUB BASS */
    A.saved_rv = kit_reverb_of(); kit_reverb(U.quiet ? 0 : 40);
    Z.on = 1; Z.q = kit_ms() / Z_STEP; Z.t = Z.q * Z_STEP; Z.npq = 0; Z.teach = 0; Z.listen = 0; Z.off_at = 0; Z.title = -1;
    Z.pose = 0; Z.argi = 0; Z.zz = 0; Z.ty = 1; Z.ty1 = 0; U.chord = 0;
    for (t = 0; t < Z_NP; t++) z_fly[t].now.life = 0;
    for (t = 0; t < Z_BANDN * KIT_W; t++) z_back[0][t] = KIT_RGB(251, 245, 230);
    kit_rect(0, 0, KIT_W, KIT_H, KIT_RGB(251, 245, 230));
    z_reset(); z_key();
}
static void z_leave(void)
{
    int t;
    if (Z.listen) z_listen(0);
    for (t = 0; t < KIT_NTRACKS; t++) kit_track_sound(t, A.saved_e[t], A.saved_p[t]);
    kit_reverb(A.saved_rv);
    U.chord = 0; Z.teach = 0;                   /* (left while teaching: not kept) */
    kit_lights_off();
    Z.on = 0;
}

/* PLAY: the song on the song player, in the audio's own time (as a_listen), its two sequences taking turns: each holds the
 * notes that start within 64 beats. A beat is 12 ticks at half the tempo, so that a long song needs fewer turns */
static int z_segment(int h, int from0)          /* fill sequence h from note from0: the first note of the one after it */
{
    static const uint8_t SP[3] = { 7, 10, 13 };
    int pos = 0, bpm = 30000 / z_beat() * SP[Z.speed + 1] / 10, c = 0, from = 0, k, stop = z_count(), cut = 0;
    for (k = from0; k < z_count(); k++) {       /* all the rest, or up to the last note that starts on a bar line */
        int l = z_len4(z_byte(k)) * 3;
        if (k > from0 && pos % KIT_TICKS_PER_BAR == 0) cut = k;
        if (pos + l > 8 * KIT_TICKS_PER_BAR) { stop = cut ? cut : k; break; }
        pos += l;
    }
    kit_song_init(&a_song[h], bpm < 40 ? 40 : bpm, 8);
    for (k = from0, pos = 0; k <= stop; k++) {
        int end = k == stop, l = end ? 0 : z_len4(z_byte(k)) * 3, n = end ? 0 : z_note(k), d = end || U.quiet ? 0 : U_CHORD_OF[U.minor][(n - U.tonic + 120) % 12], i, cn[4];
        if (c) { u_chord_notes(c, cn); for (i = 0; i < 3; i++) if (d && cn[i] % 12 == n % 12) d = c; }   /* the pad as u_pad plays it: kept while the note is in its chord */
        if (c && d != c) for (i = 0; i < 4; i++) kit_song_add(&a_song[h], i < 3 ? KIT_TRACK_CHORDS : KIT_TRACK_BASS, from, pos - from, cn[i], i < 3 ? U_PADV : U_BASSV);
        if (d != c) { c = d; from = pos; }
        if (!end) kit_song_add(&a_song[h], A_MEL, pos, l - 1, n, 100);
        pos += l;
    }
    if (stop < z_count()) a_song[h].bars = (uint8_t)((pos + KIT_TICKS_PER_BAR - 1) / KIT_TICKS_PER_BAR);
    return stop;
}
static void z_listen(int on)
{
    int t;
    z_hush(); u_pad_off();
    if (!on) {
        kit_seq_stop();
        for (t = 0; t < KIT_NTRACKS; t++) { rl_apply(t); if (sq_q[t] || sq_sw[t]) sq_apply(t); }   /* the tracks' GRID, FEEL back */
        Z.listen = 0;
        return;
    }
    Z.lseg = 0; Z.lfrom = 0; Z.lend = z_segment(0, 0); Z.ltick = 0;
    if (Z.lend < z_count()) Z.lnext = z_segment(1, Z.lend);
    for (t = 0; t < KIT_NTRACKS; t++) { kit_seq_quantize(t, 0, 100); kit_seq_feel(t, 0); }   /* as written */
    kit_seq_follow(0);
    kit_seq_play(&a_song[0]);
    Z.listen = 1;
}
static void z_listen_poll(void)                 /* the frame: where the song is; she follows it */
{
    kit_song_t *s = kit_seq_song();
    int tick = kit_seq_tick(), k, pos = 0;
    if (!s || tick < 0) { z_listen(0); z_reset(); return; }
    if (s != &a_song[Z.lseg]) {                 /* the other one plays now: fill the one it left with what comes after */
        Z.lseg ^= 1; Z.lfrom = Z.lend; Z.lend = Z.lnext; Z.ltick = 0;
        if (Z.lend < z_count()) Z.lnext = z_segment(Z.lseg ^ 1, Z.lend);
    }
    if (Z.lend < z_count() && tick >= (s->bars - 1) * KIT_TICKS_PER_BAR) kit_seq_next(&a_song[Z.lseg ^ 1]);   /* its last bar */
    for (k = Z.lfrom; k < Z.lend; k++) {
        if (tick < pos) break;
        if (k >= Z.idx) z_show(z_note(k), z_len4(z_byte(k)) * z_beat() / 4);
        pos += z_len4(z_byte(k)) * 3;
    }
    if (Z.idx >= z_count() && (tick >= pos + 24 || tick < Z.ltick)) { z_listen(0); z_reset(); return; }
    Z.ltick = tick;
}

/* teaching (REC on a MY SONG): each note with how long it was; REC or SAVE keeps it, K1 back takes back the last */
static void z_teach_on(void) { z_hush(); u_pad_off(); z_reset(); Z.teach = 1; Z.tn = 0; Z.title = 0; }
static void z_teach_save(void)
{
    int m = z_my(), i, j, beat = 0;
    Z.teach = 0;
    if (Z.tn > 0) {
        z_gap[Z.tn - 1] = (uint16_t)(Z.t_down ? Z.t_down : 400);   /* the last: as long as it was held */
        for (i = 0; i < Z.tn; i++) {            /* a beat: the middle one of the lengths */
            int less = 0, same = 0;
            for (j = 0; j < Z.tn; j++) { less += z_gap[j] < z_gap[i]; same += z_gap[j] == z_gap[i]; }
            if (less <= Z.tn / 2 && less + same > Z.tn / 2) beat = z_gap[i];
        }
        while (beat > 1000) beat /= 2;
        while (beat && beat < 250) beat *= 2;
        for (i = 0; i < Z.tn; i++) {            /* each length: the nearest of the eight */
            int k = 1, best = 1 << 30;
            for (j = 0; j < 8; j++) { int d = z_gap[i] * 4 - Z_L4[j] * beat; if (d < 0) d = -d; if (d < best) { best = d; k = j; } }
            set.my_song[m][i] = ZN(U.tbuf[i], k);
        }
        if (Z.tn < MY_SONG_MAX) set.my_song[m][MY_SONG_MAX - 1] = (uint8_t)(beat / 8);
        set.my_len[m] = (uint8_t)Z.tn;
        settings_save();
        kit_sfx(KIT_SFX_CHIRP, 5);
    }
    z_reset(); z_key();
}
static void z_teach_note(int n)
{
    while (n < KIT_DRUM_LO) n += 12;
    while (n > KIT_DRUM_LO + KIT_NKEYS - 1) n -= 12;
    if (Z.tn >= MY_SONG_MAX) return;
    if (Z.tn) { uint32_t g = Z.t - Z.t_last; z_gap[Z.tn - 1] = (uint16_t)(g > 4000 ? 4000 : g < 50 ? 50 : g); }
    U.tbuf[Z.tn++] = (uint8_t)n; Z.t_last = Z.t; Z.t_down = 0;
    z_flute(n, 450); z_show(n, 450);
}

/* ---- playing ---- */
static void z_bits(int kind, int n, int x, int y)   /* n bits fly out from x, y */
{
    int i;
    for (i = 0; i < n; i++) {
        z_bit_t *b = &z_fly[i].now;
        b->x = x << 8; b->y = y << 8; b->vx = d_sin(i * 1024 / n + 40) * (40 + i % 3 * 20) / 4; b->vy = d_sin(i * 1024 / n + 296) * (30 + i % 3 * 12) / 4 - 4000;
        b->life = 900; b->kind = (uint8_t)kind; b->c = (uint8_t)(kind ? i & 1 ? 3 : 5 : i * 5 % 12);
    }
}
static void z_gag(int g) { Z.gag = g; Z.gt = 0; Z.band = 1; }
static void z_press_now(int n)
{
    int was_idle = Z.idle > 20000;
    Z.idle = 0;
    if (was_idle) Z.zz = 1;                     /* (awake: the z's are painted over) */
    if (n >= 128) {                             /* a key let go, while teaching: how long the last note was held */
        if (Z.tn && U.tbuf[Z.tn - 1] == n - 128 && !Z.t_down) { uint32_t g = Z.t - Z.t_last; Z.t_down = g < 50 ? 50 : g > 2000 ? 2000 : g; }
        return;
    }
    if (Z.teach) { z_teach_note(n); return; }
    if (Z.listen) return;
    if (Z.party || !z_count()) { z_flute(n, 300); Z.hi = n; Z.blow = 300; return; }
    if (Z.mode && n != z_note(Z.idx)) {         /* the wrong key: Argi; two in a row, something silly */
        if (++Z.misses < 2) { z_gag(ZG_SCOLD); kit_sfx(KIT_SFX_CHIRP, 6); u_hit(19, 50); }
        else { Z.misses = 0; z_gag(ZG_SNEEZE + Z.ngag++ % 3); }
        return;
    }
    Z.misses = 0;
    z_sing(z_byte(Z.idx));
    if (Z.idx >= z_count()) { Z.party = 1; Z.lit = 999; Z.sweep = 0; Z.more = 0; Z.arp = 0; Z.arp_at = Z.t + 600; }
}
static void z_step(void)
{
    int i;
    Z.t += Z_STEP;
    if (Z.off_at && (int32_t)(Z.t - Z.off_at) >= 0) z_hush();
    if (Z.slide) { Z.slide -= Z.slide / 3 + 256; if (Z.slide < 256) Z.slide = 0; Z.band = 1; }
    if (Z.blow > 0) Z.blow -= Z_STEP;
    if (Z.title > 0) Z.title -= Z_STEP;
    if (!Z.teach && !Z.listen && !Z.party && z_count()) {
        Z.idle += Z_STEP;
        if (Z.idle == 8000) kit_sfx(KIT_SFX_CHIRP, 4);   /* Argi: play with us? */
        if (Z.idle == 20000) Z.zz = 1;          /* asleep, until a key */
    }
    if (Z.party) {
        static const uint8_t JOY[7] = { 72, 76, 79, 84, 79, 84, 88 };
        Z.party += Z_STEP;
        if (Z.arp >= 0 && Z.arp < 7 && (int32_t)(Z.t - Z.arp_at) >= 0) { z_flute(JOY[Z.arp++], 100); Z.arp_at = Z.t + 110; }
        if (Z.party == 2501) u_pad_off();
        if (Z.party > 8000) z_reset();
    }
    if (Z.gag) {
        int was = Z.gt;
        Z.gt += Z_STEP;
#define Z_AT(ms) (was < (ms) && Z.gt >= (ms))
        if (Z.gag == ZG_SNEEZE && Z_AT(600)) { kit_sfx(KIT_SFX_SNEEZE, 7); z_bits(1, 6, 120, 150); Z.band = 1; }
        if (Z.gag == ZG_BUBBLE) {
            if (Z_AT(50)) kit_sfx(KIT_SFX_PFFT, 6);
            Z.bub = Z.gt < 1050 ? 4 + Z.gt / 40 : 0;
            if (Z_AT(1050)) { kit_sfx(KIT_SFX_PLOP, 7); z_bits(0, 8, 184, 118); }
        }
        if (Z.gag == ZG_ACORN) {
            if (Z_AT(50)) { z_bits(2, 1, 120, 70); z_fly[0].now.vx = 0; z_fly[0].now.vy = 0; }
            if (Z_AT(400)) { u_hit(20, 90); z_bits(0, 5, 120, 90); z_bits(2, 1, 120, 82); z_fly[0].now.vx = 9000; z_fly[0].now.vy = -12000; }
        }
        if (Z.gt >= 1700) { Z.gag = ZG_NONE; Z.band = 1; }
        if (Z_AT(1100)) Z.band = 1;
    }
    for (i = 0; i < Z_NP; i++)
        if (z_fly[i].now.life > 0) { z_bit_t *b = &z_fly[i].now; b->life -= Z_STEP; b->x += b->vx / 20; b->y += b->vy / 20; b->vy += 1400; }
}

static void z_again(int x0, int y0, int x1, int y1)   /* she moved: paint this part again, a strip a frame (the notes do not wait) */
{
    if (Z.ty <= Z.ty1) {                        /* not done with the last one: both */
        if (Z.tx0 < x0) x0 = Z.tx0;
        if (Z.tx1 > x1) x1 = Z.tx1;
        if (Z.ty0 < y0) y0 = Z.ty0;
        if (Z.ty1 > y1) y1 = Z.ty1;
    }
    Z.tx0 = x0; Z.tx1 = x1; Z.ty = Z.ty0 = y0; Z.ty1 = y1;
}

/* ---- the frame: only what changes is painted, the quickest first ---- */
static void z_draw(void)
{
    static uint8_t bub_was, stars_was, turn;
    int i, pose, busy = 0, wait = !Z.slide && !Z.gag, sleep = Z.idle >= 20000, argi;
    /* she: a finger up for the note she plays; the ocarina down when she has not played for 2 s */
    pose = Z.party ? 17 : Z.blow > 0 ? 18 + Z.hi * 5 % 8 : (Z.idx || Z.teach) && Z.idle < 2000 && !Z.gag ? 17 : 0;
    if (Z.gag == ZG_SNEEZE || (Z.gag == ZG_ACORN && Z.gt > 400) || sleep || (!pose && wait && Z.idle % 4600 > 4400)) pose |= 16;
    if (pose != Z.pose) {
        int old = Z.pose, f = (old & 15) - 2, g = (pose & 15) - 2;
        Z.pose = pose;
        if ((pose & 15 ? 1 : 0) != (old & 15 ? 1 : 0)) z_again(66, 104, 174, 214);   /* the arms, the ocarina and the eyes */
        else {
            if ((pose ^ old) & 16) z_again(92, 104, 148, 153);
            if (f != g && f >= 0) z_again(f < 4 ? 88 : 120, f < 4 ? 155 : 168, f < 4 ? 120 : 154, f < 4 ? 196 : 205);
            if (f != g && g >= 0) z_again(g < 4 ? 88 : 120, g < 4 ? 155 : 168, g < 4 ? 120 : 154, g < 4 ? 196 : 205);
        }
    }
    if (Z.ty <= Z.ty1) { int y = Z.ty; busy = 1; Z.ty += Z.tx1 - Z.tx0 > 60 ? 24 : 48; z_part(Z.tx0, y, Z.tx1, Z.ty - 1 < Z.ty1 ? Z.ty - 1 : Z.ty1); }
    if (Z.bub != bub_was) {                     /* the bubble, where it was and is */
        int r = (Z.bub > bub_was ? Z.bub : bub_was) + 2;
        z_part(184 - r, 152 - r * 34 / 30 - r - 2, 184 + r, 154 - (r - 6) * 34 / 30 + r);
        bub_was = Z.bub;
    }
    for (i = 0; i < Z_NP; i++) {                /* the bits */
        z_bit_t *b = &z_fly[i].now, o = z_fly[i].was;
        if (o.life <= 0 && b->life <= 0) continue;
        if (o.life > 0 && o.x == b->x && o.y == b->y && b->life > 0) continue;
        z_fly[i].was = *b;
        {                                       /* the box round where it was and where it is */
            int ax = o.x >> 8, ay = o.y >> 8, bx = b->x >> 8, by = b->y >> 8, y;
            if (o.life <= 0) { ax = bx; ay = by; } else if (b->life <= 0) { bx = ax; by = ay; }
            y = (ay < by ? ay : by) - 8;
            z_part((ax < bx ? ax : bx) - 8, y < Z_BAND0 + Z_BANDN ? Z_BAND0 + Z_BANDN : y, (ax > bx ? ax : bx) + 8, (ay > by ? ay : by) + 8);
        }
    }
    /* Argi: five hovering steps a second, still while the notes slide; red and shaking when he scolds */
    argi = Z.gag && Z.gt < 1100 ? 16 + Z.gt / 100 : "\0\1\2\3\3\2\1\0"[Z.t / 200 & 7];
    if (busy) ;                                 /* one slow thing a frame */
    else if (argi != Z.argi && !Z.slide) { Z.argi = argi; z_part(0, Z_BAND0 + Z_BANDN, 66, 126); }
    else if (Z.sweep < KIT_H && (!Z.slide || Z.listen || (++turn & 3) == 0)) {   /* the colour runs on: a strip of the picture a frame */
        int y = Z.sweep, n = Z.sweep < 62 ? 19 : 15, x;
        z_part(0, y, KIT_W - 1, y + n - 1);
        for (i = y; i < y + n; i++)
            if (i >= Z_BAND0 && i < Z_BAND0 + Z_BANDN) { kit_color_t *r = kit_row(i); for (x = 0; x < KIT_W; x++) z_back[i - Z_BAND0][x] = r[x]; Z.band = 1; }
        Z.sweep += n;
        if (Z.sweep >= KIT_H) { Z.zz = 1; if (Z.more) { Z.more = 0; Z.sweep = 0; } }
    } else if (Z.party && Z.party / 500 != stars_was) {   /* the stars twinkle */
        stars_was = Z.party / 500;
        for (i = 0; i < Z_STARS; i++) { int x = 12 + i * 89 % 218, y = 14 + i * 53 % 205; if (y > Z_BAND0 + Z_BANDN + 4 && (stars_was + i) % 3 < 2) z_part(x - 4, y - 4, x + 4, y + 4); }
    }
    if (Z.zz && Z.sweep >= KIT_H) { z_part(166, 78, 214, 124); if (sleep) for (i = 0; i < 3; i++) z_word(176 + i * 12, 104 - i * 12, "z", i ? KIT_FONT_MEDIUM : KIT_FONT_SMALL, Z_PAL[0]); Z.zz = 0; }
    if (Z.title >= 0 && Z.sweep >= KIT_H) {     /* the song's name, for a moment */
        if (Z.title > 0) z_word(120, 216, z_name(), KIT_FONT_SMALL, Z_PAL[0]); else { z_part(0, 205, KIT_W - 1, KIT_H - 1); Z.title = -1; }
    }
    if (Z.band) { Z.band = 0; z_band(); }
}
static void z_lights(void)
{
    int k, want = Z.listen ? (Z.blow > 0 ? Z.hi : -1) : Z.mode && !Z.party && z_count() ? z_note(Z.idx) : -1;
    for (k = 0; k < KIT_NKEYS; k++)
        kit_key_light(k, Z.teach || (!Z.mode && !Z.listen) ? KIT_LIGHT_BREATH : KIT_DRUM_LO + k == want ? KIT_LIGHT_ON : KIT_LIGHT_OFF);
    kit_btn_light(KIT_BTN_PLAY, Z.listen ? KIT_LIGHT_ON : z_count() && !Z.teach ? KIT_LIGHT_DIM : KIT_LIGHT_OFF);
    kit_btn_light(KIT_BTN_REC, Z.teach ? KIT_LIGHT_ON : z_my() >= 0 ? KIT_LIGHT_DIM : KIT_LIGHT_OFF);
}
static void z_press(int n, uint32_t at) { if (Z.npq < 8) { Z.pq_n[Z.npq] = (uint8_t)n; Z.pq_q[Z.npq] = at / Z_STEP; Z.npq++; } }

static int z_event(const kit_event_t *e)
{
    if (e->type == KIT_EV_KEY_DOWN) { z_press(KIT_DRUM_LO + e->id, kit_event_ms()); return 1; }
    if (e->type == KIT_EV_MIDI_NOTE_ON) { z_press(e->id, kit_ms()); return 1; }
    if (Z.teach && e->type == KIT_EV_KEY_UP) { z_press(128 + KIT_DRUM_LO + e->id, kit_event_ms()); return 1; }
    if (e->type == KIT_EV_BTN_DOWN && (e->id == KIT_BTN_REC || e->id == KIT_BTN_SAVE)) {
        if (Z.teach) z_teach_save();
        else if (e->id == KIT_BTN_REC && z_my() >= 0) { if (Z.listen) z_listen(0); z_teach_on(); }
        return 1;
    }
    if (e->type == KIT_EV_BTN_DOWN && e->id == KIT_BTN_PLAY && !Z.teach) {
        int on = !Z.listen && z_count();
        if (Z.listen) z_listen(0);
        z_reset(); Z.npq = 0;
        if (on) z_listen(1);
        return 1;
    }
    if (e->type != KIT_EV_ENC) return 1;
    if (e->id == KIT_ENC_KNOB1) {
        if (!Z.teach) { Z.mode = e->delta > 0; Z.band = 1; }
        else if (e->delta < 0 && Z.tn) { Z.tn--; Z.band = 1; }
    }
    if (e->id == KIT_ENC_KNOB2) { Z.speed += e->delta > 0 ? 1 : -1; Z.speed = Z.speed < -1 ? -1 : Z.speed > 1 ? 1 : Z.speed; if (Z.listen) { z_listen(0); z_reset(); } }
    if (e->id == KIT_ENC_KNOB3 && !Z.teach) {
        if (Z.listen) z_listen(0);
        z_hush(); u_pad_off();
        Z.tune = (Z.tune + (e->delta > 0 ? 1 : Z_NALL - 1)) % Z_NALL; Z.title = 1600;
        z_reset(); z_key();
    }
    if (e->id == KIT_ENC_KNOB4 && (e->delta > 0) == U.quiet) {
        U.quiet = !U.quiet; kit_reverb(U.quiet ? 0 : 40); u_pad_off();
        if (Z.listen) { z_listen(0); z_reset(); }
    }
    return 1;
}
static void z_frame(uint32_t now)
{
    int moved = 0;
    if (!Z.on) { z_enter(); moved = 1; }
    while (Z.q < now / Z_STEP) {
        int j, k = 0;
        for (j = 0; j < Z.npq; j++)
            if (Z.pq_q[j] <= Z.q) z_press_now(Z.pq_n[j]);
            else { Z.pq_n[k] = Z.pq_n[j]; Z.pq_q[k] = Z.pq_q[j]; k++; }
        Z.npq = k;
        Z.q++; z_step(); moved = 1;
    }
    if (Z.listen) { z_listen_poll(); moved = 1; }
    if (!moved && Z.sweep >= KIT_H) return;
    z_lights();                                 /* first: the key with its note */
    z_draw();
}
