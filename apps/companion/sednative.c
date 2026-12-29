/* SPDX-License-Identifier: GPL-3.0-only */
/* D-263: the six Felucca engines' two pages drawn as the Sound Lab draws them (docs/labs/sound-edit-lab.html: drawAnaOsc,
 * drawAnaFilter, drawPhase, drawPhaseLine, drawLofiChip, drawLofiMotion, drawTrioOsc, drawTrioTone, drawOrganBars,
 * drawOrganTone, drawNoiseSrc, drawNoiseMove; Grain's drawGrain, drawGrainMotion, D-300), in 32-bit integers: values per mille (-1000..1000), phases per mille of a
 * cycle. The box is 4, 34, 232 x 120; a plot runs x 8..232, around y 94 (the lab's natPlot). No words. */
enum { SN_ANALOG = 1, SN_PHASE, SN_LOFI, SN_TRIO, SN_WHEEL, SN_NOISE, SN_GRAIN = KIT_ENGINE_GRAIN };
static int sn_e[8];
static kit_color_t sn_col;
#define SN_YEL KIT_RGB(255, 209, 102)
#define SN_CYN KIT_RGB(111, 214, 255)
#define SN_PUR KIT_RGB(199, 155, 255)
#define SN_RED KIT_RGB(255, 107, 107)

static int sn_clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int sn_cos(int p) { return sed_isin(p + 250); }   /* cos, per mille, p per mille of a cycle */

/* a plot of n + 1 points: f(i) per mille, around cy with amp px, x 8..232; thick 2 doubles the line */
static void sn_plot(int n, int (*f)(int), int cy, int amp, int lo, int hi, kit_color_t c, int thick)
{
    int i, lx = 8, ly = cy;
    for (i = 0; i <= n; i++) {
        int x = 8 + 224 * i / n, y = sn_clamp(cy - sn_clamp(f(i), -1000, 1000) * amp / 1000, lo, hi);
        if (i) { kit_line(lx, ly, x, y, c); if (thick > 1) kit_line(lx, ly + 1, x, y + 1, c); }
        lx = x; ly = y;
    }
}

/* a biquad's response as WebAudio draws it (lab natCurve), 20 Hz .. 20 kHz on x 6..234: 0 dB at zero_y, 120 px for 60 dB.
 * type 0 low-pass, 1 band-pass, 2 high-pass, 3 notch; q_db: Q in dB x 256 (low-, high-pass), q_lin: Q x 256 (the others) */
static void sn_curve(int type, int hz, int q256, int zero_y, int top, int bottom, kit_color_t color)
{
    int i, last = zero_y, lfc, qdb = 0;
    uint32_t qq;
    if (type == 0 || type == 2) {               /* WebAudio's low- and high-pass Q are dB: 10^(Q / 20) */
        int q8 = (int)(sed_exp2_q16(q256 * 85 / 512) >> 8);     /* dB / 6.02 octaves: x 256 / 6.02 / 256 */
        qq = (uint32_t)(q8 * q8) >> 10;
    } else {
        qq = (uint32_t)(q256 * q256) >> 10;
        qdb = (sed_log2_q8((uint32_t)(q256 > 1 ? q256 : 1)) - 8 * 256) * 1541 >> 8;   /* 20 log10 Q, Q8 dB */
    }
    if (!qq) qq = 1;
    if (hz > 21000) hz = 21000;
    lfc = sed_warp_q8(sed_log2_q8((uint32_t)(hz > 1 ? hz : 1)));
    for (i = 0; i <= 114; i++) {
        int lu = sed_warp_q8(1106 + 2552 * i / 114) - lfc, den, db, y;
        if (lu <= -3 * 256) den = 0;
        else if (lu >= 3 * 256) den = lu * 3083 >> 8;  /* 12 dB an octave: (f / fc)^4 */
        else {
            int u2 = (int)(sed_exp2_q16(2 * lu) >> 8), a = 256 - u2;   /* (f / fc)^2, Q8 */
            uint32_t amag = (uint32_t)(a * a) + ((uint32_t)u2 << 14) / qq;
            den = (sed_log2_q8(amag ? amag : 1) - 4096) * 771 >> 8;
        }
        if (type == 0) db = -den;
        else if (type == 2) db = (lu * 3083 >> 8) - den;
        else if (type == 1) db = (lu * 1541 >> 8) - qdb - den;
        else {                                  /* 20 log10 |1 - u| */
            int u2 = lu >= 6 * 256 ? 1 << 20 : lu <= -6 * 256 ? 0 : (int)(sed_exp2_q16(2 * lu) >> 8), a = u2 > 256 ? u2 - 256 : 256 - u2;
            db = (a ? (sed_log2_q8((uint32_t)a) - 8 * 256) * 1541 >> 8 : -60 * 256) - den;
        }
        y = sn_clamp(zero_y - db * (bottom - top + 4) / (128 * 120), top, bottom);
        if (i) { kit_line(6 + 228 * (i - 1) / 114, last, 6 + 228 * i / 114, y, color); kit_line(6 + 228 * (i - 1) / 114, last + 1, 6 + 228 * i / 114, y + 1, color); }
        last = y;
    }
}

/* ---- ANALOG */
static int sn_awave(int w, int p)
{
    p = sed_m1k(p);
    switch (w) {
    case 0: return 1000 - 2 * p;
    case 1: return p < 500 ? 1000 : -1000;
    case 2: return sed_itri(p);
    case 3: return sed_isin(p);
    default: return p < 300 ? 1000 : -1000;
    }
}
static int sn_ana_w1(void) { return sn_e[0] >= 5 ? 0 : sn_e[0] > 4 ? 4 : sn_e[0]; }
static int sn_lv(int l127) { return 250 + 750 * l127 / 127; }
static int sn_ana1(int i)
{
    int sub = sn_e[0] == 6, l = sub ? 127 : 127 - sn_e[2], v = sn_awave(sn_ana_w1(), i * 2000 / 240);
    if (sn_e[3]) v += sed_pnoise(i) * sn_e[3] * 35 / 12700;
    return v * sn_lv(l) / 1000;
}
static int sn_ana2(int i)
{
    int v;
    if (sn_e[0] == 6) return sn_awave(1, i * 1000 / 240) * sn_lv(sn_e[2]) / 1000;
    if (sn_e[0] == 5) {                         /* SYNC: OSC 2 a saw restarting with OSC 1, 3/16 semitone a step above it */
        uint32_t r = sed_exp2_q16(sn_e[1] * 4);
        v = sn_awave(0, (int)((uint32_t)(i * 2000 / 240 % 1000) * (r >> 4) >> 12));
    } else v = sn_awave(sn_ana_w1(), i * 2000 / 240 * (10000 + 6 * sn_e[1]) / 10000);
    return v * sn_lv(sn_e[2]) / 1000;
}
static void sn_draw_analog(int page)
{
    if (!page) {
        int l1 = sn_e[0] == 6 ? 127 : 127 - sn_e[2], l2 = sn_e[2];
        sn_plot(240, sn_ana1, 94, 54, 36, 152, sed_blend(111, 183, 255, 35 + 65 * l1 / 127), 2);
        sn_plot(240, sn_ana2, 94, 54, 36, 152, sed_blend(191, 227, 255, 35 + 65 * l2 / 127), 2);
        return;
    }
    {
        int hz = kit_native_cutoff_hz(sn_e[4]), q = 154 + sn_e[5] * 4608 / 127;   /* 0.6 + 18 RES dB, x 256 */
        if (sn_e[6]) sn_curve(0, hz, q, 79, 36, 152, sed_blend(255, 179, 71, sn_e[6] * 50 / 127));   /* DRIVE: a shadow */
        sn_curve(0, hz, q, 76, 36, 152, sn_col);
    }
}

