# SPDX-License-Identifier: GPL-3.0-only
"""Audition two Doinua Funk progressions. Run python3 render.py with NumPy."""
import wave
from pathlib import Path
import numpy as np

RATE = 44100
rng = np.random.default_rng(42)
# MIDI bass root, close right-hand voicing. Chords from STYLES.md.
F = (41, [57, 60, 64, 65])
G = (43, [55, 59, 62, 67])
E = (40, [55, 59, 62, 64])
A = (33, [55, 60, 64, 69])
D = (38, [57, 60, 62, 65])
# Each melody event is (sixteenth, MIDI note, length in sixteenths).
songs = [
    ('Sidewalk', 114, [F, G, E, A], [
        [(2,69,1),(3,72,2),(7,76,1),(10,74,1),(11,72,3)],
        [(2,71,1),(3,74,2),(7,79,1),(10,76,1),(11,74,2),(14,71,1)],
        [(2,67,1),(3,71,2),(7,74,1),(10,72,1),(11,71,3)],
        [(0,69,2),(3,72,1),(6,76,3),(10,79,1),(12,76,1),(14,72,1)]]),
    ('Switchback', 106, [A, D, E, F], [
        [(0,69,1),(2,81,1),(5,76,2),(8,72,1),(11,71,1),(12,69,2)],
        [(0,65,1),(2,77,1),(5,72,2),(9,69,1),(11,72,2),(15,74,1)],
        [(0,67,1),(2,79,1),(5,74,2),(8,71,1),(11,69,1),(12,67,2)],
        [(1,69,1),(3,72,2),(6,76,2),(9,77,1),(10,76,2),(14,72,1)]]),
]


def render(name, bpm, changes, hook):
    step = 15/bpm
    out = np.zeros((round(RATE*(128*step + .92)), 2))
    def put(at, x, pan=0):
        i = round(at*step*RATE)
        out[i:i+len(x)] += x[:,None]*np.sqrt([1-pan,1+pan])
    def voice(at, note, length, amp, tone, pan=0):
        release = [.05,.085,.12][tone]
        t = np.arange(round((length*step + 4*release)*RATE))/RATE
        f = 440*2**((note-69)/12)
        phase = 2*np.pi*f*(t+.0015*(1-np.exp(-t*90)))
        env = (1-np.exp(-t*400))*np.exp(-t*[3,6,4][tone]-np.maximum(0,t-step*length)/release)
        if tone==0:
            x = np.tanh(1.7*np.sin(phase)+.42*np.sin(2*phase)+.35*np.sin(3*phase)*np.exp(-t*28))
        elif tone==1:
            x = np.sin(phase+1.6*np.exp(-t*19)*np.sin(2*phase))+.4*np.sin(phase*1.004)
        else:
            x = sum(np.sin(h*phase+.3*np.sin(34*t))*np.exp(-h*t*2)/h for h in range(1,8))
            put(at+3, x*env*amp*.18, -.4)
        put(at, x*env*amp, pan)
    t = np.arange(round(.24*RATE))/RATE
    for bar in range(8):
        offset = 16*bar
        root,chord = changes[bar%4]
        for k in range(16):
            beat = offset+k
            if k in ([0,4,8,12] if name=='Sidewalk' else [0,6,8,11]):
                put(beat,.37*np.sin(2*np.pi*(51*t+2.6*(1-np.exp(-t*48))))*np.exp(-t*17))
            if k in (4,12):
                noise = rng.normal(size=len(t))
                clap = sum(np.exp(-np.maximum(t-d,0)*45)*(t>=d) for d in (0,.011,.021))
                put(beat,.035*noise*clap+.12*np.sin(2*np.pi*190*t)*np.exp(-t*32))
            if k%2==0 or k in (7,15):
                noise = np.diff(rng.normal(size=len(t)+1))
                put(beat,.015*noise*np.exp(-t*(23 if k%4==2 else 65)), .24 if k%4 else -.26)
        bass = [(0,0,2),(3,12,1),(6,7,1),(8,0,2),(11,12,1),(14,7,1)]
        if name=='Switchback':
            bass = [(0,0,3),(5,7,1),(6,12,1),(9,0,2),(12,12,1),(15,7,1)]
        for k,octave,d in bass:
            voice(offset+k,root+octave,d*.82,.23 if octave==0 else .15,0)
        for k,d in ([(0,1.8),(3,.7),(6,.8),(10,1.4),(14,.7)] if name=='Sidewalk' else
                    [(0,2.4),(4,.6),(7,1.8),(11,.9),(14,.7)]):
            for i,n in enumerate(chord):
                voice(offset+k+i*.017,n,d,.061,1,(i-1.5)*.32)
        if bar>=4:
            for k,n,d in hook[bar%4]:
                voice(offset+k,n,d*.86,.155,2,.07)
    assert np.isfinite(out).all()
    out *= .80/np.max(np.abs(out))
    with wave.open(str(Path(__file__).with_name(name+'.wav')), 'wb') as wav:
        wav.setparams((2,2,RATE,0,'NONE',''))
        wav.writeframes(np.rint(out*32767).astype('<i2').tobytes())
    print(name, round(64*step,2), round(len(out)/RATE,2), np.max(np.abs(out)))


if __name__ == '__main__':
    for song in songs:
        render(*song)
