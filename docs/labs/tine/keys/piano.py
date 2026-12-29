# SPDX-License-Identifier: GPL-3.0-only
"""Prepare three CC BY 3.0 Salamander strikes from local Tone.js A2/A3/A4 MP3s."""
import base64, json, subprocess, sys
from pathlib import Path
import numpy as np

def strike(octave):
    src=Path(sys.argv[1])/f'A{octave}.mp3'
    data=subprocess.check_output(['ffmpeg','-loglevel','error','-i',src,'-ac','1','-ar','16000','-f','f32le','-'])
    y=np.frombuffer(data,'<f4')
    start=max(0,np.argmax(abs(y)>.015*max(abs(y)))-24)
    y=y[start:start+1536]
    y=y*(.96/max(abs(y)))
    t=np.arange(816,1520)/16000
    freq=110*2**(octave-2)
    def fit(hz):
        phase=2*np.pi*t[:,None]*hz*np.arange(1,4)
        return np.linalg.lstsq(np.c_[np.sin(phase),np.cos(phase)],y[816:1520],rcond=None)[:2]
    hz=min(np.linspace(.985*freq,1.015*freq,151),key=lambda f:fit(f)[1][0])
    c=fit(hz)[0]
    amp=np.hypot(c[:3],c[3:])
    params=[hz]
    for a,p in zip(amp,np.arctan2(c[3:],c[:3])/(2*np.pi)):
        params.extend([a/amp[0],p%1])
    params.append(1/amp[0])
    print(octave,np.round(params,3))
    return dict(fit=params,pcm=base64.b64encode(np.rint(y*32767).astype('<i2').tobytes()).decode())

Path('piano.json').write_text(json.dumps([strike(o) for o in (2,3,4)])+'\n')
