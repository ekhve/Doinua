/* SPDX-License-Identifier: GPL-3.0-only */
/* The SMK-37 under device.c, part 3: what the Bluetooth radio (ble_radio.c, D-493) needs of the board. */
#ifndef BOARD_SMK37_BLE_H
#define BOARD_SMK37_BLE_H
#include "fm1_clock.h"
/* M-VAVE's supplies and its 360 MHz, as Stage 37 asks before the radio's first calibration (app/radio/ble_own.c
 * sb_energia). app_main has raised the two rails already; here the DC-DC and the radio's regulator. The clock is only
 * checked: the screen's and the serial port's dividers come from it. 0: the radio stays off */
int kit__ble_power(void)
{
    uint32_t k = irq_save(), i;
    int ok;
    for (i = 0; i < 3u; i++) {
        fm1_vdc14_raise(7);
        fm1_sysvdd_raise(15);
        if (fm1_vdc14() == 7u && fm1_sysvdd() == 15u) break;
    }
    fm1_power_stock();
    ok = fm1_vdc14() == 7u && fm1_sysvdd() == 15u && fm1_clock_is_stock();
    irq_restore(k);
#ifdef KIT_BLE_TEST_START                        /* factory/smk37.py's own build, never a package for a keyboard: the
                                                 * emulator has neither M-VAVE's clock nor a radio, the code runs all the same */
    ok = 1;
#endif
    return ok;
}
const uint8_t *kit__ble_id(void)
{
    static uint8_t id[16];
    (void)FL_FAR(fl_uid_ram)(id);               /* (unread: zeros, the same address on every such keyboard) */
    return id;
}
void kit__ble_wait(void) { fm1_wdt_feed(); fm1_delay_ms(1); }
/* before the update and the update mode take over: the radio off, so its engine writes to no RAM of theirs */
static void smk_ble_leave(int leaving) { if (leaving) kit__ble_stop_now(); }
#endif
