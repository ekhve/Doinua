# The Bluetooth MIDI stack (D-493)

`bt/ble/` of [fm1-base](https://github.com/charlesvestal/fm1-base) at commit 30ec73719322a81822e74907e08712e9a22a92f3,
**unchanged**: Optimist's own stack by Henri David, written from the Bluetooth Core and BLE-MIDI specifications (no JieLi
library). Its files are GPL-3.0-only OR MPL-2.0 (`LICENSE`: MPL-2.0).

Only what a peripheral needs is here: a phone or computer connects to the keyboard. The files for connecting out to other
devices, its diagnostics and the stored calibration's reader are left out. The radio's registers and calibration
(`fm1_ble.h`, `fm1_ble_rf.h`, `fm1_rf_cal.h`) come from felucca-bsp (`tools/build_smk37.py`).

Do not edit these files: fix it in fm1-base and take the new version. `fm1kit/src/ble_radio.c` is what uses them.