/* ---- PHASE (eng_phase.c pd_setup, pd_wave) */
static int sn_pd(int w, int dcw, int ph)        /* dcw per mille of the bend's range */
{
    int x, pd;
    ph = sed_m1k(ph);
    switch (w) {
    case 0: x = 500 + dcw / 2; pd = ph < x ? 500 * ph / x : 500 + 500 * (ph - x) / (1000 - x > 0 ? 1000 - x : 1); break;
    case 1: x = 500 - dcw * 4749 / 10000; pd = ph < x ? 500 * ph / x : ph < 500 ? 500 : ph < 500 + x ? 500 + 500 * (ph - 500) / x : 1000; break;
    case 2: x = 1000 - dcw * 9687 / 10000; pd = ph < x ? 1000 * ph / x : 1000; break;
    case 3: x = 1000 - dcw * 3 / 4; pd = ph < x ? 1000 * ph / x : 1000 * (ph - x) / (1000 - x); break;
    case 4: {
        int pk;
        x = 1000 - dcw / 2; pk = x * (500 + dcw * 45 / 100) / 1000;
        if (pk < 1) pk = 1;
        pd = ph >= x ? 1000 : ph < pk ? 500 * ph / pk : 500 + 500 * (ph - pk) / (x - pk > 0 ? x - pk : 1);
        break;
    }
    default: {                                  /* RSAW, RTRI, RTRP: a windowed sine, its pitch rising with the bend */
        int rp = ph + ph * dcw * 47 / 10000, core = -sn_cos(rp) * 5 / 8, win;
        win = w == 5 ? 1000 - ph : w == 6 ? (ph < 500 ? 2 * ph : 2000 - 2 * ph) : ph < 250 ? 4 * ph : ph > 750 ? 4 * (1000 - ph) : 1000;
        return core * win / 1000;
    }
    }
    return -sn_cos(pd);
}
static int sn_dcw(int k) { return (k > 127 ? 127 : k) * 855 / 127; }
static int sn_pd_line(int dcw, int t)           /* t in thousandths of cycles: WAVE, then WAVE 2, in turn */
{
    int w2 = sn_e[1] ? sn_e[1] - 1 : sn_e[0];
    return sn_pd((t / 1000) % 2 ? w2 : sn_e[0], dcw, t % 1000);
}
static int sn_ph_bright(int i) { return sn_pd_line(sn_dcw(sn_e[2]), i * 2000 / 240); }
static int sn_ph_env(int i) { return sn_pd_line(sn_dcw(sn_e[2] + sn_e[3]), i * 2000 / 240); }
static int sn_ph_mix(int i)
{
    int t = i * 4000 / 320, dcw = sn_dcw(sn_e[2]), a = sn_pd_line(dcw, t), b;
    if (!sn_e[4] && !sn_e[5]) return a;
    b = sn_pd_line(dcw, (int)((uint32_t)t * (10000u + 6u * (unsigned)sn_e[4]) / 10000u));
    return sn_e[5] ? a * b / 1000 : (a + b) / 2;
}
static int sn_ph_out(int i)
{
    int s = sn_ph_mix(i), sub = sn_e[6] * 775 / 127;
    if (sn_e[7]) s = sed_isin(s * (163 + sn_e[7] * 1885 / 127) / 1024);   /* FOLD: sin(pi / 2 x gain x s), 0.64x .. 8x */
    return (s * 1000 + sed_isin(i * 2000 / 320) * sub) / (1000 + sub);
}
static void sn_draw_phase(int page)
{
    if (!page) {
        if (sn_e[3]) sn_plot(240, sn_ph_env, 94, 54, 36, 152, sed_blend(111, 183, 255, 35), 1);
        sn_plot(240, sn_ph_bright, 94, 54, 36, 152, sn_col, 2);
        return;
    }
    if (sn_e[7]) sn_plot(320, sn_ph_mix, 94, 54, 36, 152, sed_blend(108, 115, 134, 60), 1);
    sn_plot(320, sn_ph_out, 94, 54, 36, 152, sn_col, 2);
}

