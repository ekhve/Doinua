/* SPDX-License-Identifier: GPL-3.0-only
 * GLO held's help fits the screen (R-461): every screen's help has at most HELP_LINES lines, each at most HELP_W pixels
 * wide in the font draw_help uses, and every screen has one (a title and a first line). */
#include <stdio.h>
#include "fm1kit.h"
#define FM1_FEAT_SHUFFLE 1                      /* the longest texts: Studio's, with the SHUFFLE page (#472) */
#define FM1_FEAT_ONESOUND 1
#include "../../apps/companion/help.h"

static uint16_t mem[KIT_W * KIT_H];
uint16_t *kit__fb = mem;

int main(void)
{
    int i, l, bad = 0;
    for (i = 0; i < HP_N; i++) {
        const help_t *h = &HELPS[i];
        if (!h->title || !h->lines[0]) { printf("FAIL help %d: no title or no lines\n", i); bad++; continue; }
        if (kit_text_width(h->title, KIT_FONT_MEDIUM) > 180) { printf("FAIL help %s: the title is too wide\n", h->title); bad++; }
        for (l = 0; l < HELP_LINES && h->lines[l]; l++) {
            int w = kit_text_width(h->lines[l], KIT_FONT_XSMALL);
            if (w > HELP_W) { printf("FAIL help %s line %d: %d px > %d: \"%s\"\n", h->title, l + 1, w, HELP_W, h->lines[l]); bad++; }
        }
    }
    printf("%s: %d help screens, every line within %d px, at most %d lines\n", bad ? "FAIL" : "ok", HP_N, HELP_W, HELP_LINES);
    return bad != 0;
}
