// SPDX-License-Identifier: GPL-3.0-only
// Run the exact offline bundle, including the embedded copy of Studio.
import {readFileSync} from 'node:fs';
import {strict as assert} from 'node:assert';
import {runInNewContext} from 'node:vm';
const html=readFileSync(new URL('Doinua.html',import.meta.url),'utf8');
const core=html.split('<script>')[1].split('// Browser controls')[0];
const {api,engines,base,checked,applyPatch,render,text,studio,sequencer,fingerprint,distance,detectNote,matchScore,probe}=runInNewContext(
  core+';({api,engines,base,checked,applyPatch,render,text,studio,sequencer,fingerprint,distance,detectNote,matchScore,probe})',{atob,TextDecoder});
assert.equal(engines.length,13);
let total=0;
for (const e of engines) {
  for (let p=0;p<e.bank.length;p++) {
    const patch=base(e,p);
    applyPatch(api,patch);
    for(const [page,label] of e.pages){
      api.draw(page);
      assert.equal(text(api.label(8)),label);
      assert.ok(text(api.label(0)),e.name+' '+label);
    }
    const sound=render(patch,60,false);
    assert.ok(sound.some(v=>Math.abs(v)>10),e.name+' '+e.bank[p]);
    total++;
  }
  const patch=base(e,0);
  const note=e.name==="Basic" ? 188 : 60; // Cm exposes mono versus poly.
  const original=render(patch,note,true);
  assert.ok(original.some(x=>Math.abs(x)>100),e.name);
  for(const [page] of e.pages){
    for(let k=0;k<4;k++) {
      patch.turns.push([page,k,1]);
    }
  }
  const {api:voice}=studio();
  applyPatch(voice,patch);
  const bytes=()=>{
    const size=voice.capture();
    assert.ok(size,e.name);
    return new Uint8Array(voice.memory.buffer,voice.payload(),size).slice();
  };
  const payload=bytes();
  voice.load(e.e,e.bank.length-1);
  assert.equal(voice.recall(),1);
  assert.deepEqual(bytes(),payload,e.name+' USER recall');
  for(const name of ['bass','chords','lead']) {
    const player=studio().api;
    applyPatch(player,base(e,0));
    const run=sequencer(player,name);
    assert.ok(run(44128,100).some(v=>v!==0),e.name+' '+name);
  }
  const edited=render(patch,note,false);
  const imported=render(JSON.parse(JSON.stringify(patch)),note,false);
  assert.deepEqual(imported,edited);
  assert.deepEqual(render(patch,note,true),original);
  for(const turns of [[[31,0,1]],[[0,-1,1]],[[0,0,9999]],[[0,null,0]]])
    assert.throws(()=>checked({...patch,turns}));
  assert.throws(()=>checked({...patch,version:'other'}));
  assert.notDeepEqual(edited,original,e.name);
  console.log(e.name,e.bank.length,'sounds,',e.pages.size,'pages');
}
console.log(total,'factory and INIT sounds');

assert.equal(fingerprint(new Float32Array(20)),null);
for(const midi of [24,36,45,57,60,69,82,96]) {
  const hz=440*2**((midi-69)/12);
  const sine=Float32Array.from({length:22050},(_,i)=>Math.sin(i*2*Math.PI*hz/44100));
  assert.equal(detectNote(sine,0),midi);
  assert.ok(matchScore(fingerprint(sine),fingerprint(sine.map(v=>v*0.25)))<0.0001);
}
assert.equal(detectNote(new Float32Array(20000),0),null);

