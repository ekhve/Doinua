// SPDX-License-Identifier: GPL-3.0-only
// Loudness-independent fingerprint of one note, at the engine rate (44100 Hz).
// Adapt tools/match_sound.py (#170) to a smaller browser frame budget.
// Reuse trigonometry across the hundreds of renders in a search.
const fftTables=new Map();
function powerSpectrum(x,start,N) {
  if(!fftTables.has(N)) {
    const table=f=>Float64Array.from({length:N},(_,i)=>f(i));
    fftTables.set(N,{window:table(i=>0.5-0.5*Math.cos(2*Math.PI*i/(N-1))),
      cos:table(i=>Math.cos(2*Math.PI*i/N)),sin:table(i=>-Math.sin(2*Math.PI*i/N))});
  }
  const {window,cos,sin}=fftTables.get(N);
  const re=new Float64Array(N), im=new Float64Array(N);
  for(let i=0,j=0;i<N;i++) {
    re[j]=(x[start+i]||0)*window[i];
    let bit=N>>1;
    while(j&bit) { j^=bit; bit>>=1; }
    j|=bit;
  }
  for(let width=2;width<=N;width*=2) {
    const half=width/2;
    for(let k=0;k<half;k++) {
      const c=cos[k*N/width], s=sin[k*N/width];
      for(let i=k;i<N;i+=width) {
        const j=i+half, a=re[j]*c-im[j]*s, b=re[j]*s+im[j]*c;
        re[j]=re[i]-a; im[j]=im[i]-b;
        re[i]+=a; im[i]+=b;
      }
    }
  }
  const power=new Float64Array(N/2+1);
  for(let i=0;i<power.length;i++) {
    power[i]=re[i]*re[i]+im[i]*im[i];
  }
  return power;
}
function spectrum(x,start) {
  const power=powerSpectrum(x,start,2048);
  const total=power.reduce((sum,p)=>sum+p,0);
  const db=v=>10*Math.log10(v+1e-12);
  const bands=[db(total)];
  for(let i=0;i<40;i++) {
    let sum=0;
    for(let j=edges[i];j<Math.max(edges[i]+1,edges[i+1]);j++) sum+=power[j];
    bands.push(db(sum));
  }
  return bands;
}
const edges=Array.from({length:41},(_,i)=>Math.ceil(40*400**(i/40)*2048/44100));
function onset(x) {
  let peak=0,start=0;
  for(const sample of x) peak=Math.max(peak,Math.abs(sample));
  if(!Number.isFinite(peak)||peak<0.00001) return -1;
  while(Math.abs(x[start])<peak*0.01) start++;
  return Math.max(0,start-64);
}

