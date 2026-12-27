# SPDX-License-Identifier: GPL-3.0-only
"""After building Studio, compile an isolated copy of Sound Edit for the offline lab."""
import os, shutil, subprocess, sys
from pathlib import Path
here = Path(__file__).resolve().parent
root = here.parents[2]
sys.path.insert(0,str(root))
from tools.build import PORTABLE
out = root/'build/preset-workshop'
out.mkdir(parents=True,exist_ok=True)
app = out/'companion'
shutil.copytree(root/'apps/companion',app,dirs_exist_ok=True)
def insert(file, needle, extra):
    p = app/file
    s = p.read_text()
    assert s.count(needle)==1
    p.write_text(s.replace(needle,needle+'\n    '+extra))
insert('soundfx.c','static void fx_dial(int cx, const char *label, const char *value, int percent, kit_color_t col)\n{','observe(cx,label,value,percent);')
insert('soundedit.c','kit_text(234, 7, page, KIT_FONT_XSMALL, KIT_ALIGN_RIGHT, color);','caption(8,page);')
(out/'stdint.h').write_text("""
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned uint32_t;
typedef unsigned uintptr_t;
typedef long long int64_t;
typedef unsigned long long uint64_t;
#define UINT16_MAX 65535u
#define UINT32_MAX 4294967295u
""")
(out/'string.h').write_text("""
void *memcpy(void *,const void *,unsigned);
void *memset(void *,int,unsigned);
""")
inc=[out,app,root/'fm1kit/include',root/'fm1kit/src',root/'build/gen',root/'build/companion/gen',root/'third_party/felucca-engines/src']
objects=[]
for source in [here/'lab.c',*(root/'fm1kit/src'/s for s in PORTABLE)]:
    obj=out/source.with_suffix('.o').name
    subprocess.run([os.environ.get('CLANG','clang'),'--target=wasm32','-DFM1_FEAT_VOCODER=1','-Oz','-ffreestanding','-nostdinc',
                    *(f'-I{i}' for i in inc),'-c',source,'-o',obj],check=True)
    objects.append(obj)
wasm=out/'editor.wasm'
subprocess.run([os.environ.get('WASM_LD','wasm-ld'),'--no-entry','--strip-all','-z','stack-size=262144',*objects,'-o',wasm],check=True)
subprocess.run([sys.executable,here/"pack.py"],check=True)
