#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")"
out=$(mktemp -d)
for n in 0 1 2 3 4; do
  "$JIELI_TOOLCHAIN/pi32v2/bin/clang" -target pi32v2 -Os -ffunction-sections -fno-builtin -mllvm -enable-ipra=false -mcpu=r3 -mfprev1 -ffp-contract=off -DONLY=$n -c voice.c -o "$out/$n.o"
done
size "$out"/*.o
nm -u "$out"/*.o
