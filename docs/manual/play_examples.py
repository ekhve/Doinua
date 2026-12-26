# SPDX-License-Identifier: GPL-3.0-only
"""Render Part 3's listening examples after building the Studio and Learn hosts.

From the repo root run python3 docs/manual/play_examples.py. Write WAVs to
work/manual-audio. Keep stereo levels intact and leave space to hear releases.
"""
import json
from pathlib import Path
import subprocess
import tempfile
import wave

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / 'work/manual-audio'
SHOTS = {s['id']: s['keys'] for s in json.loads((HERE / 'shots.json').read_text())['shots']}
RATE = 44100


def take(keys, start, end, *, learn_keys=None):
    """Replay both editions. Compare audio even for AUTO parts without MIDI out."""
    performances = []
    for app in ('companion', 'companion-learn'):
        if app == 'companion-learn' and learn_keys is not None:
            keys = learn_keys
        with tempfile.TemporaryDirectory() as tmp:
            subprocess.run([ROOT / 'build' / app / 'app-host', '--ms', str(end),
                            '--out', tmp, '--keys', keys], check=True)
            events = []
            for line in Path(tmp, 'midi_out.txt').read_text().splitlines():
                t, msg = line.split()
                if int(t) >= start and msg.startswith('9'):
                    events.append((int(t) - start, msg))
            performances.append(events)
            with wave.open(str(Path(tmp, 'audio.wav'))) as f:
                assert (f.getframerate(), f.getnchannels(), f.getsampwidth()) == (RATE, 2, 2)
                raw = np.frombuffer(f.readframes(f.getnframes()), dtype='<i2').reshape(-1, 2)
                pcm = raw[start * RATE // 1000:].astype(float)
            assert np.max(np.abs(pcm)) < 32767 and np.std(pcm) > 30, (app, keys)
            if app == 'companion':
                studio = pcm
            else:
                assert np.array_equal(studio, pcm), 'Studio and Learn audio differ'
    assert performances[0] == performances[1], 'Studio and Learn MIDI events differ'
    studio[:220] *= np.linspace(0, 1, 220)[:, None]
    studio[-1100:] *= np.linspace(1, 0, 1100)[:, None]
    return studio, performances[0]


def save(name, *takes):
    with wave.open(str(OUT / (name + '.wav')), 'wb') as f:
        f.setparams((2, 2, RATE, 0, 'NONE', ''))
        for index, (pcm, notes) in enumerate(takes):
            if index:
                assert not np.array_equal(pcm, takes[index - 1][0]), 'identical comparison takes'
            f.writeframes(pcm.astype('<i2').tobytes())
            print(name, round(len(pcm) / RATE, 2), 'seconds,', len(notes), 'MIDI note-ons')


def harmony(number, expected):
    clip = take(SHOTS['play-guide' + str(number)] + ',7900:F5^', 6100, 8500)
    for start, chord in zip((600, 1400), expected):
        pitches = sorted(int(m[2:4], 16) for t, m in clip[1]
                         if start <= t < start + 80 and m.startswith('90'))
        assert pitches == chord, pitches
    return clip


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    save('grow', take(SHOTS['play-name'] + ',3300:G4^,3300:B4^,4350:A3^,4350:C4^,4350:E4^', 1000, 5000))
    detour = take(SHOTS['play-borrow'] + ',4550:D5^,4700:G5@100,5350:G5^,5500:F5@100,6350:F5^', 2950, 6750)
    for start, expected in ((150, [62, 65, 69, 72, 76]), (950, [58, 62, 65]),
                            (1750, [58, 62, 65]), (2550, [60, 64, 67, 71])):
        assert sorted(int(m[2:4], 16) for t, m in detour[1] if start <= t < start + 80) == expected
    save('detour', detour)
    save('bass-note', harmony(2, [[62, 65, 69], [62, 65, 69, 72]]))
    save('melody-note', harmony(3, [[60, 64, 67], [69, 72, 76, 79]]))
    queue = SHOTS['play-queue']
    save('verse', take(queue, 950, 6420), take(queue.replace('e2:+12', 'e2:+13'), 950, 6420))
    # Restart at the top after recording the backing, then change only FOLLOW.
    backing = SHOTS['bass-fills'].split(',25300:')[0] + ',25100:PLAY,25150:PLAY^'
    save('kick', *(take(backing + change + ',26000:PLAY,26050:PLAY^', 25900, 31300)
                   for change in ('', ',25500:e5:+1', ',25500:e5:+2')))
    save('voices', take(SHOTS['play-third'] + ',3600:C4^', 1000, 4300))
    save('answer', take(SHOTS['play-answer'] + ',6910:F3^', 1450, 7350))


if __name__ == '__main__':
    main()
