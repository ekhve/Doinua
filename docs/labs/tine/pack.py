# SPDX-License-Identifier: GPL-3.0-only
"""Build a self-contained lab from local, hash-checked CC BY one-shots."""
import base64, hashlib, json, os, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from scipy.signal import resample_poly

folder=Path(sys.argv[1]).resolve()
os.chdir(Path(__file__).parent)
def encode(data):
    return base64.b64encode(data).decode()

def sample(id, note, digest):
    src=folder/f'{id}.ogg'
    assert hashlib.sha256(src.read_bytes()).hexdigest()==digest
    data=subprocess.check_output(['ffmpeg','-loglevel','error','-i',src,'-f','f32le','-'])
    y=resample_poly(np.frombuffer(data,'<f4')[:44100*3],160,441)
    y=np.rint(y*32767).clip(-32767,32767).astype('<i2')
    # Fit three harmonics across the splice, including their phase at t=0.
    t=np.arange(816,1520)/16000
    freq=440*2**((note-69)/12)
    def fit(hz):
        phase=2*np.pi*t[:,None]*hz*np.arange(1,4)
        return np.linalg.lstsq(np.c_[np.sin(phase),np.cos(phase)],y[816:1520]/32768,rcond=None)[:2]
    hz=min(np.linspace(.985*freq,1.015*freq,151),key=lambda f:fit(f)[1][0])
    c=fit(hz)[0]
    amp=np.hypot(c[:3],c[3:])
    params=[hz]
    for a,p in zip(amp,np.arctan2(c[3:],c[:3])/(2*np.pi)):
        params.extend([a/amp[0],p%1])
    params.append(1/amp[0])
    print(id,note, np.round(params,3))
    return dict(note=note,id=id,fit=params,pcm=encode(y.tobytes()))

samples=[
    sample(65762,43,'6d069facc558a3b435f1b0341d91f16b385c0c38dfbeed1822dd7b0332c07740'),
    sample(65730,55,'88b2beb95f7aa244af1b210bf7af463892b60f09e24a1144e07b9e372a2493e8'),
    sample(65726,64,'ff55c1b5245bd5d0ab7fb6b2a73938dca93964e2760e122275b306182b3aed24')]
with tempfile.TemporaryDirectory() as d:
    obj=Path(d)/'voice.o'
    wasm=obj.with_suffix('.wasm')
    subprocess.run([os.environ.get('CLANG','clang'),'--target=wasm32','-O3','-ffreestanding','-nostdlib','-c','voice.c','-o',obj],check=True)
    subprocess.run([os.environ.get('WASM_LD','wasm-ld'),'--no-entry','--export=render','--export=__heap_base','--initial-memory=2097152',obj,'-o',wasm],check=True)
    code=encode(wasm.read_bytes())
phrases=Path('../preset-workshop/phrases.js').read_text().split('function pattern(')[0]
js=phrases+Path('lab.js').read_text().replace('WASM_DATA',code).replace('SAMPLES_DATA',json.dumps(samples))
Path('Tine.html').write_text(Path('layout.html').read_text().replace('/*LAB*/',js))
