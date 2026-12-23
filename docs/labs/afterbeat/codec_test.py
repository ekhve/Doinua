# SPDX-License-Identifier: GPL-3.0-only
"""Compare the workshop stream against the kit's actual C encoder and decoder."""
from pathlib import Path
import tempfile
import subprocess

here=Path(__file__).resolve().parent
kit=here.parents[2]/'fm1kit'
source=(kit/'src/smp.c').read_text()
codec=source[source.index('static const int16_t IMA_STEP'):source.index('\n}',source.index('static int ima_encode('))+2]
with tempfile.TemporaryDirectory() as tmp:
    c=Path(tmp)/'reference.c'
    exe=Path(tmp)/'reference'
    c.write_text('#include "fm1kit.h"\n#include <stdio.h>\n'+codec+'''
int main(void) {
    kit_ima_t state={0};
    for(int i=0;i<65536;i++) {
        int nib=ima_encode(&state, ((i*13933)&65535)-32768);
        putchar(nib);
        putchar(state.pred & 255);
        putchar((state.pred >> 8) & 255);
    }
}
''')
    subprocess.run(['cc','-I',kit/'include',c,'-o',exe],check=True)
    js=(here/'Doinua.html').read_text().split('<script>')[1].split('// UI begins')[0]
    js+='''
const pcm=Float32Array.from({length:65536},(_,i)=>(((i*13933)&65535)-32768)/32768);
const {packed,preview}=encode(pcm,table);
const bytes=Buffer.alloc(pcm.length*3);
preview.forEach((v,i)=>{
    bytes[i*3]=(packed[i>>1]>>((i%2)*4))&15;
    bytes.writeInt16LE(v*32768,i*3+1);
});
process.stdout.write(bytes);
'''
    assert subprocess.check_output([exe])==subprocess.check_output(['node'],input=js.encode())
    print('PASS: 65536 encoded nibbles and decoded samples match fm1kit')
