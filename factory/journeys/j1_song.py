#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Journey J-1: build a four-track song through the panel, then profile the same loop with and without sends.

SEQ 1 is a two-bar loop at 90 BPM: CHORDS on Pads, BASS, MELODY and a beat with 16th-note hi-hats.
SEQ 2 copies the loop, removes the hats and overdubs an arpeggio. Run this script to regenerate the JSON input for profile_j1.py.
"""
import json
from pathlib import Path

BPM = 90
BEAT = 60000 / BPM            # 666.7 ms
BAR = 4 * BEAT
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
# The song: two bars (GLO SONG K3 LENGTH). A fresh session defaults to COUNT-IN off.
at(t, "GLO"); at(t + 50, "GLO^")
t += 200
for i in range(2):
    at(t + 20 * i, "e4:-1")
t += 300
at(t, "GLO"); at(t + 50, "GLO^")
t += 300
shot(t, "CHORDS PLAY, the song 2 bars")
# CHORDS on Pads (K1 HELP: Free, Key, Shapes, Pads). REC arms and PLAY starts the loop.
at(t, "e2:+3")
t += 300
tap(t, "REC")
play_at = t + 100
tap(play_at, "PLAY")
L0 = play_at
LOOP = 2 * BAR
for i, (key, beat) in enumerate([("C4", 0), ("A3", 2), ("F3", 4), ("G3", 6)]):
    on = L0 + beat * BEAT + 30
    at(on, f"{key}@100"); at(on + 2 * BEAT - 80, f"{key}^")
shot(L0 + BEAT, "chords: C played, recording")
t = L0 + LOOP - 25
tap(t - 45, "REC", ms=45)                  # let the last chord release before disarming
shot(t + 200, "chords recorded")


def take(track_step, notes, title, setup=None):
    """ALGORITHM to the next track, REC armed before the loop comes round, the notes played over one loop, REC off"""
    global t
    k = round((t - L0) / LOOP) + 1       # the next loop
    start = L0 + k * LOOP
    at(start - 1200, f"e1:{track_step:+d}")
    if setup:
        at(start - 900, setup)
    tap(start - 500, "REC")
    for key, beat, dur in notes:
        on = start + beat * BEAT + 30
        at(on, f"{key}@100"); at(on + max(60, dur * BEAT - 60), f"{key}^")
    shot(start + BEAT, title + ", recording")
    tap(start + LOOP - 70, "REC", ms=45)
    t = start + LOOP


take(+1, [("C4", 0, .5), ("C4", .75, .25), ("D#4", 1.5, .5), ("C4", 2.5, .25), ("G3", 3, .5), ("A#3", 3.5, .5),
          ("C4", 4, .5), ("C4", 4.75, .25), ("F4", 5.5, .5), ("D#4", 6.5, .5), ("C4", 7, .5)], "BASS, a funky line")
take(+1, [("E5", 0, 1.5), ("G5", 4, 1.5)], "MELODY, two notes")
drums = [("F3", 0, .25), ("F3", 2, .25), ("F3", 4, .25), ("F3", 5.5, .25), ("F3", 6, .25)]
drums += [("G3", b, .25) for b in (1, 3, 5, 7)]
drums += [("F#3", b / 4, .16) for b in range(32)]
take(+1, sorted(drums, key=lambda n: n[1]), "DRUMS, a beat", setup="e4:+2")  # K3 GRID: 1/16
shot(t + BEAT, "SEQ 1 plays all four")
first_loop = t
# Profile with the same page and at the same offsets in the same sequence. Opening the TRACKS meter happens afterwards.
offsets = [60, 210, 720, 1400, 2730, 4070]
dry = [int(first_loop + offset) for offset in offsets]
wet_loop = first_loop + 2 * LOOP
t = first_loop + LOOP + 150
at(t, "e1:-3")                              # CHORDS
tap(t + 200, "FX")                          # PERFORM
tap(t + 350, "FX")                          # DELAY
at(t + 500, "e2:+24", "e4:+12")             # delay time, then 48/127 track delay send
shot(t + 800, "CHORDS delay and send")
tap(t + 900, "FX")                          # REVERB
at(t + 1050, "e3:+12")                      # 48/127 track reverb send
shot(t + 1300, "CHORDS reverb send")
tap(t + 1400, "HOME")
at(t + 1650, "e1:+3")                       # same DRUMS PLAY screen as dry
wet = [int(wet_loop + offset) for offset in offsets]
for label, start in (("dry", first_loop), ("wet", wet_loop)):
    checks.append({"type": "sound", "from": int(start + 70), "to": int(start + LOOP - 70),
                   "what": f"SEQ 1 plays in the {label} pass"})
shot(wet_loop + BEAT, "SEQ 1 with delay and reverb")
t = wet_loop + LOOP
tap(t + 100, "GLO")
tap(t + 270, "SCL")
shot(t + 700, "TRACKS note counts and voice meter")
t += 1000
tap(t, "HOME")
tap(t + 140, "PLAY")                        # stop playback before copying the sequence
tap(t + 330, "SEQ")                         # SONG
at(t + 550, "F3@100")                      # hold sequence 1
tap(t + 670, "G3")                         # copy to sequence 2
at(t + 800, "F3^")
shot(t + 910, "SONG: sequence 1 copied to sequence 2")
tap(t + 1040, "G3")                        # append and select sequence 2
tap(t + 1240, "HOME")
tap(t + 1420, "REC")
tap(t + 1590, "PLAY")                      # loop sequence 2 on the track page
at(t + 1730, "EDIT")
at(t + 1860, "F#3@100")                    # erase only the hats as the playhead passes
at(t + 1860 + LOOP + 260, "F#3^")
at(t + 1860 + LOOP + 390, "EDIT^")
tap(t + 1860 + LOOP + 540, "REC")
tap(t + 1860 + LOOP + 740, "GLO")
tap(t + 1860 + LOOP + 895, "SCL")
shot(t + 1860 + LOOP + 1240, "SEQ 2: nine kick and snare notes remain")
t += 1860 + LOOP + 1450
tap(t, "HOME")
at(t + 140, "e1:-1")                       # MELODY
tap(t + 330, "ARP")
tap(t + 560, "REC")
at(t + 810, "C4@100", "E4@100", "G4@100")
at(t + 1940, "C4^", "E4^", "G4^")
tap(t + 2210, "ARP")
tap(t + 2420, "REC")
checks.append({"type": "sound", "from": int(t + 2650), "to": int(t + 2650 + LOOP),
               "what": "SEQ 2 plays after the ARP overdub"})
tap(t + 2700, "GLO")
tap(t + 2870, "SCL")
shot(t + 3150, "SEQ 2: TRACKS after the ARP overdub")
t += 2650 + LOOP

sc = {
    "scenario": "J-1: record a four-track song and compare playback with FX",
    "name": "J-1: record four tracks, compare FX, copy a sequence, erase hats and overdub ARP",
    "app": "companion",
    "ms": int(t + 900),
    "lcd_timed": True,
    "keys": ",".join(f"{a}:{k}" for a, k in sorted(ev, key=lambda event: event[0])),
    "checks": checks,
    "cpu_samples": {"dry": dry, "wet": wet},
}
if __name__ == "__main__":
    Path(__file__).with_name("journey_j1_song.json").write_text(json.dumps(sc, indent=2) + "\n")
    for c in checks:
        print(c.get("at", c.get("from")), c["what"])
