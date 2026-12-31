/* SPDX-License-Identifier: GPL-3.0-only */
/* The SMK-37 (Elite / Pro) under device.c, part 1: where this keyboard's flash may be written (D-491). device.c
 * includes it before any BSP header, in place of the FM-1's map; tools/build_smk37.py builds with felucca-bsp's
 * boards/smk37 (its fm1_flash.h: the whole map and why) before chip/.
 *
 *   0xBB000-0xBFFFF  the update's staging (chip/ota.c)                              as every SMK-37 port
 *   0xEE000-0xF1FFF  the store and the sounds (KIT_STORE_SECTORS)                   free in the stock table
 *   0xF2000-0xF3FFF  the pads' chords, two copies (kit_pads_*)                      free in the stock table
 *   0xA3000-0xAAFFF  the song (KIT_BANK_SECTORS)                                    the stock firmware's settings store
 *   0xAF000          the owner tag: which firmware the data above belongs to        the stock firmware's settings store
 *
 * Nothing else, ever: not the boot head, BTIF (Bluetooth pairing) and USRTRIM (the factory calibration) at
 * 0xC0000-0xC1FFF, the stock presets (0xC2000-0xEAFFF, so a return to stock finds them), USR, nor key_mac. No sample
 * slots yet: kit__smp_base answers none. */
#ifndef BOARD_SMK37_H
#define BOARD_SMK37_H
#define KIT_STORE_LO 0x000EE000u
#define KIT_STORE_HI 0x000F2000u
#define KIT_PADS_LO 0x000F2000u
#define KIT_PADS_HI 0x000F4000u
#define KIT_BANK_LO 0x000A3000u
#define KIT_BANK_HI 0x000AB000u
#define KIT_OWNER_LO 0x000AF000u
#define KIT_OWNER_HI 0x000B0000u
#define FM1_FLASH_WRITE_REGIONS(X) X(0x000BB000u, 0x000C0000u) X(KIT_STORE_LO, KIT_STORE_HI) \
    X(KIT_PADS_LO, KIT_PADS_HI) X(KIT_BANK_LO, KIT_BANK_HI) X(KIT_OWNER_LO, KIT_OWNER_HI)
/* the update (chip/ota.c): only a package laid out for this keyboard is taken; another writer's (M-VAVE's own package)
 * only when it carries this same region table and puts its resources in USR */
#define OTA_BOARD_FL_LEN 0x9D000u
#define OTA_BOARD_RT_OFF 0x4060u               /* the five region entries after app.bin's and cfg_tool.bin's */
#define OTA_BOARD_RT_LEN 160u
#define OTA_BOARD_USR_LO 0x000F4000u
#define OTA_BOARD_USR_LEN 0x0000A000u
#define OTA_REC_NAME "ota-SMK-37 Elite_016"
#define FL_UID 1                                /* fl_uid_ram: the flash part's own number, for the Bluetooth address */
#include "fm1_flash.h"                          /* boards/smk37's: before every other BSP header */
_Static_assert(FL_OTA_LO == 0xBB000u && FL_OTA_HI == 0xC0000u && FL_OWNER == KIT_OWNER_LO && FL_APP_HI == OTA_BOARD_FL_LEN &&
               KIT_STORE_LO >= FL_FREE_LO && KIT_PADS_HI <= FL_FREE_HI && KIT_BANK_LO >= FL_XDATA1_LO &&
               KIT_BANK_HI <= KIT_OWNER_LO && OTA_BOARD_USR_LO == FL_PROT2_LO,
               "the SMK-37's windows are not where felucca-bsp's board map has them");
#endif
