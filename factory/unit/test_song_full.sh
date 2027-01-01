#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The kept song with the real app (song_full.c, #465): full songs, a cut at every step, an older firmware's song.
set -eu
cd "$(dirname "$0")/../.."
w=work/unit/song_full; mkdir -p "$w"
defs="$(python3 -I -c 'import sys; sys.path.insert(0, "tools"); import variants; print(" ".join(d for d in variants.defines("companion") if " " not in d))')"
gen=build/companion/gen; [ -d "$gen" ] || tools/build.py --host-only companion >/dev/null
inc="-I$gen -Ifm1kit/include -Ifm1kit/src -Ibuild/gen -Ithird_party/felucca-engines/src"
src="$(python3 -I -c 'import re; s = open("tools/build.py").read(); print(" ".join("fm1kit/src/" + f for f in eval(re.search(r"^PORTABLE = (\[.*?\])", s, re.M | re.S).group(1))))')"
cc -O1 -w -std=gnu11 $inc $defs factory/unit/song_full.c $src -lm -o "$w/song_full"
"$w/song_full" 0 "$w/grid" "$w/grid.notes"; "$w/song_full" 2 "$w/grid" "$w/grid.notes"
"$w/song_full" 1 "$w/hand" "$w/hand.notes"; "$w/song_full" 2 "$w/hand" "$w/hand.notes"
python3 -I - "$w/old" <<'P'
import sys
s, k = b"\xff" * 4 * 4096, open("factory/unit/song_api111.bin", "rb").read()
open(sys.argv[1], "wb").write(s + k + b"\xff" * (14 * 4096 - len(s) - len(k)))
P
"$w/song_full" 3 "$w/old" -; "$w/song_full" 4 "$w/old" -
"$w/song_full" 6 "$w/hand" "$w/hand.notes"
"$w/song_full" 5 "$w/grid" "$w/grid.notes"
echo "song kept whole: ok"
