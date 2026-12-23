// SPDX-License-Identifier: GPL-3.0-only
const fs=require('fs'), assert=require('node:assert/strict');
const script=fs.readFileSync(__dirname+'/Doinua.html','utf8').split('<script>')[1].split('// UI begins')[0];
const {score,table,smooth,notesOf,movement,render,pack,wav,grooves,tick,optionsFor,encode}=Function(script+';return {score,table,smooth,notesOf,movement,render,pack,wav,grooves,tick,optionsFor,encode}')();
const cost=rows=>rows.reduce((total,row,i)=>total+movement(row,rows[(i+1)%rows.length]),0);
let improved=0;
for(const r of score) for(const mode of ['major','minor']) for(let key=0;key<12;key++){
  const chords=r[mode].steps.map(c=>({...c,root:(c.root+key)%12}));
  const plain=chords.map(notesOf),voiced=smooth(chords);
  const pc=chord=>chord.map(n=>n%12).sort();
  voiced.forEach((row,i)=>assert.deepEqual(pc(row),pc(plain[i])));
  assert(cost(voiced)<=cost(plain));
  if(cost(voiced)<cost(plain)) improved++;
}
console.log('Reduced movement in',improved,'of 2928 loops');
assert.equal(tick(4,0,-8),21);
assert.equal(tick(3,1,2),21);
assert.equal(optionsFor(0,false,[60,64,67,71])[0].root,0);
const samples=new Float32Array([0,.1,.2,-.4,.5,.75]);
const result=pack([{id:0,start:0,end:4},{id:0,start:2,end:6}],[samples],table);
assert.equal(result.packed.length,3);
assert.deepEqual(result.map,[[0,4],[2,6]]);
assert.throws(()=>pack([{id:0,start:0,end:155649}],[new Float32Array(155649)],table));
assert.equal(encode(new Float32Array([1,-1]),table).packed[0],247);
const chords=score.at(-2).major.steps.map(c=>({...c,root:(c.root+4)%12}));
for(const style of Object.keys(grooves)) for(const smooth of [false,true]) {
  const state={style,smooth,chords,bpm:100,controls:[50,28,58,66],offsets:{},melody:chords.map(()=>[])};
  const pcm=render(state,'mix',false);
  assert(pcm.every(x=>Number.isFinite(x)&&Math.abs(x)<.85)&&pcm.some(x=>x>.2));
  if(process.argv[2]) fs.writeFileSync(process.argv[2]+'/'+style.replace(' ','-')+(smooth?'-smooth':'-root')+'.wav',wav(pcm));
}
console.log('PASS: harmony, offsets, kit packing, eight audio renders');
