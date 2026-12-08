/* SPDX-License-Identifier: GPL-3.0-only */
/* The take's save (D-203, #113, #102), on a simulated flash and audio:
 *   - kit_take_arm lends the screen and arms at once: nothing touches the flash while it records
 *   - after kit_take_stop the sound is asked out (kit__hush) and no erase or write comes until the backend says it is
 *     out (kit__hushed)
 *   - only the sectors the take needs are erased, one a main loop pass, then the take is written as it was recorded
 *   - then KIT_TAKE_DONE, the screen back and the sound in again
 *   - a take with nothing in it saves nothing and never mutes */
#include <stdio.h>
#include <string.h>
#include "kit_internal.h"

static uint16_t fbm[KIT_W * KIT_H];
uint16_t *kit__fb = fbm;
int kit__fb_top;
static int lent;
void kit__screen_lend(int rows) { lent = rows; }
void kit__dirty(int y0, int y1) { (void)y0; (void)y1; }

static uint8_t fl[65 * 4096];
static int erases, writes, flash_while_loud, wrote, next_off;
static const int SAMPLE_SECTOR = 38;            /* SAMPLE follows MY KIT 1 and 2 (19 sectors each) */
const uint8_t *kit__smp_base(void) { return fl; }
int kit__smp_erase(int sector) { erases++; if (!kit__hushed) flash_while_loud++; memset(fl + sector * 4096, 0xFF, 4096); return 0; }
int kit__smp_write(int off, const void *src, int n)
{
    int i;
    writes++;
    if (!kit__hushed) flash_while_loud++;
    if (off != next_off) flash_while_loud += 1000;   /* out of order: counted as a failure below */
    next_off = off + n; wrote += n;
    for (i = 0; i < n; i++) fl[off + i] &= ((const uint8_t *)src)[i];
    return 0;
}
int kit__smp_save(int off, const void *src, int n) { return kit__smp_write(off, src, n); }

static int fails;
static void check(int ok, const char *what) { if (!ok) { printf("FAIL: %s\n", what); fails++; } }

static void backend_block(void)                 /* what device.c and host.c do each audio block (D-203) */
{
    static int sg = 256, z;
    int to = kit__hush ? 0 : 256;
    z = kit__hush && !sg && !to ? z + 1 : 0;
    kit__hushed = z >= 2;
    sg = to;
}

static void take(int blocks, int *passes_to_done, int *erased)
{
    int16_t in[128];
    int i, p;
    for (i = 0; i < 128; i++) in[i] = (int16_t)((i * 517) % 20000 - 10000);
    memset(fl, 0x00, sizeof fl);                /* the old take: anything, not erased */
    erases = writes = flash_while_loud = wrote = 0;
    next_off = SAMPLE_SECTOR * 4096;
    kit_take_arm(0);
    check(kit_take_state() == KIT_TAKE_ARMED, "armed at once");
    check(lent > 0 && kit__fb_top > 0, "the screen lent at once");
    for (i = 0; i < blocks; i++) { kit__audio_input(in, 128); backend_block(); kit__smp_poll(); }
    check(erases == 0 && writes == 0, "no flash while it records");
    kit_take_stop();
    for (p = 0; p < 2000 && kit_take_state() != KIT_TAKE_DONE; p++) { backend_block(); kit__smp_poll(); }
    *passes_to_done = p;
    *erased = erases;
    check(kit_take_state() == KIT_TAKE_DONE, "saved");
    check(!kit__hush, "the sound back in after");
    check(lent == 0 && kit__fb_top == 0, "the screen back after");
    check(flash_while_loud == 0, "no erase or write before the sound is out (and writes in order)");
}

int main(void)
{
    int p, e, n;
    take(200, &p, &e);                          /* 200 blocks of 128 at 44.1 kHz: 12,800 samples, 6,400 bytes */
    n = kit_take_samples();
    check(n == 200 * 64, "the take's samples");
    check(e == (n / 2 + 4095) / 4096, "only the sectors it needs erased");
    check(wrote == n / 2, "the take's bytes written, in order from the slot's start");
    check(fl[SAMPLE_SECTOR * 4096 + n / 2] == 0xFF, "erased, not written, past its end");
    take(0, &p, &e);
    check(e == 0 && writes == 0, "nothing recorded: nothing erased or written");
    check(p <= 2, "nothing recorded: done at once, no mute");
    if (fails) { printf("FAIL: the take's save, %d failed\n", fails); return 1; }
    printf("PASS: the take's save (D-203): armed at once, muted before the flash, %d sectors for a 0.29 s take\n", (200 * 64 / 2 + 4095) / 4096);
    return 0;
}
