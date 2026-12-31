#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# D-487. Run from either tree with a baseline that has both lookup functions.
set -euo pipefail
cd "$(dirname "$0")/.."
base=${1:?pass the Git revision to compare against}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git archive "$base" fm1kit/src/obervave/pitch.h fm1kit/src/juno/fm106_tables.h | tar -x -C "$work"
cat > "$work/probe.c" <<'C'
#include <stdio.h>
#include "obervave/pitch.h"
#include "juno/fm106_tables.h"
int main(void)
{
    for (int i = -1; i <= 132 * 256; ++i)
        printf("%u\n", (unsigned)obv_pitch_inc(i));
    for (unsigned i = 0; i < 4096; ++i)
        printf("%u\n", (unsigned)fm106_vcf_g1(i));
    return fflush(stdout) || ferror(stdout);
}
C
render() {
    cc -O2 -fsanitize=undefined -fno-sanitize-recover=all -I"$1/fm1kit/src" "$work/probe.c" -o "$work/probe"
    "$work/probe" > "$work/$2"
}
render "$work" before
render . after
cmp "$work/before" "$work/after"
echo 'PASS: all 33792 OberVave pitch steps, both clamps and all 4096 Juno DAC codes'
