/* SPDX-License-Identifier: GPL-3.0-only */
/* Host-only probe. Use the actual fixed progression mapper in app.c.
 * No transport is needed to read the fixed sets. */
#include <stdio.h>
#include <stdlib.h>
#include "apps/companion/app.c"

int kit_seq_playing(void) { return 0; }
int kit_seq_tick(void) { return -1; }

static void emit(const ph_chord_t *c)
{
    char label[20];
    ch_chord_name(c, label, sizeof label);
    if (!label[0]) { fprintf(stderr, "Missing chord name for progression %d\n",play_prog[track]); exit(1); }
    printf(" %d", ph_root(c)*4096 + ph_intervals(c));
}

int main(void)
{
    if (ci_nideas(4) != 6 || ci_prog(4,6) != -1 || !PH_PROGS[CI_LESSONS_END].mode)
        return 1;   /* the original three Funk lessons have two rhythms each */
    for (int m = 0; m < 2; ++m)
        for (int t = 0; t < 12; ++t)
            for (int p = PG_FIRST; p < PH_NPROGS; ++p) {
                pads[track].minor = m;
                pads[track].tonic = t;
                play_prog[track] = p;
                ph_layout();
                printf("%d %d %d", m, t, p);
                for (int j = 0; j < 14; ++j) emit(&ph_map.chord[j]);
                for (int i = 0; i < ph_prog_len(); ++i) {
                    ph_chord_t c;
                    ph_prog_chord(i, &c);
                    emit(&c);
                    for (int oct = -12; oct <= 0; oct += 12) {
                        ph_pad_oct[track] = oct;
                        printf(" %d", ph_step_key(i));
                    }
                }
                putchar('\n');
            }
    return 0;
}
