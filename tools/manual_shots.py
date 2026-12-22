#!/usr/bin/env python3
"""The manual's pictures, made by the firmware itself (#287).

Each shot in docs/manual/shots.json runs the host simulator with a key script, takes the screen and the
lights at one moment, and draws a 16:9 "scene" (1280x720, ready for a video): the screen at twice its size,
what was pressed to get there, and the keyboard with its lights and the keys held.

    python3 tools/manual_shots.py            every shot (builds the host simulators if missing)
    python3 tools/manual_shots.py ID ...     only those shots

A shot: {"id": "...", "variant": "companion" | "companion-learn", "keys": "900:GLO,...", "at": 2500,
         "title": "...", "show": ["GLO"]}
"input" is optional, as a scenario's (factory/run.py: a break played into the input, for a Sampler take).
"show" is optional: by default the controls of the last 1.5 s before "at" are listed. Pictures go to
docs/manual/img/<id>.png. A shot whose key script no longer reaches its screen shows it here: re-run
after a screen change and look at the pictures again.
"""
import json
import os
import re
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHOTS = os.path.join(ROOT, "docs", "manual", "shots.json")
OUT = os.path.join(ROOT, "docs", "manual", "img")

W, H = 1280, 720
BG, PANEL, INK, MUTED, LINE = (20, 22, 28), (32, 35, 44), (236, 238, 243), (150, 156, 172), (58, 62, 76)
HL = (255, 214, 0)          # what you press (the yellow of the review sheets, the owner 2026-12-19)
LIT = (120, 200, 255)       # a key's light

ENCODERS = ["SELECT", "ALGORITHM", "K1", "K2", "K3", "K4", "PRESETS"]
NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]


def font(size, bold=False):
    for f in (["/usr/share/fonts/opentype/inter/Inter-Bold.otf"] if bold else []) + \
             ["/usr/share/fonts/opentype/inter/Inter-Medium.otf",
              "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"]:
        if os.path.exists(f):
            return ImageFont.truetype(f, size)
    return ImageFont.load_default()


def key_names():
    """The FM-1's 27 keys, F3 to G5."""
    out, n = [], 5 + 3 * 12          # F3
    for _ in range(27):
        out.append(f"{NOTES[n % 12]}{n // 12}")
        n += 1
    return out


KEYS = key_names()


def parse(script):
    """[(ms, kind, name, extra)] from a key script."""
    ev = []
    for tok in filter(None, (t.strip() for t in script.split(","))):
        ms, rest = tok.split(":", 1)
        ms = int(ms)
        m = re.fullmatch(r"e(\d):([+-]\d+)", rest)
        if m:
            ev.append((ms, "enc", ENCODERS[int(m.group(1))], m.group(2)))
        elif rest.startswith("pot:"):
            ev.append((ms, "pot", "MASTER", rest[4:]))
        elif re.fullmatch(r"[A-G]#?\d@\d+", rest):
            ev.append((ms, "down", rest.split("@")[0], ""))
        elif re.fullmatch(r"[A-G]#?\d\^", rest):
            ev.append((ms, "up", rest[:-1], ""))
        elif rest.endswith("^"):
            ev.append((ms, "bup", rest[:-1], ""))
        else:
            ev.append((ms, "bdown", rest, ""))
    return ev


def pressed(ev, at, window=1500):
    """The controls to name: those touched in the window, and what is held at `at`."""
    held_keys, held_btn, recent = set(), set(), []
    for ms, kind, name, extra in ev:
        if ms > at:
            break
        if kind == "down":
            held_keys.add(name)
        elif kind == "up":
            held_keys.discard(name)
        elif kind == "bdown":
            held_btn.add(name)
        elif kind == "bup":
            held_btn.discard(name)
        if at - ms <= window and kind in ("enc", "pot", "bdown", "down"):
            label = f"{name} {extra}" if kind == "enc" else name
            if label not in recent:
                recent.append(label)
    for b in sorted(held_btn):
        if b not in recent:
            recent.append(b)
    return recent, held_keys, held_btn


