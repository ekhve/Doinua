#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# D-478: a render pass of two control blocks (the FM-1's KIT_RBLOCK 64) gives the same samples as one (the host's 32)
set -eu
cd "$(dirname "$0")/../.."
mkdir -p work/unit
for rb in 32 64; do
    cc -Wall -Wextra -O1 -DKIT_RBLOCK=$rb -Ifm1kit/include -Ifm1kit/src -Ibuild/gen -Ithird_party/felucca-engines/src \
        factory/unit/synth_pass.c fm1kit/src/synth.c fm1kit/src/fxbus.c fm1kit/src/smp.c -lm -o work/unit/synth_pass_$rb
done
a=$(work/unit/synth_pass_32); b=$(work/unit/synth_pass_64)
[ "$a" = "$b" ] || { echo "FAIL: render pass: 64 samples a pass gives other samples than 32 ($b, $a)"; exit 1; }
echo "ok    render pass: 64 samples a pass, the same samples as 32 (D-478, $a)"
