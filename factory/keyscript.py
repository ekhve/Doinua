# SPDX-License-Identifier: GPL-3.0-only
"""Key scripts (factory/run.py's docstring): note names, and the same script for the emulator's SMK-37."""
import re

NOTE_BASE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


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
