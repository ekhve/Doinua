#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# D-499. Compare every chorus type, rate and depth, including saturation
# and changes of type with the previous filter state still ringing.
set -euo pipefail
cd "$(dirname "$0")/.."
base=${1:?pass the Git revision to compare against}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git show "$base:fm1kit/src/fxbus.c" > "$work/old.c"
cat > "$work/probe.c" <<'C'
#include <stdio.h>
#include FX_SOURCE
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t key) { (void)key; }

int main(void)
{
    uint32_t seed = 41;
    int audible = 0;
    for (int rate = 0; rate < 128; rate++)
        for (int depth = 0; depth < 128; depth++)
            for (int type = 0; type < 3; type++) {
                kit_fx_t settings = {.cho_type = type, .cho_rate = rate, .cho_depth = depth};
                kit_fx_bus(&settings);
                int32_t mix[KIT_BLOCK] = {0};
                for (int i = 0; i < KIT_BLOCK; i++) {
                    seed = 1664525u * seed + 1013904223u;
                    cho_in[i] = depth < 32 ? -131072 : depth < 64 ? 131072 :
                                depth < 96 ? (int32_t)(seed >> 14) - 131072 : 0;
                }
                kit__fx_buses(mix);
                audible |= mix[0];
                if (fwrite(mix, sizeof mix, 1, stdout) != 1) return 1;
            }
    return !audible || fflush(stdout) || ferror(stdout);
}
C
render() {
    cc -O2 -fsanitize=undefined -fno-sanitize-recover=all -Ifm1kit/src -Ifm1kit/include \
        "-DFX_SOURCE=\"$1\"" "$work/probe.c" -lm -o "$work/probe"
    "$work/probe" | sha256sum
}
before=$(render "$work/old.c")
after=$(render fxbus.c)
test "$before" = "$after"
echo 'PASS: identical chorus returns across 49152 settings'
