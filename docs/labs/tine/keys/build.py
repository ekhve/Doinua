# SPDX-License-Identifier: GPL-3.0-only
"""Package the playable prototype. Run from this directory after tools/build.py companion."""
import base64, json, os, re, struct, subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[4]
out=root/'build/tine'
out.mkdir(parents=True,exist_ok=True)
# name, group, description, mode, dials, gain, ratio, body, index, pair carrier/mod,
# pair level, attack ms, body/strike/pair e-folding ms, tremolo depth and Hz
bank=[
 ('Stage 73','Keys','A real Mark II strike with a long, rounded sustain.',1,[62,40,60,74],.92,1,0,.8,2,1,0,1.1,2700,62,870,0,0),
 ('Velvet','Keys','Muted top and a soft, slow bloom under the fingers.',2,[49,26,70,80],1,0,.23,.68,1,1,0,3.8,2350,92,350,0,0),
 ('Suitcase','Keys','A gentle pulse moves through sustained harmony.',1,[56,54,67,84],1.07,1,0,.94,2,1,0,1.7,2400,105,1050,.16,4.4),
 ('Back Room','Keys','Short, dark and slightly gritty on accented notes.',1,[36,81,28,57],1.14,1,0,1.4,2,1,0,1.3,1290,150,510,0,0),
 ('Soft Reed','Keys','A reed-like growl under a warm second harmonic.',4,[53,43,47,63],1,1,.41,1.0,2.006,1,.23,1.8,2050,175,780,.053,5.1),
 ('After Hours','Keys','A soft, wide-beating pair for spacious ninths.',4,[47,25,81,92],.88,1,.15,.65,1.006,2,.34,9,2700,170,1700,.073,3.3),
 ('Pocket','Bass','Rounded low end with a quick finger-like transient.',4,[56,52,48,54],1.07,2,.31,1.37,3,1,.2,1.2,1100,67,130,0,0),
 ('Flat Mute','Bass','Damped, short notes for leaving space around a kick.',2,[40,48,23,41],1.14,1,.52,1.3,1,1,0,1,460,56,110,0,0),
 ('Round Sub','Bass','A nearly pure bottom with a little edge at the front.',2,[33,22,82,60],1.16,2,.16,1.02,1,1,0,3,3100,88,130,0,0),
 ('Rubber','Bass','A quick nasal sweep for syncopated disco lines.',4,[68,74,58,47],.99,1,.5,1.64,2,3,.34,1,1350,106,180,0,0),
 ('Dry Clav','Plucks','A crisp, woody stab with a fast mute.',4,[71,60,42,37],.99,2,.56,1.37,3,2,.33,.72,390,47,175,0,0),
 ('Felt','Plucks','A rounded mallet with the highs tucked away.',2,[39,27,56,77],1,1,.27,.54,1,1,0,3.3,650,42,170,0,0)]
bank += [
 ('Reed 200','Keys','Soft and woody at low velocity. Dig in for a nasal bark.',4,[65,67,48,57],.88,1,.48,1.34,2.001,2,.29,1.1,1680,198,590,.106,5.5),
 ('Reed Room','Keys','A darker vibrating reed with slow, deep tremolo.',4,[48,51,59,68],.92,1,.42,1.12,2.003,1,.25,1.55,1900,223,760,.17,4.6),
 ('Tape Piano','Keys','Grand piano hammer with a short, dry synthetic body.',3,[62,16,39,58],.56,1,0,.4,2,1,0,.55,1240,126,590,0,0),
 ('Felt Room','Keys','A softer hammer and longer body for held chords.',3,[42,9,65,75],.58,1,0,.35,2,1,0,2.3,1540,108,820,0,0)]
# Motion page. Rate spans 0.5 to 10.5 Hz. Depth is peak-to-trough.
for patch in bank:
    patch[4].extend([50,round(patch[-2]*200),round(((patch[-1] or 4.5)-.5)*10),0])

def constants(x):
    return ','.join(map(str,x))
def decay(ms):
    return 1-1/(44.1*ms)
def resources():
    tables=(root/'build/gen/kit_tables.h').read_text()
    samples=json.loads(re.search('const samples=(.*);',Path('../Tine.html').read_text())[1])
    if any(p[3]==3 for p in bank):
        samples.extend(json.loads(Path('piano.json').read_text()))
    h=['#ifdef __wasm__']
    for name in ['KIT_SINE','KIT_NOTE_INC']:
        values=re.search(name+r'\[\d+\] = (\{[^}]+\})',tables)[1]
        type_='short' if name=='KIT_SINE' else 'unsigned'
        h.append(f'static const {type_} {name}[]={values};')
    h+=['#else','#include "kit_tables.h"','#endif']
    h.append('static const float fit[][8]={')
    for s in samples:
        h.append('{'+constants(s['fit'])+'},')
    h.append('};\nstatic const signed char attacks[][1536]={')
    for s in samples:
        pcm=struct.unpack_from('<1536h',base64.b64decode(s['pcm']))
        h.append('{'+constants(max(-128,min(127,round(v/256))) for v in pcm)+'},')
    h.append('};')
    h.append('''typedef struct {
        unsigned char mode,dial[8];
        float gain,ratio,body,index,ring,mod,level,rise,fall,strike,fade,strike32,fade32;
    } Patch;
    static const Patch patches[]={''')
    for name,group,desc,mode,dials,g,r,b,i,p,m,l,rise,fall,strike,fade,trem,speed in bank:
        assert i*1.34+b<3 and max(r,p,m)<=3.1
        args=[g,r,b,i,p,m,l,1-decay(rise),1-decay(fall),decay(strike),decay(fade),
              decay(strike)**32,decay(fade)**32]
        h.append('{%d,{%s},%s},'%(mode,constants(dials),constants(args)))
    h.append('};\n#define BANK_SIZE %d'%len(bank))
    (out/'bank.h').write_text('\n'.join(h))
if __name__=='__main__':
    resources()
    obj=out/'keys.o'
    wasm=out/'keys.wasm'
    subprocess.run([os.environ.get('CLANG','clang'),'--target=wasm32','-O3','-ffreestanding','-ffp-contract=off','-nostdlib','-I',out,'-c','keys.c','-o',obj],check=True)
    subprocess.run([os.environ.get('WASM_LD','wasm-ld'),'--no-entry','--export=__heap_base','--initial-memory=262144',obj,'-o',wasm],check=True)
    code=base64.b64encode(wasm.read_bytes()).decode()
    phrases=Path('../../preset-workshop/phrases.js').read_text().split('function pattern(')[0]
    data=json.dumps([p[:5] for p in bank])
    js=phrases+Path('keys.js').read_text().replace('BANK_DATA',data).replace('WASM_DATA',code)
    Path('Keys.html').write_text(Path('layout.html').read_text().replace('/*KEYS*/',js))
