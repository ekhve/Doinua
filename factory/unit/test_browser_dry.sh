#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# D-482 (the owner, 2026-12-31: "I prefer to start from dry"): a Sound Browser sound starts with the reverb send its
# list row gives (browser.json "rev"): every Bass none. The header is browser.json's, and the app applies it: the host
# picks sounds through the list and each pick's logged reverb must be its row's.
set -eu
cd "$(dirname "$0")/../.."
exe=build/companion/app-host
[ -x "$exe" ] || { echo "test_browser_dry: no $exe (tools/build.py companion first)"; exit 1; }
python3 - "$exe" <<'PY'
import json, re, subprocess, sys, tempfile, os
exe = sys.argv[1]
with tempfile.TemporaryDirectory() as d:
    subprocess.run([sys.executable, "tools/gen_browser.py", "assets/sounds/browser.json", d + "/sb.h"], check=True, capture_output=True)
    if open(d + "/sb.h").read() != open("apps/companion/sb_data.h").read():
        sys.exit("FAIL: browser dry: apps/companion/sb_data.h is not tools/gen_browser.py's output (run it)")
    b = json.load(open("assets/sounds/browser.json"))
    wet = [s["name"] for s in b["sounds"] if s["group"] == "Bass" and s.get("rev", 0) != 0]
    if wet:
        sys.exit(f"FAIL: browser dry: basses with reverb {wet}")
    AS = {"CoralFlower: VA": "VA", "CoralFlower: VA (bass)": "VA", "OberVave: OberVave": "OberVave",
          "Bass Something 2: Bass Something 2": "Bass Something 2", "FM-106: Juno-106": "Juno-106"}
    rev = {(AS.get(s["engine"], s["engine"]), s["preset"]): s.get("rev") for s in b["sounds"]}
    # CHORDS: PRESETS opens Keys; K1 two groups back to Bass, four sounds on; K1 to Pad, three on; K1 to Lead, back one
    keys = "1000:e6:+1,1400:e2:-2,1700:e6:+1,2000:e6:+1,2300:e6:+1,2600:e2:+4,2900:e6:+1,3200:e6:+2,3500:e2:-3,3800:e6:-1"
    subprocess.run([exe, "--ms", "4500", "--keys", keys, "--out", d], check=True, capture_output=True)
    log = open(os.path.join(d, "log.txt")).read().splitlines()
    picks, got, n = [], None, 0
    for ln in log:                              # (pick_sound logs the reverb first, then the sound)
        m = re.match(r"^\d+ companion: reverb 0 (\d+)$", ln)
        if m: got = int(m.group(1)); continue
        m = re.match(r"^\d+ companion: sound 0\t([^\t]*)\t(.*)$", ln)
        if m and got is not None:
            snd = (m.group(1), m.group(2)); want = rev.get(snd)
            if want is None or got != want:
                sys.exit(f"FAIL: browser dry: {snd[1]} ({snd[0]}) started with reverb {got}, its row says {want}")
            picks.append(f"{snd[1]} {got}"); got = None; n += 1
    if n < 6:
        sys.exit(f"FAIL: browser dry: only {n} list picks logged ({picks})")
    print(f"ok    browser dry: {n} picks start with their row's reverb ({', '.join(picks)}) (D-482)")
PY
