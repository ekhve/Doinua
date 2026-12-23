#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Portable ARP timing model. No audio or hardware clock required.
set -eu
cd "$(dirname "$0")/../.."
mkdir -p work/unit
cc -std=c11 -Wall -Wextra -Werror -Iapps/companion -x c - -o work/unit/arp-grooves <<'C'
#include <assert.h>
#include <stdio.h>
#include "arp_grooves.h"

int main(void)
{
    static const unsigned counts[] = {12,11,13,16,11,11,9,7,10,9,6,14};
    static const unsigned ticks[] = {24,12,8,6,4,3,48};
    static const unsigned bpm[] = {60,90,137,240};
    ar_hit_t hits[3];
    assert(!ar_groove_hits(21,0,3,hits));
    assert(!ar_groove_hits(28,0,3,hits)); /* pickup starts on a rest */
    assert(!ar_groove_hits(34,0,3,hits));
    assert(!ar_groove_hits(22,0,7,hits));
    /* At 90 BPM the early hat crosses zero. The late hat adds 34 ms. */
    assert(ar_groove_hits(24,6,3,hits)==1);
    assert(ar_groove_due(3,167,hits[0])==UINT32_MAX-4u);
    assert(ar_groove_hits(24,1,3,hits)==1);
    assert(ar_groove_due(10,167,hits[0])==44);
    assert(ar_groove_hits(25,15,3,hits)==3);
    assert(ar_groove_due(500,150,hits[2])==600);
    assert(ar_groove_gate(75,hits[2])==25);
    assert(ar_groove_gate(2,hits[2])==1);

    for (unsigned r=22; r<34; ++r)
        for (unsigned rate=0; rate<7; ++rate)
            for (unsigned b=0; b<4; ++b) {
                unsigned step = 60000u*ticks[rate]/(24u*bpm[b]);
                uint32_t start = UINT32_MAX-8u*step, last = start-1;
                unsigned count = 0;
                for (unsigned k=0; k<32; ++k) {
                    int n = ar_groove_hits(r,k,rate,hits);
                    assert(n>=0 && n<=3);
                    for (int j=0; j<n; ++j) {
                        ar_hit_t h = hits[j];
                        assert(h.parts==n && h.level>=35 && h.level<=100);
                        if ((rate==2 || rate==4) && n==1) assert(h.offset==0);
                        uint32_t due = ar_groove_due(start+k*step,step,h);
                        assert((int32_t)(due-last)>0);
                        assert(due-start < (k+1)*step);
                        if (!(k%16) && !j) assert(due==start+k*step);
                        last=due;
                        ++count;
                    }
                }
                assert(count==2*counts[r-22]);
            }
    puts("PASS: ARP groove deadlines, 12 rhythms x 7 rates x 4 tempi, two cycles across clock wrap");
    return 0;
}
C
work/unit/arp-grooves
