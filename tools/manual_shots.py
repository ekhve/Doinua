#!/usr/bin/env python3
"""The manual's pictures, made by the firmware itself (#287).

Each shot in docs/manual/shots.json runs the host simulator with a key script, takes the screen and the
lights at one moment, and draws a 16:9 "scene" (1920x1080, ready for a video): the screen at three times its size,
the full fm1-live panel, a row of actions and colour-matched labels for K1 through K4.
The panel helper builds with rustc and the pinned fm1-emu submodule.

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

W, H = 1920, 1080
BG, PANEL, INK, MUTED, LINE = (20, 22, 28), (32, 35, 44), (236, 238, 243), (150, 156, 172), (58, 62, 76)
HL = (255, 214, 0)          # what you press (the yellow of the review sheets, the owner 2026-12-19)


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
    tmp = tempfile.TemporaryDirectory(prefix="shot-")
    d = tmp.name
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
    tmp.cleanup()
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


BUTTONS = "OCT- OCT+ FX SCL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC".split()
ACCENTS = ["#65d9ff", "#a9e289", "#f7ad70", "#d0adff"]


def panel(exe, lcd, leds, events, at, held, buttons, focus, knobs):
    """Match the model's own geometry, including the staggered semitone row."""
    turns = [sum(int(v) for ms, kind, name, v in events
                 if ms <= at and kind == "enc" and name == enc) for enc in ENCODERS]
    down = [int(name in held or name in buttons) for name in BUTTONS + KEYS]
    args = leds["buttons"] + leds["keys"] + down + turns
    meta, data = subprocess.check_output([exe, *map(str, args)]).split(b"\n\n", 1)
    size, *controls = meta.decode().splitlines()
    w, h, x, y = map(int, size.split())
    model = Image.frombytes("RGB", (w, h), data)
    model.paste(lcd.resize((480, 480), Image.NEAREST), (x, y))
    d = ImageDraw.Draw(model)
    for line in controls:
        name, *coords = line.split()
        if name.startswith("enc"):
            name = ENCODERS[int(name[3:])]
            x, y, r = map(int, coords)
            active = name in focus
            if name.startswith("K") and knobs and knobs[int(name[1])-1]:
                color = ACCENTS[int(name[1])-1]
                d.ellipse((x-r-4, y-r-4, x+r+4, y+r+4), outline=color, width=5)
                d.text((x, y+62), name, font=font(24, True), fill=color, anchor="mm")
            if active:
                d.ellipse((x-r-8, y-r-8, x+r+8, y+r+8), outline=HL, width=5)
        else:
            x, y, w, h = map(int, coords)
            if name.startswith("key"):
                name = KEYS[int(name[3:])]
                if name in held or name in ("C4", "C5"):
                    color = HL if name in held else INK
                    d.rounded_rectangle((x+3, y+h//2-16, x+w-3, y+h//2+16), 7, fill=color)
                    d.text((x+w/2, y+h/2), name, font=font(22, True), fill=BG, anchor="mm")
                if name not in held and name not in focus:
                    continue
                radius = w//2
            elif name in focus or name in buttons:
                radius = 10
            else:
                continue
            d.rounded_rectangle((x-3, y-3, x+w+3, y+h+3), radius, outline=HL, width=6)
    return model


def scene(shot, lcd, leds, exe):
    img = Image.new("RGB", (W, H), BG)
    d = ImageDraw.Draw(img)
    ev = parse(shot["keys"])
    recent, held, buttons = pressed(ev, shot["at"])
    show = shot.get("show", recent)
    knobs = shot.get("knobs", [])
    assert not knobs or len(knobs) == 4, shot["id"]
    focus = shot.get("focus", [s.split()[0] for s in recent])
    model = panel(exe, lcd, leds, ev, shot["at"], held, buttons, focus, knobs)
    img.paste(model.resize((1024, 656), Image.Resampling.LANCZOS), (844, 113))
    d.text((55, 55), shot["title"], font=font(48, True), fill=INK, anchor="lm")
    d.text((1866, 55), "DOINUA    /    FM-1", font=font(26, True), fill=MUTED, anchor="rm")
    d.rounded_rectangle((41, 106, 791, 856), 25, fill="#07090c", outline=LINE, width=2)
    img.paste(lcd.resize((720, 720), Image.NEAREST), (56, 121))
    # Keep captions large enough for a paused video.
    for size in range(27, 16, -1):
        f = font(size, True)
        if sum(d.textlength(s, font=f) + 40 for s in show) < 1030:
            break
    x = 850
    for label in show:
        x += chip(d, x, 794, label, f, label in held or label.split()[0] in focus) + 12
    if x > W:
        raise ValueError(f"{shot['id']} needs a shorter show list")
    if knobs:
        for i, label in enumerate(knobs):
            if not label:
                continue
            x = 52 + i * 458
            color = ACCENTS[i]
            name = f"K{i+1}"
            d.rounded_rectangle((x, 885, x+441, 970), 16, fill=PANEL,
                                outline=HL if name in focus else LINE, width=3)
            d.text((x+23, 928), name, font=font(32, True), fill=color, anchor="lm")
            f = font(28, True)
            if d.textlength(label, font=f) > 330:
                raise ValueError(label)
            d.text((x+90, 928), label, font=f, fill=INK, anchor="lm")
    if shot.get("say"):
        y = 1018 if knobs else 923
        lines = wrap(d, shot["say"], font(29), W-112)
        if knobs and len(lines) > 1:
            raise ValueError(shot['id'])
        for line in lines:
            d.text((56, y), line, font=font(29), fill=INK, anchor="lm")
            y += 46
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
    with tempfile.TemporaryDirectory() as tmp:
        exe = os.path.join(tmp, "manual-panel")
        subprocess.run(["rustc", "--edition=2021", "-O", os.path.join(ROOT, "tools", "manual_panel.rs"), "-o", exe], check=True)
        render(shots, want, exe)


def render(shots, want, exe):
    for shot in shots:
        if want and shot["id"] not in want:
            continue
        lcd, leds = run(shot.get("variant", "companion"), shot["keys"], shot["at"], shot.get("ms", shot["at"] + 200), shot.get("input"))
        scene(shot, lcd, leds, exe).save(os.path.join(OUT, shot["id"] + ".png"), compress_level=4)
        print("shot", shot["id"])


if __name__ == "__main__":
    main()