// YIN difference minima from several short windows. Keep manual pitch selection
// for noisy attacks, octave ambiguity and recordings without a stable pitch.
function detectNote(x,start) {
  const votes=[];
  const maxLag=1360;
  for(const offset of [1024,5120,12288]) {
    const pos=start+offset;
    if(pos+2048+maxLag>x.length) break;
    const d=new Float64Array(maxLag+1);
    let sum=0;
    for(let lag=1;lag<=maxLag;lag++) {
      let diff=0;
      for(let j=pos;j<pos+2048;j+=2) diff+=(x[j]-x[j+lag])**2;
      sum+=diff;
      d[lag]=sum ? diff*lag/sum : 1;
    }
    for(let i=20;i<maxLag;i++) {
      if(d[i]>=0.18 || d[i]>d[i-1] || d[i]>=d[i+1]) continue;
      const lag=i+0.5*(d[i-1]-d[i+1])/(d[i-1]+d[i+1]-2*d[i]);
      const note=Math.round(69+12*Math.log2(44100/lag/440));
      if(note>=24 && note<=96) votes.push(note);
      break;
    }
  }
  return votes.find(n=>votes.filter(v=>v===n).length>=2) ?? null;
}
// Resolve adjacent partials even at C1. Pool power from the attack and
// sustain so quiet tails don't dominate. The short frames still track timing.
function partials(x,start,note) {
  const hz=440*2**((note-69)/12);
  const N=hz<65?8192:hz<130?4096:2048;
  const step=hz*N/44100;
  const count=Math.min(16,Math.floor(16000/hz));
  const energy=new Float64Array(count+1);
  let total=0, moment=0;
  for(const offset of [0,8192,20480]) {
    if(start+offset+N>x.length) break;
    const power=powerSpectrum(x,start+offset,N);
    for(let i=1;i*44100/N<=16000;i++) {
      const h=Math.round(i/step);
      // Tolerate small tuning offsets without counting a bin twice.
      const width=Math.min(step*0.44,1.5+h*step*0.018);
      const harmonic=h>=1 && h<=count && Math.abs(i-h*step)<=width;
      energy[harmonic?h:0]+=power[i];
      total+=power[i];
      moment+=power[i]*i;
    }
  }
  if(!total) return null;
  return {amplitudes:energy.map(p=>Math.sqrt(p/total)),centroid:moment/total*44100/N};
}
// Short windows separate the initial click from the body of the note.
// Pool bins so a slightly detuned partial can move without dominating the score.
function attackProfile(x,start) {
  const bands=[];
  for(let offset=0;offset<4096;offset+=256) {
    const power=powerSpectrum(x,start+offset,512);
    for(const [lo,hi] of [[1,4],[4,12],[12,32],[32,80],[80,186]]) {
      let sum=0;
      for(let i=lo;i<hi;i++) sum+=power[i];
      bands.push(Math.sqrt(sum));
    }
  }
  const norm=Math.hypot(...bands);
  return norm ? bands.map(v=>v/norm) : null;
}
function fingerprint(x,note) {
  const start=onset(x);
  if(start<0) return null;
  const frames=[];
  // Dense at the attack, then one frame per 46 ms. Ignore missing tail
  // samples on a cropped recording rather than treating them as silence.
  const length=Math.min(65536,x.length-start);
  for(let i=0;i===0 || i+2048<=length;i+=i<4096?512:2048)
    frames.push(spectrum(x,start+i));
  const peak=Math.max(...frames.map(f=>f[0]));
  return {attack:attackProfile(x,start),frames:frames.map(f=>f.map(db=>Math.max(-50,db-peak))),
    partials:note===undefined?null:partials(x,start,note)};
}
function matchScore(reference,sound) {
  if(!sound) return Infinity;
  const target=reference.frames, candidate=sound.frames;
  let spectral=0, envelope=0, weights=0;
  for(let i=0;i<target.length;i++) {
    const a=target[i], b=candidate[i];
    const weight=(a[0]+50)/50+0.1;
    for(let k=1;k<=40;k++) spectral+=weight*Math.abs(a[k]-(b?.[k]??-50));
    envelope+=Math.abs(a[0]-(b?.[0]??-50));
    weights+=weight;
  }
  let score=spectral/(40*weights)+0.5*envelope/target.length;
  if(reference.attack && sound.attack)
    score+=Math.hypot(...reference.attack.map((v,i)=>v-sound.attack[i]));
  const a=reference.partials, b=sound.partials;
  if(!a || !b) return score;
  // Bounded extras: squared Hellinger distance (0..1) and brightness in octaves.
  const balance=a.amplitudes.reduce((sum,v,i)=>sum+(v-b.amplitudes[i])**2,0)/2;
  const brightness=Math.min(2,Math.abs(Math.log2(a.centroid/b.centroid)));
  return score+6*balance+0.6*brightness;
}
function probe(patch,note,hold=32768) {
  if(hold===32768) return render(patch,note,false);
  const {api:v}=studio();
  applyPatch(v,patch);
  // Match a single note even if the factory sound normally arpeggiates.
  v.configure(0,0,3,1,2,0);
  const out=new Int16Array(131072);
  v.key(note,96);
  out.set(new Int16Array(v.memory.buffer,v.block(hold),2*hold));
  v.key(note,0);
  out.set(new Int16Array(v.memory.buffer,v.block(65536-hold),2*(65536-hold)),hold*2);
  return out;
}
function probeMono(patch,note,hold) {
  const raw=probe(patch,note,hold);
  const x=new Float32Array(raw.length/2);
  for(let i=0;i<x.length;i++) x[i]=(raw[2*i]+raw[2*i+1])/65536;
  return x;
}
function distance(target,patch,note,hold) {
  return matchScore(target,fingerprint(probeMono(patch,note,hold),target.root??note));
}

