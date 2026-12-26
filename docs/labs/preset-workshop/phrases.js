// SPDX-License-Identifier: GPL-3.0-only
// Original two-bar sketches. Positions and gates are in sixteenths.
const phrases = {
  bass: [
    [0,3,111,36],[4,1,69,48],[6,2,100,43],[9,1,78,39],[11,3,105,41],[15,1,72,43],
    [16,3,108,32],[20,1,80,44],[22,2,92,39],[25,2,97,34],[28,1,78,41],[30,1,87,35]
  ],
  chords: [
    [0,6,90,48,55,58,63],[7,1,61,55,58,63],[8,6,88,41,53,57,63],
    [16,7,92,44,55,60,63],[24,4,87,46,53,60,62],[30,1,70,53,60,62]
  ],
  lead: [
    [0,2,95,67],[3,1,70,70],[5,4,106,75],[10,2,91,74],[13,1,81,72],[15,2,85,67],
    [18,1,77,63],[20,3,98,68],[24,2,86,65],[27,1,74,67],[29,2,100,70]
  ]
};
function pattern(name) {
  const events=Array.from({length:32},()=>[]);
  for(const [at,len,velocity,...notes] of phrases[name]) {
    for(const n of notes) {
      events[at].push([n,velocity]);
      events[(at+len)%32].unshift([n,0]);
    }
  }
  return events;
}
// Never round a beat independently. Carry the fractional block into the next step.
function sequencer(voice,name) {
  const events=pattern(name);
  let step=0, remaining=0;
  return (frames,bpm)=>{
    const out=new Int16Array(frames*2);
    for(let offset=0;offset<frames;) {
      if(remaining<16) {
        for(const [note,velocity] of events[step]) voice.key(note,velocity);
        step=(step+1)%events.length;
        remaining+=44100*15/bpm;
      }
      const n=Math.min(frames-offset,Math.round(remaining/32)*32);
      out.set(new Int16Array(voice.memory.buffer,voice.block(n),2*n),offset*2);
      remaining-=n;
      offset+=n;
    }
    return out;
  };
}