// Adjacent upper partials can fall into the same broad band. Prefer a
// slightly detuned, quieter copy to an in-tune but different harmonic.
function tone(note,partial,cents=0,gain=1) {
  const hz=440*2**((note-69)/12+cents/1200);
  return Float32Array.from({length:32768},(_,i)=>{
    const phase=i*2*Math.PI*hz/44100;
    return gain*(Math.sin(phase)+0.75*Math.sin(partial*phase));
  });
}
for(const note of [24,33,45,57,60,69]) {
  for(const h of [8,14,16]) {
    const target=fingerprint(tone(note,h),note);
    const close=fingerprint(tone(note,h,14,0.25),note);
    const wrong=fingerprint(tone(note,h-1),note);
    assert.ok(target.partials.amplitudes[h]>0.55);
    assert.ok(matchScore(target,close)<matchScore(target,wrong),'note '+note+', harmonic '+h);
  }
}
assert.equal(fingerprint(tone(24,2).slice(0,2000),24).partials,null);
assert.ok(matchScore(fingerprint(tone(33,3),33),fingerprint(tone(33,3,0,0.25),33))<0.0001);
const brass=base(engines.find(e=>e.name==='Juno-106'),0);
const pcm=render(brass,60,false);
assert.notDeepEqual(probe(brass,60,11008),probe(brass,60,55136));
const x=new Float32Array(pcm.length/2+512);
for(let i=0;i<pcm.length/2;i++) x[i+512]=(pcm[2*i]+pcm[2*i+1])/131072;
const ref=fingerprint(x);
assert.ok(distance(ref,brass,60)<distance(ref,base(engines[0],0),60));
for(const name of ['bass','chords','lead']) {
  const notes=new Set();
  const run=sequencer({
    key(n,v) {
      if(v) { assert.ok(!notes.has(n)); notes.add(n); }
      else assert.ok(notes.delete(n));
    },
    memory:{buffer:new ArrayBuffer(8192)},
    block(n){assert.ok(n>0 && n%32===0);return 0}
  },name);
  for(let i=0;i<250;i++) run(2048,i<100?76:124);
}
console.log('Three loops, tempo changes, USER round trips and WAV similarity passed.');

// Exercise the firmware clock at 120 BPM. Sample just after each sixteenth.
{
  const {api:v}=studio();
  const patch=base(engines.find(e=>e.name==='Juno-106'),0);
  patch.arp=[1,0,3,1,2,0];
  patch.fx=[24,43,33,81,12,105,66];
  applyPatch(v,patch);
  v.bpm(120);
  const notes=[60,64,67];
  for(const n of notes) v.key(n,96);
  for(const n of notes) {
    v.block(n===60?1024:5504);
    assert.equal(v.sounding(),n);
  }
  for(const n of notes) v.key(n,0);
  assert.equal(v.sounding(),-1);
  assert.ok(v.capture());
  assert.deepEqual([...new Uint8Array(v.memory.buffer,v.payload()+1,7)],patch.fx);
  v.load(engines.find(e=>e.name==='Juno-106').e,1);
  assert.ok(v.recall());
  assert.deepEqual(patch.fx.map((_,i)=>v.fx(i)),patch.fx);
  assert.equal(v.arp(0),0);
  assert.notDeepEqual(render(patch,188,false,120),render(patch,188,false));
  assert.throws(()=>checked({...patch,fx:[128,...patch.fx.slice(1)]}));
  assert.throws(()=>checked({...patch,arp:[1,0,3,0,2,0]}));
  for(const [engine,preset] of [['FMini','PLUCK ARP'],['OberVave','SHADOW ARP']]) {
    const e=engines.find(x=>x.name===engine);
    applyPatch(v,base(e,e.bank.indexOf(preset)));
    assert.ok(v.arp(0) && v.arp(6));
    assert.equal(v.arp(4),5);
  }
  console.log('Factory ARPs, live note order, preview and USER effects passed.');
}

// Type 0 with running status, an ignored SysEx and drum, and one empty bar.
{
  const {readMidi,midiWindow}=runInNewContext(core+';({readMidi,midiWindow})',{atob,TextDecoder});
  function smf(track) {
    return Uint8Array.of(77,84,104,100,0,0,0,6,0,0,0,1,0,96,77,84,114,107,0,0,0,track.length,...track);
  }
  const sample=smf([0,240,2,1,247,0,153,36,110,131,0,144,60,90,24,60,0,0,255,47,0]);
  const {parts,bpm,ppq}=readMidi(sample);
  assert.equal(parts.length,1);
  assert.equal(bpm,120);
  const win=midiWindow(parts[0].notes,ppq,1);
  assert.equal(win.bar,1);
  assert.equal(JSON.stringify(win.events),'[[0,1,90,72]]');
  for(let i=0;i<sample.length;i++) assert.throws(()=>readMidi(sample.slice(0,i)));
  assert.throws(()=>readMidi(smf([0,60,90])),/status/);
  assert.throws(()=>readMidi(smf([0,153,36,110])),/pitched/);
  assert.throws(()=>readMidi(smf([128,128,128,128,0])),/length/);
  const notes=[[1,4],[2,24],[755,800],[768,800]].map(([tick,off])=>({tick,off,pitch:60,velocity:90}));
  const w=midiWindow(notes,96,0);
  assert.equal(JSON.stringify(w.events),'[[0,1,90,60],[31,1,90,60]]');
  assert.equal(w.clipped,1);
  assert.equal(w.merged,1);
  assert.equal(w.outside,1);
  console.log('MIDI parsing, grid, bounds and error cases passed.');
}
