# SPDX-License-Identifier: GPL-3.0-only
"""Four original arrangements. Bar steps are zero-based sixteenths."""
import wave
from pathlib import Path
import numpy as np

RATE = 44100
# Bass root and playable keyboard voicing
chords = {
    'F#m7': (30,[57,61,64,66]), 'G#m7': (32,[59,63,66,68]),
    'Amaj7': (33,[57,61,64,68]), 'B': (35,[59,63,66]),
    'F#m': (30,[57,61,66]), 'Dmaj7': (38,[57,61,62,66]),
    'Dmaj9': (38,[57,61,64,66]), 'Gmaj7': (31,[59,62,66,67]),
    'Gmaj9': (31,[59,62,66,69]), 'Bm7': (35,[57,59,62,66]),
    'G': (31,[55,59,62]), 'Em9': (40,[55,59,62,66]),
    'Cmaj7': (36,[55,59,60,64]), 'Am9': (33,[55,59,60,64]),
    'B7': (35,[57,59,63,66]), 'Dm9': (38,[57,60,64,65]),
    'G7': (31,[55,59,62,65]),
}
# Changes within each bar, kick steps, bass (step, semitones, gate),
# and a four-bar response (bar-relative step, MIDI note, gate).
scores = {
    'Lift': (114, ['F#m7','G#m7','Amaj7','B'], [0,4,8,12],
             [(0,0,2),(3,12,1),(6,7,1),(8,0,2),(10,12,1),(13,7,1)],
             [[(2,73,1),(3,76,2),(7,78,2)],[(2,75,1),(3,78,2),(10,80,2)],
              [(2,76,1),(3,80,2),(7,81,3)],[(0,83,2),(6,78,2),(10,75,1),(11,73,2)]]),
    'Turn': (108, ['F#m F#m7','Dmaj7 Dmaj9','Gmaj7 Gmaj9','Gmaj9 Bm7'], [0,6,8,11],
             [(0,0,3),(5,7,1),(6,12,1),(8,0,2),(11,12,1),(14,7,1)],
             [[(1,69,2),(5,73,1),(6,76,2)],[(1,69,2),(5,73,1),(10,76,3)],
              [(1,71,2),(5,74,1),(6,78,2)],[(3,81,3),(9,78,1),(10,74,2),(14,71,1)]]),
    'Loose': (86, ['Em9','Cmaj7','Am9','B7'], [0,3,7,10],
              [(0,0,3),(3,7,1),(7,0,2),(10,12,1),(13,7,2)],
              [[(3,71,2),(7,74,2),(10,78,3)],[(2,76,3),(9,71,2)],
               [(3,72,2),(7,76,2),(10,79,3)],[(2,78,3),(7,75,1),(11,71,2)]]),
    'Coast': (96, ['Dm9','G7','Dm9','G7'], [0,6,9,14],
              [(0,0,5),(6,7,1),(9,12,3),(13,7,1),(14,0,2)],
              [[(2,81,5),(8,84,2),(10,86,4)],[(3,83,3),(6,81,1),(7,79,6)],
               [(2,81,5),(8,84,2),(10,88,4)],[(3,86,3),(6,83,1),(7,79,4),(13,77,2)]])
}


def render(name, bpm, changes, kicks, bass, lead):
    step = 15/bpm
    rng = np.random.default_rng(42)
    out = np.zeros((round(RATE*(128*step+1)),2))
    loose = name == 'Loose'
    previous = {}

    def add(at, x, pan=0):
        i = round(at*RATE)
        out[i:i+len(x)] += x[:,None]*np.sqrt([1-pan,1+pan])

    def timing(k, lane):
        if not loose:
            return (bar*16+k)*step
        swing, shift, jitter = [(72,-4,12),(50,32,6),(60,6,12),(64,10,8)][lane]
        return max(0,(bar*16+k+(k%2)*(swing-50)/50)*step
                   + (shift+rng.uniform(-jitter,jitter))/1000)

    def play(at, note, length, tone, amp, pan=0):
        t = np.arange(round((length*step+.32)*RATE))/RATE
        f = 440*2**((note-69)/12)
        glide = .052 if name == 'Coast' and tone != 'keys' else 0
        bend = (previous.get(tone,f)-f)*glide*(1-np.exp(-t/.052))
        previous[tone] = f
        p = 2*np.pi*(f*t+bend)
        env = (1-np.exp(-t*480))*np.exp(-np.maximum(t-step*length,0)/.038)
        if tone == 'bass':
            x = np.tanh(1.45*np.sin(p)+.42*np.sin(2*p)+.5*np.exp(-30*t)*np.sin(3*p))
            env *= np.exp(-1.9*t)
        elif tone == 'keys':
            x = np.sin(p+1.35*np.exp(-17*t)*np.sin(2*p))+.4*np.sin(p*1.004)
            env *= np.exp(-4*t)
        else:
            p += .36*np.sin(32*t)*(1-np.exp(-5*t))
            x = np.sin(p)+(.13 if glide else .38)*np.sin(2*p)+.09*np.sin(3*p)
            env *= np.exp(-2*t)
            add(at+3*step,x*env*amp*.21,-.5)
        add(at,x*env*amp,pan)

    t = np.arange(round(.3*RATE))/RATE
    for bar in range(8):
        seq = changes[bar%4].split()
        for k in range(16):
            if k in kicks:
                add(timing(k,0),.44*np.sin(2*np.pi*(50*t+2.6*(1-np.exp(-48*t))))*np.exp(-16*t))
            if k in (4,12) or (loose and k in (7,15)):
                noise = rng.normal(size=len(t))
                clap = sum(np.exp(-np.maximum(t-d,0)*45)*(t>=d) for d in (0,.011,.021))
                add(timing(k,1),(.037*noise*clap+.15*np.sin(2*np.pi*190*t)*np.exp(-32*t))
                    * (.24 if k%2 else 1))
            if k%2==0 or k in (7,15) or loose:
                noise = np.diff(rng.normal(size=len(t)+1))
                add(timing(k,2),[.012,.006,.02,.008][k%4]*noise*np.exp(-t*(23 if k==14 else 68)),.24)
        for k,interval,d in bass:
            root = chords[seq[k*len(seq)//16]][0]
            play(timing(k,3),root+interval,d*.84,'bass',.27 if not interval else .19)
        if bar < 4:
            continue
        stabs = {'Lift':[0,3,6,10,14],'Turn':[0,8],'Loose':[0,7,11],'Coast':[2,6,10,14]}
        for k in stabs[name]:
            notes = chords[seq[k*len(seq)//16]][1]
            for i,n in enumerate(notes):
                play(timing(k,3)+i*.003,n,4 if name=='Turn' else 1.4,'keys',.063,(i-1.5)*.33)
        if name == 'Turn' and bar in (4,6):
            for n in chords['F#m7' if bar==4 else 'G'][1]:
                play(timing(14,3),n+12,.64,'keys',.048,.45)
        for k,n,d in lead[bar%4]:
            play(timing(k,3),n,d*.82,'lead',.15,.04)
    assert np.isfinite(out).all()
    out *= .80/np.max(np.abs(out))
    with wave.open(str(Path(__file__).with_name(name+'.wav')), 'wb') as wav:
        wav.setparams((2,2,RATE,0,'NONE',''))
        wav.writeframes(np.rint(out*32767).astype('<i2').tobytes())
    print(name, round(64*step,2), round(len(out)/RATE,2), np.max(np.abs(out)))


if __name__ == '__main__':
    for name, score in scores.items():
        render(name,*score)
