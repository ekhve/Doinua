# SPDX-License-Identifier: GPL-3.0-only
"""Run from the workshop checkout. Pass a Studio app-host built from 1fac99a."""
from pathlib import Path
import json
import subprocess
import sys
import tempfile
import wave
import numpy as np

here=Path(__file__).resolve().parent
script=Path('docs/labs/afterbeat/Doinua.html').read_text().split('<script>')[1].split('// UI begins')[0]
script+="""
const chords=score.at(-2).major.steps.map(c=>({...c,root:(c.root+4)%12}));
console.log(JSON.stringify({root:chords.map(notesOf),smooth:smooth(chords)}));
"""
rows=json.loads(subprocess.check_output(['node'],input=script.encode()))

def render(shape,late):
    script=[]
    def note(ms,channel,midi,velocity,duration):
        script.append((ms,f'm{0x90+channel-1:02x}{midi:02x}{velocity:02x}'))
        script.append((ms+duration,f'm{0x80+channel-1:02x}{midi:02x}40'))
    for i,hand in enumerate(rows[shape]):
        bar=1200+2400*i
        for offset in [0,1050]:
            for n in hand:
                note(bar+offset,1,n,84,750)
        base=rows['root'][i][0]-12
        for offset,interval in [(0,0),(1050,7),(1500,0),(2100,12)]:
            note(bar+offset,2,base+interval,90,240)
        for offset in [0,1050,1500]:
            note(bar+offset,10,36,110,60)
        for offset in [600,1800+(50 if late else 0)]:
            note(bar+offset,10,38,100,60)
        for offset in range(0,2400,300):
            note(bar+offset,10,42,60 if offset%600 else 40,60)
    events=','.join(f'{ms}:{ev}' for ms,ev in sorted(script))
    assert len(events)<4096 and len(script)<512
    with tempfile.TemporaryDirectory() as d:
        subprocess.run([sys.argv[1],'--keys',events,'--ms','11600','--out',d,'--snap','1500'],check=True)
        with wave.open(str(Path(d)/'audio.wav')) as wav:
            assert wav.getframerate()==44100 and wav.getnchannels()==2
            data=np.frombuffer(wav.readframes(wav.getnframes()),dtype='<i2').reshape(-1,2)[52920:]
    name=shape+('-late' if late else '-straight')
    assert abs(data.astype(float)).max()<32767
    print(name,len(script),len(events),np.max(abs(data)),np.round(np.mean(data.astype(float)**2)**.5))
    with wave.open(str(here/(name+'.wav')),'wb') as wav:
        wav.setparams((2,2,44100,0,'NONE',''))
        wav.writeframes(data.tobytes())
    return data

a=render('root',False)
b=render('smooth',False)
c=render('smooth',True)
assert np.array_equal(a[:44100*2],b[:44100*2]) and not np.array_equal(a,b)
assert np.array_equal(b[:44100],c[:44100]) and not np.array_equal(b,c)