def run(variant, keys, at, ms, inp=None):
    exe = os.path.join(ROOT, "build", variant, "app-host")
    if not os.path.exists(exe):
        subprocess.run([sys.executable, os.path.join(ROOT, "tools", "build.py"), "--host-only", variant],
                       check=True, stdout=subprocess.DEVNULL)
    d = tempfile.mkdtemp(prefix="shot-")
    extra = []
    if inp:                                     # the scenarios' input, made by factory/run.py
        sys.path.insert(0, os.path.join(ROOT, "factory"))
        import pathlib
        import run as scen
        scen.make_input(inp, pathlib.Path(d) / "input.raw")
        extra = ["--input", f"{os.path.join(d, 'input.raw')}@{inp.get('at', 0)}"]
    subprocess.run([exe, "--ms", str(ms), "--keys", keys, "--out", d, "--snap", str(at)] + extra,
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    lcd = Image.open(os.path.join(d, f"lcd_{at}.ppm")).convert("RGB")
    with open(os.path.join(d, f"leds_{at}.json")) as f:
        leds = json.load(f)
    return lcd, leds


def chip(d, x, y, text, f, latest):
    tw = d.textlength(text, font=f)
    w = int(tw) + 28
    if latest:
        d.rounded_rectangle([x, y, x + w, y + 44], 10, fill=HL)
        d.text((x + 14, y + 22), text, font=f, fill=(20, 20, 20), anchor="lm")
    else:
        d.rounded_rectangle([x, y, x + w, y + 44], 10, outline=HL, width=3)
        d.text((x + 14, y + 22), text, font=f, fill=INK, anchor="lm")
    return w


def keyboard(d, x0, y0, width, height, leds, held):
    whites = [k for k in KEYS if "#" not in k]
    ww = width / len(whites)
    pos = {}
    i = 0
    for k in KEYS:
        if "#" not in k:
            pos[k] = (x0 + i * ww, ww)
            i += 1
    lit = leds.get("keys", [0] * 27)
    for idx, k in enumerate(KEYS):           # white keys first
        if "#" in k:
            continue
        x, w = pos[k]
        fill = HL if k in held else (LIT if lit[idx] else (225, 228, 235))
        d.rounded_rectangle([x + 2, y0, x + w - 2, y0 + height], 6, fill=fill)
        if k.startswith("C"):
            d.text((x + w / 2, y0 + height - 14), k, font=font(15), fill=(60, 64, 76), anchor="mm")
    for idx, k in enumerate(KEYS):
        if "#" not in k:
            continue
        prev = KEYS[idx - 1]
        x = pos[prev][0] + ww * 0.68
        w = ww * 0.64
        fill = HL if k in held else ((70, 130, 190) if lit[idx] else (28, 30, 36))
        d.rounded_rectangle([x, y0, x + w, y0 + height * 0.48], 5, fill=fill, outline=(10, 10, 12))


def scene(shot, lcd, leds):
    img = Image.new("RGB", (W, H), BG)
    d = ImageDraw.Draw(img)
    # The screen, twice its size, in a bezel.
    sx, sy = 64, 40
    d.rounded_rectangle([sx - 16, sy - 16, sx + 480 + 16, sy + 480 + 16], 22, fill=(8, 9, 12), outline=LINE, width=2)
    img.paste(lcd.resize((480, 480), Image.NEAREST), (sx, sy))
    # The title and what you press.
    rx = sx + 480 + 72
    d.text((rx, sy + 4), shot.get("title", ""), font=font(34, True), fill=INK)
    ev = parse(shot["keys"])
    recent, held_keys, _ = pressed(ev, shot["at"])
    show = shot.get("show", recent)
    if show:
        d.text((rx, sy + 78), "PRESS", font=font(16, True), fill=MUTED)
        x, y = rx, sy + 104
        fb = font(22, True)
        for n, label in enumerate(show):
            w = d.textlength(label, font=fb) + 28
            if x + w > W - 48:
                x, y = rx, y + 58
            chip(d, x, y, label, fb, n == len(show) - 1 or label in held_keys)
            x += w + 12
    if shot.get("say"):
        y = sy + 300
        for line in wrap(d, shot["say"], font(22), W - 48 - rx):
            d.text((rx, y), line, font=font(22), fill=MUTED)
            y += 32
    keyboard(d, 64, 590, W - 128, 110, leds, held_keys)
    return img


def wrap(d, text, f, width):
    out, line = [], ""
    for word in text.split():
        t = (line + " " + word).strip()
        if d.textlength(t, font=f) > width and line:
            out.append(line)
            line = word
        else:
            line = t
    if line:
        out.append(line)
    return out


def main():
    with open(SHOTS) as f:
        shots = json.load(f)["shots"]
    want = set(sys.argv[1:])
    os.makedirs(OUT, exist_ok=True)
    for shot in shots:
        if want and shot["id"] not in want:
            continue
        lcd, leds = run(shot.get("variant", "companion"), shot["keys"], shot["at"], shot.get("ms", shot["at"] + 200), shot.get("input"))
        scene(shot, lcd, leds).save(os.path.join(OUT, shot["id"] + ".png"), optimize=True)
        print("shot", shot["id"])


if __name__ == "__main__":
    main()
