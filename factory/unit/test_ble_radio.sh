#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Bluetooth MIDI (D-493): fm1kit/src/ble_radio.c and fm1-base's whole stack, as the SMK-37 runs them, against a simulated
# phone (ble_phone.c). The chip's radio itself is not in it: factory/smk37.py runs its start in the emulator.
set -e
R="$(cd "$(dirname "$0")/../.." && pwd)"
mkdir -p "$R/work/unit"
cc -Wall -Wno-unused-function -Wno-maybe-uninitialized -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -I"$R/fm1kit/include" -I"$R/third_party/fm1-base-ble" "$R/factory/unit/ble_phone.c" -o "$R/work/unit/ble_phone"
"$R/work/unit/ble_phone"
