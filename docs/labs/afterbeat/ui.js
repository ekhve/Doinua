// SPDX-License-Identifier: GPL-3.0-only
const el=id=>document.getElementById(id);
function setStatus(t) {
  el('status').textContent=t;
  el('kitMessage').textContent=el('kit').hidden?'':t;
}
function button(text,action) {
  const b=document.createElement('button');
  b.textContent=text;
  b.onclick=action;
  return b;
}
function fill(select,labels) {
  select.replaceChildren(...labels.map((text,i)=>new Option(text,i)));
}
const pressed=(b,yes)=>b.setAttribute('aria-pressed',String(yes));
const state={smooth:true,controls:[50,28,58,66],offsets:{},chords:[],melody:[]};
let bar=0,original=[],trial=null,recording=-1;
let context,player,looping=false,epoch=0,period=0;
function audio() {
  context??=new AudioContext();
  context.resume();
  return context;
}
let live=false, draft=null, liveTimer;
function endTake(keep) {
  clearTimeout(liveTimer);
  live=false;
  el('live').textContent='Record a loop';
  el('liveHelp').hidden=true;
  document.querySelectorAll('button,select,input').forEach(e=>{
    if(e.dataset.liveLock){e.disabled=false;delete e.dataset.liveLock}
  });
  if(keep) state.melody=draft;
  recording=-1;
  redraw();
  setStatus(keep?'Melody captured. Try a chord under each bar.':'Take cancelled. Previous melody kept.');
}
function stop() {
  if(live){looping=false;endTake(false)}
  if(player) player.stop();
  player=null;
  looping=false;
  el('play').textContent='▶ Play loop';
  document.querySelectorAll('.playing').forEach(b=>b.classList.remove('playing'));
}
function sound(pcm,loop=false,resume=false) {
  const ctx=audio();
  const phase=resume&&looping?((ctx.currentTime-epoch)%period)/period:0;
  stop();
  const data=ctx.createBuffer(1,pcm.length,rate);
  data.copyToChannel(pcm,0);
  player=ctx.createBufferSource();
  player.buffer=data;
  player.loop=loop;
  const gain=ctx.createGain();
  gain.gain.value=.58;
  player.connect(gain).connect(ctx.destination);
  period=data.duration;
  epoch=ctx.currentTime-phase*period;
  player.start(0,phase*period);
  looping=loop;
  if(loop) el('play').textContent='↻ Restart';
}
setInterval(()=>{
  if(!looping) return;
  const current=Math.floor((context.currentTime-epoch)%period/period*state.chords.length);
  [...el('bars').children].forEach((b,i)=>b.classList.toggle('playing',current===i));
},60);
function current() {
  const chords=state.chords.slice();
  if(Array.isArray(trial)) return {...state,chords:trial};
  if(trial) chords[bar]=trial;
  return {...state,chords};
}
function play(resume=false) {
  sound(render(current(),el('part').value,false),true,resume);
  setStatus(Array.isArray(trial)?'Previewing the whole melody. Keep or discard the changes.':trial?'Previewing '+label(trial)+' in bar '+(bar+1)+'. Choose Keep chord to apply.':'Playing '+state.style+' · '+state.bpm+' BPM');
}
function refresh(){if(looping) play(true)}
let timer;
function debounce(){clearTimeout(timer);timer=setTimeout(refresh,100)}
function download(bytes,name,type) {
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([bytes],{type}));
  a.download=name;
  a.click();
  setTimeout(()=>URL.revokeObjectURL(a.href),30000);
}
el('play').onclick=()=>play();
el('stop').onclick=()=>{stop();setStatus('Stopped')};
el('export').onclick=()=>download(wav(render(current(),el('part').value,false)),'Doinua-'+el('part').value+'.wav','audio/wav');
el('part').onchange=refresh;
const tabs=[...document.querySelectorAll('nav button')];
tabs.forEach(b=>b.onclick=()=>tabs.forEach(t=>{
  pressed(t,b===t);
  el(t.dataset.tab).hidden=b!==t;
}));
tabs[0].click();
const label=c=>pitch[c.root]+c.sym;
fill(el('song'),score.map(r=>(r.id+1)+' · '+r.group+' / '+r.name));
fill(el('key'),pitch);
fill(el('style'),Object.keys(grooves));
el('song').value=score.length-2;
el('key').value=4;
const tonic=()=>Number(el('key').value);
function resetScore() {
  original=score[+el('song').value][el('mode').value].steps.map(c=>({...c,root:(c.root+tonic())%12}));
  state.chords=original.slice();
  state.melody=original.map((_,i)=>state.melody[i]||[null,null,null,null]);
  bar=0; trial=null; recording=-1;
  redraw();
}
el('song').onchange=()=>{state.melody=[];resetScore()};
el('key').onchange=el('mode').onchange=resetScore;
function drawBars() {
  const chords=current().chords;
  const voiced=smooth(chords),plain=chords.map(notesOf);
  const cost=rows=>rows.reduce((n,row,i)=>n+movement(row,rows[(i+1)%rows.length]),0);
  el('distance').textContent='Loop movement score · '+cost(plain)+' → '+cost(voiced)+' (lower is closer)';
  pressed(el('root'),!state.smooth);
  pressed(el('smooth'),state.smooth);
  el('bars').replaceChildren(...chords.map((c,i)=>{
    const b=button(label(c)+(Array.isArray(trial)||i===bar&&trial?' *':''),()=>{
      bar=i;trial=null;recording=-1;redraw();tabs[0].click();
      if(!looping) preview();
    });
    const details=document.createElement('span');
    details.textContent=(state.smooth?voiced:plain)[i].map(nameOf).join(' ');
    b.append(details);pressed(b,i===bar);
    return b;
  }));
}
function preview(){
  const s=current();
  const notes=(s.smooth?smooth(s.chords):s.chords.map(notesOf))[bar];
  const clip=render({...s,chords:[{root:s.chords[bar].root,intervals:notes.map(n=>n-48-s.chords[bar].root)}],smooth:false,melody:[s.melody[bar]]},'keys',true);
  sound(clip);
}
function suggest() {
  const list=optionsFor(tonic(),el('mode').value==='minor',state.melody[bar]).slice(0,4);
  el('choices').replaceChildren(...list.map(c=>{
    const b=button('Try '+label(c),()=>{
      trial=c;drawBars();suggest();refresh();
      if(!looping) play();
    });
    pressed(b,trial && !Array.isArray(trial) ? label(trial)===label(c) : false);
    return b;
  }));
  el('auto').disabled=!state.melody.some(row=>row.some(n=>n!==null));
  el('keep').disabled=el('cancel').disabled=!trial;
  el('keep').textContent=Array.isArray(trial)?'Keep progression':'Keep chord';
}
function redraw(){
  drawBars();
  el('barTitle').textContent='Melody · Bar '+(bar+1)+' of '+original.length;
  el('beats').replaceChildren(...state.melody[bar].map((n,i)=>{
    const l=document.createElement('label');
    l.textContent='Beat '+(i+1);
    const select=document.createElement('select');
    fill(select,['Rest',...Array.from({length:25},(_,j)=>nameOf(60+j))]);
    select.value=n===null?0:n-59;
    select.onchange=()=>{
      state.melody[bar][i]=+select.value?+select.value+59:null;
      trial=null;redraw();
    };
    l.append(select);
    return l;
  }));
  el('record').textContent=recording<0?'Tap four beats':'Cancel · Waiting for '+(recording+1);
  el('keys').hidden=recording<0&&!live;
  suggest();refresh();
}
el('record').onclick=()=>{recording=recording<0?0:-1;redraw()};
el('clear').onclick=()=>{state.melody[bar].fill(null);trial=null;recording=-1;redraw()};
function enterNote(n) {
  if(live){
    const beat=Math.min(draft.length*4-1,Math.floor((context.currentTime-epoch)*state.bpm/60));
    draft[beat>>2][beat%4]=n;
    const voice=context.createOscillator(), gain=context.createGain();
    voice.frequency.value=hz(n);
    const now=context.currentTime;
    gain.gain.setValueAtTime(.085,now);
    gain.gain.exponentialRampToValueAtTime(.0001,now+.45);
    voice.connect(gain).connect(context.destination);
    voice.start();voice.stop(now+.46);
    setStatus('Bar '+((beat>>2)+1)+' · Beat '+(beat%4+1)+' · '+nameOf(n));
  } else if(recording>=0) {
    state.melody[bar][recording++]=n;
    if(recording===4) recording=-1;
    trial=null;redraw();
    if(!looping) sound(render({...state,chords:[original[bar]],melody:[[n]]},'lead').slice(0,rate*.55));
  }
}
for(let n=60;n<=72;n++) el('keys').append(button(nameOf(n),()=>enterNote(n)));
document.addEventListener('keydown',e=>{
  if(e.ctrlKey||e.metaKey||e.altKey||e.repeat||el('keys').hidden||el('harmony').hidden) return;
  const k='awsedftgyhujk'.indexOf(e.key.toLowerCase());
  if(k>=0) enterNote(60+k);
});
el('live').onclick=()=>{
  stop();
  clearTimeout(timer);
  trial=null;recording=-1;
  draft=state.chords.map(()=>[null,null,null,null]);
  sound(render({...state,melody:draft},'mix',false),true);
  live=true;
  el('live').textContent='Recording…';
  el('liveHelp').hidden=false;
  el('keys').hidden=false;
  document.querySelectorAll('button,select,input').forEach(e=>{
    if(!e.disabled&&e.id!=='stop'&&!e.closest('#keys')){e.dataset.liveLock='1';e.disabled=true}
  });
  setStatus('Play now. Stop cancels this take.');
  liveTimer=setTimeout(()=>endTake(true),1000*period);
};
el('auto').onclick=()=>{
  trial=state.melody.map((row,i)=>row.every(n=>n===null)?state.chords[i]:
    optionsFor(tonic(),el('mode').value==='minor',row)[0]);
  redraw();
  if(!looping) play();
};
el('cancel').onclick=()=>{trial=null;redraw();setStatus('Previous chords restored.')};
el('keep').onclick=()=>{
  if(Array.isArray(trial)) state.chords=trial;
  else state.chords[bar]=trial;
  trial=null;redraw();setStatus('Kept in this sketch.');
};
el('restore').onclick=()=>{state.chords[bar]=original[bar];trial=null;redraw()};
for(const id of ['root','smooth']) el(id).onclick=()=>{state.smooth=id==='smooth';drawBars();refresh()};
let hit='snare12';
function offsetText(){
  const value=state.offsets[hit]||0;
  el('offset').value=value;
  el('offsetLabel').textContent=hit.replace(/(\d+)/,(_,n)=>' · Step '+(+n+1))+' · '+value+' ticks ('+Math.round(value*60000/state.bpm/24)+' ms) before groove swing';
}
function lanes(){
  el('lanes').replaceChildren();
  for(const lane of ['kick','snare','hat']){
    const row=document.createElement('div');
    row.className='grid';
    for(let i=0;i<16;i++){
      const id=lane+i;
      const b=button(i+1,()=>{hit=id;lanes()});
      b.disabled=!grooves[state.style][lane].includes(i);
      if(!b.disabled) b.className='on'+(id===hit?' selected':'');
      b.setAttribute('aria-label',lane+' '+(i+1));
      row.append(b);
    }
    el('lanes').append(lane.toUpperCase(),row);
  }
  offsetText();
}
el('offset').oninput=()=>{state.offsets[hit]=+el('offset').value;offsetText();debounce()};
el('reset').onclick=()=>{delete state.offsets[hit];offsetText();refresh()};
el('style').onchange=()=>{
  state.style=Object.keys(grooves)[+el('style').value];
  hit='snare12';lanes();refresh();
};
el('bpm').onchange=()=>{
  state.bpm=clamp(Math.round(+el('bpm').value)||100,60,160);
  el('bpm').value=state.bpm;offsetText();refresh();
};
const targets=['Cutoff','Resonance','Punch','Color'];
const assignments=[0,1,2,3];
function knobs() {
  el('knobs').replaceChildren(...assignments.map((dest,i)=>{
    const box=document.createElement('div'),select=document.createElement('select');
    const slider=document.createElement('input'),read=document.createElement('label');
    fill(select,targets);select.value=dest;
    read.textContent='K'+(i+1)+' · '+state.controls[dest];
    slider.type='range';slider.value=state.controls[dest];
    slider.setAttribute('aria-label',targets[dest]);
    slider.oninput=()=>{
      state.controls[dest]=+slider.value;
      read.textContent='K'+(i+1)+' · '+slider.value;
      debounce();
    };
    select.onchange=()=>{
      assignments[assignments.indexOf(+select.value)]=dest;
      assignments[i]=+select.value;
      knobs();
    };
    box.append(read,select,slider);
    return box;
  }));
}
knobs();
el('style').onchange();
el('bpm').onchange();
resetScore();
setStatus('Lift · E major · Press Play or tap a chord.');
let sources=[],slots=Array(27).fill(null),destination=0,source=-1,packed=pack(slots,sources,table);
const trim=()=>({id:source,start:+el('start').value,end:+el('end').value});
function trimmed(){
  const {id,start,end}=trim();
  return sources[id].slice(start,end);
}
function plot() {
  const {id,start,end}=trim(),samples=sources[id];
  const canvas=el('wave'),ctx=canvas.getContext('2d');
  ctx.clearRect(0,0,1000,128);
  if(!samples) return;
  const scale=samples.length/1000;
  ctx.fillStyle='#214d50';
  ctx.fillRect(start/scale,0,(end-start)/scale,128);
  ctx.fillStyle='#8de5d3';
  for(let x=0;x<1000;x++){
    let peak=0;
    for(let i=Math.floor(x*scale);i<(x+1)*scale&&i<samples.length;i++) peak=Math.max(peak,Math.abs(samples[i]));
    ctx.fillRect(x,64-60*peak,1,1+120*peak);
  }
  el('length').textContent=(start/rate).toFixed(3)+' – '+(end/rate).toFixed(3)+' s · '+Math.ceil((end-start)/2)+' bytes alone';
}
function selectSource(id,start=0,end=sources[id]?.length){
  source=id;
  for(const key of ['start','end','put','chop','hear','trimWav']) el(key).disabled=id<0;
  if(id>=0){
    el('start').max=end? sources[id].length-1:0;
    el('end').max=sources[id].length;
    el('start').value=start;el('end').value=end;
  } else el('length').textContent='Capture a part or load audio.';
  plot();
}
el('start').oninput=()=>{el('start').value=Math.min(+el('start').value,+el('end').value-1);plot()};
el('end').oninput=()=>{el('end').value=Math.max(+el('end').value,+el('start').value+1);plot()};
function take(samples) {
  if(!samples.length||samples.length>rate*60) throw Error('Use up to one minute of audio.');
  // Retain every original referenced by a key, release abandoned recordings.
  const used=new Set(slots.filter(Boolean).map(s=>s.id));
  for(let i=0;i<sources.length;i++) if(!used.has(i)) sources[i]=null;
  selectSource(sources.push(samples)-1);
  setStatus('New source ready. Select a key and trim before placing.');
}
el('take').onclick=()=>take(render(current(),el('part').value));
el('file').onchange=e=>{importAudio(e.target.files[0]);e.target.value=''};
el('wave').ondragover=e=>e.preventDefault();
el('wave').ondrop=e=>{e.preventDefault();importAudio(e.dataTransfer.files[0])};
async function importAudio(file){
  if(!file)return;
  try {
    const decoder=new OfflineAudioContext(1,rate,rate);
    const buf=await decoder.decodeAudioData(await file.arrayBuffer());
    const mono=new Float32Array(buf.length);
    for(let i=0;i<buf.numberOfChannels;i++) {
      const ch=buf.getChannelData(i);
      for(let j=0;j<mono.length;j++) mono[j]+=ch[j]/buf.numberOfChannels;
    }
    take(mono);
  } catch(err){setStatus(err.message)}
}
el('hear').onclick=()=>sound(trimmed());
el('trimWav').onclick=()=>download(wav(trimmed()),'trim.wav','audio/wav');
function pads() {
  el('pads').replaceChildren(...slots.map((s,i)=>{
    const b=button(nameOf(i+53),()=>{
      destination=i;
      if(s) {
        sound(packed.preview.slice(...packed.map[i]));
        setStatus('Encoded preview · '+nameOf(i+53));
      }
      pads();
    });
    b.className=(s?'filled ':'')+(destination===i?'selected':'');
    return b;
  }));
  el('budget').textContent=packed.packed.length+' / '+capacity+' bytes · '+(capacity-packed.packed.length)+' free';
  el('put').textContent='Put on '+nameOf(53+destination);
  el('remove').disabled=!slots[destination];
  el('edit').disabled=!slots[destination];
  el('save').disabled=!slots.some(Boolean);
}
el('edit').onclick=()=>{
  const {id,start,end}=slots[destination];selectSource(id,start,end);
};
function change(count) {
  try {
    const next=slots.slice(),s=trim();
    if(count+destination>27) throw Error('Choose a lower starting key.');
    if(s.end-s.start<count) throw Error('Too few samples for that many slices.');
    if(!count) next[destination]=null;
    for(let i=0;i<count;i++){
      const point=n=>s.start+Math.floor(n*(s.end-s.start)/count);
      next[destination+i]={id:s.id,start:point(i),end:point(i+1)};
    }
    const candidate=pack(next,sources,table);
    if(slots.slice(destination,destination+Math.max(count,1)).some(Boolean)&&!confirm('Replace occupied keys in this range?')) return;
    slots=next; packed=candidate; pads();
    setStatus(count?'Tap a green key to audition.':'Key removed.');
  } catch(err){setStatus(err.message)}
}
el('put').onclick=()=>change(1);
el('chop').onclick=()=>change(+el('chops').value);
el('remove').onclick=()=>change(0);
el('save').onclick=()=>{
  const ids=[...new Set(slots.filter(Boolean).map(s=>s.id))];
  const project={version:1,rate,slots:slots.map(s=>s&&({...s,id:ids.indexOf(s.id)})),
    sources:ids.map(id=>{
      const bytes=new Uint8Array(sources[id].buffer);
      let str='';
      for(let i=0;i<bytes.length;i+=8192) str+=String.fromCharCode(...bytes.subarray(i,i+8192));
      return btoa(str);
    })};
  download(JSON.stringify(project),'kit.json','application/json');
};
el('load').onchange=async e=>{
  const file=e.target.files[0];if(!file)return;
  try{
    const p=JSON.parse(await file.text());
    if(p.version!==1||p.rate!==rate||!Array.isArray(p.slots)||p.slots.length!==27||
       !Array.isArray(p.sources)||p.sources.length>27||
       p.slots.some(s=>s!==null&&(!Number.isInteger(s.id)||s.id<0||s.id>=p.sources.length))) throw Error('Invalid project');
    const data=p.sources.map(str=>{
      const pcm=new Float32Array(Uint8Array.from(atob(str),ch=>ch.charCodeAt(0)).buffer);
      if(!pcm.every(Number.isFinite)||pcm.length>60*rate) throw Error('Invalid audio');
      return pcm;
    });
    const candidate=pack(p.slots,data,table);
    if(slots.some(Boolean)&&!confirm('Replace this local kit with the saved project?')) return;
    sources=data;slots=p.slots;packed=candidate;destination=0;
    selectSource(-1);pads();setStatus('Kit restored. Select a filled key to edit a slice.');
  }catch(err){setStatus('Could not open kit. '+err.message)}
  finally{e.target.value=''}
};
selectSource(-1);pads();
