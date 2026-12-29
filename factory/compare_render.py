#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare host stereo renders against a clean build of the base revision.
Usage: python3 factory/compare_render.py BASE/build [CANDIDATE/build]
Build companion and companion-stress for both revisions first.
"""
import argparse
import re
import subprocess
import tempfile
import wave
from pathlib import Path


def cases():
    # The same browser walk as cpu.py. Discover indices from the baseline.
    with tempfile.TemporaryDirectory() as d:
        path = Path(d)
        prefix = ['900:e6:+1']
        turns = [f'{1000 + i*12}:e6:+1' for i in range(200)]
        render(args.base, 'companion', path, 3800, prefix + turns)
        seen = set()
        for line in (path / 'log.txt').read_text().splitlines():
            match = re.match(r'^(\d+) companion: sound 0\t([^\t]*)\t(.*)$', line)
            if not match:
                continue
            ms, engine, name = match.groups()
            if engine not in ('VA', 'Grain', 'FMini') or (engine, name) in seen:
                continue
            seen.add((engine, name))
            keys = prefix + [turn for turn in turns if int(turn.split(':')[0]) <= int(ms)]
            t = int(ms) + 230
            notes = 'C4 E4 G4 B4 D4 F4 A4 C5'.split()
            keys += [f'{t + i*47}:{note}@{47 + 10*i}' for i, note in enumerate(notes)]
            keys += [f'{t + 1100 + i*23}:{note}^' for i, note in enumerate(notes)]
            yield 'companion', engine + '/' + name, t + 2400, keys
        if not all(any(e == group for e, _ in seen) for group in ('VA', 'Grain', 'FMini')):
            raise SystemExit('Missing VA, FMini or Grain in the Sound Browser walk')
    for s in range(7):
        keys = [f'800:e6:+{s}'] if s else ['800:e6:+1', '800:e6:-1']
        yield 'companion-stress', f'scene {s}', 8900, keys


def render(build, app, path, ms, keys):
    subprocess.run([build / app / 'app-host', '--ms', str(ms), '--keys', ','.join(keys),
                    '--out', path], check=True, capture_output=True)
    with wave.open(str(path / 'audio.wav'), 'rb') as f:
        if f.getnchannels() != 2 or f.getsampwidth() != 2 or f.getframerate() != 44100:
            raise SystemExit('Expected stereo 16-bit 44100 Hz')
        data = f.readframes(f.getnframes())
    return data


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('base', type=Path)
    parser.add_argument('candidate', type=Path, nargs='?', default=Path('build'))
    args = parser.parse_args()
    for app, name, ms, keys in cases():
        with tempfile.TemporaryDirectory() as d:
            a, b = Path(d)/'before', Path(d)/'after'
            a.mkdir()
            b.mkdir()
            ref = render(args.base, app, a, ms, keys)
            got = render(args.candidate, app, b, ms, keys)
            if app == 'companion':
                for path in (a, b):
                    choices = re.findall(r'companion: sound 0\t([^\t]*)\t(.*)', (path/'log.txt').read_text())
                    if not choices or '/'.join(choices[-1]) != name:
                        raise SystemExit(f'Wrong preset for {name}: {choices[-1:]}')
            if not any(ref):
                raise SystemExit(f'Silent reference for {name}')
            if ref != got:
                pos = next((i for i, (x, y) in enumerate(zip(ref, got)) if x != y), min(len(ref),len(got)))
                raise SystemExit(f'{name} differs at frame {pos//4}')
            print(f'PASS {name} {len(ref)//4} identical stereo frames', flush=True)
