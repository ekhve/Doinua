# SPDX-License-Identifier: GPL-3.0-only
"""Render four Studio takes from one synthetic drum break. Run from repo root."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import wave

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / 'factory'))
import run as scenarios

RATE = 44100
TAKES = [('hit', 13300, 'G5'), ('grain', 14300, 'C4'),
         ('voice', 15500, 'C4 E4 G4'), ('scratch', 15500, 'G4')]


def render(folder, shot, start, notes):
    # Hold the pitched notes and the scratch pattern past the original slice.
    keys = shot['keys'] + ''.join(f',{start + 2400}:{key}^' for key in notes.split())
    subprocess.run([ROOT / 'build/companion/app-host', '--ms', str(start + 3000),
                    '--keys', keys, '--out', folder, '--input',
                    f"{folder / 'input.raw'}@{shot['input']['at']}"], check=True)
    with wave.open(str(folder / 'audio.wav')) as wav:
        assert wav.getparams()[:3] == (2, 2, RATE)
        wav.setpos(start * RATE // 1000)
        pcm = np.frombuffer(wav.readframes(3 * RATE), dtype='<i2').reshape(-1, 2).astype(float)
    assert len(pcm) == 3 * RATE and np.max(np.abs(pcm)) < 32767 and pcm.std() > 30, shot['id']
    print(shot['id'], 'peak', abs(pcm).max(), 'rms', round(pcm.std()), 'second half', round(pcm[RATE*3//2:].std()))
    # Leave the attack intact and fade the end before the next example.
    pcm[-2205:] *= np.linspace(1, 0, 2205)[:, None]
    return pcm


def main():
    shots = {s['id']: s for s in json.loads((HERE / 'shots.json').read_text())['shots']}
    source = shots['take-hit']
    out = ROOT / 'work/manual-audio'
    out.mkdir(parents=True, exist_ok=True)
    clips = []
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        scenarios.make_input(source['input'], folder / 'input.raw')
        for name, start, notes in TAKES:
            shot = shots['take-' + name]
            assert shot['input'] == source['input']
            assert shot['keys'].split(',12800:')[0] == source['keys'].split(',12800:')[0]
            clip = render(folder, shot, start, notes)
            assert all(not np.array_equal(clip, prev) for prev in clips)
            clips.append(clip)
    with wave.open(str(out / 'one-slice.wav'), 'wb') as wav:
        wav.setparams((2, 2, RATE, 0, 'NONE', ''))
        # Apply the same gain to every take, peaking at -3 dBFS.
        gain = 32767 * 10**(-3/20) / max(np.abs(c).max() for c in clips)
        for clip in clips:
            wav.writeframes((gain * clip).astype('<i2').tobytes())


if __name__ == '__main__':
    main()
