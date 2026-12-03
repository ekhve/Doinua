#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
EMU="$TMP/emu"
mkdir -p "$EMU"
git -C "$EMU" init -q
git -C "$EMU" config user.email factory@example.invalid
git -C "$EMU" config user.name Factory
printf 'source\n' >"$EMU/source"
git -C "$EMU" add source
git -C "$EMU" commit -qm source
PATCH="$TMP/factory.patch"
BIN="$TMP/fm1-live"
META="$TMP/fm1-live.meta"
printf 'patch\n' >"$PATCH"
printf '#!/bin/sh\nexit 0\n' >"$BIN"
commit=$(git -C "$EMU" rev-parse HEAD)
patch_sha=$(sha256sum "$PATCH" | awk '{print $1}')
binary_sha=$(sha256sum "$BIN" | awk '{print $1}')
printf 'format=1\nplatform=linux-x86_64\nfm1_emu_commit=%s\nfactory_patch_sha256=%s\nbinary_sha256=%s\n' \
    "$commit" "$patch_sha" "$binary_sha" >"$META"

"$ROOT/tools/install-fm1-live.sh" "$EMU" "$PATCH" "$BIN" "$META"
test -x "$EMU/target/release/fm1-live"
installed_sha=$(sha256sum "$EMU/target/release/fm1-live" | awk '{print $1}')
[ "$installed_sha" = "$binary_sha" ]

printf 'tampered\n' >>"$BIN"
if "$ROOT/tools/install-fm1-live.sh" "$EMU" "$PATCH" "$BIN" "$META" >/dev/null 2>&1; then
    echo "FAIL: accepted a tampered binary"; exit 1
fi
[ "$(sha256sum "$EMU/target/release/fm1-live" | awk '{print $1}')" = "$binary_sha" ]

sed "s/fm1_emu_commit=.*/fm1_emu_commit=0000000000000000000000000000000000000000/" "$META" >"$TMP/bad.meta"
if "$ROOT/tools/install-fm1-live.sh" "$EMU" "$PATCH" "$EMU/target/release/fm1-live" "$TMP/bad.meta" >/dev/null 2>&1; then
    echo "FAIL: accepted the wrong emulator commit"; exit 1
fi
echo "PASS: verified fm1-live bootstrap"