// Same search for the workshop and the listening regression suite.
// Yield between renders so cancellation does not need to wait for a whole bank.
async function rankSounds(clip,note,hold,progress,pause,cancelled,measure=distance) {
  const target=fingerprint(clip,note);
  if(!target) throw Error('No audible signal.');
  // A 16-foot oscillator sounds an octave below the key. Use the actual
  // fundamental to place harmonic bins, and the played key to render patches.
  const detected=detectNote(clip,onset(clip));
  if(detected!==null && (detected-note)%12===0 && detected!==note) {
    target.root=detected;
    target.partials=partials(clip,onset(clip),detected);
  }
  const bank=[];
  for(const e of engines) {
    for(let i=0;i<e.bank.length;i++) {
      if(cancelled()) return;
      const patch=base(e,i), score=measure(target,patch,note,hold);
      bank.push({e,patch,score});
      progress('Comparing '+bank.length+' · '+e.name+' · '+e.bank[i]);
      await pause();
    }
  }
  bank.sort((a,b)=>a.score-b.score);
  const seen=new Set(), ranked=[];
  for(const row of bank) {
    if(!Number.isFinite(row.score) || seen.has(row.e)) continue;
    seen.add(row.e);
    ranked.push({...row,initial:row.score});
  }
  for(const best of ranked.slice(0,3)) {
    const {e}=best;
    progress('Fine-tuning '+e.name+' · '+best.patch.name);
    // Keep pitch and routing intact. Refine the winning timbre more deeply.
    const steps=best===ranked[0]?[10,3,1]:[10,3];
    for(const step of steps) {
      if(best.score<0.00001) break;
      for(const [page,label] of e.pages) {
        if(!['FILTER','ENV','A.ENV','TONE','OSC MIX','F.ENV','MIX','SUB','BARS'].includes(label)) continue;
        for(let k=0;k<4;k++) {
          const start=best.patch;
          for(const d of [-step,step]) {
            if(cancelled()) return;
            const patch={...start,turns:[...start.turns,[page,k,d]]};
            const score=measure(target,patch,note,hold);
            if(score<best.score) Object.assign(best,{patch,score});
            await pause();
          }
        }
      }
    }
  }
  ranked.sort((a,b)=>a.score-b.score);
  const winner=ranked[0];
  if(winner && winner.score>0.1) {
    // One bounded extra pass. Leave transpose, sample selection and routing alone.
    const {api:v,text:caption}=studio();
    applyPatch(v,winner.patch);
    const fx=Array.from({length:7},(_,i)=>v.fx(i));
    const edits=[];
    for(const [page,label] of winner.e.pages) {
      if(!/^(OSC( [1-4])?|DCO|ANALOG|LFO|LINE|GRAIN|PHASE|CHIP|SOURCE)$/.test(label)) continue;
      v.draw(page);
      for(let k=0;k<4;k++) {
        const name=caption(v.label(k));
        if(!name || /RANGE|BEND|TARGET|SEMI|PITCH|TUNE$|PWM BY/.test(name) && name!=='DETUNE') continue;
        const step=name.startsWith('WAVE')?1:5;
        edits.push((start,sign)=>({...start,turns:[...start.turns,[page,k,sign*step]]}));
      }
    }
    edits.push((start,sign)=>({...start,fx:[Math.max(0,Math.min(127,fx[0]+sign*12)),...fx.slice(1)]}));
    progress('Checking oscillator colour and drive · '+winner.patch.name);
    for(const edit of edits) {
      const start=winner.patch;
      for(const sign of [-1,1]) {
        if(cancelled()) return;
        const patch=edit(start,sign), score=measure(target,patch,note,hold);
        if(score<winner.score) Object.assign(winner,{patch,score});
        await pause();
      }
    }
  }
  return {bank,ranked};
}
