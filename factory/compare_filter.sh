#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# D-489: compare the full track signal path, including changes while sounding.
set -euo pipefail
cd "$(dirname "$0")/.."
base=${1:?pass the Git revision to compare against}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git archive "$base" fm1kit | tar -x -C "$work"
cat > "$work/filter.c" <<'C'
#include <stdio.h>
#include "kit_internal.h"
uint32_t kit__lock(void) { return 0; }
void kit__unlock(uint32_t key) { (void)key; }

int main(void)
{
    static const int pairs[] = { KIT_PERFORM_FILTER, KIT_PERFORM_WAH, KIT_PERFORM_WOBBLE, KIT_PERFORM_DIRT };
    uint32_t seed = 21;
    int audible = 0;
    for (int b = 0; b < 16384; ++b) {
        int32_t x[KIT_BLOCK], mix[KIT_BLOCK] = {0};
        int cutoff = b % 128, res = b / 128;
        kit_dirt_t dirt = { (b * 13) & 127, (b * 11) & 127, (b & 4) ? 127 : (b * 9) & 127 };
        kit_track_dirt(0, &dirt);
        kit_track_mix_filter(0, cutoff, res);
        kit_track_sends(0, b & 8 ? 0 : 127, 37, 58, 76);
        kit_perform_fx(0, pairs[(b / 64) % 4], (b * 19) & 127, (b * 7) & 127);
        kit__fx_begin();
        for (int i = 0; i < KIT_BLOCK; ++i) {
            seed = 1664525u * seed + 1013904223u;
            x[i] = b % 53 < 4 ? 0 : (int)(seed >> 14) - 131072;
        }
        kit__fx_track(0, x, mix, 0);
        for (int i = 0; i < KIT_BLOCK; ++i) audible |= mix[i];
        if (!fwrite(mix, sizeof mix, 1, stdout)) return 1;
    }
    return !audible || fflush(stdout);
}
C
render() {
    cc -O2 -fsanitize=undefined -fno-sanitize-recover=all -I"$1/fm1kit/src" -I"$1/fm1kit/include" \
        "$work/filter.c" "$1/fm1kit/src/fxbus.c" -lm -o "$work/probe"
    "$work/probe" > "$work/$2"
}
render "$work" before
render . after
cmp "$work/before" "$work/after"
echo 'PASS: identical mixer and performance filter output over 16384 blocks'
