// SPDX-License-Identifier: GPL-3.0-only
// Run from the repository with Node and ffmpeg. Only existing audition files
// are read. The listening page stores settings and scores, never the recordings.
import {readFileSync,writeFileSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import {strict as assert} from 'node:assert';
const here=path=>new URL(path,import.meta.url);
const read=path=>readFileSync(here(path),'utf8');
const core=read('Doinua.html').split('<script>')[1].split('// Browser controls')[0];
const {rankSounds,probeMono,matchScore,fingerprint,onset,engines,checked}=
  new Function(core+';return {rankSounds,probeMono,matchScore,fingerprint,onset,engines,checked}')();
const cases=['01-dub-plate','02-station-bass','03-acid-slide','06-fm-growl',
  '07-wobble-dub','08-sync-punch','09-grit-bass'];
// Isolated windows inside the 96 BPM bass audition in tools/audition/phrases.py.
// Stop before the next key. Hold lengths round to the nearest 32-sample block.
const keys=[[33,0,19404,20672],[45,27563,11466,13792],[36,55125,11466,13792]];
const fixtures=[];
const mean=s=>s.reduce((a,b)=>a+b)/s.length;
let hits=0;
for(const id of cases) {
  const file='bs2-'+id+'.ogg';
  const raw=execFileSync('ffmpeg',['-v','error','-i',fileURLToPath(here('../../audition/bs2/'+file)),
    '-ac','1','-ar','44100','-f','f32le','-'],{maxBuffer:4000000});
  const pcm=new Float32Array(raw.buffer,raw.byteOffset,raw.byteLength/4);
  const clips=keys.map(([,offset,length])=>pcm.slice(offset,offset+length));
  const targets=clips.map((x,i)=>fingerprint(x,keys[i][0]));
  const [note,,,hold]=keys[0];
  const {bank,ranked}=await rankSounds(clips[0].slice(onset(clips[0])),note,hold,()=>{},()=>{},()=>false);
  assert.equal(bank.length,engines.reduce((n,e)=>n+e.bank.length,0));
  function measure({patch}) {
    checked(patch);
    const scores=keys.map(([n,,length,h],i)=>{
      const x=probeMono(patch,n,h).subarray(0,length);
      return matchScore(targets[i],fingerprint(x,n));
    });
    return {patch,scores,average:mean(scores)};
  }
  // Keep different presets of the same engine in contention. Score all keys
  // with identical reference/render lengths, equally weighted by note.
  const shortlist=bank.slice(0,5).map(measure).sort((a,b)=>a.average-b.average);
  const factory=shortlist[0], tuned=measure(ranked[0]);
  const name=id.slice(3).replaceAll('-',' ');
  hits+=Number(bank[0].patch.name.toLowerCase()===name);
  console.log(file,bank[0].patch.name,'=>',factory.patch.name,factory.average.toFixed(2),'vs tuned',tuned.average.toFixed(2));
  assert.equal(factory.patch.engine,'Bass Something 2');
  assert.equal(factory.patch.name.toLowerCase(),name);
  assert.ok(Number.isFinite(tuned.average));
  assert.ok(ranked[0].score<=bank[0].score);
  fixtures.push({file,first:bank[0].patch.name,factory,tuned});
}
assert.ok(hits>=6);
if(process.argv.includes('--write')) {
  const page=read('bass-review.html').replace('/*STUDIO*/',()=>core)
    .replace('/*RESULTS*/',()=>JSON.stringify({keys,fixtures},(k,v)=>typeof v==='number'?+v.toFixed(4):v));
  writeFileSync(here('listening/Bass.html'),page);
}
