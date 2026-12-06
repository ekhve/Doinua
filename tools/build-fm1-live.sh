#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build the pinned emulator with the Factory output patch, leaving the submodule clean.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
EMU="$ROOT/third_party/fm1-emu"
PATCH="$ROOT/factory/patches/fm1-emu-factory-outputs.patch"
applied=0

cleanup() {
    if [ "$applied" -eq 1 ]; then
        git -C "$EMU" apply --reverse "$PATCH"
    fi
}
trap cleanup EXIT HUP INT TERM

git -C "$ROOT" submodule update --init third_party/fm1-emu
if git -C "$EMU" apply --check "$PATCH" 2>/dev/null; then
    git -C "$EMU" apply "$PATCH"
    applied=1
elif ! git -C "$EMU" apply --reverse --check "$PATCH" 2>/dev/null; then
    echo "fm1-live build: factory patch does not match the pinned emulator" >&2
    exit 1
fi
(cd "$EMU" && cargo build --release -p fm1-live)
echo "fm1-live build: $EMU/target/release/fm1-live"
