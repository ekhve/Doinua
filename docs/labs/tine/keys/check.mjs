// SPDX-License-Identifier: GPL-3.0-only
import {writeFileSync,mkdtempSync,rmSync,readFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {runInNewContext} from 'node:vm';
import {execFileSync} from 'node:child_process';
import assert from 'node:assert/strict';
const js=readFileSync('Keys.html','utf8').split('<script>')[1].split('// Browser controls')[0];
const {engine,sequence,bank}=runInNewContext(js+';({engine,sequence,bank})',{atob,WebAssembly});
const synth=engine(), sr=44100;
function play(blocks,fn){
  const audio=new Int16Array(blocks*32);
  for(let i=0;i<blocks;i++){fn?.();audio.set(synth.read(),i*32)}
  return audio;
}
const peak=x=>x.reduce((p,y)=>Math.max(p,Math.abs(y)),0);
let highest=0,longest=0;
for(const [i,[name,group]] of bank.entries()){
  synth.select(i);
  for(const key of [24,36,43,55,64,76,96]){
    for(const v of [45,100,127]){
      synth.note(key,v);
      const x=play(1250);
      assert(peak(x)>200,name);
      highest=Math.max(highest,peak(x));
      synth.note(key,0);
      let blocks=0;
      while(synth.active()&&blocks<13782){synth.read();blocks++}
      assert(!synth.active(),name);
      longest=Math.max(blocks,longest);
    }
  }
  for(const k of [48,55,58,63,48,65])synth.note(k,100);
  assert.equal(synth.active(),4);
  for(let k=0;k<8;k++)synth.control(k,100);
  highest=Math.max(highest,peak(play(1000)));
  for(const k of [48,55,58,63,65])synth.note(k,0);
  play(3200);
  assert(!synth.active());
  synth.select(i);
}
assert(highest<30000);
console.log(bank.length,'presets, peak',highest,'of 32768. Longest factory release',longest*32/sr,'seconds');
for(const [filename,indices,phrase,seconds] of [
  ['reed-piano',[12,13,14,15],'chords',7],['keys',[0,1,2,3,4,5],'chords',7],['bass',[6,7,8,9],'bass',6],['plucks',[10,11],'lead',6]]){
  const audio=new Int16Array(sr*seconds*indices.length);
  for(const [j,id] of indices.entries()){
    synth.select(id);
    const step=sequence(phrase,synth.note);
    const data=play(Math.floor(sr*seconds/32),step);
    const end=sr*480/({chords:84,bass:104,lead:92})[phrase];
    for(let i=0;i<data.length;i++)audio[j*sr*seconds+i]=data[i]*Math.min(1,Math.max(0,(end-i)/1600));
  }
  if(!process.argv.includes('--audio'))continue;
  const dir=mkdtempSync(tmpdir()+'/tine-');
  try {
    writeFileSync(dir+'/audio.raw',Buffer.from(audio.buffer));
    execFileSync('ffmpeg',['-loglevel','error','-y','-f','s16le','-ar','44100','-ac','1','-i',dir+'/audio.raw',
      '-metadata',filename==='reed-piano'?'comment=Salamander Grand Piano V2 strikes adapted from Alexander Holm https://github.com/Tonejs/audio/tree/master/salamander CC BY 3.0 https://creativecommons.org/licenses/by/3.0/':'comment=Mark II attacks adapted from tim.kahn (https://freesound.org/people/tim.kahn/packs/3957/) CC BY 4.0 https://creativecommons.org/licenses/by/4.0/',
      '-codec:a','libmp3lame','-b:a','160k',filename+'.mp3']);
  } finally {rmSync(dir,{recursive:true})}
}
