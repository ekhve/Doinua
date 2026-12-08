#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Vibe (ST-107): writes the executable scenarios of features/fm1-scales.feature's Vibe scenarios,
factory/scenarios/companion_vibe_*.json. Run it again after changing it; the JSON files are committed.

Each builds its song through the panel, as the owner would: a 1-bar song at 90 BPM (GLO SONG K3 LENGTH, no click), CHORDS in
HELP Free (Am on beats 1-2, Dm9 on 3-4), then DRUMS (the kick on 1 and 3, the snare on 2 and 4), each recorded over one
loop. The scene moves, so its frames differ between the host and the FM-1: the checks look at parts of the screen
(run.py's "region" and "region_ratio") and at the sound, on every target. The frame rate is factory/vibe_fps.py's."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BPM = 90
BEAT = 60000 / BPM
BAR = 4 * BEAT
CUBE = [100, 72, 90, 36]                 # the Kursaal's front
SKY = [0, 0, 240, 24]
LAMP1 = [51, 113, 13, 13]                # lamps 1 and 2 (x 57 and 100), their glow over the bridge
LAMP2 = [94, 115, 13, 13]
RAIL1 = [51, 125, 13, 7]                 # their light on the bridge rail under them (clear of the Kursaal behind lamp 2)
RAIL2 = [94, 125, 13, 7]
CHORD = [28, 32, 24, 10]                 # the chord's name, in the ring of stars (centre 40, 42)
BAND = [0, 212, 240, 24]
BUS = [116, 134, 30, 5]                  # the bus halfway over the bridge: its body under the windows
WARM, COOL = 0, -50                # the cube redder than blue when calm in a major key; bluer when intense in a minor one (measured +25, -97)                 # a knob's name and value in the water


class Keys:
    def __init__(self):
        self.ev = []

    def at(self, t, *keys):
        for k in keys:
            self.ev.append((int(t), k))

    def tap(self, t, key, ms=60, vel=100):
        self.at(t, f"{key}@{vel}" if key[0] in "ABCDEFG" and key[-1].isdigit() else key)
        self.at(t + ms, f"{key}^")

    def hold_scl(self, t):
        """SCL held 700 ms: the scene (R-511)"""
        self.at(t, "SCL")
        self.at(t + 700, "SCL^")
        return t + 700

    def script(self):
        return ",".join(f"{t}:{k}" for t, k in sorted(self.ev, key=lambda e: e[0]))


def song(k, chords=True, drums=True, key=0):
    """the 1-bar song; returns the time the last take's loop ends (the song plays on, on the DRUMS page); key: K1 KEY's clicks from Auto (1 C, 2 Cm)"""
    k.at(900, "GLO"); k.at(916, "GLO^"); k.at(932, "GLO"); k.at(950, "GLO^")    # SONG
    if key:
        k.at(1060, f"e2:+{key}")                                                 # K1 KEY
    for i in range(3):
        k.at(1000 + 20 * i, "e4:-1")                                            # K3 LENGTH 1 bar
    k.tap(1100, "SCL"); k.tap(1200, "SCL")                                      # CLICK
    k.at(1300, "e2:-2")                                                         # K1 CLICK: No click (the mutes' check)
    k.tap(1400, "HOME")
    k.at(1550, "e2:-1")                                                         # CHORDS K1 HELP: Free
    l0 = 1900
    if not chords:
        k.at(1600, "e1:+3")                                                     # ALGORITHM: DRUMS
    k.tap(1700, "REC")
    k.tap(l0, "PLAY")
    t = l0
    if chords:
        for notes, beat in ((("A3", "C4", "E4"), 0), (("D4", "F4", "A4", "C5", "E5"), 2)):
            for n in notes:
                k.at(l0 + beat * BEAT + 30, f"{n}@100")
                k.at(l0 + (beat + 2) * BEAT - 80, f"{n}^")
        k.tap(l0 + BAR - 70, "REC", ms=45)
        t = l0 + BAR
    if drums:
        d = t
        if chords:                                                              # the next loop
            k.at(t + 300, "e1:+3")                                              # ALGORITHM: DRUMS
            k.tap(t + BAR - 500, "REC")
            d = t + BAR
        for b in (0, 2):
            k.tap(d + b * BEAT + 30, "F3")                                      # the kick
        for b in (1, 3):
            k.tap(d + b * BEAT + 30, "G3")                                      # the snare
        k.tap(d + BAR - 70, "REC", ms=45)
        t = d + BAR
    return l0, t


def loop_at(l0, t, beat):
    """the first time at or after t that the loop is at this beat"""
    n = int((t - l0 - beat * BEAT) // BAR) + 1
    return int(l0 + n * BAR + beat * BEAT)


def write(name, scenario, what, ms, keys, checks, **extra):
    sc = {"scenario": scenario, "name": f"companion (ST-107): {what}", "app": "companion", "ms": int(ms),
          "keys": keys.script(), "checks": checks}
    sc.update(extra)
    (ROOT / "factory" / "scenarios" / f"companion_vibe_{name}.json").write_text(json.dumps(sc, indent=2) + "\n")


def region(at, rect, stat, lo=None, hi=None):
    c = {"type": "region", "at": int(at), "rect": rect, "stat": stat}
    if lo is not None:
        c["min"] = lo
    if hi is not None:
        c["max"] = hi
    return c


def ratio(a, b, rect, stat, lo=None, hi=None):
    c = {"type": "region_ratio", "a": int(a), "b": int(b), "rect": rect, "stat": stat}
    if lo is not None:
        c["min"] = lo
    if hi is not None:
        c["max"] = hi
    return c


# 1. a track page
k = Keys()
l0, t = song(k)
k.at(t + 200, "e1:-3")                                                          # ALGORITHM: CHORDS
o = k.hold_scl(t + 600)
stop = o + 1800
k.tap(stop, "PLAY")                                                             # PLAY acts as on the page (R-514)
k.at(stop + 1400, "C4@100"); k.at(stop + 1900, "C4^")                           # a key plays (R-514)
write("track", "SCL held on a track page shows the Vibe scene and the keys still play",
      "the 1-bar song (CHORDS, DRUMS) plays; on the CHORDS page SCL held 700 ms: the Kursaal (bright, its sky blue); "
      "PLAY stops the song and C4 plays a note, as on the page",
      stop + 2300, k,
      [region(o - 800, CUBE, "mean", hi=40), region(o + 900, CUBE, "mean", lo=60), region(o + 900, SKY, "warm", hi=-10),
       {"type": "sound", "from": o + 200, "to": stop - 100},
       {"type": "silence", "from": stop + 900, "to": stop + 1350},
       {"type": "sound", "from": stop + 1500, "to": stop + 1850}])

# 2. MIX, the drums muted
k = Keys()
l0, t = song(k, chords=False)
k.tap(t + 200, "GLO")                                                           # MIX
o = k.hold_scl(t + 500)
m = o + 1500
kick = min(loop_at(l0, o + 100, 0), loop_at(l0, o + 100, 2))                  # a kick while the Kursaal shows
k.tap(m, "B3")                                                                  # the DRUMS mute key (R-514)
write("mix", "SCL held on MIX shows the Vibe scene and the mutes still work",
      "the 1-bar song (DRUMS) plays; on MIX SCL held 700 ms: the Kursaal; B3 tapped mutes DRUMS: silence",
      m + 1500, k,
      [region(o - 300, CUBE, "mean", hi=40), region(o + 900, CUBE, "mean", lo=60),
       {"type": "sound", "from": kick, "to": kick + 150},
       {"type": "silence", "from": m + 500, "to": m + 1400}])

# 3. leaving
k = Keys()
k.tap(900, "EDIT")                                                              # the CHORDS EDIT page, for the end
k.tap(1300, "HOME")
o = k.hold_scl(1700)
k.tap(o + 700, "SCL")                                                           # SCL tapped: the page (R-512)
o2 = k.hold_scl(o + 1300)
k.tap(o2 + 700, "HOME")                                                         # HOME: the page (R-512)
o3 = k.hold_scl(o2 + 1300)
k.tap(o3 + 700, "EDIT")                                                         # EDIT: leaves, as on the page (R-513)
write("leave", "SCL or HOME leaves Vibe to the page it came from, and EDIT opens its page",
      "the CHORDS EDIT page and back; SCL held: the Kursaal; SCL tapped: the CHORDS page as left; again with HOME; "
      "SCL held, EDIT: the CHORDS EDIT page",
      o3 + 1200, k,
      [region(o + 400, CUBE, "mean", lo=60),
       {"type": "same_screen", "a": 1600, "b": o + 1100},
       region(o2 + 400, CUBE, "mean", lo=60),
       {"type": "same_screen", "a": 1600, "b": o2 + 1100},
       region(o3 + 400, CUBE, "mean", lo=60),
       {"type": "same_screen", "a": 1200, "b": o3 + 1100}])

# 4. a tap on SCL
k = Keys()
k.tap(900, "GLO")                                                               # MIX, TRACK
k.at(1300, "SCL"); k.at(1700, "SCL^")                                           # 400 ms: a tap (R-469)
write("tap", "A tap on SCL still steps the pages",
      "MIX on TRACK; SCL held 400 ms and let go: MIX on VOLUMES, no Kursaal",
      2600, k,
      [{"type": "screen", "at": 1600}, {"type": "screen", "at": 2400},
       region(2400, CUBE, "mean", hi=40)])

# 5. the lamps
k = Keys()
l0, t = song(k, chords=False)
k.tap(t + 200, "GLO")                                                           # MIX
o = k.hold_scl(t + 500)
kick = loop_at(l0, o + 1500, 0) + 150
snare = kick + int(BEAT)
kick3 = kick + int(2 * BEAT)
snare4 = kick + int(3 * BEAT)
mute = loop_at(l0, snare4 + 400, 0) + 600
k.tap(mute, "B3")                                                               # DRUMS muted
k.at(mute + 200, "e0:+1")                                                       # SELECT: the play keys
note = mute + 2400
k.tap(note, "C4")                                                               # a note: a lamp (R-601)
write("lamps", "The lamps follow the kick and the snare, and the notes when the drums are silent",
      "the 1-bar song (DRUMS) plays; on MIX the Kursaal: lamp 1 brighter just after the kicks (1, 3) than after the "
      "snares (2, 4), lamp 2 the other way; DRUMS muted, SELECT: the play keys; C4 brightens lamp 1 (60 % 5)",
      note + 800, k,
      [ratio(snare, kick, RAIL1, "mean", lo=1.3), ratio(snare4, kick3, RAIL1, "mean", lo=1.3),
       ratio(kick, snare, RAIL2, "mean", lo=1.3), ratio(kick3, snare4, RAIL2, "mean", lo=1.3),
       ratio(note - 300, note + 150, LAMP1, "mean", lo=1.2)])

# 6. with info
k = Keys()
l0, t = song(k)
k.at(t + 200, "e1:-3")                                                          # CHORDS
o = k.hold_scl(t + 600)
q1 = loop_at(l0, o + 600, 1.5)                                                  # the moon at x ~ 89: q .375
q3 = loop_at(l0, q1, 3.1)                                                       # at x ~ 191: q .775
am = loop_at(l0, q3, 0.6)                                                       # Am sounds
dm = loop_at(l0, am, 2.6)                                                       # Dm9 sounds
turn = dm + 900
k.at(turn, "e2:+1")                                                             # K1 turned (R-606)
MOON_L = [78, 0, 42, 24]
MOON1 = [78, 0, 22, 26]                                                         # around the moon at q .375 (x 87)
MOON3 = [182, 0, 22, 26]                                                        # at q .775 (x 191)
MOON_R = [170, 0, 50, 24]
write("info", "With info the moon, the chord in the stars and a turned knob show",
      "the 1-bar song (CHORDS Am Dm9, DRUMS) plays; the Kursaal from CHORDS, WITH INFO: the moon over x 89 at "
      "beat 2.5 and over x 191 at beat 4.1; the chord's name in the ring of stars; K1 turned: a band in the water "
      "with its name and value, gone 2 s later",
      turn + 2600, k,
      [region(q1, MOON1, "max", lo=235), region(q3, MOON3, "max", lo=235),
       ratio(q3, q1, MOON_L, "max", lo=1.15), ratio(q1, q3, MOON_R, "max", lo=1.15),
       region(am, CHORD, "max", lo=200), region(dm, CHORD, "max", lo=200),
       ratio(turn + 2300, turn + 300, BAND, "mean", hi=0.8)])

# 7. SCENE ONLY, after power-off
k = Keys()
l0, t = song(k)
k.tap(t + 200, "GLO"); k.tap(t + 300, "GLO")                                    # SONG
for i in range(4):
    k.tap(t + 500 + 150 * i, "SCL")                                             # SYSTEM
k.at(t + 1300, "e5:+1")                                                         # K4 VIBE: SCENE ONLY (R-607)
k.tap(t + 1500, "PLAY")                                                         # stop: the store writes only when nothing plays
k2 = Keys()
k2.tap(1000, "PLAY")
o = k2.hold_scl(1400)
q1b = loop_at(1000, o + 600, 1.5)
q3b = loop_at(1000, q1b, 3.1)
am2 = loop_at(1000, q3b, 0.6)
turn2 = am2 + 400
k2.at(turn2, "e2:+1")
write("scene_only", "SCENE ONLY hides the info and is kept after power-off",
      "the 1-bar song; GLO SYSTEM K4 VIBE: SCENE ONLY; after a power cycle, PLAY and the Kursaal from CHORDS: no "
      "moon in the sky, no chord in the stars, no band in the water when K1 turns",
      t + 4500, k,
      [{"type": "screen", "at": int(t + 1700)}],
      reboot={"ms": int(turn2 + 1200), "keys": k2.script(),
              "checks": [region(o + 600, CUBE, "mean", lo=60), region(q1b, MOON1, "max", hi=215),
                         region(q3b, MOON3, "max", hi=215), region(am2, CHORD, "max", hi=215),
                         ratio(turn2 - 100, turn2 + 300, BAND, "mean", lo=0.9)]})

# 9. the feeling: a calm song in a major key warms the Kursaal, an intense one in a minor key cools it (R-517)
FEEL = "The Vibe scene follows the feeling of the music"
k = Keys()
l0, t = song(k, drums=False, key=1)
o = k.hold_scl(t + 300)
bus = loop_at(l0, o, 0) + 3 * BAR + 4 * BEAT                                   # the 4th bar since the scene opened: the bus halfway (R-603)
write("feel_calm", FEEL, "the 1-bar song in C major (CHORDS Am Dm9, no drums); SCL held: the Kursaal warm (its red over its blue); "
      "in the 4th bar the bus halfway over the bridge, gone 2 bars later",
      bus + 2 * BAR + 200, k, [region(o + 8000, CUBE, "warm", lo=WARM),
                               ratio(bus + 2 * BAR, bus, BUS, "mean", hi=0.7)])
k = Keys()
l0, t = song(k, key=2)
o = k.hold_scl(t + 300)
write("feel_intense", FEEL, "the 1-bar song in C minor (CHORDS Am Dm9, DRUMS); SCL held: the Kursaal cool (less red over its blue)",
      o + 8500, k, [region(o + 8000, CUBE, "warm", hi=COOL)])

print("written: factory/scenarios/companion_vibe_*.json")
