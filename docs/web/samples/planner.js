// SPDX-License-Identifier: GPL-3.0-only
import * as smx from './smx.js';
import * as kit from './kit.js';
const $=id=>document.getElementById(id);
const say=(text,bad=false)=>{$('status').textContent=text;$('status').classList.toggle('error',bad);};
const drafts=[kit.blank(),kit.blank()],undo=[[],[]],selected=[0,0],picked=[0,0,0];
let target=0,source=0,images=null,device=null,input=null,output=null,locked=false,editing=false;
let context,playing;
const draft=()=>drafts[target], position=()=>selected[target], origin=()=>images?.[source];
const cap=()=>images?.[target].cap??kit.capacities[target];
const secs=n=>(n/smx.RATE).toFixed(2)+' s';
const title=k=>smx.keyName(k)+' · '+(kit.roles[k]||'Free');
const sum=()=>kit.budget(draft(),cap());
const audio=()=>context??=new AudioContext();
function stop(){if(playing) playing.stop(); playing=null;}
function listen(samples){
  stop();
  const c=audio(),b=c.createBuffer(1,samples.length,smx.RATE),d=b.getChannelData(0);
  for(let i=0;i<samples.length;i++) d[i]=samples[i]/32768;
  c.resume();
  playing=c.createBufferSource();
  playing.buffer=b; playing.connect(c.destination); playing.start();
}
function text(tag,s){const e=document.createElement(tag);e.textContent=s;return e;}
function meter(id,pads,capacity,used){
  const el=$(id),b=kit.budget(pads,capacity),remaining=used===undefined?b.left:2*(capacity-used);
  const bytes=used??b.bytes;
  el.replaceChildren();
  el.classList.toggle('over',remaining<0);
  const row=text('div',''); row.className='row';
  row.append(text('b',secs(used===undefined?b.samples:2*used)+' / '+secs(2*capacity)));
  const count=text('span',id==='usage'&&source===2?'Read only':b.count+' / 27 keys');
  count.className='push';row.append(count);
  const track=text('div','');track.className='meter';
  for(const p of pads) if(p){
    const part=text('i','');part.style.width=(100*p.samples.length/(2*capacity))+'%';part.style.flexShrink=0;
    part.title=p.name+' · '+secs(p.samples.length);track.append(part);
  }
  let label=remaining<0?'Over by '+(Math.ceil(-remaining*100/smx.RATE)/100).toFixed(2)+' s · trim or remove a sound':secs(remaining)+' free';
  el.append(row,track,text('small',label+' · '+bytes.toLocaleString('en-US')+' / '+capacity.toLocaleString('en-US')+' bytes'));
}
function wave(id,pcm,a=0,b=pcm?.length){
  const c=$(id),g=c.getContext('2d'),w=c.width,h=c.height;
  g.clearRect(0,0,w,h);
  g.fillStyle='#324765';g.fillRect(0,h/2,w,2);
  if(!pcm) return;
  for(let x=0;x<w;x+=5){
    const i=Math.floor(x*pcm.length/w),j=Math.ceil((x+5)*pcm.length/w);
    let peak=0;
    for(let k=i;k<j;k++) peak=Math.max(peak,Math.abs(pcm[k]));
    const amp=Math.max(1,peak*h/65536);
    g.fillStyle=i<a||i>=b?'#405476':id==='wave'?'#63e1d5':'#ffbf69';
    g.fillRect(x,h/2-amp,3,2*amp);
  }
}
function grid(id,pads,k,local){
  const box=$(id);box.replaceChildren();
  const take=!local&&source===2;
  for(let i=0;i<(take?1:smx.KEYS);i++){
    const p=pads[i],el=text('button',take?'SAMPLE':smx.keyName(i));
    if(take) el.style.gridColumn='1/-1';
    el.append(text('small',take?'Take':kit.roles[i]||'Free'));
    if(p&&!take)el.append(text('small',secs(p.samples.length)));
    el.title=(take?'SAMPLE':title(i))+' · '+(p?p.name+' '+secs(p.samples.length):'Empty');
    el.classList.toggle('has',!!p); el.classList.toggle('selected',k===i&&(local||!!p));
    el.setAttribute('aria-pressed',el.classList.contains('selected'));
    el.disabled=!local&&!p;
    el.onclick=()=>{
      if(local){selected[target]=i;editing=false;} else picked[source]=i;
      if(p) listen(local?audition():p.samples);
      draw();
    };
    if(local) dropOn(el,i);
    box.append(el);
  }
}
function selection(){
  const p=draft()[position()];
  return editing?p.samples.subarray(+$('start').value,+$('end').value):p?.samples;
}
// Hear the encoded draft in context: one IMA stream, including preceding keys.
function audition(){
  if(editing||!sum().ok)return selection();
  const packed=kit.pack(draft(),cap());
  const entry=packed.keys.find(p=>p.key===position());
  return smx.decode(packed.bytes,entry.start,entry.len);
}
function drawTrim(){
  const pcm=draft()[position()]?.samples;
  const a=editing?+$('start').value:0,b=editing?+$('end').value:pcm?.length;
  wave('wave',pcm,a,b);
  $('duration').textContent=pcm?(editing?secs(a)+' – '+secs(b):secs(pcm.length)):'Empty';
  if(!editing) return;
  const room=sum().left+pcm.length;
  $('fit').disabled=room<=0||pcm.length<=room;
  const space=room-(b-a);
  $('apply').textContent='Keep '+secs(b-a)+(space<0?' · still over':'');
}
function draw(){
  const k=position(),p=draft()[k],o=origin(),i=picked[source],item=o?.pads[i];
  for(const e of document.querySelectorAll('[data-draft]'))e.setAttribute('aria-pressed',+e.dataset.draft===target);
  for(const e of document.querySelectorAll('[data-source]'))e.setAttribute('aria-pressed',+e.dataset.source===source);
  meter('budget',draft(),cap());
  grid('pads',draft(),k,true);
  $('name').textContent=title(k)+(p?' / '+p.name:'');
  $('pick').textContent=p?'Replace':'Add here';
  for(const id of ['listen','remove','trim']) $(id).disabled=!p;
  $('trimbox').hidden=!editing;drawTrim();
  $('undo').disabled=!undo[target].length;
  $('save').disabled=$('clear').disabled=!sum().count;
  $('review').disabled=!images||!sum().ok||editing;
  $('review').textContent=(images&&!device?'Review demo':'Review')+' · '+smx.SLOTS[target];
  $('listen').textContent=!editing&&sum().ok?'Hear encoded':'Listen';
  $('mode').textContent=device?'CONNECTED':images?'DEMO':'OFFLINE';
  $('connect').textContent=device?'Read again':'Connect FM-1';
  $('demo').disabled=!!device;
  if(o) meter('usage',o.pads,o.cap,o.used);
  else $('usage').replaceChildren(text('b',secs(2*kit.capacities[source])+' capacity'),text('small','Connect or try the demo to see stored audio.'));
  grid('keys',o?.pads||kit.blank(),i,false);
  $('original').textContent=item?(source===2?'SAMPLE · Take':title(i)):'No sound selected';
  $('length').textContent=item?secs(item.samples.length):'';
  wave('sourceWave',item?.samples);
  $('copy').textContent=(p?'Replace ':'Copy to ')+smx.keyName(k)+' in draft';
  $('hear').disabled=$('copy').disabled=$('wav').disabled=!item;
  $('backup').disabled=$('clone').disabled=source===2||!o?.keys.length;
  $('hint').textContent=source===2?'SAMPLE is read only. Copy the take to a draft key, then trim it to the part you want.':'Tap a lit key to listen. Copy just that sound, or start with the whole kit. Empty keys here have no mapped audio in this slot.';
}
function change(next){
  const history=undo[target];
  history.push(draft()); if(history.length>8) history.shift();
  drafts[target]=next;editing=false;draw();
  say('Draft updated. The FM-1 is unchanged.');
}
function put(k,p){const next=draft().slice();next[k]=p;selected[target]=k;change(next);}
function replaceAll(next){
  selected[target]=Math.max(0,next.findIndex(Boolean));change(next);
}
function download(name,data,type){
  const a=document.createElement('a');a.download=name;
  a.href=URL.createObjectURL(new Blob([data],{type}));a.click();
  setTimeout(()=>URL.revokeObjectURL(a.href),30000);
}
function saveWav(pcm){
  const v=new DataView(new ArrayBuffer(44+2*pcm.length)),le=true;
  const tag=(i,s)=>[...s].forEach((c,j)=>v.setUint8(i+j,c.charCodeAt(0)));
  tag(0,'RIFF');v.setUint32(4,v.byteLength-8,le);tag(8,'WAVEfmt ');
  v.setUint32(16,16,le);v.setUint16(20,1,le);v.setUint16(22,1,le);
  v.setUint32(24,smx.RATE,le);v.setUint32(28,smx.RATE*2,le);v.setUint16(32,2,le);v.setUint16(34,16,le);
  tag(36,'data');v.setUint32(40,v.byteLength-44,le);
  pcm.forEach((s,i)=>v.setInt16(44+2*i,s,le));
  download(smx.SLOTS[source]+(source===2?'':' '+smx.keyName(picked[source]))+'.wav',v,'audio/wav');
}
function disconnect(){
  if(input) input.onmidimessage=null;
  if($('confirm').open)$('confirm').close();
  input=output=device=images=null;
}
async function run(fn){
  if(locked)return;
  locked=true;stop();
  const blocks=document.querySelectorAll('main,header');
  for(const b of blocks)b.inert=true;
  try {await fn();}
  catch(e){say(e.message,true);}
  finally{locked=false;for(const b of blocks)b.inert=false;draw();}
}
async function readFile(file){
  if(file.size>32*1024*1024)throw Error('file larger than 32 MB');
  const buf=await new OfflineAudioContext(1,1,smx.RATE).decodeAudioData(await file.arrayBuffer());
  if(!buf.length||buf.length>kit.limit)throw Error('choose a clip up to 30 seconds');
  const mono=new OfflineAudioContext(1,buf.length,smx.RATE),src=mono.createBufferSource();
  src.buffer=buf;src.connect(mono.destination);src.start();
  const samples=(await mono.startRendering()).getChannelData(0);
  return {name:file.name.slice(0,256),samples:Int16Array.from(samples,v=>Math.max(-32768,Math.min(32767,Math.round(v*32768))))};
}
function add(files,key){
  if(!files.length)return;
  return run(async()=>{
    if(key!==undefined&&files.length!==1)throw Error('Drop one file on a key, or several into the box below.');
    const next=draft().slice(),skipped=[];let first,added=0;
    say('Converting to 22,050 Hz mono…');
    for(const f of files){
      const k=key??next.indexOf(null);
      if(k<0){skipped.push(f.name+' (no free key)');continue;}
      try {next[k]=await readFile(f);first??=k;added++;}
      catch(e){skipped.push(f.name+' ('+e.message+')');}
    }
    if(added){selected[target]=first;change(next);}
    say(added+' added.'+(skipped.length?' Skipped '+skipped.length+': '+skipped.slice(0,3).join(', '):' The FM-1 is unchanged.'),!!skipped.length);
  });
}
window.addEventListener('dragover',e=>e.preventDefault());
window.addEventListener('drop',e=>e.preventDefault());
function dropOn(el,k){
  el.ondragover=e=>{e.preventDefault();el.classList.add('hot');};
  el.ondragleave=()=>el.classList.remove('hot');
  el.ondrop=e=>{e.preventDefault();el.classList.remove('hot');add([...e.dataTransfer.files],k);};
}
dropOn($('drop'));
for(const [id,picker] of [['drop','files'],['pick','one'],['open','json']]) $(id).onclick=()=>$(picker).click();
for(const id of ['files','one']) $(id).onchange=e=>{
  const files=[...e.target.files];e.target.value='';add(files,id==='one'?position():undefined);
};
$('json').onchange=e=>run(async()=>{
  const file=e.target.files[0];e.target.value='';
  if(!file)return;
  if(file.size>50*1024*1024)throw Error('Kit file too large.');
  replaceAll(kit.openDraft(await file.text()));
});
$('undo').onclick=()=>{drafts[target]=undo[target].pop();editing=false;draw();say('Last draft change undone.');};
$('clear').onclick=()=>replaceAll(kit.blank());
$('remove').onclick=()=>put(position(),null);
$('save').onclick=()=>download('Doinua-draft-'+(target+1)+'.json',kit.saveDraft(draft()),'application/json');
$('backup').onclick=()=>download('Doinua-original-'+(source+1)+'.json',kit.saveDraft(origin().pads),'application/json');
$('wav').onclick=()=>saveWav(origin().pads[picked[source]].samples);
$('listen').onclick=()=>listen(audition());
$('hear').onclick=()=>listen(origin().pads[picked[source]].samples);
$('clone').onclick=()=>replaceAll(origin().pads.slice());
$('copy').onclick=()=>put(position(),origin().pads[picked[source]]);
$('trim').onclick=()=>{
  const n=selectionFull().length;
  editing=true;$('start').max=n-1;$('end').max=n;
  $('start').value=0;$('end').value=n;draw();
};
const selectionFull=()=>draft()[position()].samples;
$('start').oninput=()=>{if(+$('start').value>=+$('end').value)$('end').value=+$('start').value+1;drawTrim();};
$('end').oninput=()=>{if(+$('end').value<=+$('start').value)$('start').value=+$('end').value-1;drawTrim();};
$('fit').onclick=()=>{
  const room=sum().left+selectionFull().length;
  $('start').value=Math.min(+$('start').value,selectionFull().length-room);
  $('end').value=+$('start').value+room;drawTrim();
};
$('apply').onclick=()=>put(position(),{name:draft()[position()].name,samples:selection().slice()});
$('cancel').onclick=()=>{editing=false;draw();};
for(const e of document.querySelectorAll('[data-draft]'))e.onclick=()=>{
  target=+e.dataset.draft;source=target;editing=false;draw();say('Editing '+smx.SLOTS[target]+'. The other draft is preserved.');
};
for(const e of document.querySelectorAll('[data-source]'))e.onclick=()=>{source=+e.dataset.source;draw();};
function setImages(next){
  images=next;
  images.forEach((s,i)=>picked[i]=Math.max(0,s.pads.findIndex(Boolean)));
}
function simulated(pads,slot){
  const packed=kit.pack(pads,kit.capacities[slot]);
  return {...packed,cap:kit.capacities[slot],used:packed.bytes.length,pads:kit.unpack(packed,slot)};
}
function example(slot){
  const pads=kit.blank();
  let seed=105;
  const noise=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/2147483648-1);
  const clip=(i,length,fn)=>pads[i]={name:kit.roles[i],samples:Int16Array.from({length:Math.round(smx.RATE*length)},(_,j)=>Math.round(21000*fn(j/smx.RATE)))};
  const tone=(hz,t)=>Math.sin(Math.PI*2*hz*t);
  if(slot===2)clip(0,2.4,t=>tone(131,t+.002*Math.sin(t*16))*Math.sin(Math.PI*t/2.4));
  else{
    clip(0,.52,t=>tone(slot?60:47,t+.06*(1-Math.exp(-35*t)))*Math.exp(-8*t));
    clip(1,.12,t=>noise()*Math.exp(-42*t));
    clip(2,.36,t=>(.65*noise()+.35*tone(184,t))*Math.exp(-13*t));
    if(!slot){
      clip(3,.58,t=>noise()*.6*Math.exp(-8*t));
      clip(4,.3,t=>noise()*Math.exp(-16*(t<.06?t%.02:t-.06)));
      clip(7,.45,t=>tone(104,t)*Math.exp(-9*t));
      clip(12,1.8,t=>tone(82,t)*Math.exp(-2*t));
    }
  }
  return simulated(pads,slot);
}
$('demo').onclick=()=>{
  setImages([0,1,2].map(example));draw();
  say('Demo instrument · Copy a kit, edit your draft, then try a simulated transfer.');
};
$('connect').onclick=()=>run(async()=>{
  disconnect();
  if(!navigator.requestMIDIAccess)throw Error('Use desktop Chrome or Edge with Web MIDI and SysEx.');
  say('Allow MIDI and SysEx access. Reading audio…');
  const midi=await navigator.requestMIDIAccess({sysex:true});
  function pick(ports){
    const matches=[...ports.values()].filter(p=>p.state==='connected'&&/felucca|fm-?1\b|doinua/i.test(p.name));
    if(matches.length!==1)throw Error('Connect exactly one FM-1 with a USB data cable.');
    return matches[0];
  }
  try{
    input=pick(midi.inputs);output=pick(midi.outputs);
    device=new kit.PlannerDevice(wire=>output.send(wire));
    input.onmidimessage=e=>device.receive(e.data);
    midi.onstatechange=()=>{
      if(input?.state==='disconnected'||output?.state==='disconnected'){
        disconnect();draw();say('Disconnected. Drafts are still here. Reconnect to check the FM-1.',true);
      }
    };
    const next=await kit.snapshot(device,(i,n,t)=>say('Reading '+smx.SLOTS[i]+' · '+Math.floor(100*n/t)+'%'));
    if(!device)throw Error('Disconnected. Reconnect and try again.');
    setImages(next);say('FM-1 read. Your drafts are unchanged.');
  }catch(e){disconnect();throw e;}
});
$('review').onclick=()=>{
  if(locked||!images||editing||!sum().ok)return;
  const old=images[target].pads,now=draft(),missing=[];
  let added=0,replaced=0;
  now.forEach((p,k)=>{
    if(!p&&old[k])missing.push(smx.keyName(k));
    if(p&&!old[k])added++;
    if(p&&old[k]&&p!==old[k])replaced++;
  });
  $('question').textContent=(device?'Replace ':'Simulate replacing ')+smx.SLOTS[target]+'?';
  $('changes').textContent=sum().count+' sounds · '+secs(sum().samples)+' · '+added+' added, '+replaced+' replaced. '+
    (missing.length?'Keys losing their samples: '+missing.join(', ')+'.':'No keys lose their samples.');
  $('warning').textContent=device?'Save the original first. This replaces all mapped audio, re-encodes the kit and resets sample tuning. After HOME, disconnecting can leave the kit empty. Keep the FM-1 idle and connected.':'This only changes the demo instrument. No data will be sent over USB.';
  $('send').textContent=device?'Ask FM-1 to replace':'Apply to demo';
  $('confirm').showModal();
};
$('back').onclick=()=>$('confirm').close();
$('send').onclick=()=>run(async()=>{
  $('confirm').close();
  if(!images||!sum().ok)throw Error('Reconnect and review the destination.');
  const label=smx.SLOTS[target];
  if(!device){
    images[target]=simulated(draft(),target);say('Demo updated · '+label+'. Nothing sent to hardware.');
  }else{
    try{
      say('Checking '+label+' against the connected FM-1…');
      const next=await kit.transfer(device,target,draft(),images[target],(step,n,total)=>{
        if(step==='ask')say('Press HOME on the FM-1 to replace '+label+'. Any other button declines.');
        if(step==='send')say('Sending '+label+' · '+Math.floor(100*n/total)+'% · Keep connected.');
        if(step==='done')say('Reading back the audio and keys to verify…');
      });
      if(!device)throw Error('Disconnected before verification.');
      setImages(next);say(label+' verified · '+sum().count+' sounds. Wait for saving to finish before unplugging.');
    }catch(e){disconnect();throw Error(e.message+' Reconnect and check the kit. Your draft is safe.');}
  }
  source=target;picked[source]=draft().findIndex(Boolean);
});
window.addEventListener('keydown',e=>{if(e.key==='Escape')stop();});
draw();
