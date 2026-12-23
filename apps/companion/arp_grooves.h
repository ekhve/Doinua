/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ARP_GROOVES_H
#define ARP_GROOVES_H
#include <stdint.h>

/* Lab IDs 22..33. Signed thousandths of a grid cell allow the scheduler
 * to look ahead for early hats. Divide the gate by parts on each roll. */
typedef struct { int16_t offset; uint8_t level, parts; } ar_hit_t;
/* Display roll cells as accents. Their individual levels come from ar_groove_hits. */
static const char *const ar_grooves[][2] = {
    {"Pocket Hats", "201g10g120101g1g"}, {"Skippy Hats", "20g1012010g120g1"},
    {"Drunken Hats", "2g1010g12g1g101g"}, {"Trap Burst", "2010202220102022"},
    {"Afro Shake", "20g201g020g201g1"}, {"Broken Beat", "20g10g201g0201g2"},
    /* IDs 28..33 work on any track. Accents, ghosts and gaps follow
     * the hand that would play each sample at RATE 1/16. */
    {"Hat Lift",   "0g2010200g20102g"}, {"Brush Snare","000g200g0g01200g"},
    {"Ride Bell",  "20102g1020102g10"}, {"Conga Talk", "20010g20g01002g1"},
    {"Rim Skip",   "200200100020100g"}, {"Shaker Air", "2g11201g2g112g10"}
};

static inline int ar_groove_hits(unsigned rhythm, unsigned step, unsigned rate, ar_hit_t out[3])
{
    static const int8_t loose[] = {0,34,11,0,19,0,-8,26,0,29,14,39,23,0,-6,32};
    static const uint8_t swing[] = {160,80,0,0,40,100,60,115,90,35,135,75};
    unsigned id = rhythm - 22, k = step % 16;
    if (id >= sizeof swing || rate >= 7) return 0;
    if (id == 3 && (k == 6 || k == 7 || k >= 14)) {
        int n = k < 8 ? 2 : 3;
        for (int i = 0; i < n; ++i) {
            int index = (int)(k % 2) * n + i;
            out[i] = (ar_hit_t){(1000 * i + n / 2) / n, 35 + 60 * index / (2 * n - 1), n};
        }
        return n;
    }
    char c = ar_grooves[id][1][k];
    if (c == '0') return 0;
    int offset = 0;
    if (rate != 2 && rate != 4) offset = (id == 2 || id == 7 || id == 11) ? loose[k] * (id == 2 ? 6 : 3) : (int)(k % 2) * swing[id];
    out[0] = (ar_hit_t){offset, c == '2' ? 100 : c == '1' ? 72 : 35, 1};
    return 1;
}
/* Map one hit to an absolute deadline from its nominal grid boundary.
 * Use the original boundary for each hit to avoid accumulating rounding
 * error. Callers prepare the next cell before early hits become due.
 * Inputs are a step in ms or fine ticks and a gate in the same units.
 * As in ar_frame, compare wrapping deadlines with signed differences. */
static inline uint32_t ar_groove_due(uint32_t boundary, uint32_t step, ar_hit_t hit)
{
    unsigned distance = (unsigned)(hit.offset < 0 ? -hit.offset : hit.offset);
    uint32_t shift = (step * distance + 500u) / 1000u;
    return hit.offset < 0 ? boundary - shift : boundary + shift;
}

static inline uint32_t ar_groove_gate(uint32_t gate, ar_hit_t hit)
{
    uint32_t duration = gate / hit.parts;
    return duration ? duration : 1u;
}
#endif