/* ---- LO-FI (eng_lofi.c lofi_render): the wave at its bits, held for CRUSH; WRAM its 32 4-bit samples */
static const uint8_t sn_wram[16][16] = {
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x89, 0xAC, 0xDE, 0xEF, 0xFF, 0xEE, 0xDC, 0xA9, 0x86, 0x53, 0x21, 0x10, 0x00, 0x11, 0x23, 0x56},
    {0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF, 0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10},
    {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF},
    {0x01, 0x12, 0x33, 0x45, 0x56, 0x77, 0x89, 0x9A, 0x56, 0x67, 0x88, 0x9A, 0xAB, 0xCC, 0xDE, 0xEF},
    {0xEE, 0xEF, 0xFF, 0xFF, 0xFF, 0xEE, 0xED, 0xDC, 0x11, 0x10, 0x00, 0x00, 0x00, 0x11, 0x12, 0x23},
    {0xCE, 0xFF, 0xED, 0xBA, 0x9A, 0xBD, 0xEF, 0xFE, 0xC9, 0x64, 0x21, 0x00, 0x00, 0x01, 0x24, 0x69},
    {0x8B, 0xEF, 0xED, 0xBA, 0x9A, 0xAA, 0x98, 0x77, 0x88, 0x87, 0x65, 0x55, 0x65, 0x42, 0x10, 0x14},
    {0x8D, 0xFE, 0xDD, 0xDD, 0xCD, 0xDD, 0xDE, 0xFD, 0x82, 0x01, 0x22, 0x22, 0x32, 0x22, 0x21, 0x02},
    {0x8F, 0xFC, 0xA7, 0x67, 0x89, 0x88, 0x88, 0x87, 0x88, 0x77, 0x77, 0x76, 0x78, 0x98, 0x53, 0x00},
    {0x8F, 0xEE, 0xFD, 0xDB, 0x98, 0x66, 0x66, 0x77, 0x88, 0x89, 0x99, 0x97, 0x64, 0x22, 0x01, 0x10},
    {0x7F, 0x96, 0xCF, 0xBB, 0xCC, 0xBB, 0xAA, 0x98, 0x77, 0x65, 0x54, 0x43, 0x34, 0x40, 0x39, 0x60},
    {0xF3, 0x00, 0x12, 0x22, 0x11, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22},
    {0xFF, 0xFF, 0xFF, 0xFF, 0xAA, 0xAA, 0xAA, 0xAA, 0x55, 0x55, 0x55, 0x55, 0x00, 0x00, 0x00, 0x00},
};
static int sn_lofi(int ph)
{
    int step = sn_e[0] == 4, bits = sn_e[0] == 2 ? 8 : sn_e[0] == 3 ? 1 : 4;
    int hold = step ? 1 : 1 + sn_e[3] / 8 + (sn_e[0] == 1), k = sed_m1k(ph) * 64 / 1000 / hold * hold, hp = k * 1000 / 64, s, qz = 1;
    switch (sn_e[1]) {
    case 1:
        if (step) { int j = k / 2; s = ((j < 16 ? 15 - j : j - 16) * 2 - 15) * 1000 / 15; qz = 0; }
        else s = hp < 500 ? 4 * hp - 1000 : 3000 - 4 * hp;
        break;
    case 2: s = 2 * hp - 1000; break;
    case 3: s = sed_pnoise(k + 7) < 0 ? -1000 : 1000; break;
    case 4: {
        int b = sn_wram[(sn_e[2] >> 3) & 15][k / 4];
        b = (k / 2) & 1 ? b & 15 : b >> 4;
        s = bits == 1 ? (b >= 8 ? 1000 : -1000) : (b * 2 - 15) * 1000 / 15; qz = 0;
        break;
    }
    default: {
        static const uint8_t duty8[4] = { 1, 2, 4, 6 };
        int duty = step ? duty8[(sn_e[2] >> 5) & 3] * 125 : (1 + (sn_e[2] >> 5)) * 125;
        s = hp < duty ? 1000 : -1000;
    }
    }
    if (qz) { int lv = 1 << (bits - 1); s = sn_clamp((s * lv + (s < 0 ? -500 : 500)) / 1000 * 1000 / lv, -1000, 1000); }
    if (!step && sn_e[3] > 64) s = (s * 8 + (s < 0 ? -500 : 500)) / 1000 * 125;
    return s;
}
static void sn_draw_lofi_chip(void)
{
    int step = sn_e[0] == 4, hh = step ? 86 : 120, cy = 34 + hh / 2, amp = hh / 2 - 6, i, lx = 8, ly = 0;
    for (i = 0; i <= 256; i++) {
        int x = 8 + 224 * i / 256, y = cy - sn_lofi(i == 256 ? 999 : i * 1000 / 128 % 1000) * amp / 1000;
        if (i) { kit_line(lx, ly, x, ly, sn_col); kit_line(lx, ly + 1, x, ly + 1, sn_col); kit_line(x, ly, x, y, sn_col); kit_line(x + 1, ly, x + 1, y, sn_col); }
        lx = x; ly = y;
    }
    if (step) {                                 /* the 4-bit volume falling 15..0, a step every DECAY frames (L: it loops) */
        int b = sn_e[3] >> 2, per = b <= 16 ? b - 1 : b - 16, vol = 15, f, by = 148, x0 = 8;
        for (f = 0; f < 240; f++) {
            int nv = b && f % (per + 1) == per ? (vol ? vol - 1 : b > 16 ? 15 : 0) : vol, x = 8 + 224 * (f + 1) / 240;
            kit_line(x0, by - 24 * vol / 15, x, by - 24 * vol / 15, SN_PUR);
            if (nv != vol) kit_line(x, by - 24 * vol / 15, x, by - 24 * nv / 15, SN_PUR);
            vol = nv; x0 = x;
        }
    }
}
static int sn_lofi_fc(void)                     /* TONE's one-pole corner: -ln(1 - a) fs / 2 pi */
{
    int a = 3000 + sn_e[7] * 256, l;
    if (a >= 32768) return 20000;
    l = 15 * 256 - sed_log2_q8((uint32_t)(32768 - a));    /* -log2(1 - a), Q8 */
    return l * 177 / 256 * 7019 / 256;
}
static void sn_draw_lofi_motion(void)
{
    static const int8_t arps[4][3] = { { 0, 0, 0 }, { 0, 12, 0 }, { 0, 4, 7 }, { 0, 3, 7 } };
    int i, lx = 8, ly = 0, fc = sn_lofi_fc(), lfc = sed_log2_q8((uint32_t)fc);
    for (i = 0; i <= 240; i++) {               /* the pitch over 0.5 s, in thousandths of a semitone */
        int ms = i * 500 / 240, sweep = (sn_e[4] / 8) * 1378 * ms / 16, st, x = 8 + 224 * i / 240, y;
        if (sweep > 128000) sweep = 128000;
        st = -sweep + arps[sn_e[6] & 3][(ms * 10 / 203) % 3] * 1000 + sed_isin(ms * 54 / 10) * sn_e[5] * 3 / 127;   /* VIBRATO drawn larger than it sounds */
        y = sn_clamp(98 - st * 4 / 1000, 42, 118);
        if (i) { kit_line(lx, ly, x, y, sn_col); kit_line(lx, ly + 1, x, y + 1, sn_col); }
        lx = x; ly = y;
    }
    for (i = 0; i <= 120; i++) {               /* TONE: -10 log10(1 + (f / fc)^2), 24 px for 24 dB */
        int lr = sed_log2_q8(20) + i * 2551 / 120 - lfc, db, x = 8 + 224 * i / 120, y;
        db = 2 * lr > 14 * 256 ? lr * 1541 >> 8 : (sed_log2_q8(65536u + sed_exp2_q16(2 * lr)) - 16 * 256) * 771 >> 8;
        y = 124 + sn_clamp(db / 256, 0, 24);
        if (i) kit_line(lx, ly, x, y, FX_DIM);
        lx = x; ly = y;
    }
}

/* ---- TRIO (eng_trio.c TRIO_SETS): the waves, RING (1) and SYNC (2), the levels in 24ths */
static const uint8_t sn_trio[16][7] = {
    { 2, 2, 2, 0, 11, 11, 11 }, { 3, 3, 3, 0, 11, 11, 11 }, { 3, 3, 1, 0, 11, 11, 14 }, { 2, 2, 1, 0, 11, 11, 14 },
    { 1, 1, 1, 0, 13, 13, 13 }, { 5, 5, 1, 0, 14, 14, 11 }, { 6, 6, 1, 0, 14, 14, 11 }, { 3, 0, 4, 0, 15, 0, 11 },
    { 4, 0, 0, 0, 24, 0, 0 }, { 2, 2, 0, 2, 10, 20, 0 }, { 3, 3, 0, 2, 10, 20, 0 }, { 2, 2, 1, 2, 8, 15, 11 },
    { 1, 0, 0, 1, 24, 0, 0 }, { 1, 0, 1, 1, 17, 0, 12 }, { 1, 2, 0, 3, 17, 15, 0 }, { 1, 3, 0, 3, 17, 15, 0 } };
