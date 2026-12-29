#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay the catalogue walks from before #415 with the same destination sounds.
Only move the PRESETS turns that cross the four new bass or eight new key rows.
"""
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
for name in ('amber_taurus_pedal', 'bass_guitar', 'bass_guitar_plus', 'bass_sound_octave',
             'clean_punch', 'moog_bass', 'preset_save', 'punch_plus', 'sub_bass',
             'sub_bass_plus', 'trap_808'):
    path = Path(f'factory/scenarios/companion_{name}.json')
    before = subprocess.check_output(['git', 'show', '8d75b0ce:' + str(path)], cwd=root, text=True)
    if name == 'preset_save':
        after = before.replace('1230:e6:+43,', '1230:e6:+51,')
    elif name == 'bass_sound_octave':
        after = before.replace('2730:e6:-1,', '2730:e6:-5,')
    else:
        pos = before.index('1400:e6:-') + len('1400:e6:-')
        after = before[:pos] + str(int(before[pos:pos+2]) + 4) + before[pos+2:]
    if (root/path).read_text() not in (before, after):
        raise SystemExit(f'Changed independently: {path}')
    (root/path).write_text(after)
