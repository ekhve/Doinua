// SPDX-License-Identifier: GPL-3.0-only
const decode=s=>Uint8Array.from(atob(s),x=>x.charCodeAt(0));
const {render,memory,__heap_base}=new WebAssembly.Instance(new WebAssembly.Module(decode('WASM_DATA'))).exports;
const samples=SAMPLES_DATA;
const rate=44100, table=Number(__heap_base), attack=table+2064, fit=attack+3072, output=fit+32;
const sine=new Int16Array(memory.buffer,table,1025);
for(let i=0;i<1025;i++) sine[i]=Math.round(32767*Math.sin(i*Math.PI/512));
for(const s of samples) s.pcm=new Int16Array(decode(s.pcm).buffer);
function voice(kind,sound,note,v,hold) {
  const hz=440*2**((note-69)/12);
  const s=samples.reduce((a,b)=>Math.abs(a.note-note)<Math.abs(b.note-note)?a:b);
  new Int16Array(memory.buffer,attack,1536).set(s.pcm.subarray(0,1536));
  new Float32Array(memory.buffer,fit,8).set(s.fit);
  const frames=Math.round((hold+(sound===3?.79:.24))*rate);
  if(frames*4+output>memory.buffer.byteLength) throw Error('Note too long');
  render(output,table,attack,fit,frames,Math.round(hold*rate),kind,sound,hz,v/127);
  return new Float32Array(memory.buffer,output,frames);
}
const scenes=['Mark II','Funk bass','Soul keys','Trap bell'];
const models=['2-op FM','4-op FM','6-op FM','Modal','Hybrid'];
const material=['chords','bass','chords','lead'];
const tempos=[86,104,75,140];
function clip(kind,sound,mode) {
  const beat=15/tempos[sound];
  const events=mode===0?phrases[material[sound]]:mode===1?
    [[0,1.55,96,43],[2,1.55,96,55],[4,1.55,96,64]]:
    [[0,.5,50,55],[.85,.5,110,55],[1.7,.5,50,55],[2.55,.5,110,55],[3.4,1.6,98,48,55,58,63]];
  const audio=new Float32Array(Math.round(rate*(mode===0?32*beat+1:(sound===3?6.5:6))));
  for(const [at,len,v,...notes] of events) for(const n of notes) {
    const start=Math.round(at*rate*(mode===0?beat:1));
    const data=voice(kind,sound,n,v,len*(mode===0?beat:1));
    for(let i=0;i<data.length;i++) audio[start+i]+=data[i];
  }
  return audio;
}
// Approximate perceived loudness by measuring through the two BS.1770
// weighting filters at 44.1 kHz. Identical event windows, no silence gating.
function weighted(x) {
  let a=0,b=0,c=0,d=0,sum=0;
  for(const v of x) {
    const u=v+1.6636551132560204*a-.7125954280732254*b;
    const y=1.5308412300503476*u-2.650979995154729*a+1.1690790799215869*b;
    b=a;a=u;
    const z=y+1.9891696736297957*c-.9891990357870394*d;
    sum+=(z-2*c+d)**2;
    d=c;c=z;
  }
  return Math.sqrt(sum/x.length);
}
function match(group) {
  let max=0;
  for(const x of group) {
    const rms=weighted(x);
    if(!(rms>0)) throw Error('Invalid audio');
    for(let i=0;i<x.length;i++) { x[i]/=rms; max=Math.max(max,Math.abs(x[i])); }
  }
  const gain=Math.min(.09,.78/max);
  for(const x of group) for(let i=0;i<x.length;i++) x[i]*=gain;
  return group;
}
function reference() {
  const x=new Float32Array(6*rate);
  samples.forEach(({pcm},i)=>{
    for(let j=0;j<rate*1.79;j++){
      const k=j*16000/rate, n=Math.floor(k);
      x[i*2*rate+j]=(pcm[n]+(pcm[n+1]-pcm[n])*(k-n))/32768*
        Math.min(1,j/80)*Math.exp(-Math.max(0,j/rate-1.55)*47);
    }
  });
  return x;
}
function groupFor(sound,mode) {
  const tracks=models.map((_,k)=>clip(k,sound,mode));
  if(!sound && mode===1) tracks.push(reference());
  return match(tracks);
}
// Browser controls
const $=id=>document.getElementById(id);
const letters='ABCDE', modes=[1,0,2];
const order=[[3,1,4,0,2],[4,2,0,1,3],[0,4,3,2,1],[1,3,2,4,0]];
const storeKey='doinua.tine.v1';
let votes=[null,null,null,null];
try {
  const saved=JSON.parse(localStorage.getItem(storeKey));
  if(Array.isArray(saved)&&saved.length===4&&saved.every(x=>x===null||letters.includes(x)&&x.length===1)) votes=saved;
} catch {}
let sound=0,mode=1,selected=0,revealed=false,loops=true,audio,run,tracks,request=0,raf;
const kind=()=>selected===5?5:order[sound][selected];
const chosen=()=>tracks[kind()];
const label=()=>selected===5?'Mark II':letters[selected];
const details=[
  'One sine changes the tone of another. Listen for a simple, rounded tail.',
  'Two FM pairs let the high ring fade independently of the body.',
  'Two extra modulators add movement and edge at the strike.',
  'Decaying vibration modes feed a nonlinear pickup model.',
  'A short Mark II attack blends into a synthesized tail.']
