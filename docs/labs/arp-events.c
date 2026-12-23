/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdio.h>
#include "arp_grooves.h"
int main(void) {
    ar_hit_t hits[3];
    for (int r = 22; r < 34; ++r)
        for (int rate = 0; rate < 7; ++rate)
            for (int k = 0; k < 32; ++k) {
                int n = ar_groove_hits(r, k, rate, hits);
                printf("%d", n);
                for (int i = 0; i < n; ++i)
                    printf(" %d %d %d", hits[i].offset, hits[i].level, hits[i].parts);
                puts("");
            }
}