static int sn_trio_pw(void) { return 20 + sn_e[7] * 960 / 127; }
static int sn_trio_osc(int w, int ph)
{
    int p = sed_m1k(ph), tri = sed_itri(p), saw = 2 * p - 1000, pls = p < sn_trio_pw() ? 1000 : -1000;
    switch (w) {
    case 1: return tri;
    case 2: return saw;
    case 3: return pls;
    case 4: return sed_pnoise(ph * 16 / 1000 + 3);
    case 5: case 6: {                           /* the AND of the 16-bit waves */
        int a = w == 5 ? saw : pls, b = w == 5 ? tri : saw;
        return (int)((((uint32_t)(a + 1000) * 32767u / 1000u) & ((uint32_t)(b + 1000) * 32767u / 1000u)) * 1000u / 32767u) - 1000;
    }
    default: return 0;
    }
}
static uint32_t sn_trio_ratio(int j)            /* Q16: the interval and DETUNE (OSC 2 up, OSC 3 down) */
{
    int c = j == 1 ? sn_e[1] * 100 + sn_e[3] : j == 2 ? sn_e[2] * 100 - sn_e[3] : 0;
    return sed_exp2_q16(c * 256 / 1200);
}
static int sn_trio_j;
static int sn_trio_sample(int j, int t)         /* t: thousandths of the note's cycles */
{
    const uint8_t *s = sn_trio[sn_e[0] & 15];
    uint32_t r = sn_trio_ratio(j);
    int ph = j == 1 && s[3] & 2 ? (int)((uint32_t)(t % 1000) * (r >> 4) >> 12) : (int)((uint32_t)t * (r >> 4) >> 12), v;
    v = sn_trio_osc(s[j], ph);
    if (j == 0 && s[3] & 1 && sed_m1k((int)((uint32_t)t * (sn_trio_ratio(2) >> 4) >> 12)) >= 500) v = -v;
    return v;
}
static int sn_trio_lane(int i)
{
    const uint8_t *s = sn_trio[sn_e[0] & 15];
    int g = s[4 + sn_trio_j], v = sn_trio_sample(sn_trio_j, i * 2000 / 240);
    return g ? v * (400 + 600 * g / 24) / 1000 * g / (g > 11 ? g : 11) : 0;   /* OSC 3 that only rings: flat */
}
static void sn_draw_trio(int page)
{
    const uint8_t *s = sn_trio[sn_e[0] & 15];
    if (!page) {
        static const kit_color_t lane_col[3] = { 0, SN_YEL, SN_CYN };
        int j;
        for (j = 0; j < 3; j++) {
            int ly = 38 + 37 * j, on = s[4 + j] > 0;
            if (!on && !(j == 2 && s[3] & 1)) { kit_line(10, ly + 18, 230, ly + 18, FX_GRID); continue; }
            sn_trio_j = j;
            sn_plot(240, sn_trio_lane, ly + 18, 14, ly, ly + 36, on ? (j ? lane_col[j] : sn_col) : sed_blend(111, 214, 255, 35), 2);
        }
        return;
    }
    {
        int pls = 0, j, i, lx = 8, ly = 0, pw = sn_trio_pw();
        for (j = 0; j < 3; j++) pls |= (s[j] == 3 || s[j] == 6) && s[4 + j];
        /* LP and HP: Q 0.7 + 9 RES dB; BP and notch: Q 0.7 + 9 RES */
        sn_curve(sn_e[4] == 0 ? 0 : sn_e[4] == 1 ? 1 : sn_e[4] == 2 ? 2 : 3, kit_native_cutoff_hz(sn_e[5]), 179 + sn_e[6] * 2304 / 127, 66, 36, 122, sn_col);
        for (i = 0; i <= 240; i++) {           /* PW: the pulse's width, 4 cycles */
            int x = 8 + 224 * i / 240, y = (i * 4000 / 240 % 1000) < pw ? 130 : 146;
            if (i) { kit_line(lx, ly, x, ly, pls ? SN_PUR : FX_GRID); if (y != ly) kit_line(x, ly, x, y, pls ? SN_PUR : FX_GRID); }
            lx = x; ly = y;
        }
    }
}

/* ---- ORGAN (eng_wheel.c DRW_REG): nine bars, 16' 5 1/3' 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1' */
static const char sn_drw[16][10] = { "008000000", "008400000", "800800000", "838000000", "888000000", "888800000", "888600006",
    "888000888", "800000888", "008080800", "008765432", "006876540", "004432000", "008888000", "858000000", "888888888" };
static const uint8_t sn_drw_mul2[9] = { 1, 3, 2, 4, 6, 8, 10, 12, 16 };     /* twice the partial's multiple of the note */
static const uint16_t sn_drw_amp[9] = { 0, 89, 126, 178, 251, 355, 501, 708, 1000 };   /* 3 dB a step */
static int sn_drw_level(int k)
{
    int l = sn_drw[sn_e[0] & 15][k] - '0' + sn_e[k < 2 ? 1 : k < 4 ? 2 : 3];
    return sn_e[4] && k == 8 ? 0 : sn_clamp(l, 0, 8);
}
static int sn_drw_wave(int t)                   /* t: thousandths of the note's cycles; an unscaled sum */
{
    int k, s = 0;
    for (k = 0; k < 9; k++) s += sn_drw_amp[sn_drw_level(k)] * sed_isin(t * sn_drw_mul2[k] / 2) / 1000;
    return s;
}
static int sn_tanh(int x)                       /* per mille: x (27 + x^2) / (27 + 9 x^2) */
{
    int x2 = x * x / 1000;
    if (x > 3000) return 1000;
    if (x < -3000) return -1000;
    return x * (27000 + x2) / (27000 + 9 * x2);
}
static int sn_fall(int ms, int tau)             /* 1000 exp(-ms / tau) */
{
    int o = -ms * 369 / tau;                    /* log2(e) x 256 */
    return o < -16 * 256 ? 0 : (int)(sed_exp2_q16(o) * 1000u >> 16);
}
static void sn_draw_wheel(int page)
{
    int k;
    if (!page) {
        static const kit_color_t bar_col[9] = { SN_YEL, SN_YEL, SN_CYN, SN_CYN, SN_PUR, SN_PUR, SN_PUR, SN_PUR, SN_PUR };
        for (k = 0; k < 9; k++) {
            int bx = 12 + k * 198 / 8, l = sn_drw_level(k), s;
            kit_rect(bx, 40, 18, 3, FX_GRID);
            if (!l) continue;
            kit_rect(bx, 42, 18, l * 13, bar_col[k]);
            for (s = 1; s < l; s++) kit_rect(bx, 42 + s * 13 - 1, 18, 1, FX_BG);
        }
        return;
    }
    {
        int peak = 1, i, lx = 8, ly = 94, dr = sn_e[6] * 6000 / 127, rot = sn_e[7] == 2 ? 6200 : sn_e[7] ? 750 : 0;
        int pk = sn_e[4] ? (sn_e[4] == 3 || sn_e[4] == 4 ? 250 : 500) : 0, tau = sn_e[4] >= 5 ? 600 : 150, td = sn_tanh(1000 + dr);
        for (i = 0; i < 200; i++) { int v = sn_drw_wave(i * 10); v = v < 0 ? -v : v; if (v > peak) peak = v; }
        for (i = 0; i <= 400; i++) {           /* a key held 0.9 s and let go, over 1.2 s; 4 cycles of the note across */
            int ms = i * 1200 / 400, env = ms < 900 ? 1000 : sn_fall(ms - 900, 50);
            int trem = rot ? 1000 - 300 * (500 + sed_isin(ms * rot / 1000) / 2) / 1000 : 1000;
            int s0 = sn_drw_wave(i * 12) * 1000 / peak, sd = dr ? sn_tanh(s0 * (1000 + dr) / 1000) * 1000 / td : s0;
            int x = 8 + 224 * i / 400, y = 94 - sd * 7 / 10 * trem / 1000 * env / 1000 * 50 / 1000;
            if (i) { kit_line(lx, ly, x, y, sn_col); kit_line(lx, ly + 1, x, y + 1, sn_col); }
            lx = x; ly = y;
        }
        if (pk)
            for (i = 0, lx = 8; i <= 200; i++) {   /* PERC's strike over the swell */
                int ms = i * 1200 / 200, env = ms < 900 ? 1000 : sn_fall(ms - 900, 50);
                int trem = rot ? 1000 - 300 * (500 + sed_isin(ms * rot / 1000) / 2) / 1000 : 1000;
                int x = 8 + 224 * i / 200, y = 94 - (700 * trem / 1000 + pk * sn_fall(ms, tau) / 1000) * env / 1000 * 50 / 1000;
                if (i) { kit_line(lx, ly, x, y, SN_YEL); kit_line(lx, ly + 1, x, y + 1, SN_YEL); }
                lx = x; ly = y;
            }
        if (sn_e[5]) {                          /* CLICK at the key's contact and (half) its release */
            int ck = sn_e[5] * 50 / 127;
            kit_rect(8, 94 - ck, 3, 2 * ck + 1, SN_CYN);
            kit_rect(8 + 224 * 900 / 1200, 94 - ck / 2, 3, ck + 1, SN_CYN);
        }
    }
}

