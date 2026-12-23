// SPDX-License-Identifier: GPL-3.0-only
// Portable audition model. No browser APIs, so listening examples run the same code.
const rate = 22050, capacity = 19 * 4096;
const clamp = (x,lo,hi) => Math.min(hi,Math.max(lo,x));
const pitch = 'C C# D D# E F F# G G# A A# B'.split(' ');
const nameOf = n => pitch[n%12] + (Math.floor(n/12)-1);
const notesOf = chord => chord.intervals.map(i => 48+chord.root+i);

// Each candidate is a cyclic inversion. Keep the root in the separate bass part.
function inversions(chord) {
  const notes = notesOf(chord), options = [notes.slice()];
  for (let k=0;k<notes.length;k++) {
    for (const shift of [-24,-12,0,12]) {
      const row = notes.map(x=>x+shift);
      if (row[0]>=48 && row.at(-1)<=81 && !options.some(o=>o.join()==row.join())) options.push(row);
    }
    let n=notes.shift()+12;
    while(n<=notes.at(-1)) n+=12;
    notes.push(n);
  }
  return options;
}
function movement(a,b) {
  // Ordered matching. An added or released voice costs five semitones.
  let row = Array.from({length:b.length+1},(_,i)=>5*i);
  for(const x of a) {
    const next=[row[0]+5];
    b.forEach((y,j)=>next.push(Math.min(row[j]+Math.abs(x-y),row[j+1]+5,next[j]+5)));
    row=next;
  }
  return row.at(-1);
}
function smooth(chords) {
  // Anchor the first chord for a fair comparison and include the return to bar one.
  const first=notesOf(chords[0]);
  let states=[{cost:0,path:[first]}];
  for(const chord of chords.slice(1)) {
    states=inversions(chord).map(row=>states.map(s=>({
      cost:s.cost+movement(s.path.at(-1),row),path:s.path.concat([row])
    })).sort((a,b)=>a.cost-b.cost)[0]);
  }
  for(const s of states) s.cost+=movement(s.path.at(-1),first);
  return states.sort((a,b)=>a.cost-b.cost)[0].path;
}
function optionsFor(key,minor,melody) {
  const scale=minor?[0,2,3,5,7,8,10]:[0,2,4,5,7,9,11];
  const degree=i=>scale[i%7]+12*Math.floor(i/7);
  const candidates=scale.map((r,i)=>{
    const intervals=[0,2,4,6].map(d=>degree(i+d)-r);
    const root=(r+key)%12;
    const sym=intervals[2]===6?'m7b5':intervals[1]===3?'m7':intervals[3]===11?'maj7':'7';
    return {root,intervals,sym};
  });
  return candidates.map(c=>{
    const score=melody.reduce((s,n,i)=>{
      if(n===null) return s;
      const d=(n-c.root+12)%12;
      return s+(i===0?2:1)*(c.intervals.includes(d)?4:[1,6].includes(d)?-3:0);
    },0);
    return {...c,score};
  }).sort((a,b)=>b.score-a.score);
}
// Steps use six ticks each. Bass tuples specify step, semitones and length in steps.
const grooves={
  'Mirror ball':{kick:[0,4,8,12],snare:[4,12],hat:[2,6,10,14],stab:[0,3,6,10,14],bass:[[0,0,2],[3,12,1],[6,7,2],[8,0,2],[11,12,1],[14,7,1]],swing:0},
  'Soft funk':{kick:[0,7,10],snare:[4,12],hat:[0,2,4,6,8,10,12,14],stab:[0,7,11],bass:[[0,0,5],[7,7,1],[10,0,3],[14,12,1]],swing:0.4},
  'Loose pocket':{kick:[0,6,9,15],snare:[4,12],hat:[0,2,5,6,8,10,13,14],stab:[0,6,13],bass:[[0,0,4],[6,0,2],[9,7,3],[15,12,1]],swing:1.6},
  'West coast':{kick:[0,3,8,11],snare:[4,12],hat:[0,2,4,6,8,10,12,14,15],stab:[2,6,10,14],bass:[[0,0,3],[3,7,3],[8,12,2],[11,0,3],[15,7,1]],swing:0.85}
};
function tick(step,swing,nudge=0) {
  return step*6+(step%2?swing:0)+clamp(nudge,-3,3);
}
const hz=n=>440*2**((n-69)/12);
function render(state,part='mix',tail=true) {
  const {chords,bpm,style,melody,offsets,controls}=state;
  const [cut,res,punch,color]=controls.map(x=>x/100);
  const rows=state.smooth?smooth(chords):chords.map(notesOf);
  const g=grooves[style], seconds=60/bpm/24;
  const size=Math.round(chords.length*96*seconds*rate);
  const out=new Float32Array(size+(tail?Math.round(rate*.65):0));
  // Resonant two-pole low-pass for the pitched voices.
  const omega=2*Math.PI*180*40**cut/rate;
  const cos=Math.cos(omega), alpha=Math.sin(omega)/(2*(.68+res*3.1));
  const b0=(1-cos)/2/(1+alpha), a1=-2*cos/(1+alpha), a2=(1-alpha)/(1+alpha);
  let seed=783;
  function play(lane,start,duration,n,level,slide=0) {
    if(part!=='mix' && part!==lane) return;
    const pos=Math.round(start*seconds*rate);
    const drum=['kick','hat','snare'].includes(lane);
    const decay=lane==='hat'?.045:lane==='kick'?.17:.12;
    const len=drum?decay*4:duration*seconds+.14;
    const tau=Math.PI*2;
    let phase=0,previous=0,z1=0,z2=0;
    for(let i=0;i<Math.round(rate*len);i++) {
      const t=i/rate;
      let v;
      if(drum) {
        seed=(Math.imul(seed,1664525)+1013904223)>>>0;
        const noise=seed/2147483648-1;
        const hiss=noise-previous*color;
        previous=noise;
        v=lane==='kick'?Math.sin(tau*(49*t+(1+3*punch)*(1-Math.exp(-t*36)))) :
          lane==='snare'?hiss*.64+.4*Math.sin(tau*184*t):hiss;
        v*=Math.exp(-t/decay);
      } else {
        phase+=tau*hz(n+slide*Math.exp(-t*36))/rate;
        const raw=Math.sin(phase)+.28*Math.sin(phase*2+.38*Math.sin(phase*3)*Math.exp(-5*t))+.09*Math.sin(phase*4);
        const tone=b0*raw+z1;
        z1=2*b0*raw-a1*tone+z2;
        z2=b0*raw-a2*tone;
        v=tone*Math.min(1,t*185)*Math.exp(-t*(lane==='keys'?2:1.2))
          *Math.exp(-Math.max(0,t-duration*seconds)*38);
      }
      // An early first hit wraps into the previous bar. Keep releases on loop boundaries.
      const at=pos+i;
      const index=at<0?at+size:tail?at:at%size;
      if(index<out.length) out[index]+=v*level;
    }
  }
  chords.forEach((c,bar)=>{
    const at=bar*96;
    for(const lane of ['kick','snare','hat']) for(const step of g[lane]) {
      const accent=lane==='kick'?.32:lane==='snare'?.17:step%4===2?.073:.042;
      play(lane,at+tick(step,g.swing,offsets[lane+step]),0,0,accent);
    }
    for(const step of g.stab) rows[bar].forEach((n,j)=>
      play('keys',at+tick(step,g.swing)+j*.17,style==='Soft funk'?20:8,n,.22/Math.sqrt(rows[bar].length)));
    for(const [step,interval,len] of g.bass)
      play('bass',at+tick(step,g.swing),len*6-1,36+c.root+interval,.20,style==='West coast'&&step===8?-5:0);
    melody[bar].forEach((n,j)=>{if(n!==null) play('lead',at+j*24,16,n,.135)});
  });
  return out.map(x=>Math.tanh(x)*.84);
}

