# SPDX-License-Identifier: GPL-3.0-only
"""After building companion, compare actual MIDI against two bars of the lab score."""
import subprocess
import sys
import json
import wave
from array import array
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'factory'))
from run import run_host, onsets, window


def check_recall(folder):
    """Record a rim shot, cold boot, play the song and hold the pad again."""
    store = folder / 'store'
    def run(ms, keys):
        subprocess.run([ROOT / 'build/companion/app-host', '--ms', str(ms), '--keys', keys,
                        '--out', folder, '--store', store], check=True, stdout=subprocess.DEVNULL)
    run(9000, '900:e1:+3,1000:ARP,1600:ARP^,1700:e0:-3,1800:HOME,1850:HOME^,'
              '1900:REC,1950:REC^,2000:PLAY,2000:B3@100,2050:PLAY^,4650:B3^,'
              '4700:REC,4750:REC^,4900:PLAY,4950:PLAY^')
    run(7800, '1000:PLAY,1050:PLAY^,3900:PLAY,3950:PLAY^,4100:e1:+3,4500:B3@100,7300:B3^')
    # Both rolls must survive on tape, including the last quiet subdivision.
    with wave.open(str(folder / 'audio.wav')) as wav:
        assert wav.getsampwidth() == 2
        for start, count in [(2000, 4), (3333, 6)]:
            roll = []
            for i in range(count):
                ms = start + i * 1000 / (3 * count)
                wav.setpos(round((ms - 12) * wav.getframerate() / 1000))
                block = array('h', wav.readframes(round(.037 * wav.getframerate())))
                roll.append(max(map(abs, block)))
            assert roll[0] > 0 and all(a < b for a, b in zip(roll, roll[1:])), roll
    # The next live hold uses the stored rhythm even before opening ARP.
    notes = [msg for line in (folder / 'midi_out.txt').read_text().splitlines()
             for time, msg in [line.split()] if int(time) >= 4500 and msg.startswith('993b')]
    assert len(notes) == 17 and notes[10:16] == ['993b%02x' % v for v in (35,47,59,71,83,95)]
    print('PASS: recorded rolls and saved ARP rhythm after cold boot')


def verify(folder, rhythm, playing, hits):
    start = "1800:HOME,1850:HOME^,2000:PLAY,2050:PLAY^," if playing else ""
    keys = (f"900:e1:+3,1000:ARP,1600:ARP^,1700:e0:{rhythm-28 if rhythm < 28 else rhythm-6},"
            f"{start}2000:F4@100,7340:F4^")
    subprocess.run([ROOT / 'build/companion/app-host', '--ms', '7600', '--keys', keys,
                    '--out', folder], check=True, stdout=subprocess.DEVNULL)
    events = [line.split() for line in (folder / 'midi_out.txt').read_text().splitlines()]
    on = [(int(t), int(msg[4:], 16)) for t, msg in events if msg.startswith('9941')]
    off = [int(t) for t, msg in events if msg.startswith('8941')]
    expected = []
    for step, row in enumerate(hits):
        data = list(map(int, row.split()))
        for i in range(data[0]):
            offset, velocity, _ = data[1+3*i:4+3*i]
            expected.append((2000 + (step + offset/1000) * 60000/360, velocity))
    label = rhythm, playing
    assert len(on) == len(off) == len(expected), (label, len(on), len(off), len(expected))
    for (time, velocity), end, (target, level) in zip(on, off, expected):
        assert time <= end and abs(time-target) <= 15 and velocity == level, (
            label, time, velocity, end, target, level)
    return len(on)


def check_feel(folder):
    """The off-sixteenth at 500 ms should swing once on playback."""
    for grid, feel, target in [(0, 0, 528), (2, 0, 500), (0, 2, 540), (2, 2, 540)]:
        keys = ('900:GLO,916:GLO^,932:GLO,950:GLO^,1000:e4:-1,1020:e4:-1,1040:e4:-1,'
                '1100:HOME,1150:HOME^,1200:e1:+3,1250:REC,1850:REC^,'
                f'1900:e2:+{grid},1950:e3:+{feel},2000:REC,2050:REC^,'
                '2100:ARP,2700:ARP^,2800:e0:-6,2900:HOME,2950:HOME^,3100:REC,3150:REC^,'
                '3200:PLAY,3200:B3@100,3250:PLAY^,5840:B3^,5845:REC,5890:REC^')
        sc = dict(app='companion', ms=8700, keys=keys, checks=[])
        result = run_host(sc, folder)
        loop = onsets(window(result['audio'], 5847, 8520))
        assert len(loop) == 12 and abs(loop[2] - loop[0] - target) < 10, (grid, feel, loop)
    print('PASS: Pocket Hats recorded with GRID off and 1/16, Straight and Swing 62')


def check_sample(folder):
    sc = json.loads((ROOT / 'factory/scenarios/companion_sample_sustain.json').read_text())
    # Keep the existing take on a one-shot key, then select Trap Burst.
    sc['keys'] = sc['keys'].split(',5500:')[0] + (
        ',5400:ARP,6020:ARP^,6100:e0:-3,6300:HOME,6350:HOME^,6500:F4@100,9200:F4^')
    sc.update(ms=10500, checks=[])
    audio = run_host(sc, folder)['audio']
    notes = [line for line in (folder / 'midi_out.txt').read_text().splitlines()
             if ' 9941' in line and int(line.split()[0]) >= 6500]
    assert len(notes) == 17
    for time in (6550, 7960, 8700):
        assert max(abs(window(audio, time, time+50))) > 500
    assert max(abs(window(audio, 10200, 10400))) < 20
    print('PASS: a recorded one-shot plays both rolls, retriggers and stops')


with TemporaryDirectory() as tmp:
    folder = Path(tmp)
    exe = folder / 'arp-events'
    subprocess.run(['cc', '-I', ROOT / 'apps/companion', ROOT / 'docs/labs/arp-events.c',
                    '-o', exe], check=True)
    rows = subprocess.check_output([exe], text=True).splitlines()
    total = 0
    for rhythm in range(22, 34):
        index = ((rhythm - 22) * 7 + 3) * 32
        for playing in (False, True):
            total += verify(folder, rhythm, playing, rows[index:index+32])
    print(f'PASS: {total} drum attacks and releases, twelve rhythms with transport stopped and playing')
    check_recall(folder)
    check_feel(folder)
    check_sample(folder)