/* ---- NOISE: its registers (eng_noise.c NOISE_TAPS, NOISE_SEQ) */
static const uint32_t sn_nz_taps[8] = { 0x420000u, 0x90000u, (1u << 16) | (1u << 13), 0x6000u, 0x100Du, 0x500u, 0x110u, 0x60u };
static const uint8_t sn_nz_bits[8] = { 23, 20, 17, 15, 13, 11, 9, 7 };
static const struct { uint32_t w[4]; uint8_t len; } sn_nz_seq[8] = {
    { { 0xD13C50C1u, 0x91C2F95Cu, 0xA58DED6Cu, 0x01FD533Bu }, 127 }, { { 0xDBD165F1u, 0x9E46A1FDu, 0x84C15692u, 0x019B1CEBu }, 127 },
    { { 0x41008001u, 0x00492402u, 0x00824824u, 0 }, 93 }, { { 0x27179461u, 0x03F566EDu, 0, 0 }, 63 }, { { 0x75A6C487u, 0x02FCA8CFu, 0, 0 }, 63 },
    { { 0x05763E69u, 0, 0, 0 }, 31 }, { { 0x00000F59u, 0, 0, 0 }, 15 }, { { 0x0000001Du, 0, 0, 0 }, 7 } };
static int sn_nz_meta(int k, int i) { int j = i % sn_nz_seq[k].len; return (int)(sn_nz_seq[k].w[j >> 5] >> (j & 31)) & 1; }
static int sn_hz_x(int hz)                      /* 20 Hz .. 20 kHz (log) on x 6..234 */
{
    return 6 + 228 * (sed_log2_q8((uint32_t)(hz > 20 ? hz : 20)) - sed_log2_q8(20)) / 2551;
}
static int sn_nz_freq(int note)                 /* FREQ at a note, with KEY TRK about C4 */
{
    return (int)((uint32_t)kit_native_cutoff_hz(sn_e[2]) * (sed_exp2_q16((note - 60) * 256 * sn_e[4] / (12 * 127)) >> 6) >> 10);
}
static void sn_draw_noise(int page)
{
    int i, len = sn_e[0] == 3 ? sn_nz_seq[sn_e[5] >> 4 & 7].len : (1 << sn_nz_bits[sn_e[5] >> 4 & 7]) - 1;
    if (!page) {
        if (sn_e[0] >= 2) {                     /* pitched: the note's (META) or the clock's comb, at C4 */
            int fc = sn_e[0] == 3 ? 1 << 30 : (int)((sed_exp2_q16(sn_e[7] * 256 / 12) >> 8) * 262u >> 8), f0 = sn_e[0] == 3 ? 262 : fc / len;
            if (f0 < 40) {
                int xe = sn_hz_x(fc < 20000 ? fc : 20000);
                kit_rect(6, 76, xe - 6, 76, KIT_RGB(44, 52, 74));
            } else
                for (i = 1; i < 200; i++) {
                    int f = f0 * i, x;
                    if (f > 20000 || f > fc) break;
                    if (f < 20) continue;
                    x = sn_hz_x(f);
                    kit_line(x, 152, x, 76 + 76 * 3 * (i - 1) / (10 * i), sed_blend(120, 140, 190, 45));
                }
        } else
            for (i = 6; i < 234; i++) {         /* COLOR: -tilt dB an octave down 10 octaves (DUST 12 dB under) */
                int db10 = -(i - 6) * 100 * sn_e[1] * 6 / (228 * 127) - (sn_e[0] == 1 ? 120 : 0);   /* tenths: no steps */
                int top = sn_clamp(76 - db10 / 5, 76, 152);
                kit_rect(i, top, 1, 153 - top, KIT_RGB(44, 52, 74));
            }
        /* the filter: low-pass, or a band-pass once RESO passes 70 (Q 0.6 + 14 RES, dB or linear) */
        sn_curve(sn_e[3] > 70 ? 1 : 0, sn_nz_freq(60), 154 + sn_e[3] * 3584 / 127, 76, 36, 152, sn_col);
        return;
    }
    {
        int hold = sn_e[0] < 2 ? 1 + sn_e[7] / 12 : 1, lx = 8, ly = 74, k = sn_e[5] >> 4 & 7;
        uint32_t l = 1;
        uint8_t bits[120];
        for (i = 0; i < 120; i++) { bits[i] = l & 1u; l >>= 1; if (bits[i]) l ^= sn_nz_taps[k]; }
        for (i = 0; i <= 224; i++) {
            int j = i / hold * hold, x = 8 + i, s, y;
            int dr = sn_e[6] ? 1000 - sn_e[6] * 500 / 127 * (500 + sed_isin((i * 5300 / 224 + sed_isin(i * 4301 / 1000)) * 159 / 1000) / 2) / 1000 : 1000;
            if (sn_e[0] == 3) s = sn_nz_meta(k, j / 2) ? 900 : -900;
            else if (sn_e[0] == 2) s = bits[j / 2 % 120] ? 900 : -900;
            else {
                int click = sed_pnoise(j * 13 + 5) > 1000 - sn_e[5] * 250 / 127 ? sed_pnoise(j * 3) * 16 / 10 : 0;
                s = (sn_e[0] == 1 ? 0 : sed_pnoise(j) * 6 / 10) + click;
            }
            y = 74 - sn_clamp(s * dr / 1000, -1000, 1000) * 30 / 1000;
            if (i) { if (hold > 1 || sn_e[0] >= 2) { kit_line(lx, ly, x, ly, sn_col); kit_line(x, ly, x, y, sn_col); } else kit_line(lx, ly, x, y, sn_col); }
            lx = x; ly = y;
        }
        if (sn_e[0] >= 2)                       /* the register's period, 2 px a bit */
            for (i = len; i * 2 < 224; i += len) kit_line(8 + 2 * i, 40, 8 + 2 * i, 108, SN_YEL);
        kit_line(10, 136, 230, 136, FX_GRID);   /* KEY TRK: FREQ for C2, C4, C6 */
        kit_circle(sn_hz_x(sn_nz_freq(36)), 136, 4, SN_RED);
        kit_circle(sn_hz_x(sn_nz_freq(84)), 136, 4, SN_RED);
        kit_circle(sn_hz_x(sn_nz_freq(60)), 136, 4, FX_INK);
    }
}

