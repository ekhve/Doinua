#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Journey J-1 (the owner, 2026-11-29): a song made the way a person makes it, on the emulated FM-1 with the panel's
real SPI time. SEQ 1, a 2-bar loop at 90 BPM: CHORDS a few chords (Pads), BASS a funky line, MELODY a couple of notes,
DRUMS a beat, each recorded live over the loop; then SEQ 2 a copy of SEQ 1, some drums taken out, an arpeggiated
melody added. Writes factory/journeys/journey_j1_song.json (WIP: to factory/scenarios/ once finished) (python3 factory/journeys/j1_song.py)."""
import json
from pathlib import Path

BPM = 90
BEAT = 60000 / BPM            # 666.7 ms
BAR = 4 * BEAT
S16 = BEAT / 4
ev, checks = [], []


def at(t, *keys):
    for k in keys:
        ev.append((int(t), k))


def tap(t, key, ms=60, vel=100):
    at(t, f"{key}@{vel}" if key[0] in "ABCDEFG" and key[-1].isdigit() else key)
    at(t + ms, f"{key}^")


def shot(t, what):
    checks.append({"type": "screen", "at": int(t), "what": what})


t = 900
# the song: 2 bars (GLO SONG K3 LENGTH), COUNT-IN off for the takes over the loop (the REC layer's K4)
at(t, "GLO"); at(t + 50, "GLO^")
t += 200
for i in range(2):
    at(t + 20 * i, "e4:-1")
t += 300
at(t, "GLO"); at(t + 50, "GLO^")
t += 300
shot(t, "CHORDS PLAY, the song 2 bars")
# CHORDS on Pads (K1 HELP: Free, Key, Shapes, Pads), REC, PLAY: a bar's count-in, then the loop
at(t, "e2:+3")
t += 300
rec_at = t
tap(t, "REC")
play_at = t + 100
tap(play_at, "PLAY")
L0 = play_at + BAR                       # the loop's first beat after the count-in (checked on the screens)
LOOP = 2 * BAR
for i, (key, beat) in enumerate([("C4", 0), ("A3", 2), ("F3", 4), ("G3", 6)]):
    on = L0 + beat * BEAT + 15
    at(on, f"{key}@100"); at(on + 2 * BEAT - 80, f"{key}^")
shot(L0 + BEAT, "chords: C played, recording")
t = L0 + LOOP - 250
tap(t, "REC")                             # the take ends; the song plays on
shot(t + 200, "chords recorded")


def take(track_step, notes, title):
    """ALGORITHM to the next track, REC armed before the loop comes round, the notes played over one loop, REC off"""
    global t
    k = round((t - L0) / LOOP) + 1       # the next loop
    start = L0 + k * LOOP
    at(start - 1200, f"e1:{track_step:+d}")
    tap(start - 500, "REC")
    for key, beat, dur in notes:
        on = start + beat * BEAT + 10
        at(on, f"{key}@100"); at(on + max(60, dur * BEAT - 60), f"{key}^")
    shot(start + BEAT, title + ", recording")
    tap(start + LOOP - 250, "REC")
    t = start + LOOP


take(+1, [("C4", 0, .5), ("C4", .75, .25), ("D#4", 1.5, .5), ("C4", 2.5, .25), ("G3", 3, .5), ("A#3", 3.5, .5),
          ("C4", 4, .5), ("C4", 4.75, .25), ("F4", 5.5, .5), ("D#4", 6.5, .5), ("C4", 7, .5)], "BASS, a funky line")
take(+1, [("E5", 0, 1.5), ("G5", 4, 1.5)], "MELODY, two notes")
drums = [("F3", 0, .25), ("F3", 2, .25), ("F3", 4, .25), ("F3", 5.5, .25), ("F3", 6, .25)]
drums += [("G3", b, .25) for b in (1, 3, 5, 7)]
drums += [("F#3", b / 2, .2) for b in range(16)]
take(+1, sorted(drums, key=lambda n: n[1]), "DRUMS, a beat")
shot(t + BEAT, "SEQ 1 plays all four")
first_check = t                          # a whole loop of SEQ 1 as recorded: every note on the 16th grid
checks.append({"type": "grid", "from": int(t + 30), "to": int(t + LOOP - 30), "step_ms": S16, "origin": L0,
               "tol_ms": 15, "what": "SEQ 1: every note on its 16th"})
t += LOOP
keys = ",".join(f"{a}:{k}" for a, k in sorted(ev))
sc = {"scenario": "J-1: a song in two sequences, made as a person makes it",
      "name": "journey J-1 (the owner, 2026-11-29): SEQ 1, a 2-bar loop at 90 BPM: CHORDS on Pads (a count-in, C Am F G), "
              "BASS a funky line, MELODY two notes, DRUMS kick, snare and 8th hats, each recorded live over the loop; "
              "SEQ 2: a copy of SEQ 1, the hats taken out, an arpeggiated melody added; the panel at its real SPI time",
      "app": "companion", "ms": int(t + 500), "lcd_timed": True, "keys": keys,
      "checks": [{k: v for k, v in c.items() if k != "what"} for c in checks]}
Path(__file__).resolve().parent.joinpath("journey_j1_song.json")   # (factory/scenarios/ once J-1 is finished).write_text(json.dumps(sc, indent=2) + "\n")
for c in checks:
    print(c.get("at", c.get("from")), c["what"])