function buttons(id,names,action) {
  names.forEach((name,i)=>{
    const b=document.createElement('button');
    b.textContent=name;
    b.onclick=()=>action(i);
    $(id).append(b);
  });
}
buttons('tabs',scenes,i=>{
  if(i===sound)return;
  sound=i; mode=i===0?1:0; reset();
});
buttons('cards',[...letters],choose);
function reset(){
  stop();
  selected=0;
  $('mode').selectedIndex=modes.indexOf(mode);
  tracks=groupFor(sound,mode);
  $('cue').textContent=mode===0?tempos[sound]+' BPM · Two bars. Switch mid-phrase to compare articulation.':
    mode===1?'G2, G3, E4 · Listen for the strike and the way each note fades.':
    'Two soft and hard pairs, then a four-note chord. Listen for bite and clarity.';
  $('ref').hidden=tracks.length!==6;
  $('round').textContent='Round 0'+(sound+1)+' / 04';
  update();
}
function update(){
  [...$('tabs').children].forEach((b,i)=>b.setAttribute('aria-pressed',i===sound));
  [...$('cards').children].forEach((b,i)=>{
    const picked=votes[sound]===letters[i];
    b.classList.toggle('picked',picked);
    b.setAttribute('aria-pressed',selected===i);
    b.innerHTML=letters[i]+'<span>'+(revealed?models[order[sound][i]]:picked?'Picked':'Version')+'</span>';
  });
  $('ref').setAttribute('aria-pressed',selected===5);
  $('play').textContent=run?'Stop':'Play '+label();
  $('pick').disabled=selected===5;
  $('pick').textContent=selected===5?'Reference':(votes[sound]===label()?'Clear ':'Pick ')+label();
  $('loop').setAttribute('aria-pressed',loops);
  $('reveal').textContent=revealed?'Hide engines':'Reveal engines';
  $('votes').innerHTML=scenes.map((s,i)=>{
    const l=votes[i];
    return '<div>'+s+'<b>'+(l?(revealed?l+' · '+models[order[i][letters.indexOf(l)]]:l):'—')+'</b></div>';
  }).join('');
  $('readout').textContent=(run?'Playing ':'Ready · ')+label()+(revealed&&kind()<5?' · '+models[kind()]:'');
  $('note').textContent=selected===5?'Three isolated recordings, trimmed and level matched.':revealed?details[kind()]:'';
  draw();
}
function position(){
  return run?Math.max(0,audio.currentTime-run.start)%run.length:0;
}
function draw(){
  cancelAnimationFrame(raf);
  const el=$('scope'),ctx=el.getContext('2d'),x=chosen(),duration=x.length/rate;
  const t=position();
  ctx.clearRect(0,0,1700,156);
  for(let i=0;i<425;i++){
    let peak=0;
    for(let j=Math.floor(i*x.length/425);j<(i+1)*x.length/425;j+=7) peak=Math.max(peak,Math.abs(x[j]));
    ctx.fillStyle=i/425<t/duration?'#ffbf68':'#679cb8';
    const h=1+peak*93;
    ctx.fillRect(4*i,78-h,3,2*h);
  }
  $('progress').textContent=t.toFixed(1)+' / '+duration.toFixed(1)+' s';
  if(run) raf=requestAnimationFrame(draw);
}
function stop(){
  request++;
  if(!run)return;
  const old=run;
  run=null;
  old.node.onended=null;
  old.gain.gain.cancelScheduledValues(audio.currentTime);
  old.gain.gain.setTargetAtTime(0,audio.currentTime,.004);
  old.node.stop(audio.currentTime+.025);
}
async function play(offset=0){
  stop();
  const id=request;
  try {
    audio??=new AudioContext();
    await audio.resume();
    if(id!==request)return;
    const node=audio.createBufferSource(), gain=audio.createGain(), x=chosen();
    node.buffer=audio.createBuffer(1,x.length,rate);
    node.buffer.copyToChannel(x,0);
    node.loop=loops;
    node.connect(gain);gain.connect(audio.destination);
    const now=audio.currentTime;
    gain.gain.setValueAtTime(0,now);
    gain.gain.linearRampToValueAtTime(1,now+.009);
    node.onended=()=>{if(run?.node===node){run=null;update()}};
    run={node,gain,start:now-offset,length:x.length/rate};
    node.start(now,offset);
    update();
  } catch(e){stop();update();$('readout').textContent='Playback failed. '+e.message}
}
function choose(i){
  if(i>=5 && tracks.length<6)return;
  const from=position();
  selected=i;
  play(from);
}
$('ref').onclick=()=>choose(5);
$('mode').onchange=()=>{mode=modes[$('mode').selectedIndex];reset()};
$('play').onclick=()=>{if(run){stop();update()}else play()};
$('restart').onclick=()=>play();
$('loop').onclick=()=>{loops=!loops;if(run)run.node.loop=loops;update()};
$('reveal').onclick=()=>{revealed=!revealed;update()};
$('pick').onclick=()=>{
  votes[sound]=votes[sound]===label()?null:label();
  try{localStorage.setItem(storeKey,JSON.stringify(votes))}catch{}
  update();
};
function download(name,blob) {
  const a=document.createElement('a');
  a.href=URL.createObjectURL(blob);a.download=name;a.click();
  setTimeout(()=>URL.revokeObjectURL(a.href),30000);
}
$('save').onclick=()=>download('Doinua-picks.txt',new Blob(['Tine v1\n'+$('votes').innerText],{type:'text/plain'}));
function wav(x) {
  const b=new ArrayBuffer(44+2*x.length), v=new DataView(b);
  function put(pos,s){for(let i=0;i<s.length;i++)v.setUint8(pos+i,s.charCodeAt(i))}
  put(0,'RIFF');v.setUint32(4,b.byteLength-8,true);put(8,'WAVEfmt ');
  v.setUint32(16,16,true);v.setUint16(20,1,true);v.setUint16(22,1,true);
  v.setUint32(24,rate,true);v.setUint32(28,rate*2,true);
  v.setUint16(32,2,true);v.setUint16(34,16,true);
  put(36,'data');v.setUint32(40,x.length*2,true);
  x.forEach((z,i)=>v.setInt16(44+2*i,Math.round(z*32767),true));
  return b;
}
$('wav').onclick=()=>download('Tine-'+scenes[sound]+'-'+mode+'-'+label()+'.wav',new Blob([wav(chosen())],{type:'audio/wav'}));
document.addEventListener('visibilitychange',()=>{if(document.hidden){stop();update()}});
document.addEventListener('keydown',e=>{
  if(e.key==='Escape'){stop();update()}
  if(!e.repeat&&!e.altKey&&!e.ctrlKey&&!e.metaKey&&e.target.tagName!=='SELECT'&&/^[a-e]$/i.test(e.key))
    choose(letters.indexOf(e.key.toUpperCase()));
});
reset();
