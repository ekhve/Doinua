/* engines.c reads synth.c's KIT_SINE for felucca-engines' SINE (D-202), and OberVave's tanh for its TANH_Q15 (D-206). An engine test is linked without
 * synth.c, so it defines the table here, and checks before main that it is felucca-engines' SINE, value for value. */
#include <stdio.h>
#include <stdlib.h>
#define KIT_SINE_HERE
#include "kit_tables.h"
#define SINE FE_SINE
#define TANH_Q15 FE_TANH
#include "fe_tables.h"
#undef SINE
#undef TANH_Q15
extern const int16_t kit__tanh_q15[257];   /* obervave.c (D-206) */
__attribute__((constructor)) static void kit_sine_same(void)
{
    for (int i = 0; i < 1025; i++)
        if (KIT_SINE[i] != FE_SINE[i]) {
            fprintf(stderr, "FAIL: KIT_SINE[%d] is %d, felucca-engines' SINE %d: engines.c can't share it (D-202)\n", i, KIT_SINE[i], FE_SINE[i]);
            exit(1);
        }
    for (int i = 0; i < 257; i++)
        if (kit__tanh_q15[i] != FE_TANH[i]) {
            fprintf(stderr, "FAIL: OberVave's tanh[%d] is %d, felucca-engines' TANH_Q15 %d: engines.c can't share it (D-206)\n", i, kit__tanh_q15[i], FE_TANH[i]);
            exit(1);
        }
}
/* the second core (D-247): an engine test has none, as the host; juno.c renders every voice on the one */
int kit__core2_on(void) { return 0; }
int kit__core2_run(kit_job_fn fn, uint32_t arg) { (void)fn; (void)arg; return 0; }
int kit__core2_wait(void) { return 0; }
