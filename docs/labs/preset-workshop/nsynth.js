// SPDX-License-Identifier: GPL-3.0-only
// NSynth notes last four seconds with key-up at three seconds. Render only
// the first 65536 frames during the search, then play the entire audition.
function nsNote(patch,note,full=true) {
  const {api:v}=studio();
  applyPatch(v,patch);
  v.configure(0,0,3,1,2,0);
  const x=new Float32Array(full?176400:65536);
  v.key(note,100);
  const release=132288; // nearest 32-frame synth block
  for(let i=0;i<x.length;) {
    if(i===release) v.key(note,0);
    const count=Math.min(65536,i<release?release-i:x.length-i,x.length-i);
    const data=new Int16Array(v.memory.buffer,v.block(Math.ceil(count/32)*32),2*count);
    for(let j=0;j<count;j++) x[i+j]=(data[2*j]+data[2*j+1])/65536;
    i+=count;
  }
  return x;
}
