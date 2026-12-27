// SPDX-License-Identifier: GPL-3.0-only
// Optional listening examples rendered by the very same editor.
import {readFileSync,writeFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';
const html=readFileSync(new URL('Doinua.html',import.meta.url),'utf8');
const core=html.split('<script>')[1].split('// Browser controls')[0];
const {studio,engines,base,applyPatch,sequencer}=runInNewContext(
  core+';({studio,engines,base,applyPatch,sequencer})',{atob,TextDecoder});
for(const [id,name] of [['bass','Bass Something 2'],['chords','Juno-106'],['lead','FMini']]) {
  const {api}=studio();
  const patch=base(engines.find(e=>e.name===name),0);
  applyPatch(api,patch);
  api.bpm(100);
  const generate=sequencer(api,id);
  const n=44100*8*60/100;
  const wav=Buffer.alloc(44+4*n);
  wav.write('RIFF');
  wav.writeUInt32LE(wav.length-8,4);
  wav.write('WAVEfmt ',8);
  wav.writeUInt32LE(16,16);
  wav.writeUInt16LE(1,20);
  wav.writeUInt16LE(2,22);
  wav.writeUInt32LE(44100,24);
  wav.writeUInt32LE(44100*4,28);
  wav.writeUInt16LE(4,32);
  wav.writeUInt16LE(16,34);
  wav.write('data',36);
  wav.writeUInt32LE(4*n,40);
  for(let i=0;i<n;i+=2048) {
    const raw=generate(2048,100);
    for(let j=0;j<2048 && i+j<n;j++) {
      const gain=0.5*Math.min(1,(n-i-j-1)/1200);
      for(let c=0;c<2;c++) wav.writeInt16LE(raw[2*j+c]*gain,44+4*(i+j)+2*c);
    }
  }
  writeFileSync(new URL(id+'.wav',import.meta.url),wav);
  console.log(name,patch.name);
}
