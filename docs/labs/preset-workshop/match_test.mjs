// SPDX-License-Identifier: GPL-3.0-only
// Exercise the exact workshop bundle. --write also builds the listening review
// from synthetic signals. No input files or uploaded recordings are accepted.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
import {strict as assert} from 'node:assert';
import {runInNewContext} from 'node:vm';
const html=readFileSync(new URL('Doinua.html',import.meta.url),'utf8');
const core=html.split('<script>')[1].split('// Browser controls')[0];
const {examples,exampleAudio,onset,rankSounds,detectNote,probeMono,engines,checked}=runInNewContext(
  core+';({examples,exampleAudio,onset,rankSounds,detectNote,probeMono,engines,checked})',
  {Math,atob,TextDecoder,Float32Array,Float64Array,Int16Array});
const out=new URL('listening/',import.meta.url);
const write=process.argv.includes('--write');
if(write) mkdirSync(out,{recursive:true});
function save(name,data) {
  if(write) writeFileSync(new URL(name,out),data);
}
function wav(clips) {
  const gap=17640;
  const count=clips.reduce((n,x)=>n+x.length,0)+gap*(clips.length-1);
  const bytes=Buffer.alloc(44+2*count);
  bytes.write('RIFF');
  bytes.writeUInt32LE(bytes.length-8,4);
  bytes.write('WAVEfmt ',8);
  bytes.writeUInt32LE(16,16);
  bytes.writeUInt16LE(1,20);
  bytes.writeUInt16LE(1,22);
  bytes.writeUInt32LE(44100,24);
  bytes.writeUInt32LE(88200,28);
  bytes.writeUInt16LE(2,32);
  bytes.writeUInt16LE(16,34);
  bytes.write('data',36);
  bytes.writeUInt32LE(2*count,40);
  let pos=0;
  for(const x of clips) {
    let peak=0;
    for(const v of x) peak=Math.max(peak,Math.abs(v));
    assert.ok(peak>0.00001);
    for(let i=0;i<x.length;i++)
      bytes.writeInt16LE(Math.round(18000*x[i]/peak*Math.min(1,(x.length-1-i)/220)),44+2*pos++);
    pos+=gap;
  }
  return bytes;
}
const pitch=x=>detectNote(x,onset(x));
const limits={brass:0.1,bass:1.9,tine:3.8,reed:2.8};
const rows=[];
for(const e of examples) {
  const {id,note,hold}=e;
  const x=exampleAudio(e);
  const {bank,ranked}=await rankSounds(x.slice(onset(x)),note,hold,()=>{},()=>{},()=>false);
  assert.equal(bank.length,engines.reduce((n,s)=>n+s.bank.length,0));
  assert.equal(ranked.length,engines.length);
  for(const [i,r] of ranked.entries()) {
    assert.ok(Number.isFinite(r.score) && r.score<=r.initial);
    assert.ok(!i || ranked[i-1].score<=r.score);
    checked(JSON.parse(JSON.stringify(r.patch)));
  }
  const best=ranked[0];
  console.log(id,bank.length,bank[0].score.toFixed(3),'->',best.score.toFixed(3),best.e.name,best.patch.name);
  assert.ok(best.score<limits[id],id+' matching regression');
  if(id==='brass') {
    assert.equal(best.patch.name,'Brass');
    assert.equal(best.e.name,'Juno-106');
  } else assert.ok(best.score<bank[0].score);
  const notes=[note-(id==='bass'?7:12),note,note+12];
  const clips=[];
  for(const n of notes) {
    const a=exampleAudio(e,n), b=probeMono(best.patch,n,hold);
    const expected=pitch(a);
    assert.ok(expected!==null && pitch(b)===expected,id+' pitch at MIDI key '+n);
    clips.push(a,b);
  }
  save(id+'-range.wav',wav(clips));
  save(id+'-choices.wav',wav([x,...ranked.slice(0,3).map(r=>probeMono(r.patch,note,hold))]));
  save(id+'.json',JSON.stringify(best.patch,null,2)+'\n');
  const label=r=>r.e.name+' / '+r.patch.name;
  const lines=['# '+e.name,'','MIDI key '+note+' · detected MIDI pitch '+pitch(x)+' · '+Math.round(hold/44.1)+' ms hold.',
    '','## Engine finalists','','Lower scores mean closer matches. Only the leading candidates get parameter adjustments.',
    '','| Place | Sound | Before | After |','|---|---|---|---|',
    ...ranked.map((r,i)=>'| '+(i+1)+' | '+label(r)+' | '+r.initial.toFixed(3)+' | '+r.score.toFixed(3)+' |'),
    '','## All starting sounds','','| Place | Sound | Distance |','|---|---|---|',
    ...bank.map((r,i)=>'| '+(i+1)+' | '+label(r)+' | '+(Number.isFinite(r.score)?r.score.toFixed(3):'Silent')+' |')];
  save(id+'.md',lines.join('\n')+'\n');
  rows.push('| '+e.name+' | [Listen]('+id+'-choices.wav) | [Listen]('+id+'-range.wav) | [Ranking]('+id+'.md) | [Patch]('+id+'.json) |');
}
save('README.md',`# Sound match listening test

Start with **Choices**. Each file plays the reference once, then three candidates in rank order, with short silences. Note your favourite by ear before opening the ranking. “None” is a useful result.

**Range** plays three pairs, low to high. Each pair is the synthetic reference followed by the top match at the same key. All clips are peak-normalized. Use headphones for the bass. Import a patch into the [workshop](https://ekhve.github.io/Doinua/presets/) to play it. The comparison bypasses ARP.

| Reference | Choices | Range | Scores | Winner |
|---|---|---|---|---|
${rows.join('\n')}

- **Brass** checks whether the workshop can recover a factory sound after gain reduction, silence and noise.
- **Bass** starts with Grit Bass and changes cutoff, resonance and decay. Listen for the length of the initial punch.
- **Tine** uses independent FM synthesis. Listen for the metallic strike fading into a softer body.
- **Reeds** uses two independently synthesized harmonic stacks 12 cents apart. Listen for shimmer and the short release.

These are generated tests. A small score means a closer fit to the measured features and is not a listening verdict. A poor result could be due to the ranking, the limited knob search or the sound engine itself.
`);
