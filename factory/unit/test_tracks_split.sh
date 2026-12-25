#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# D-362: whole tracks on the second core give the same samples. The host renders the second core's tracks after the
# first's (FM1_TRACKS_SPLIT: 1 the split the FM-1 plans, 2 every track it may take); each scenario's audio must be the
# same bytes as the render without a split.
set -eu
cd "$(dirname "$0")/../.."
exe=build/companion/app-host
[ -x "$exe" ] || { echo "test_tracks_split: no $exe (tools/build.py companion first)"; exit 1; }
python3 - "$exe" <<'PY'
import glob, hashlib, json, os, subprocess, sys, tempfile
exe = sys.argv[1]
n = 0
with tempfile.TemporaryDirectory() as d:
    for p in sorted(glob.glob("factory/scenarios/companion_*.json")):
        sc = json.load(open(p))
        if sc.get("app") != "companion" or sc.get("input") or sc.get("usb_send") or sc.get("reboot"):
            continue
        got = []
        for mode in ("0", "1", "2"):
            out = os.path.join(d, mode)
            os.makedirs(out, exist_ok=True)
            cmd = [exe, "--ms", str(sc["ms"]), "--keys", sc["keys"], "--out", out] + (["--one-core"] if sc.get("one_core") else [])
            subprocess.run(cmd, check=True, capture_output=True, env=dict(os.environ, FM1_TRACKS_SPLIT=mode))
            got.append(hashlib.sha256(open(os.path.join(out, "audio.wav"), "rb").read()).hexdigest())
        if len(set(got)) != 1:
            sys.exit(f"FAIL: tracks split: {os.path.basename(p)}: the audio differs with the tracks on two cores")
        n += 1
print(f"ok    tracks split: {n} scenarios, the same audio with the tracks on one core or two (D-362)")
PY
