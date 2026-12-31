/* SPDX-License-Identifier: GPL-3.0-only */
/* Doinua's own sounds on Felucca's Analog and Lo-fi (eng_own.h), on OberVave (obervave/bank_own.h) and on CoralFlower's VA (coralflower/va_own.h), #383: each
 * comes after its engine's own list (a song's sound numbers stay), has its name, sounds while held, stays below the
 * mix's clip and ends after its release. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "kit_internal.h"
#include "../../apps/companion/presetosc.c"

uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t k) { (void)k; }
int kit__track_pitch(int track) { (void)track; return 0; }
int kit__track_bend_raw(int track) { (void)track; return 0; }
#include "kit_sine_here.h"
void kit_track_voice(int t, int mode, int ms, int slide)
{ (void)t; (void)mode; (void)ms; (void)slide; }

#define LAST_ANALOG "STRINGS"                    /* the last of each engine's own list */
#define LAST_LOFI "STEP LEAD"
#define LAST_OBV "HIHAT"
#define LAST_VA "SYNTH BRASS"
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)
#define FS 44100
static int32_t mix[FS * 2];

static void render(int ms, double *rms, int32_t *peak)
{
    int n = (ms * FS / 1000) / 32 * 32, i;
    double s = 0;
    int32_t p = 0;
    memset(mix, 0, sizeof mix);
    kit__eng_render(mix, n);
    for (i = 0; i < n; i++) { s += (double)mix[i] * mix[i]; if (mix[i] > p) p = mix[i]; if (-mix[i] > p) p = -mix[i]; }
    if (rms) *rms = sqrt(s / n);
    if (peak) *peak = p;
}

static void own(int e, const char *before, const char *const *names, int n)     /* before: the engine's last */
{
    int i, k, first = kit__eng_npresets(e) - n;
    CHECK(first > 0 && !strcmp(kit__eng_preset_name(e, first - 1), before), "%s: its own up to %s, then our %d (%s)",
          kit__eng_name(e), before, n, first > 0 ? kit__eng_preset_name(e, first - 1) : "-");
    for (i = 0; i < n; i++) {
        double held, after = 0;
        int32_t pk;
        CHECK(!strcmp(kit__eng_preset_name(e, first + i), names[i]), "%s sound %d is %s (%s)", kit__eng_name(e), first + i,
              names[i], kit__eng_preset_name(e, first + i));
        kit__eng_select(0, e, first + i);
        kit__eng_note_on(0, 57, 100);
        render(1500, &held, &pk);
        CHECK(held > 200, "%s sounds while held (rms %.0f)", names[i], held);
        CHECK(pk < 60000, "%s stays below 60000 (peak %d)", names[i], pk);
        kit__eng_note_off(0, 57);
        for (k = 0; k < 20 && kit__eng_nactive(0); k++) render(500, &after, 0);
        CHECK(!kit__eng_nactive(0), "%s ends after its release", names[i]);
    }
    CHECK(!strcmp(kit__eng_preset_name(e, first + n), "?"), "%s: nothing after our own", kit__eng_name(e));
}

int main(void)
{
    static const char *const ANALOG[] = { "SUNSET PLUCK", "TRAP ARP PLUCK", "SUNSET PAD", "COOL DUCKY LEAD" };
    static const char *const LOFI[] = { "SHATTA LEAD", "CHIP TRI BASS", "CHIP PULSE BASS", "1BIT BUZZ", "CHIP VOICE", "CHIP ORGAN", "COIN BLIP", "LASER ZAP" };
    static const char *const OBV[] = { "JUMP BRASS", "DISCO POLY", "DUAL BRASS", "OB STRINGS", "FUNK SYNC", "WIDE UNISON", "BRIGHT SYNC" };
    static const char *const VA[] = { "VA BRASS STAB" };
    int e, obv = -1, va = -1;
    for (e = 0; e < kit__eng_count(); e++) { if (!strcmp(kit__eng_name(e), "OberVave")) obv = e; if (!strcmp(kit__eng_name(e), "VA")) va = e; }
    CHECK(!strcmp(kit__eng_name(0), "Analog") && !strcmp(kit__eng_name(2), "Lo-fi") && obv >= 0 && va >= 0, "the engines are where we look");
    own(0, LAST_ANALOG, ANALOG, 4);
    own(2, LAST_LOFI, LOFI, 8);
    if (obv >= 0) own(obv, LAST_OBV, OBV, 7);
    if (va >= 0) own(va, LAST_VA, VA, 1);
    printf("%s: engines own, %d failed\n", fails ? "FAIL" : "PASS", fails);
    return fails != 0;
}
