#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Run after tools/build.py companion has generated the app headers.
set -eu
cd "$(dirname "$0")/../.."
probe="$(mktemp)"
trap 'rm -f "$probe" "$probe.txt"' EXIT
cc -std=gnu11 -O0 -ffunction-sections -fdata-sections -Wl,--gc-sections \
   -I. -Ibuild/companion/gen -Ifm1kit/include -Ifm1kit/src -Ibuild/gen \
   -Ithird_party/felucca-engines/src docs/labs/chord-firmware.c fm1kit/src/music.c -o "$probe"
"$probe" > "$probe.txt"
CHORD_FIRMWARE="$probe.txt" node docs/labs/chord-library.test.cjs
node docs/labs/chord-pads.test.cjs
