#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Install a Factory-built fm1-live only after its provenance and bytes match this checkout.
set -eu
[ "$#" -eq 4 ] || { echo "usage: $0 EMU_DIR PATCH BINARY METADATA" >&2; exit 2; }
EMU=$1
PATCH=$2
BINARY=$3
META=$4

fail() { echo "fm1-live bootstrap: $*" >&2; exit 1; }
one() {
    key=$1
    [ "$(grep -c "^$key=" "$META" 2>/dev/null || true)" -eq 1 ] ||
        fail "metadata must contain one $key"
    sed -n "s/^$key=//p" "$META"
}

[ -f "$BINARY" ] || fail "binary not found: $BINARY"
[ -f "$META" ] || fail "metadata not found: $META"
[ -f "$PATCH" ] || fail "factory patch not found: $PATCH"
[ "$(uname -s)" = Linux ] || fail "prebuilt binary is only for Linux"
case "$(uname -m)" in x86_64|amd64) ;; *) fail "prebuilt binary is only for x86-64" ;; esac

format=$(one format)
platform=$(one platform)
want_commit=$(one fm1_emu_commit)
want_patch=$(one factory_patch_sha256)
want_binary=$(one binary_sha256)
[ "$format" = 1 ] || fail "unsupported metadata format: $format"
[ "$platform" = linux-x86_64 ] || fail "unsupported platform: $platform"

have_commit=$(git -C "$EMU" rev-parse HEAD)
have_patch=$(sha256sum "$PATCH" | awk '{print $1}')
have_binary=$(sha256sum "$BINARY" | awk '{print $1}')
[ "$have_commit" = "$want_commit" ] || fail "emulator commit mismatch"
[ "$have_patch" = "$want_patch" ] || fail "factory patch mismatch"
[ "$have_binary" = "$want_binary" ] || fail "binary hash mismatch"

mkdir -p "$EMU/target/release"
install -m 755 "$BINARY" "$EMU/target/release/fm1-live"
echo "fm1-live bootstrap: verified $have_commit ($have_binary)"
