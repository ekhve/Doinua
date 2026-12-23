# SPDX-License-Identifier: GPL-3.0-only
"""Render the beta listening examples and check host MIDI. See README.md."""
from pathlib import Path
import json
import subprocess
import sys
import tempfile
import wave
import numpy as np
from PIL import Image, ImageDraw
out = Path(sys.argv[1])
here = Path(__file__).resolve().parent
out.mkdir(exist_ok=True)
panels = []

def demo(name, events, times, length=6600):
    if name in ('Trance', 'Ambient', 'Smooth', 'Follow2', 'Follow3', 'HatLift', 'Pluck', 'Auto7'):
        checks = [dict(type='screen', at=t) for t in times]
        start = 7500 if name.startswith('Follow') else 3800 if name == 'Smooth' else 1850
        checks.append(dict(type='sound', **{'from': start, 'to': start + 400}))
        # Count attacks across the phrase, including the late pickup.
        if name == 'HatLift':
            checks[-1] = {'type': 'grid', 'from': 1800, 'to': 4600, 'origin': 1720, 'step_ms': 166.667, 'tol_ms': 25, 'min': 10}
        spec = dict(scenario='Pocket ' + name, name=name + ' live audition', app='companion', ms=min(length, max(times) + 680), keys=events, checks=checks)
        spec['keys'] = ','.join((e for e in events.split(',') if int(e.split(':')[0]) < spec['ms']))
        if '--specs' in sys.argv:
            (here / (name + '.json')).write_text(json.dumps(spec, indent=2) + '\n')
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(['build/companion/app-host', '--ms', str(length), '--out', d, '--keys', events, '--snap', ','.join(map(str, times))], check=True)
        notes = Path(d, 'midi_out.txt').read_text().splitlines()

        def pitches(start):
            return sorted((int(m[2:4], 16) for line in notes for t, m in [line.split()[:2]] if start <= int(t) < start + 80 and m.startswith('90')))
        if name == 'Follow2':
            assert [pitches(t) for t in (6700, 7500)] == [[62, 65, 69], [62, 65, 69, 72]]
        if name == 'Follow3':
            assert [pitches(t) for t in (6700, 7500)] == [[60, 64, 67], [69, 72, 76, 79]]
        if name == 'Smooth':
            assert pitches(5200) == pitches(5900) != []
            for t in (3100, 3800, 4500, 5200):
                assert pitches(t) and all((60 <= n < 72 for n in pitches(t)))
        Path(out, name + '.txt').write_text('\n'.join(notes))
        for t in times:
            im = Image.open(Path(d, f'lcd_{t}.ppm')).convert('RGB')
            im.save(out / f'{name}-{t}.png')
            panels.append((name + str(t), im))
        with wave.open(str(Path(d, 'audio.wav'))) as f:
            data = np.frombuffer(f.readframes(f.getnframes()), dtype='<i2').reshape(-1, 2).astype(float)
        pcm = data[44100 * (6 if name.startswith('Follow') else 1):]
        pcm[-500:] *= np.linspace(1, 0, 500)[:, None]
        with wave.open(str(out / (name + '.wav')), 'wb') as f:
            f.setparams((2, 2, 44100, 0, 'NONE', ''))
            f.writeframes(pcm.astype('<i2').tobytes())
        print(name, len(notes), int(np.abs(data).max()))


for i, name in enumerate(['Trance', 'Ambient', 'Disco', 'DeepHouse', 'Electrofunk', 'Chill']):
    demo(name, f'800:SCL,855:SCL^,900:SCL,940:SCL^,970:e2:+{12 + i},1100:G3@105,1300:G3^,6500:B4@100,6700:B4^', [1800], 12300)
for i, name in enumerate(['HatLift', 'BrushSnare', 'RideBell', 'CongaTalk', 'RimSkip', 'ShakerAir']):
    k = ['F#3', 'G3', 'G#3', 'C4', 'B3', 'A#3'][i]
    demo(name, f'800:e1:+3,850:ARP,1400:ARP^,1500:e0:+{22 + i},1700:{k}@105,6800:{k}^', [2100, 4100], 7200)
for i in [0, 5]:
    demo('Smooth' if i else 'Root', f'900:e2:+2,950:e3:+124,980:e4:+{i},3100:F4@100,3660:F4^,3800:G4@100,4360:G4^,4500:A4@100,5060:A4^,5200:B4@100,5750:B4^,5900:G5@100,6360:G5^', [4000], 7000)
for role, n, src in [(1, 'D4', 2), (2, 'E4', 3)]:
    demo('Follow' + str(src), f'800:e1:+{role},900:REC,940:REC^,1000:PLAY,1050:PLAY^,1250:{n}@100,3470:{n}^,3600:REC,3650:REC^,3700:PLAY,3750:PLAY^,3800:e1:-{role},3900:e2:+2,4000:e3:+{src},6100:PLAY,6150:PLAY^,6700:F5@100,7100:F5^,7300:e0:+1,7500:F5@100,7900:F5^', [6900, 7660], 8300)
demo('Pluck', '800:e1:+2,850:ARP,1400:ARP^,1500:e0:+22,1700:C4@105,1700:E4@105,1700:G4@105,6800:C4^,6800:E4^,6800:G4^', [2100, 4100], 7200)
demo('Auto7', '800:SCL,855:SCL^,900:SCL,940:SCL^,970:e5:+3,1100:G3@105,1300:G3^,2800:e5:+1', [1800, 3450], 5000)
sheet = Image.new('RGB', (960, 264 * ((len(panels) + 3) // 4)))
for i, (label, img) in enumerate(panels):
    x = i % 4 * 240
    y = i // 4 * 264
    ImageDraw.Draw(sheet).text((x, y), label)
    sheet.paste(img, (x, y + 20))
sheet.save(out / 'all.png')

def attacks(name, channel):
    return [(int(t), m[4:]) for line in (out / (name + '.txt')).read_text().splitlines() for t, m in [line.split()[:2]] if m.startswith(channel)]
hat = attacks('HatLift', '99')
assert len(hat) == 17 and hat == attacks('Pluck', '92')


def check_auto_follow(role, note, mode, expected):
    """Record a guide. Check AUTO's last verse stab while the guide sounds."""
    keys = (f'800:e1:+{role},900:REC,940:REC^,1000:PLAY,1050:PLAY^,1250:{note}@100,3470:{note}^,'
            f'3600:REC,3650:REC^,3700:PLAY,3750:PLAY^,3800:e1:-{role},4000:SCL,4060:SCL^,'
            f'4100:SCL,4160:SCL^,4200:e5:+{mode},6100:G3@100,6250:G3^')
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(['build/companion/app-host', '--ms', '8600', '--keys', keys, '--out', d], check=True)
        events = Path(d, 'midi_out.txt').read_text().splitlines()
        chord = sorted(int(m[2:4], 16) for t, m in map(str.split, events)
                       if m.startswith('90') and 8400 <= int(t) < 8550)
        assert chord == expected, (mode, chord)


check_auto_follow(1, 'D4', 1, [62, 65, 69])
check_auto_follow(1, 'D4', 3, [62, 65, 69, 72])
check_auto_follow(2, 'E4', 2, [60, 64, 67])
check_auto_follow(2, 'E4', 4, [57, 60, 64, 67])
