/* engines.c reads synth.c's KIT_SINE for felucca-engines' SINE (D-202). An engine test is linked without
 * synth.c, so it defines the table here, and checks before main that it is felucca-engines' SINE, value for value. */
#include <stdio.h>
#include <stdlib.h>
#define KIT_SINE_HERE
#include "kit_tables.h"
#define SINE FE_SINE
#include "fe_tables.h"
#undef SINE
__attribute__((constructor)) static void kit_sine_same(void)
{
    for (int i = 0; i < 1025; i++)
        if (KIT_SINE[i] != FE_SINE[i]) {
            fprintf(stderr, "FAIL: KIT_SINE[%d] is %d, felucca-engines' SINE %d: engines.c can't share it (D-202)\n", i, KIT_SINE[i], FE_SINE[i]);
            exit(1);
        }
}