#if !(FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_GRAIN))   /* Learn leaves Grain out (D-251) */
/* ---- Grain (D-300): the sample's outline, the grain window, the grains sounding (lab drawGrain, drawGrainMotion) */
#define SN_GW 112                               /* the outline's columns, 2 px each over x 8..231 */
static uint8_t sn_gpk[SN_GW];                   /* the outline of the track's sample, cached (its decoding is long) */
static int sn_gkey = -1, sn_gms;                /* whose (track x 256 + source), and its length in ms */
static kit_grain_head_t sn_gh[24];              /* the grains sounding (sound_edit_frame reads them) */
static int sn_gn;
static void sn_grain_peaks(void)
{
    int key = track * 256 + kit_track_grain_source(track) + 1;
    if (key == sn_gkey) return;
    sn_gkey = key;
    sn_gms = kit_track_grain_peaks(track, sn_gpk, SN_GW);
    if (!sn_gms) for (int i = 0; i < SN_GW; i++) sn_gpk[i] = 0;
}
static void grain_sync(void);                   /* app.c: tells the engine of a change (D-303) */
static int gr_source_kit(int t, int *key);      /* app.c: the MY KIT and key track t's Grain reads (D-303) */
static int gr_kit_key(int m, int want);
static int gr_next(int m, int k);               /* app.c: #401, the key after k in the same take, -1 none */
static int gr_span_to(int t, int m, int key);
static void sn_key_name(char *s, int k)          /* a MY KIT key's name: G5 */
{ cat_int(cat(s, kit_note_name(KIT_DRUM_LO + k, KIT_NAMES_LETTERS)), kit_octave(KIT_DRUM_LO + k)); }
static void sn_grain_forget(void) { sn_gkey = -1; }   /* a slice put to GRAIN: its outline read again */
static int sn_grain_live(void)                  /* 1 when the picture moved */
{
    int n = kit_track_grain_heads(track, sn_gh, 24), moved = n || sn_gn;
    sn_gn = n;
    return moved;
}
static kit_color_t sn_over(int r, int g, int b, int pct, int r2, int g2, int b2)   /* r, g, b at pct % over r2, g2, b2 */
{
    return KIT_RGB((r * pct + r2 * (100 - pct)) / 100, (g * pct + g2 * (100 - pct)) / 100, (b * pct + b2 * (100 - pct)) / 100);
}
static int sn_win(int u, int shape)             /* a grain's envelope (lab grnWin), u and the result per mille */
{
    int a = 500 - 450 * shape / 100;
    return u < a ? 500 - sn_cos(500 * u / a) / 2 : 500 + sn_cos(500 * (u - a) / (1000 - a)) / 2;
}
static int sn_gx(int pct)                       /* where a grain at pct % starts (lab grnX): the window stays inside */
{
    int span = sn_gms ? 1000 - sn_clamp(sn_e[1] * 2 * 1000 / sn_gms, 0, 1000) : 1000;
    return 8 + 224 * span / 1000 * sn_clamp(pct, 0, 100) / 100;
}
/* the outline at alpha % (DIM over the background), and over [b0, b1) the band of colour c at 28 or 22 % under it */
static void sn_gwave(int top, int alpha, int b0, int b1, int band)
{
    int i, cr = sn_col >> 11 << 3, cg = (sn_col >> 5 & 63) << 2, cb = (sn_col & 31) << 3;
    int br = (cr * band + 14 * (100 - band)) / 100, bg = (cg * band + 16 * (100 - band)) / 100, bb = (cb * band + 23 * (100 - band)) / 100;
    if (b1 > b0) kit_rect(b0, top, b1 - b0, 74, KIT_RGB(br, bg, bb));
    for (i = 0; i < SN_GW; i++) {
        int x = 8 + i * 2, a = sn_clamp(sn_gpk[i] * 14 / 10, 0, 255) * 35 / 255;
        int in = x >= b0 && x < b1;
        if (a < 1) a = 1;
        kit_rect(x, top + 37 - a, 1, 2 * a, in ? sn_over(108, 115, 134, alpha, br, bg, bb) : sn_over(108, 115, 134, alpha, 14, 16, 23));
    }
}
static void sn_gheads(int top)                  /* the grains sounding: as tall as their envelope; an octave up, a ring */
{
    int i;
    for (i = 0; i < sn_gn; i++) {
        int px = 8 + 224 * sn_clamp(sn_gh[i].pos, 0, 1000) / 1000, hh = sn_gh[i].env * 35 / 255;
        if (hh < 3) hh = 3;
        kit_rect(px - 1, top + 37 - hh, 3, 2 * hh, FX_INK);
        if (sn_gh[i].up) { kit_circle(px, top + 32 - hh, 3, sn_col); kit_circle(px, top + 32 - hh, 2, FX_BG); }
    }
}
static void sn_genv(int x0, int w, int by, int amp, kit_color_t c, int thick)   /* one grain's envelope, x0 to x0 + w */
{
    int j, lx = x0, ly = by - sn_win(0, sn_e[3]) * amp / 1000;
    for (j = 1; j <= 16; j++) {
        int x = x0 + w * j / 16, y = by - sn_win(j * 1000 / 16, sn_e[3]) * amp / 1000;
        kit_line(lx, ly, x, y, c);
        if (thick > 1) kit_line(lx, ly - 1, x, y - 1, c);
        lx = x; ly = y;
    }
}
static void sn_draw_grain(int page)
{
    int top = 38, size = sn_e[1] * 2;
    sn_grain_peaks();
    if (!page) {                                /* GRAIN: the window at POSITION; under it a second of grains */
        int gx = sn_gx(sn_e[0]), gw = sn_gms ? 224 * size / sn_gms : 3, t, len = size, hop, by = 146;
        if (gw < 3) gw = 3;
        if (gx + gw > 232) gw = 232 - gx;
        sn_gwave(top, 90, gx, gx + gw, 28);
        kit_rect(gx, top, 2, 74, sn_col);
        sn_gheads(top);
        kit_line(8, by, 231, by, FX_GRID);
        hop = sn_e[2] > 0 ? 1000 / sn_e[2] : 1000;
        if (hop < len / 4) hop = len / 4;
        if (hop < 1) hop = 1;
        for (t = 0; t < 1000; t += hop) {       /* ms: one second across 224 px */
            int x0 = 8 + 224 * t / 1000, w = 224 * len / 1000;
            if (x0 + w > 232) w = 232 - x0;
            sn_genv(x0, w, by, 26, sn_col, 2);
        }
        {                                       /* its sample, above the outline (D-303, as the grain-mykit lab) */
            int key = GR_KEY, m = gr_source_kit(track, &key), src = kit_track_grain_source(track);
            if (m && src == KIT_GRAIN_SLICE) {
                char nm[12], kn[6];
                int w;
                kn[0] = 0; sn_key_name(kn, key);
                w = kit_text_width(kn, KIT_FONT_TINY);
                cat_int(cat(nm, "MY KIT "), m);
                kit_rect(229 - w - 13 - kit_text_width(nm, KIT_FONT_TINY), 40, w + 16 + kit_text_width(nm, KIT_FONT_TINY), 12, KIT_RGB(15, 18, 24));
                kit_text(228, 41, kn, KIT_FONT_TINY, KIT_ALIGN_RIGHT, KIT_RGB(245, 215, 110));
                kit_rect(228 - w - 5, 46, 2, 2, KIT_RGB(245, 215, 110));
                kit_text(228 - w - 9, 41, nm, KIT_FONT_TINY, KIT_ALIGN_RIGHT, KIT_RGB(245, 215, 110));
            } else if (src >= 0 && src != KIT_GRAIN_SLICE && kit_grain_factory_name(src)) {
                kit_rect(225 - kit_text_width(kit_grain_factory_name(src), KIT_FONT_TINY), 40, kit_text_width(kit_grain_factory_name(src), KIT_FONT_TINY) + 6, 12, KIT_RGB(15, 18, 24));
                kit_text(228, 41, kit_grain_factory_name(src), KIT_FONT_TINY, KIT_ALIGN_RIGHT, KIT_RGB(154, 163, 177));
            }
        }
        return;
    }
    {                                           /* MOTION: SCAN's path, SCATTER's band, DETUNE, SHIMMER */
        int p0 = sn_e[0], p1 = sn_clamp(sn_e[0] + sn_e[4] * 2, 0, 100), lo = p0 < p1 ? p0 : p1, hi = p0 < p1 ? p1 : p0;
        int a = sn_gx(lo - sn_e[5]), b = sn_gx(hi + sn_e[5]), x0 = sn_gx(p0), x1 = sn_gx(p1), my = top + 37, by = 148;
        int cr = sn_col >> 11 << 3, cg = (sn_col >> 5 & 63) << 2, cb = (sn_col & 31) << 3;
        if (b - a < 2) b = a + 2;
        sn_gwave(top, 45, a, b, 22);
        kit_rect(x0 - 1, top, 2, 74, sn_col);
        if (x1 - x0 > 3 || x0 - x1 > 3) {
            int d = x1 > x0 ? 1 : -1, k;
            kit_line(x0, my, x1, my, FX_INK); kit_line(x0, my + 1, x1, my + 1, FX_INK);
            for (k = 0; k <= 8; k++) {          /* the arrow's head: from x1 + 6d back to x1 - 2d, 5 px each side */
                int x = x1 + d * (6 - k), h = 5 * k / 8;
                kit_line(x, my - h, x, my + h, FX_INK);
            }
        }
        sn_gheads(top);
        if (sn_e[6]) {
            kit_color_t f = sn_over(cr, cg, cb, 35, 14, 16, 23);
            sn_genv(44, 120 * (60 - sn_e[6]) / 60, by, 30, f, 1);
            sn_genv(44, 120 * (60 + sn_e[6]) / 60, by, 30, f, 1);
        }
        sn_genv(44, 120, by, 30, sn_col, 2);
        if (sn_e[7]) sn_genv(176, 60, by, 30, sn_over(cr, cg, cb, 25 + 75 * sn_e[7] / 100, 14, 16, 23), 2);
    }
}

