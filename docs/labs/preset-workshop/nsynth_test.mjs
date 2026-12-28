// SPDX-License-Identifier: GPL-3.0-only
// Input is a local copy of the Google NSynth test split, separate from Git.
// Writes only patch parameters, aggregate distances, and sample identifiers.
import {readFileSync,writeFileSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {join} from 'node:path';
import {strict as assert} from 'node:assert';
const here=p=>new URL(p,import.meta.url);
const read=p=>readFileSync(here(p),'utf8');
const core=read('Doinua.html').split('<script>')[1].split('// Browser controls')[0]+read('nsynth.js');
const {rankSounds,nsNote,fingerprint,matchScore,onset,engines,checked}=
  new Function(core+';return {rankSounds,nsNote,fingerprint,matchScore,onset,engines,checked}')();
const cases=[
  ['bass_electronic_025','Electronic bass',[40,47,52]],
  ['bass_synthetic_009','Bright distorted bass',[36,42,54]],
  ['bass_synthetic_068','Dark synth bass',[40,45,48]],
  ['keyboard_electronic_001','Electronic keyboard',[52,57,65]],
  ['guitar_acoustic_010','Acoustic guitar',[50,60,69]],
  ['reed_acoustic_018','Acoustic reed',[55,61,66]]
];
const fixtures=[];
const measure=(target,patch,note)=>matchScore(target,fingerprint(nsNote(patch,note,false),target.root??note));
for(const [id,name,notes] of cases) {
  const files=notes.map(n=>id+'-'+String(n).padStart(3,'0')+'-100.wav');
  const clips=files.map(file=>{
    const pcm=execFileSync('ffmpeg',['-v','error','-i',join(process.argv[2],file),'-ac','1','-ar','44100','-f','f32le','-']);
    const x=new Float32Array(pcm.buffer,pcm.byteOffset,pcm.byteLength/4);
    assert.equal(x.length,176400);
    return x.slice(onset(x),onset(x)+65536);
  });
  const {bank,ranked}=await rankSounds(clips[1],notes[1],132288,()=>{},()=>{},()=>false,measure);
  assert.equal(bank.length,engines.reduce((n,e)=>n+e.bank.length,0));
  const result={id,name,files,notes};
  for(const [kind,row] of [['factory',bank[0]],['tuned',ranked[0]]]) {
    const {patch,score}=row;
    patch.arp=[0,0,3,1,2,0];  // Reopen as the same single note in the workshop.
    checked(patch);
    const scores=notes.map((n,i)=>i===1?score:measure(fingerprint(clips[i],n),patch,n));
    assert.ok(scores.every(Number.isFinite));
    result[kind]={patch,scores};
    console.log(id,kind,patch.engine,patch.name,scores.map(x=>+x.toFixed(2)));
  }
  assert.ok(result.tuned.scores[1]<=result.factory.scores[1]);
  fixtures.push(result);
}
if(process.argv.includes('--write')) {
  const page=read('nsynth-review.html').replace('/*STUDIO*/',()=>core)
    .replace('/*RESULTS*/',()=>JSON.stringify(fixtures,(k,v)=>typeof v==='number'?+v.toFixed(4):v));
  writeFileSync(here('listening/NSynth.html'),page);
}
