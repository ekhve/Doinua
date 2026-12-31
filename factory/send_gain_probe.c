/* SPDX-License-Identifier: GPL-3.0-only */
/* cc -O2 -fsanitize=undefined -fno-sanitize-recover=all -Ifm1kit/include
 *   -Ifm1kit/src factory/send_gain_probe.c -o /tmp/send_gain && /tmp/send_gain */
#include <stdio.h>
#include "fxbus.c"

uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t k) { (void)k; }

int main(void)
{
    for (int gain = 0; gain <= 127; ++gain) {
        for (int x = -(1 << 20); x <= (1 << 20); ++x) {
            if (send_gain(x, gain) != mulq15(x, gain * 258)) {
                fprintf(stderr, "send mismatch at sample %d, gain %d\n", x, gain);
                return 1;
            }
        }
    }
    puts("PASS: all 128 send gains across the signed mixer range");
    return 0;
}