// Same continuous IMA predictor, index and nibble order as fm1kit/src/smp.c.
function encode(pcm,table) {
  const packed=new Uint8Array(Math.ceil(pcm.length/2)), preview=new Float32Array(pcm.length);
  let pred=0,index=0;
  pcm.forEach((v,i)=>{
    const step=table[index],diff=clamp(Math.round(v*32768),-32768,32767)-pred;
    let nib=diff<0?8:0,rest=Math.abs(diff),d=step>>3;
    for(let b=0;b<3;b++) if(rest>=(step>>b)) {
      nib|=4>>b;
      rest-=step>>b;
      d+=step>>b;
    }
    pred=clamp(pred+(diff<0?-d:d),-32768,32767);
    index=clamp(index+[-1,-1,-1,-1,2,4,6,8][nib&7],0,88);
    packed[i>>1]|=nib<<((i%2)*4);
    preview[i]=pred/32768;
  });
  return {packed,preview};
}
function pack(slots,sources,table) {
  const groups=new Map();
  // A set of chops shares the same source span. Unused ends are trimmed once.
  for(const s of slots) if(s) {
    if(!sources[s.id]||!Number.isInteger(s.start)||!Number.isInteger(s.end)||
       s.start<0||s.start>=s.end||s.end>sources[s.id].length) throw Error('Invalid slice');
    const g=groups.get(s.id)||{start:s.start,end:s.end};
    g.start=Math.min(s.start,g.start);
    g.end=Math.max(s.end,g.end);
    groups.set(s.id,g);
  }
  let size=0;
  for(const g of groups.values()) {g.offset=size-g.start;size+=g.end-g.start}
  if(size>capacity*2) throw Error('Over budget by '+Math.ceil((size-capacity*2)/2)+' bytes. Shorten the take.');
  const pcm=new Float32Array(size);
  for(const [id,g] of groups) pcm.set(sources[id].subarray(g.start,g.end),g.offset+g.start);
  const map=slots.map(s=>s&&[s.start+groups.get(s.id).offset,s.end+groups.get(s.id).offset]);
  return {...encode(pcm,table),map};
}
function wav(pcm) {
  const bytes=new Uint8Array(44+2*pcm.length), view=new DataView(bytes.buffer);
  const put=(offset,str)=>[...str].forEach((c,i)=>bytes[offset+i]=c.charCodeAt(0));
  put(0,'RIFF'); put(8,'WAVEfmt '); put(36,'data');
  for(const [i,n] of [[4,bytes.length-8],[16,16],[24,rate],[28,rate*2],[40,bytes.length-44]]) view.setUint32(i,n,true);
  for(const [i,n] of [[20,1],[22,1],[32,2],[34,16]]) view.setUint16(i,n,true);
  pcm.forEach((x,i)=>view.setInt16(44+2*i,clamp(Math.round(x*32768),-32768,32767),true));
  return bytes;
}