/* SAMPLE (D-303): the track's Grain sample, its outline over the list. K1 the source: the factory samples, then MY KIT 1
 * and 2 (one holding no slice is passed over); K2 the key of that MY KIT, among those holding a slice */
#define SN_SMP_ROWS (kit_grain_factory_count() + DR_NMY)
static int sn_smp_row(int *key)                 /* the row playing now, and its key */
{
    int m = gr_source_kit(track, key), src = kit_track_grain_source(track);
    if (m) return kit_grain_factory_count() + m - 1;
    return src >= 0 && src < kit_grain_factory_count() ? src : 0;
}
static int sn_smp_ok(int r)                     /* a row that can be chosen */
{
    return r < kit_grain_factory_count() || gr_kit_key(r - kit_grain_factory_count() + 1, GR_KEY) >= 0;
}
static void sed_adjust_grain_smp(int knob, int delta)
{
    int key = GR_KEY, r = sn_smp_row(&key), d = delta > 0 ? 1 : -1, n = delta > 0 ? delta : -delta;
    if (track >= 6 || knob > 2) return;
    if (knob == 2) {                            /* #401 K3 TO: the span's last key, along the take from the key */
        int m = r - kit_grain_factory_count() + 1, to = gr_span_to(track, m, key);
        if (m < 1) return;
        while (n--) { int j = d > 0 ? gr_next(m, to) : to > key ? to - 1 : -1; if (j < 0) break; to = j; }
        gr_sel[12 + track] = (uint8_t)(to > key ? to + 1 : 0);
    } else if (knob == 1) {                     /* K2: the next key holding a slice */
        int m = r - kit_grain_factory_count() + 1, k = key;
        if (m < 1) return;
        while (n--) {
            int j = k + d;
            while (j >= 0 && j < KIT_DRUM_PADS && gr_kit_key(m, j) != j) j += d;
            if (j < 0 || j >= KIT_DRUM_PADS) break;
            k = j;
        }
        gr_sel[6 + track] = (uint8_t)(k + 1);
        gr_sel[12 + track] = 0;                 /* a new key: alone until K3 */
    } else {
        while (n--) {                           /* the next row that can be chosen, if any */
            int k = r + d;
            while (k >= 0 && k < SN_SMP_ROWS && !sn_smp_ok(k)) k += d;
            if (k < 0 || k >= SN_SMP_ROWS) break;
            r = k;
        }
        if (r < kit_grain_factory_count()) {
            gr_sel[track] = 0;
            kit_track_grain_factory(track, r);
        } else if (gr_sel[track] != r - kit_grain_factory_count() + 1) {
            gr_sel[track] = (uint8_t)(r - kit_grain_factory_count() + 1);
            gr_sel[6 + track] = 0;              /* G5, else its last slice */
            gr_sel[12 + track] = 0;
        }
    }
    grain_sync();
    sn_grain_forget();
}
static void sn_smp_name(char *s, int r, int full)   /* a row's name: SOFT CHORDS, MY KIT 1; short: CHORDS, KIT 1 */
{
    const char *f;
    if (r < kit_grain_factory_count()) {
        f = kit_grain_factory_name(r);
        if (!full) { const char *sp = f; while (*sp && *sp != ' ') sp++; if (*sp) f = sp + 1; }
        cat(s, f);
    } else cat_int(cat(s, full ? "MY KIT " : "KIT "), r - kit_grain_factory_count() + 1);
}
static void sn_draw_grain_smp(void)
{
    int i, key = GR_KEY, r = sn_smp_row(&key), top = 38, y, nf = kit_grain_factory_count();
    kit_color_t gold = KIT_RGB(245, 215, 110), dim = KIT_RGB(154, 163, 177);
    char s[24];
    sn_col = gold;
    sn_grain_peaks();
    for (i = 0; i < SN_GW; i++) {               /* the outline, 40 px tall */
        int x = 8 + i * 2, a = sn_clamp(sn_gpk[i] * 14 / 10, 0, 255) * 19 / 255;
        if (a < 1) a = 1;
        kit_rect(x, top + 20 - a, 1, 2 * a, KIT_RGB(108, 115, 134));
    }
    for (i = 0; i < SN_SMP_ROWS; i++) {
        int on = i == r, ok = sn_smp_ok(i);
        kit_color_t c = on ? FX_INK : ok ? dim : FX_GRID;
        y = 84 + i * 17;
        if (on) { kit_rect(6, y - 1, 228, 16, KIT_RGB(58, 52, 30)); kit_rect(6, y - 1, 3, 16, gold); }
        s[0] = 0; sn_smp_name(s, i, 1);
        kit_text(14, y + 1, s, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, c);
        if (i >= nf) {
            int m = i - nf + 1, k = on ? key : gr_kit_key(m, GR_KEY), w = kit_text_width(s, KIT_FONT_XSMALL);
            if (k >= 0) {
                int to = on ? gr_span_to(track, m, k) : k;
                s[0] = 0; sn_key_name(s, k);
                if (to > k) { char *e = s; while (*e) e++; sn_key_name(cat(e, "-"), to); }
                kit_rect(14 + w + 5, y + 7, 2, 2, on ? gold : c);
                kit_text(14 + w + 10, y + 1, s, KIT_FONT_XSMALL, KIT_ALIGN_LEFT, on ? gold : c);
            } else kit_text(230, y + 2, "empty", KIT_FONT_TINY, KIT_ALIGN_RIGHT, FX_GRID);
        }
    }
    s[0] = 0; sn_smp_name(s, r, 0);
    fx_dial(30, "SAMPLE", s, SN_SMP_ROWS > 1 ? r * 100 / (SN_SMP_ROWS - 1) : 0, gold);
    s[0] = 0;
    if (r >= nf) sn_key_name(s, key); else cat(s, "-");
    fx_dial(90, "KEY", s, r >= nf ? key * 100 / (KIT_DRUM_PADS - 1) : 0, r >= nf ? KIT_RGB(111, 183, 255) : FX_GRID);
    {                                           /* #401 K3 TO: the span's last key; "-" alone, dimmed when no slice goes on */
        int m = r - nf + 1, to = r >= nf ? gr_span_to(track, m, key) : -1, more = r >= nf && gr_next(m, key) >= 0;
        s[0] = 0;
        if (to > key) sn_key_name(s, to); else cat(s, "-");
        fx_dial(150, "TO", s, to > key ? (to - key) * 100 / (KIT_DRUM_PADS - 1 - key) : 0, more ? KIT_RGB(255, 107, 107) : FX_GRID);
    }
}
#else
static void sn_grain_forget(void) {}
static int sn_grain_live(void) { return 0; }
static void sed_adjust_grain_smp(int knob, int delta) { (void)knob; (void)delta; }
static void sn_draw_grain_smp(void) {}
#endif

