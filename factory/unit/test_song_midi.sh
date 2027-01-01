#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The song out as MIDI (D-496): seq.c with the SMK-37's sound switch, as tools/build_smk37.py compiles it.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp -d)
trap 'rm -rf "${OUT:?}"' EXIT
${CC:-cc} -O1 -g -Wall -Wextra -std=gnu11 -DKIT_SOUND_SWITCH=1 -I"$ROOT/fm1kit/include" -I"$ROOT/fm1kit/src" \
    "$ROOT/factory/unit/song_midi.c" "$ROOT/fm1kit/src/seq.c" -o "$OUT/t" -lm
"$OUT/t"
