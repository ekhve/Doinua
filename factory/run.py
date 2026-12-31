#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The factory's gate runner: play scenarios on the host simulator and on the real firmware in the
emulator, and check what came out.

  factory/run.py                      every scenario in factory/scenarios/, both targets
  factory/run.py SCENARIO.json ...    just these
  --target host|emu|both              (default both)
  --no-build                          use what is in build/
  --app BUILD                         play them on another build of the same app (D-249: the @smoke set on a variant),
                                      against the same approved screens; results in work/factory/<name>__<BUILD>/
  --discard-passing-raw               keep review PNGs and results, reclaim passing raw captures
  --approve                           write the host screens as the approved references (a person's call)

A scenario (JSON):
  { "name": "...", "app": "hello", "ms": 3000,
    "keys": "1000:C4@100,1800:C4^",        the emulator's script syntax (fm1-live FM1_BENCH_KEYS);
                                           times from boot; keep the first one >= 800 ms (the
                                           firmware is up by then)
    "checks": [
      {"type": "silence", "from": 600, "to": 950},
      {"type": "sound", "from": 1100, "to": 1700},            rms >= 300 (default): something plays
      {"type": "harmonic_ratio", "from": 1100, "to": 1700, "note": "C4", "harmonic": 2, "min": 0.1},
                                                               the specified harmonic is at least 10% of the fundamental
      {"type": "level_ratio", "a": [1400, 1700], "b": [2400, 2700], "ratio": 3.97, "tol": 0.1}   rms(b) / rms(a)
      {"type": "balance", "from": 1100, "to": 1700, "ratio": 2.0, "tol": 0.1}   rms(left) / rms(right) (API 58); with
                                           "max_right": 30 instead, the right side is silent and the left is not
      {"type": "width", "from": 1100, "to": 1700, "min": 0.2}   rms((L - R) / 2) / rms((L + R) / 2), the stereo width
                                           (D-408); "max": 0.01 instead, the sound plays in mono
      {"type": "peak", "from": 1100, "to": 2500, "max_dbfs": -6.0}   the output's peak, dBFS of full 16-bit scale
      {"type": "pitch", "from": 1100, "to": 1700, "note": "C4", "cents": 20},   "offset": +50 wants it 50 cents above
                                           the note (a tuning), within the same tolerance
      {"type": "lights", "from": 1100, "to": 1700, "keys": {"C4": "on", "D4": "dim", "C#4": "off", "C5": "breath"}},
                                           levels: off, dim, half (API 28), on, breath
      {"type": "grid", "from": 4000, "to": 9000, "step_ms": 166.7, "origin": 1400, "tol_ms": 15, "min": 4}
                                           every sound that starts in the window starts within tol_ms of the
                                           grid origin + k step_ms (journeys: the song played back in time);
                                           "origin_onset": [a, b] in place of "origin": the grid is the song's as it
                                           plays (D-460): from the first sound that starts between a and b ms, at the
                                           tempo the starts themselves keep (fitted), which must be within
                                           "step_pct" (default 0.5) % of step_ms; each start within tol_ms of it.
                                           A check of keeping time with the song, not of the emulator's audio, which
                                           runs 0.25 % slower than its clock (9 ms over 3.6 s, song and ARP alike)
      {"type": "same_screen", "a": 1500, "b": 2600}   the screen at b is the screen at a, on every target
                                           (#95: GLO's help over a page, and the page again when GLO is let go)
      {"type": "region", "at": 3000, "rect": [x, y, w, h], "stat": "mean", "min": 90, "max": 200}   (ST-107) a part of
                                           the screen on every target, for a scene that moves (the frames of host and
                                           device differ): "mean" or "max" brightness (.3 R + .55 G + .15 B, 0..255), or
                                           "warm", the mean of red minus blue; "min" and/or "max" bound it
      {"type": "region_ratio", "a": 3000, "b": 3500, "rect": [x, y, w, h], "stat": "mean", "min": 1.3}   the stat at b
                                           over the stat at a, at least "min" (and at most "max", if given)
      {"type": "screen", "at": 1500}       the device frame equals the host frame, and the host frame
                                           equals the approved one in factory/approved/ (if any); with
                                           "dark": true, also that the screen is black (under 1% of pixels lit).
                                           "volatile_rect": [x, y, w, h] excludes a variable label from
                                           the approved reference only. The full host and device frames still match.
                                           "live_rect": [x, y, w, h], "live_min": M (D-253) a part that shows the sound
                                           live (a spectrum), drawn from the moment each target draws its frame: left
                                           out of both comparisons, and on every target its mean brightness (as
                                           "region") is at least M, so it is drawn. The rest of the frame matches
    ],
    "keys_on": {"companion-learn": "..."}   optional (D-410): the keys on that variant (--app), where its Sound Browser
                                           lists other sounds by design and a turn lands elsewhere; the checks stay the same
    "reboot": { "ms": ..., "keys": "...", "checks": [...] }   optional: a second run that starts with the store
                                           (host --store, emulator --flash) the first one left
      a "reboot" may name another "app" (a variant, D-250): the same store, another build;
                                        a list of them runs one after another, each on the store the one before left
    "lcd_timed": true                       optional (D-140): the emulator sends the screen at the panel's real SPI speed
                                           (~77 ms a whole screen), as an FM-1 does; such a scenario runs on the emulator
                                           alone (the host draws at once)
    "input": {"kind": "break", "bpm": 90, "bars": 2, "at": 1500}   optional (API 49): the input (USB audio in) plays this
                                           from at ms: "break" (kick, snare, hats), "loop" (the Sampler Lab's chord loop: Am Dm E Am with the bass, a chord a beat; "chords", MIDI notes, for others) or "tone" ("note", "ms", "cents" off it); "gain" scales it; the emulator
                                           does not model USB audio in (D-130), so such a scenario runs on the host alone
    "usb_rec": [2000, 5000]                optional (API 59): a computer records the FM-1 from 2000 to 5000 ms (host
                                           alone); a check with "out": "usb" (silence, sound, level_ratio, ...) looks at
                                           what the computer gets instead of what the FM-1 plays
    "usb_send": [[1400, "F0..F7"], ...]   optional (API 94, D-332): a computer sends these SysEx messages over USB at those
                                           ms (FM1_USB_SEND on both targets). The emulator takes USB only in its --shot mode:
                                           there each screen check is a run of its own to that ms and its replies come from a
                                           run to the end; it has no audio then, so sound checks run on the host alone
      {"type": "usb_reply", "from": 1400, "to": 1600, "cmd": 64, "body": "0103"}   a reply from the FM-1 in the window,
                                           in the update's framing (8-to-7, [00 59 cmd len24 body ~sum]), with that command
                                           and a body starting with those bytes (hex; optional); "none": true wants none
      {"type": "midi_out", "from": 2500, "to": 2900, "messages": ["90 30 *", "90 34 *"]}   (D-491) the notes, controls and
                                           bends the keyboard sends in the window are these, in any order, and no others
                                           (hex, "*" any byte; "last": true wants only the window's last message to be
                                           this one, for a wheel or fader on its way). The host's midi_out.txt, and the
                                           emulator's USB cable in a second run (--usb --shot)
    A scenario on an SMK-37 build (D-491) uses the FM-1's names for what both keyboards have, and P0..P15@VEL (pads),
    CHORD, REPEAT, LEFT, RIGHT, X48..X52 and X80..X84@VEL (the outer keys), F0..F3:V, W0:V (bend, 14 bits), W1:V for the
    rest; smk_keys() writes them as the emulator's SMK-37 has them.
    "one_core": true                       optional (D-247): the second core fails: the emulator misreads every word
                                           it loads (--flaky-core1 1), so its first job is refused and the FM-1 goes on
                                           with one core; the host, which has no second core, says one (--one-core) }
Exit status 0 only when every check on every target passed. Results: work/factory/<scenario>/."""
import argparse
import json
import math
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import variants  # noqa: E402
FS = 44100
EMU = ROOT / "third_party" / "fm1-emu" / "target" / "release" / "fm1-live"
NOTE_BASE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
LEVELS = ["off", "dim", "on", "breath", "half"]
FRAME_MS = 20


def midi_of(name):
    n = name.strip()
    base = NOTE_BASE[n[0].upper()]
    rest = n[1:]
    acc = 0
    if rest.startswith("#"):
        acc, rest = 1, rest[1:]
    elif rest.startswith("b") and len(rest) > 1:
        acc, rest = -1, rest[1:]
    return (int(rest) + 1) * 12 + base + acc


def key_of(name):              # piano key 0..26 (0 = F3)
    k = midi_of(name) - 53
    if not 0 <= k < 27:
        raise SystemExit(f"{name}: not on the FM-1's keys (F3..G5)")
    return k


# ---- running ----

def make_input(spec, path):     # the input a scenario plays into the FM-1 (raw s16le mono 44.1 kHz)
    fs, rng = FS, np.random.default_rng(7)
    if spec["kind"] == "tone":
        n = int(fs * spec.get("ms", 2000) / 1000)
        t = np.arange(n) / fs
        x = 0.5 * np.sin(2 * np.pi * 440.0 * 2 ** ((midi_of(spec.get("note", "A4")) - 69 + spec.get("cents", 0) / 100) / 12) * t)
    elif spec["kind"] == "loop":                # the Sampler Lab's chord loop (chordLoop): Am Dm E Am with the bass, a
        beat = 60.0 / spec.get("bpm", 90)       # chord a beat, piano-ish (the lab's piano()), "bars" times over
        n = int(fs * beat * 4 * spec.get("bars", 2))
        x = np.zeros(n)
        tp = np.arange(int((beat + 0.2) * fs)) / fs
        for k in range(int(4 * spec.get("bars", 2))):
            ch = spec.get("chords", [[57, 60, 64, 45], [57, 62, 65, 50], [56, 59, 64, 52], [57, 60, 64, 45]])
            for m in ch[k % len(ch)]:
                f0 = 440.0 * 2 ** ((m - 69) / 12)
                sig = sum(np.sin(2 * np.pi * f0 * h * np.sqrt(1 + .0004 * h * h) * tp) * np.exp(-tp * (1.2 + h * .7)) / (h * 1.3)
                          for h in range(1, 9)) * .45 * np.minimum(1, tp / .004) * .5
                i0 = int(k * beat * fs)
                m0 = max(0, min(len(sig), n - i0))
                x[i0:i0 + m0] += sig[:m0]
    else:
        beat = 60.0 / spec.get("bpm", 90)
        n = int(fs * beat * 4 * spec.get("bars", 2))
        x = np.zeros(n)

        def put(at, sig):
            i = int(at * fs)
            m = max(0, min(len(sig), n - i))
            x[i:i + m] += sig[:m]
        tk = np.arange(int(0.35 * fs)) / fs
        kick = 0.8 * np.sin(2 * np.pi * np.cumsum(50 + 80 * np.exp(-tk * 30)) / fs) * np.exp(-tk * 9)
        ts = np.arange(int(0.18 * fs)) / fs
        snare = (0.5 * rng.standard_normal(len(ts)) + 0.3 * np.sin(2 * np.pi * 185 * ts)) * np.exp(-ts * 22)
        th = np.arange(int(0.05 * fs)) / fs
        hat = 0.25 * np.diff(rng.standard_normal(len(th) + 1)) * np.exp(-th * 80)
        for b in range(int(4 * spec.get("bars", 2))):
            put(b * beat + beat / 2, hat)
            put(b * beat, kick if b % 4 in (0, 2) else snare)
    x = x * spec.get("gain", 1.0)               # "gain": a quieter (or louder) input
    path.write_bytes((np.clip(x, -1, 1) * 32767).astype("<i2").tobytes())


def run_host(sc, out, store=None):
    out.mkdir(parents=True, exist_ok=True)
    snaps = sorted({c["at"] for c in sc["checks"] if c["type"] == "screen"} |
                   {t for c in sc["checks"] if c["type"] == "same_screen" for t in (c["a"], c["b"])})
    snaps += [c["at"] for c in sc["checks"] if c["type"] == "region"]
    snaps += [t for c in sc["checks"] if c["type"] == "region_ratio" for t in (c["a"], c["b"])]
    lights = [c for c in sc["checks"] if c["type"] == "lights"]
    for c in lights:            # host lights are exact: one sample in the window is enough
        snaps.append((c["from"] + c["to"]) // 2)
    cmd = [ROOT / "build" / sc["app"] / "app-host", "--ms", str(sc["ms"]), "--keys", sc["keys"], "--out", out]
    if sc.get("input"):
        make_input(sc["input"], out / "input.raw")
        cmd += ["--input", f"{out / 'input.raw'}@{sc['input'].get('at', 0)}"]
    if sc.get("usb_rec"):
        cmd += ["--usb-rec", f"{sc['usb_rec'][0]}:{sc['usb_rec'][1]}"]
    if sc.get("one_core"):
        cmd += ["--one-core"]
    env = None
    if sc.get("usb_send"):                       # API 94: the computer's SysEx (FM1_USB_SEND, as the emulator's)
        (out / "usb_send.txt").write_text(usb_send_text(sc["usb_send"]))
        env = dict(os.environ, FM1_USB_SEND="@" + str(out / "usb_send.txt"))
    if snaps:
        cmd += ["--snap", ",".join(str(s) for s in sorted(set(snaps)))]
    if store:
        cmd += ["--store", store]
    r = subprocess.run([str(c) for c in cmd], check=True, env=env, capture_output=bool(env), text=True)
    rate, st = read_wav(out / "audio.wav")
    usb = read_wav(out / "usb.wav")[1][:, 0] if (out / "usb.wav").exists() else None
    return {"audio": st[:, 0], "right": st[:, -1], "usb": usb,   # the left channel, as the emulator's (API 58: stereo)
            "usb_in": usb_replies(r.stdout) if env else [],
            "midi": midi_lines(ln.split()[:2] for ln in (out / "midi_out.txt").read_text().splitlines() if ln.strip())
                    if (out / "midi_out.txt").exists() else [],
            "lcd": lambda ms: np.asarray(Image.open(out / f"lcd_{ms}.ppm").convert("RGB"), dtype=np.int16),
            "lights": lambda a, b: host_lights(out, (a + b) // 2)}


def host_lights(out, ms):
    d = json.loads((out / f"leds_{ms}.json").read_text())
    return [LEVELS[v] for v in d["keys"]]


DATA_LO, DATA_HI = 0x93000, 0xE0000   # the store, the song bank and the samples (fm1kit/src/device.c): what an update keeps


def install(fwsc, store):
    """Another build on the same FM-1 (D-250): the file is the whole flash chip, app included, so a fresh chip with the
    new firmware gets the old one's data regions, as an update leaves them (it rewrites the app window only)."""
    old = store.read_bytes()
    store.unlink()
    r = subprocess.run([str(EMU), "--fwsc", str(fwsc), "--bench", "1", "--flash", str(store)],
                       env=dict(os.environ, FM1_FACTORY="1"), capture_output=True, text=True, cwd=store.parent)
    if r.returncode or not store.exists():
        sys.stderr.write(r.stdout + r.stderr)
        raise SystemExit("emulator failed to install the next build")
    new = bytearray(store.read_bytes())
    new[DATA_LO:DATA_HI] = old[DATA_LO:DATA_HI]
    store.write_bytes(bytes(new))


def usb_send_text(sends):
    return ";".join(f"{int(ms)}:{hx}" for ms, hx in sends)


def usb_replies(log):
    """the FM-1's USB SysEx in a run's output ("[ ms] usb in: f0 .. f7"): (ms, bytes)"""
    got = []
    for ln in log.splitlines():
        m = re.match(r"\[\s*(\d+) ms\] usb in:\s+(f0( [0-9a-f]{2})* f7)\s*$", ln.strip())
        if m:
            got.append((int(m.group(1)), bytes.fromhex(m.group(2).replace(" ", ""))))
    return got


def unframe(w):
    """an F0..F7 message in the update's framing: (cmd, body), or None"""
    acc, nb, d = 0, 0, bytearray()
    for b in w[1:-1]:
        acc |= (b & 0x7F) << nb
        nb += 7
        if nb >= 8:
            d.append(acc & 255)
            acc >>= 8
            nb -= 8
    if len(d) < 7 or d[0] != 0 or d[1] != 0x59:
        return None
    n = d[3] | d[4] << 8 | d[5] << 16
    if n + 7 != len(d) or (~sum(d[6:6 + n])) & 255 != d[6 + n]:
        return None
    return d[2], bytes(d[6:6 + n])


def run_emu_usb(sc, out):
    """API 94: the emulator with a USB cable to a computer that sends sc["usb_send"]. Its --shot mode is the one that
    takes USB: a run to each screen's ms (the panel's screen, 2x, at 42, 370), and one to the end for the replies"""
    (out / "work").mkdir(parents=True, exist_ok=True)
    (out / "usb_send.txt").write_text(usb_send_text(sc["usb_send"]))
    env = dict(os.environ, FM1_FACTORY="1", FM1_NO_PLAY="1", FM1_BENCH_KEYS=sc["keys"],
               FM1_USB_SEND="@" + str(out / "usb_send.txt"))
    fwsc = ROOT / "build" / sc["app"] / f"{sc['app']}.fwsc"

    def shot(ms):
        r = subprocess.run([str(EMU), "--fwsc", str(fwsc), "--usb", "--shot", str(ms)], env=env, capture_output=True,
                           text=True, cwd=out)
        if r.returncode:
            sys.stderr.write(r.stdout + r.stderr)
            raise SystemExit("emulator failed")
        return r.stdout + r.stderr

    frames = {}

    def lcd(ms):
        if ms not in frames:
            shot(ms)
            p = np.asarray(Image.open(out / "work" / "panel.ppm").convert("RGB"), dtype=np.int16)
            frames[ms] = p[42:522:2, 370:850:2]
            Image.fromarray(frames[ms].astype(np.uint8)).save(out / f"lcd_{ms}.png")
        return frames[ms]

    return {"audio": None, "right": None, "lcd": lcd, "lights": None, "usb_in": usb_replies(shot(sc["ms"]))}


SMK_BUTTONS = {"OCTDN": "OCTAVE-", "OCTUP": "OCTAVE+", "FX": "FX", "SCL": "SCALE", "ENV": "KNOB_BANK", "LFO": "FADER_BANK",
               "EDIT": "PARA", "GLO": "GLOBE", "HOME": "PATCH", "SAVE": "BT", "ARP": "ARP", "SEQ": "SEQ", "PLAY": "SEQ_PLAY",
               "REC": "SEQ_REC", "CHORD": "CHORD", "REPEAT": "NOTE_REPEAT", "LEFT": "<", "RIGHT": ">"}
SMK_ENCODERS = [5, 7, 0, 1, 2, 3, 6]        # SELECT K6, ALGORITHM K8, KNOB1..4 K1..K4, PRESETS K7


def smk_keys(text):
    """A scenario's keys as the emulator's SMK-37 takes them (D-491: fm1kit/src/board_smk37_io.h has the same table)"""
    out = []
    for ev in filter(None, (e.strip() for e in text.split(","))):
        t, name, *arg = ev.split(":")
        if name == "BLE":                                       # what the simulator's radio says; the emulator has none, so
            continue                                            # Doinua there says "did not start" (4) by itself (D-493)
        up = name.endswith("^")
        base, _, vel = name.rstrip("^").partition("@")
        tail = "^" if up else f"@{vel}" if vel else ""
        if re.fullmatch(r"P\d+", base):                         # a pad: its force, which the board reads as the velocity
            out.append(f"{t}:a{base[1:]}:{0 if up else min(1023, int(vel or 100) * 8)}")
        elif re.fullmatch(r"F\d", base) and arg:                 # a fader (F4 alone is the key)
            out.append(f"{t}:a{16 + int(base[1:])}:{int(arg[0]) * 1023 // 127}")
        elif base in ("W0", "W1"):
            out.append(f"{t}:a{20 + int(base[1:])}:{int(arg[0]) * 1023 // (16383 if base == 'W0' else 127)}")
        elif re.fullmatch(r"X\d+", base):                       # an outer key, by its MIDI note (k0 is C3, 48)
            out.append(f"{t}:k{int(base[1:]) - 48}{tail}")
        elif re.fullmatch(r"e\d", base):
            out.append(f"{t}:e{SMK_ENCODERS[int(base[1:])]}:{arg[0]}")
        elif base in SMK_BUTTONS:
            out.append(f"{t}:{SMK_BUTTONS[base]}{tail}")
        elif base.startswith("m") or base == "pot":
            out.append(ev)
        else:
            out.append(f"{t}:k{midi_of(base) - 48}{tail}")
    return ",".join(out)


def midi_lines(text):                       # "MS HEX" lines -> (ms, "90 30 64"), without the clock and SysEx
    rows = [(int(a), " ".join(b[i:i + 2] for i in range(0, len(b), 2)).lower()) for a, b in text]
    return [(ms, m) for ms, m in rows if m[:1] in "89be"]


def run_emu(sc, out, store=None):
    if not EMU.exists():
        raise SystemExit(f"no emulator at {EMU} (tools/setup.sh builds it)")
    out.mkdir(parents=True, exist_ok=True)
    for f in out.glob("*"):
        if f.is_file():
            f.unlink()
    if sc.get("usb_send"):
        return run_emu_usb(sc, out)
    smk = variants.board(sc["app"]) == "smk37"
    keys = smk_keys(sc["keys"]) if smk else sc["keys"]
    env = dict(os.environ, FM1_FACTORY="1", FM1_BENCH_KEYS=keys, FM1_BENCH_WAV=str(out / "bench.raw"),
               FM1_BENCH_FRAMES=f"{out},{FRAME_MS}")
    if sc.get("lcd_timed"):     # the panel takes its real time over SPI, as on an FM-1 (D-140)
        env["FM1_LCD_TIMED"] = "1"
    fwsc = ROOT / "build" / sc["app"] / f"{sc['app']}.fwsc"
    cmd = [str(EMU), "--fwsc", str(fwsc), "--bench", str(sc["ms"])]
    if store:                   # the flash chip from this file and back to it: what was saved survives the reboot
        tag = store.with_name(store.name + ".app")
        if store.exists() and tag.exists() and tag.read_text() != sc["app"]:
            install(fwsc, store)
        tag.write_text(sc["app"])
        cmd += ["--flash", str(store)]
        if store.exists():
            shutil.copyfile(store, out / "flash_before.bin")   # (midi_out's own run starts from the same chip)
    if sc.get("one_core"):      # the second core misreads (D-247)
        cmd += ["--flaky-core1", "1", "--seed", "1"]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    if r.returncode:
        sys.stderr.write(r.stdout + r.stderr)
        raise SystemExit("emulator failed")
    st = np.frombuffer((out / "audio.raw").read_bytes(), dtype="<i2").reshape(-1, 2).astype(np.float64)
    raw = st[:, 0]
    leds = [json.loads(ln) for ln in (out / "leds.jsonl").read_text().splitlines()]

    def lcd(ms):
        t = min((int(p.stem.split("_")[1]) for p in out.glob("lcd_*.bmp") if int(p.stem.split("_")[1]) >= ms), default=None)
        if t is None:
            raise SystemExit(f"emulator: no frame at or after {ms} ms")
        return np.asarray(Image.open(out / f"lcd_{t}.bmp").convert("RGB"), dtype=np.int16)

    def lights(a, b):
        rows = [r["leds"][14:41] for r in leds if a <= r["ms"] <= b]
        if not rows:
            raise SystemExit(f"emulator: no LED data between {a} and {b} ms")
        m = np.array(rows)
        res = []
        for k in range(27):
            col = m[:, k]
            if col.max() < 0.001:
                res.append("off")
            elif col.max() - col.min() > 0.02:
                res.append("breath")
            elif col.mean() > 0.05:
                res.append("on")
            elif col.mean() > 0.008:     # KIT_LIGHT_HALF (API 28, D-075): ~15 % of on (~0.0135), dim ~0.003
                res.append("half")
            else:
                res.append("dim")
        return res

    midi = None
    if any(c["type"] == "midi_out" for c in sc["checks"]):     # what a computer gets: a run of its own, with the cable
        chip = ["--flash", str(out / "flash_before.bin")] if (out / "flash_before.bin").exists() else []
        u = subprocess.run([str(EMU), "--fwsc", str(fwsc), "--usb", "--shot", str(sc["ms"]), *chip], capture_output=True, text=True,
                           cwd=out, env=dict(os.environ, FM1_FACTORY="1", FM1_BENCH_KEYS=keys))
        if u.returncode:
            sys.stderr.write(u.stdout + u.stderr)
            raise SystemExit("emulator failed")
        midi = midi_lines((m[0], m[1].replace(" ", "")) for m in re.findall(r"\[\s*(\d+) ms\] usb in:\s+((?:[0-9a-f]{2} ?)+)", u.stdout + u.stderr))
    return {"audio": raw, "right": st[:, 1], "lcd": lcd, "lights": lights, "midi": midi}


def read_wav(p):
    b = p.read_bytes()
    assert b[:4] == b"RIFF" and b[8:12] == b"WAVE"
    ch = int.from_bytes(b[22:24], "little")
    rate = int.from_bytes(b[24:28], "little")
    i = b.index(b"data") + 8
    a = np.frombuffer(b[i:], dtype="<i2").astype(np.float64)
    return rate, a.reshape(-1, ch) if ch > 1 else a.reshape(-1, 1)


# ---- checks ----

def window(audio, a, b):
    return audio[int(a * FS / 1000):int(b * FS / 1000)]


def f0(x):
    x = x - x.mean()
    n = min(len(x), 8192)
    x = x[:n]
    c = np.correlate(x, x, "full")[n - 1:]
    lo, hi = int(FS / 2000), int(FS / 50)
    lag = lo + int(np.argmax(c[lo:hi]))
    if 1 <= lag < len(c) - 1:            # parabolic peak: sub-sample lag
        y0, y1, y2 = c[lag - 1], c[lag], c[lag + 1]
        d = (y0 - y2) / (2 * (y0 - 2 * y1 + y2)) if (y0 - 2 * y1 + y2) else 0
        return FS / (lag + d)
    return FS / lag


def onsets(x, thr=150.0):
    """where sounds start: the 2 ms energy jumps (x2.5 over the last, above thr), at least 60 ms apart, in ms"""
    h = int(FS * 0.002)
    n = len(x) // h
    if n < 2:
        return []
    e = np.sqrt((x[:n * h].reshape(n, h) ** 2).mean(1))
    out, last = [], -1e9
    for i in range(1, n):
        if e[i] > thr and e[i] > 2.5 * e[i - 1] + 30 and (i - last) * 2 >= 60:
            out.append(i * 2.0)
            last = i
        elif (i >= 2 and e[i] > thr and e[i - 1] <= thr and e[i - 1] > 2.5 * e[i - 2] + 30
              and (i - 1 - last) * 2 >= 60):   # D-450: an attack split over two bins (it began late in the first)
            out.append((i - 1) * 2.0)
            last = i - 1
    return out


def region_stat(img, rect, stat):
    """(ST-107) a part of the screen: its mean or max brightness (the Kursaal Lab's .3 R + .55 G + .15 B), or "warm",
    its mean red minus blue"""
    x, y, w, h = rect
    p = img[y:y + h, x:x + w].astype(np.float64)
    if stat == "warm":
        return float((p[..., 0] - p[..., 2]).mean())
    lum = p[..., 0] * .3 + p[..., 1] * .55 + p[..., 2] * .15
    return float(lum.max() if stat == "max" else lum.mean())


def check(c, res, target, sc, out):
    t = c["type"]
    if t == "usb_reply":                # API 94: what the FM-1 answered over USB in the window
        hits = []
        for ms, w in res.get("usb_in", []):
            f = unframe(w)
            if f and c["from"] <= ms <= c["to"] and f[0] == c["cmd"] and f[1].startswith(bytes.fromhex(c.get("body", ""))):
                hits.append(ms)
        if c.get("none"):
            return not hits, f"no reply {c['cmd']:#04x}" + (f" (one at {hits[0]} ms)" if hits else "")
        return bool(hits), f"reply {c['cmd']:#04x}" + (f" {c['body']}..." if c.get("body") else "") + (f" at {hits[0]} ms" if hits else ": none")
    if t == "midi_out":                 # D-491: what the keyboard sends in the window
        got = [m for ms, m in res["midi"] if c["from"] <= ms <= c["to"]]
        show = ", ".join(got) or "nothing"
        fits = lambda m, w: re.fullmatch(w.lower().replace("*", "[0-9a-f]{2}"), m) is not None
        if c.get("last"):
            return bool(got) and fits(got[-1], c["messages"][0]), f"last {got[-1] if got else 'nothing'}, want {c['messages'][0]}"
        left = list(got)
        for w in c["messages"]:
            hit = next((m for m in left if fits(m, w)), None)
            if hit is None:
                return False, f"{show}: no {w}"
            left.remove(hit)
        return not left, show + (f": {', '.join(left)} not wanted" if left else "")
    if res.get("audio") is None and t not in ("screen", "same_screen", "region", "region_ratio"):
        return None, "no audio on this target (USB: the emulator's --shot)"
    if c.get("out") == "usb":           # API 59: what the computer records (usb_rec), not what the FM-1 plays
        if res.get("usb") is None:
            return False, "no USB recording in this run (usb_rec)"
        res = dict(res, audio=res["usb"])
    if t == "grid":                     # every sound that starts in the window starts on the grid (D-140, journeys)
        x = window(res["audio"], c["from"], c["to"])
        on = [c["from"] + o for o in onsets(x)]
        step, tol = c["step_ms"], c.get("tol_ms", 15)
        n_ok = len(on) >= c.get("min", 4)
        if "origin_onset" in c:         # D-460: the song's grid as it plays: its first beat, the tempo kept
            a0, b0 = c["origin_onset"]
            first = [a0 + o for o in onsets(window(res["audio"], a0, b0))]
            if not first or len(on) < 2:
                return False, f"no sound starts at {a0}-{b0} ms to take the grid from" if not first else "too few starts"
            org = first[0]
            k = np.round((np.array(on) - org) / step)
            k = np.concatenate(([0.0], k))
            t = np.concatenate(([org], np.array(on, dtype=np.float64)))
            sl, ic = np.polyfit(k, t, 1)
            pct = (sl / step - 1) * 100
            worst = float(np.abs(np.array(on) - (ic + sl * k[1:])).max())
            ok = bool(n_ok and worst <= tol and abs(pct) <= c.get("step_pct", 0.5))
            return ok, (f"{len(on)} starts, the furthest {worst:.1f} ms off the song's grid as it plays (at most {tol}); "
                        f"its 16th {sl:.1f} ms, {pct:+.2f} % of {step:.0f} (at most {c.get('step_pct', 0.5)} %)")
        org = c["origin"]
        dev = [((o - org + step / 2) % step) - step / 2 for o in on]
        worst = max((abs(d) for d in dev), default=0.0)
        return n_ok and worst <= tol, f"{len(on)} starts, the furthest {worst:.0f} ms off the {step:.0f} ms grid (at most {tol})"
    if t == "balance":     # API 58 (D-190): rms(left) / rms(right) in the window, within tol of ratio
        lx, rx = window(res["audio"], c["from"], c["to"]), window(res["right"], c["from"], c["to"])
        lr, rr = float(np.sqrt((lx ** 2).mean())), float(np.sqrt((rx ** 2).mean()))
        if "max_right" in c:
            return rr <= c["max_right"] and lr >= 300, f"left rms {lr:.0f}, right rms {rr:.0f}"
        q = lr / rr if rr else float("inf")
        return abs(q - c["ratio"]) <= c.get("tol", 0.1) * c["ratio"], f"left / right rms {lr:.0f} / {rr:.0f} = {q:.2f}, want {c['ratio']}"
    if t == "width":       # D-408: a sound's own stereo, side over mid in the window
        lx, rx = window(res["audio"], c["from"], c["to"]), window(res["right"], c["from"], c["to"])
        mid, side = float(np.sqrt((((lx + rx) / 2) ** 2).mean())), float(np.sqrt((((lx - rx) / 2) ** 2).mean()))
        w = side / mid if mid else 0.0
        if "max" in c:
            return mid >= 300 and w <= c["max"], f"side / mid rms {side:.0f} / {mid:.0f} = {w:.3f}, at most {c['max']}"
        return mid >= 300 and w >= c["min"], f"side / mid rms {side:.0f} / {mid:.0f} = {w:.3f}, at least {c['min']}"
    if t == "silence":
        x = window(res["audio"], c["from"], c["to"])
        rms = float(np.sqrt((x ** 2).mean())) if len(x) else 0.0
        return rms < c.get("rms", 30), f"rms {rms:.0f}"
    if t == "sound":
        x = window(res["audio"], c["from"], c["to"])
        rms = float(np.sqrt((x ** 2).mean())) if len(x) else 0.0
        return rms >= c.get("rms", 300), f"rms {rms:.0f}"
    if t == "peak":
        x = window(res["audio"], c["from"], c["to"])
        peak = float(np.abs(x).max()) if len(x) else 0.0
        dbfs = 20 * math.log10(peak / 32768) if peak > 0 else -120.0
        return dbfs <= c["max_dbfs"], f"peak {peak:.0f} = {dbfs:.1f} dBFS, ceiling {c['max_dbfs']} dBFS"
    if t == "level_ratio":
        xa = window(res["audio"], *c["a"])
        xb = window(res["audio"], *c["b"])
        ra, rb = (float(np.sqrt((x ** 2).mean())) if len(x) else 0.0 for x in (xa, xb))
        if ra < 30:
            return False, f"window a is silent (rms {ra:.0f})"
        got = rb / ra
        return abs(got / c["ratio"] - 1) <= c.get("tol", 0.1), f"rms {rb:.0f} / {ra:.0f} = {got:.2f}, want {c['ratio']:.2f}"
    if t == "pitch":
        x = window(res["audio"], c["from"], c["to"])
        rms = float(np.sqrt((x ** 2).mean())) if len(x) else 0.0
        if rms < 100:
            return False, f"no sound (rms {rms:.0f})"
        want = 440 * 2 ** ((midi_of(c["note"]) - 69) / 12)
        got = f0(x)
        cents = 1200 * math.log2(got / want)
        off = c.get("offset", 0)
        what = f" (want {off:+d})" if off else ""
        return abs(cents - off) <= c.get("cents", 20), f"{got:.1f} Hz for {c['note']} {want:.1f} Hz ({cents:+.0f} cents{what})"
    if t == "harmonic_ratio":
        x = window(res["audio"], c["from"], c["to"])
        if not len(x):
            return False, "empty harmonic window"
        frequency = 440 * 2 ** ((midi_of(c["note"]) - 69) / 12)
        phase = np.arange(len(x)) * (2 * np.pi * frequency / FS)
        samples = (x - x.mean()) * np.hanning(len(x))
        fundamental = abs(np.dot(samples, np.exp(-1j * phase)))
        harmonic = abs(np.dot(samples, np.exp(-1j * c["harmonic"] * phase)))
        if fundamental < 1:
            return False, "no fundamental"
        ratio = float(harmonic / fundamental)
        return ratio >= c["min"], f"harmonic {c['harmonic']} / fundamental = {ratio:.3f}, minimum {c['min']}"
    if t == "lights":
        if "breath" in c["keys"].values() and c["to"] - c["from"] < 1200:
            raise SystemExit(f"{sc['name']}: a 'breath' check needs a window of at least 1200 ms (one breath is 1.13 s)")
        got = res["lights"](c["from"], c["to"])
        bad = [f"{n}: {got[key_of(n)]} not {want}" for n, want in c["keys"].items() if got[key_of(n)] != want]
        return not bad, "; ".join(bad) if bad else f"{len(c['keys'])} keys as expected"
    if t == "region":
        v = region_stat(res["lcd"](c["at"]), c["rect"], c["stat"])
        return c.get("min", -1e9) <= v <= c.get("max", 1e9), f"{c['stat']} {v:.1f} at {c['at']} in {c['rect']}, want {c.get('min', '-')}..{c.get('max', '-')}"
    if t == "region_ratio":
        va = region_stat(res["lcd"](c["a"]), c["rect"], c["stat"])
        vb = region_stat(res["lcd"](c["b"]), c["rect"], c["stat"])
        got = vb / va if va > 0 else float("inf")
        return c.get("min", 0) <= got <= c.get("max", 1e9), f"{c['stat']} {vb:.1f} at {c['b']} / {va:.1f} at {c['a']} = {got:.2f} in {c['rect']}, want {c.get('min', '-')}..{c.get('max', '-')}"
    if t == "screen":
        return None, "compared across targets"
    if t == "same_screen":      # #95: the screen at b is the screen at a (help over a page, and back to it)
        diff = float((np.abs(res["lcd"](c["a"]) - res["lcd"](c["b"])).max(axis=2) > 8).mean())
        return diff <= 0.001, f"screen {c['b']} vs {c['a']}: {diff * 100:.2f}% pixels differ"
    raise SystemExit(f"unknown check type {t}")


def screen_checks(sc, results, out, approve):
    lines, ok_all = [], True
    for c in (c for c in sc["checks"] if c["type"] == "screen"):
        at = c["at"]
        host = results["host"]["lcd"](at) if "host" in results else None
        if host is not None:
            Image.fromarray(host.astype(np.uint8)).save(out / f"screen_{at}.png")
            ref = ROOT / "factory" / "approved" / f"{Path(sc['file']).stem}{sc.get('suffix', '')}_{at}.png"
            if "on" in sc:                     # D-303a: a variant's own reference, where it differs by design (else the shared one)
                own = ref.with_name(f"{Path(sc['file']).stem}{sc.get('suffix', '')}__{sc['on']}_{at}.png")
                if own.exists(): ref = own
            if approve:
                ref.parent.mkdir(parents=True, exist_ok=True)
                Image.fromarray(host.astype(np.uint8)).save(ref)
                lines.append(("ok", f"screen {at}: approved -> {ref.relative_to(ROOT)}"))
            elif ref.exists():
                want = np.asarray(Image.open(ref).convert("RGB"), dtype=np.int16)
                different = np.abs(want - host).max(axis=2) > 8
                mask = np.ones(different.shape, dtype=bool)
                for k in ("volatile_rect", "live_rect"):
                    if k in c:
                        x, y, w, h = c[k]
                        mask[y:y + h, x:x + w] = False
                different = different[mask]
                diff = float(different.mean())
                ok = diff <= 0.001
                ok_all &= ok
                lines.append(("ok" if ok else "FAIL", f"screen {at}: host vs approved, {diff * 100:.2f}% pixels differ"))
            else:
                lines.append(("new", f"screen {at}: no approved reference yet (review {out / f'screen_{at}.png'}, then --approve)"))
        if c.get("dark"):                       # the screen is dark: on every target
            for tg in results:
                frame = results[tg]["lcd"](at)
                lit = float((frame.max(axis=2) > 8).mean())
                ok = lit < 0.01
                ok_all &= ok
                lines.append(("ok" if ok else "FAIL", f"[{tg}] screen {at} dark: {lit * 100:.2f}% pixels lit"))
        if "live_rect" in c:                    # the live part is drawn, on every target (D-253)
            for tg in results:
                v = region_stat(results[tg]["lcd"](at), c["live_rect"], "mean")
                ok = v >= c["live_min"]
                ok_all &= ok
                lines.append(("ok" if ok else "FAIL", f"[{tg}] screen {at} live part: mean {v:.1f} in {c['live_rect']}, want {c['live_min']}.."))
        if host is not None and "emu" in results:
            dev = results["emu"]["lcd"](at)
            Image.fromarray(dev.astype(np.uint8)).save(out / f"screen_{at}_device.png")
            different = np.abs(dev - host).max(axis=2) > 8
            if "live_rect" in c:
                x, y, w, h = c["live_rect"]
                keep = np.ones(different.shape, dtype=bool)
                keep[y:y + h, x:x + w] = False
                different = different[keep]
            diff = float(different.mean())
            ok = diff <= 0.005
            ok_all &= ok
            lines.append(("ok" if ok else "FAIL", f"screen {at}: device vs host, {diff * 100:.2f}% pixels differ"))
    return ok_all, lines


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("scenarios", nargs="*")
    ap.add_argument("--target", default="both", choices=["host", "emu", "both"])
    ap.add_argument("--no-build", action="store_true")
    ap.add_argument("--app")
    ap.add_argument("--discard-passing-raw", action="store_true",
                    help="discard raw host and emulator captures after a scenario passes")
    ap.add_argument("--approve", action="store_true")
    a = ap.parse_args()
    files = [Path(s) for s in a.scenarios] or sorted((ROOT / "factory" / "scenarios").glob("*.json"))
    targets = ["host", "emu"] if a.target == "both" else [a.target]
    scenarios = []
    for f in files:
        sc = json.loads(f.read_text())
        sc["file"] = str(f)
        if a.app:                                   # the same scenario on another variant (D-249)
            rbs = sc.get("reboot", [])
            for rb in rbs if isinstance(rbs, list) else [rbs]:
                if rb.get("app") == sc["app"]:
                    rb["app"] = a.app
            sc["app"], sc["on"] = a.app, a.app
            if a.app in sc.get("keys_on", {}):     # D-410: a variant's own keys, where its Sound Browser differs by design
                sc["keys"] = sc["keys_on"][a.app]
        scenarios.append(sc)
    if not a.no_build:
        apps = {sc["app"] for sc in scenarios}
        for sc in scenarios:
            rbs = sc.get("reboot", [])
            apps |= {rb["app"] for rb in (rbs if isinstance(rbs, list) else [rbs]) if "app" in rb}
        for app in sorted(apps):
            cmd = [sys.executable, str(ROOT / "tools" / "build.py"), app] + (["--host-only"] if targets == ["host"] else [])
            subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
    failed = 0
    summary = []
    for sc in scenarios:
        out = ROOT / "work" / "factory" / (Path(sc["file"]).stem + (f"__{sc['on']}" if "on" in sc else ""))
        out.mkdir(parents=True, exist_ok=True)
        failures_before = failed
        capture_dirs = []
        print(f"\n{sc['name']}  ({Path(sc['file']).name})")
        phases = [sc]
        reboots = sc.get("reboot", [])   # more runs that start with the store (the flash chip) the one before left
        for k, rb in enumerate(reboots if isinstance(reboots, list) else [reboots]):
            phases.append(dict(rb, app=rb.get("app", sc["app"]), file=sc["file"], name=sc["name"], suffix="_reboot" + (str(k + 1) if k else ""),
                               **({"on": sc["on"]} if "on" in sc else {})))
        if sc.get("host_ble") and "emu" in targets:
            print("  note: scripted Bluetooth states are a host fixture: no build has the radio yet (D-492)")
        if sc.get("host_battery") and "emu" in targets:
            print("  note: scripted battery divider is a host fixture")
        sc_targets = ["host"] if sc.get("input") or sc.get("usb_rec") or sc.get("host_battery") or sc.get("host_ble") else targets   # USB audio: not in the emulator (D-130)
        if sc.get("input") and "emu" in targets:
            print("  note: the input (USB audio in) is not modelled by the emulator: host only")
        if sc.get("usb_rec") and "emu" in targets:
            print("  note: a computer recording over USB is not modelled by the emulator: host only")
        if sc.get("lcd_timed"):   # the panel's SPI time is the emulator's (D-140): the host draws at once
            sc_targets = [t for t in targets if t == "emu"]
            if "host" in targets:
                print("  note: the panel's real SPI time is modelled by the emulator only: emu only")
        stores = {t: (out / f"store_{t}.bin" if len(phases) > 1 else None) for t in sc_targets}
        for f in stores.values():
            for g in ([f, f.with_name(f.name + ".app")] if f is not None else []):
                if g.exists():
                    g.unlink()
        for k, ph in enumerate(phases):
            pout = out if k == 0 else out / ("reboot" + (str(k) if k > 1 else ""))
            pout.mkdir(parents=True, exist_ok=True)
            if k:
                print("  -- after a reboot")
            results = {}
            for t in sc_targets:
                capture = pout / t
                results[t] = (run_host if t == "host" else run_emu)(dict(ph, input=sc.get("input"), usb_rec=sc.get("usb_rec")), capture, stores[t])
                capture_dirs.append(capture)
            for t in sc_targets:
                for c in ph["checks"]:
                    ok, msg = check(c, results[t], t, ph, pout)
                    if ok is None:
                        continue
                    print(f"  {'ok  ' if ok else 'FAIL'} [{t}] {c['type']} {c.get('from', c.get('at', ''))}-{c.get('to', '')}: {msg}")
                    failed += not ok
                    summary.append({"scenario": sc["name"], "phase": k, "target": t, "check": c, "ok": ok, "detail": msg})
            ok, lines = screen_checks(ph, results, pout, a.approve)
            for status, msg in lines:
                print(f"  {status:4} {msg}")
            failed += sum(1 for s_, _ in lines if s_ == "FAIL")
        if a.discard_passing_raw and failed == failures_before:
            # Defer cleanup until every phase has passed, including a reboot.
            # Review PNGs and store snapshots live outside the capture directories.
            for capture in capture_dirs:
                if not any(path.is_symlink() for path in (out, capture.parent, capture)):
                    shutil.rmtree(capture)
    (ROOT / "work" / "factory").mkdir(parents=True, exist_ok=True)
    (ROOT / "work" / "factory" / "summary.json").write_text(json.dumps(summary, indent=1))
    print(f"\n{'PASS' if not failed else 'FAIL'}: {len(summary)} checks, {failed} failed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