/* the lab's page colours (NAT pages) and names */
static kit_color_t sn_page_color(int engine, int page)
{
    static const kit_color_t c[6][2] = {
        { KIT_RGB(111, 183, 255), KIT_RGB(255, 179, 71) }, { KIT_RGB(111, 183, 255), KIT_RGB(127, 227, 208) },
        { KIT_RGB(111, 183, 255), KIT_RGB(255, 158, 203) }, { KIT_RGB(111, 183, 255), KIT_RGB(255, 179, 71) },
        { KIT_RGB(255, 209, 102), KIT_RGB(255, 158, 203) }, { KIT_RGB(154, 208, 255), KIT_RGB(127, 227, 208) } };
    if (engine == SN_GRAIN) return page & 1 ? KIT_RGB(127, 227, 208) : KIT_RGB(255, 209, 102);
    return engine >= SN_ANALOG && engine <= SN_NOISE ? c[engine - 1][page & 1] : FX_CYAN;
}

static void sn_draw(int engine, int page)
{
    int i;
    for (i = 0; i < 8; i++) {
        kit_native_control_t c;
        sn_e[i] = kit_track_native_of(track, i, &c) ? c.value : 0;
    }
    sn_col = sn_page_color(engine, page);
    switch (engine) {
#if !(FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_TINE))
    case KIT_ENGINE_TINE: {
        int p = kit_track_preset(track), count = kit_preset_count(engine);
        if (p < count) {
            kit_text(120, 53, kit_preset_name(engine, (p+count-1)%count), KIT_FONT_SMALL, KIT_ALIGN_CENTER, FX_DIM);
            kit_text(120, 112, kit_preset_name(engine, (p+1)%count), KIT_FONT_SMALL, KIT_ALIGN_CENTER, FX_DIM);
        }
        kit_text(120, 79, kit_preset_name(engine, p), KIT_FONT_MEDIUM, KIT_ALIGN_CENTER, sn_col);
        break;
    }
#endif
    case SN_ANALOG: sn_draw_analog(page); break;
    case SN_PHASE: sn_draw_phase(page); break;
    case SN_LOFI: if (page) sn_draw_lofi_motion(); else sn_draw_lofi_chip(); break;
    case SN_TRIO: sn_draw_trio(page); break;
    case SN_WHEEL: sn_draw_wheel(page); break;
    case SN_NOISE: sn_draw_noise(page); break;
#if !(FM1_ENGINE_OFF_MASK & (1u << KIT_ENGINE_GRAIN))
    case SN_GRAIN: sn_draw_grain(page); break;
#endif
    }
}
