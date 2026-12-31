#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Usage: bash factory/compare_delay.sh origin/main
set -euo pipefail
cd "$(dirname "$0")/.."
base=${1:?pass the Git revision to compare against}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git archive "$base" fm1kit | tar -x -C "$work"
render() {
    cc -O2 -fsanitize=undefined -fno-sanitize-recover=all -I"$1/fm1kit/src" -I"$1/fm1kit/include" factory/delay_render_probe.c \
        "$1/fm1kit/src/fxbus.c" -lm -o "$work/probe"
    "$work/probe" > "$work/$2"
}
render "$work" before
render . after
cmp "$work/before" "$work/after"
echo 'PASS: identical delay samples across all four types'
