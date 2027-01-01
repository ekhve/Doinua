#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Packs Izar's shapes (tools/ocarina/shapes.js) for the firmware: a shape is colour | kind << 6, its points, x y each.
Kinds: 0 painted with an outline, 1 painted, 2 a line, 3 a dot (x, y, r in 1/8 px; a soft glow when r > 60). 255 ends.

  python3 tools/ocarina/pack.py IN.json apps/companion/ocarina_art.h"""
import json, sys
d=json.load(open(sys.argv[1]))
h=lambda c:[int(x,16) for x in ((c[1]*2,c[2]*2,c[3]*2) if len(c)==4 else (c[1:3],c[3:5],c[5:7]))]
pal=[];INK='#46363a'
def ci(c,a=1):
    r=[round(x*a+y*(1-a)) for x,y in zip(h(c),(255,250,240))];r=tuple(((r[0]>>3)<<3,(r[1]>>2)<<2,(r[2]>>3)<<3))
    for i,p in enumerate(pal):
        if sum(abs(x-y) for x,y in zip(p,r))<10:return i
    pal.append(r);return len(pal)-1
ci(INK)
cl=lambda v:max(0,min(255,round(v)))
def enc(shapes,forest=0):
    o=[];n=0
    for s in shapes:
        p=s['pts'];t=s['t']
        xs=[q[0] for q in p];ys=[q[1] for q in p]
        if min(ys)>242 or max(xs)<0 or min(xs)>240:continue
        if t=='c':o+=[ci(s['col'])|192,round(p[0][0]),round(p[0][1]),max(5,round(s['r']*8))];n+=1;continue
        if t=='f':
            a=s['a'] if s.get('a',1)<.9 else 1
            if forest:a=min(1,a+.08)
            o+=[ci(s['col'],a)|(0 if s.get('o') not in(None,'#94a27c') else 64),len(p)]
        else:o+=[ci(s['col'])|128,len(p)]
        for q in p:o+=[cl(q[0]),cl(q[1])]
        n+=1
    return o+[255],n
I,P=d['idle'],d['play']
F=[]
lk=0
for s in d['forest']:
    p=s['pts'];w=max(q[0] for q in p)-min(q[0] for q in p);hh=max(q[1] for q in p)-min(q[1] for q in p)
    if s['t']=='f' and len(p)==4 and w<14 and hh<14:continue
    if s['t']=='l' and len(p)==2:
        lk+=1
        if lk%3 or p[0][1]<206:continue
    F.append(s)
import math
for x,y,dd,n in((20,236,1,26),(226,214,-1,28),(84,242,1,16)):
    for kk in(-1,0,1):
        tx,ty=x+dd*kk*16+dd*4,y-n+abs(kk)*7;L=math.hypot(tx-x,ty-y);a=math.atan2(ty-y,tx-x)
        pts=[[x+u*L*math.cos(a)-v*math.sin(a),y+u*L*math.sin(a)+v*math.cos(a)] for u,v in((0,0),(.35,-5),(.7,-4),(1,0),(.7,4),(.35,5))]
        F.append({'t':'f','col':'#3f8a58','a':1,'o':INK,'pts':pts})

def cheeks(l):   # the blush, a soft glow
    o=[]
    for s in l:
        if s['t']=='f' and s['col']=='#f0705e':
            q=s['pts'];o.append({'t':'c','col':'#f0705e','pts':[[sum(a[0] for a in q)/len(q),sum(a[1] for a in q)/len(q)]],'r':9})
        else:o.append(s)
    return o
B=cheeks(I[:46]);tot=0;out=''
L=[('FOREST',F,1),('BASE',B,0),('OPEN',I[46:],0),('SHUT',P[46:],0)]
L+=[('IDLE',d['held'][0],0),('PLAY',d['held'][1],0)]
for nm,l,f in L:
    b,n=enc(l,f);tot+=len(b);print(nm,n,len(b),end='; ');out+=f'static const uint8_t Z_{nm}[] = {{ {", ".join(map(str,b))} }};\n'
out+='#define Z_SKIN %d\nstatic const kit_color_t Z_PAL[] = { '+', '.join(f'KIT_RGB({a}, {b}, {c})' for a,b,c in pal)+' };\n'
out=out.replace('Z_SKIN %d','Z_SKIN '+str(ci('#e8b083')))
print(len(pal),'colours; one set',tot+2*len(pal));assert len(pal)<63
import textwrap
out='\n'.join('\n'.join(textwrap.wrap(l,118,subsequent_indent='    ',break_long_words=False)) for l in out.split('\n'))
open(sys.argv[2],'w').write('/* SPDX-License-Identifier: GPL-3.0-only */\n/* Made by tools/ocarina/pack.py: do not edit. Izar and her forest, our own drawing (D-504). */\n'+out)
