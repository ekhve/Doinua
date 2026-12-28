// SPDX-License-Identifier: GPL-3.0-only
const moduleBytes = Uint8Array.from(atob('WASM_DATA'), c => c.charCodeAt(0));
const synth = new WebAssembly.Module(moduleBytes);
// Same Sound Edit controls and catalogue as the first offline workshop.
const revision = 'ca18767ec59980fc';
const decoder = new TextDecoder();
function studio() {
  const api = new WebAssembly.Instance(synth).exports;
  api.init();
  const bytes = new Uint8Array(api.memory.buffer);
  const text = ptr => ptr ? decoder.decode(bytes.subarray(ptr, bytes.indexOf(0,ptr))) : '';
  return {api,text};
}
const {api, text} = studio();
const engines = [];
for (let e=0; e<api.count(); ++e) {
  const name = text(api.engine(e));
  if (!name) continue;
  const bank = Array.from({length:api.size(e)+1}, (_,p) => text(api.preset(e,p)));
  const mask = api.load(e,0);
  const pages = new Map();
  for (let i=0; i<32; ++i) if (mask & 1<<i) {
    api.draw(i);
    pages.set(i,text(api.label(8)));
  }
  engines.push({e,name,bank,pages});
}
function base(e,p) {
  return {version:revision, name:e.bank[p], engine:e.name, preset:p, turns:[]};
}
function checked(patch) {
  const e = engines.find(x => x.name===patch?.engine);
  if (!e || patch.version!==revision || !Number.isInteger(patch.preset) ||
      !e.bank[patch.preset] || typeof patch.name!=='string' || !patch.name.trim() ||
      patch.name.length>48 || !Array.isArray(patch.turns) || patch.turns.length>4096 ||
      !patch.turns.every(t => Array.isArray(t) && t.length===3 && t.every(Number.isInteger) &&
        e.pages.has(t[0]) && t[1]>=0 && t[1]<4 && Math.abs(t[2])<=12))
    throw Error('Invalid preset or different workshop version.');
  for(const [values,max] of [[patch.fx,[127,127,127,127,127,127,127]], [patch.arp,[1,12,6,4,5,27]]]) {
    if(values!==undefined && (!Array.isArray(values) || values.length!==max.length ||
       values.some((v,i)=>!Number.isInteger(v) || v<0 || v>max[i])))
      throw Error('Invalid performance controls.');
  }
  if(patch.arp && !patch.arp[3]) throw Error('Invalid ARP octaves.');
  if(patch.arp?.[4]===5) {
    const {api:probe}=studio();
    probe.load(e.e,patch.preset);
    if(!probe.arp(7)) throw Error('This preset has no factory gate.');
  }
  if(patch.payload!==undefined) {
    const bytes=patch.payload;
    if(!Array.isArray(bytes) || !bytes.length || bytes.length>48 ||
       !bytes.every(n=>Number.isInteger(n) && n>=0 && n<=255))
      throw Error('Invalid USER data.');
    stage(api,e,patch);
  }
  return e;
}
function stage(target,e,patch) {
  new Uint8Array(target.memory.buffer,target.payload(),48).set(patch.payload);
  if(!target.accept(e.e,patch.preset,patch.payload.length)) throw Error('Unsupported USER sound.');
}
function applyPatch(target, patch, original=false) {
  const e = checked(patch);
  target.load(e.e,patch.preset);
  if(!original && patch.payload) {
    stage(target,e,patch);
    if(!target.recall()) throw Error('Cannot recall USER sound.');
  }
  if(!original && patch.fx) target.setFx(...patch.fx);
  if(!original && patch.arp) target.configure(...patch.arp);
  if (!original) for (const turn of patch.turns) target.turn(...turn);
}
function render(patch,note,original,bpm) {
  const {api:voice} = studio();
  applyPatch(voice,patch,original);
  // Keep the WAV matching probe dry of performance gestures.
  if(!bpm || !voice.arp(0)) return new Int16Array(voice.memory.buffer,voice.play(note),131072);
  voice.bpm(bpm);
  const notes=note>127 ? [note-128,note-125,note-121] : [note];
  const raw=new Int16Array(131072);
  for(const n of notes) voice.key(n,96);
  raw.set(new Int16Array(voice.memory.buffer,voice.block(49152),98304));
  for(const n of notes) voice.key(n,0);
  raw.set(new Int16Array(voice.memory.buffer,voice.block(16384),32768),98304);
  return raw;
}

// Browser controls
const $ = id => document.getElementById(id);
const statusLine = msg => $('status').textContent=msg;
const ctx = document.querySelector('canvas').getContext('2d');
const pixels = ctx.createImageData(240,240);
let current, engine, page, saved, audio, player;
const dials = [];
function redraw() {
  const frame = new Uint16Array(api.memory.buffer,api.draw(page),240*240);
  for (let i=0;i<frame.length;i++) {
    const x=frame[i];
    pixels.data.set([x>>11<<3,(x>>5&63)<<2,(x&31)<<3,255],4*i);
  }
  ctx.putImageData(pixels,0,0);
  for (const b of $('pages').children) b.setAttribute('aria-pressed', Number(b.value)===page);
  dials.forEach(({box,knob},i)=>{
    const label=text(api.label(i)), value=text(api.label(i+4)), pct=api.percent(i);
    box.hidden=!label;
    box.querySelector('small').textContent=label;
    box.querySelector('b').textContent=value;
    knob.style.setProperty('--pos',pct*2.8+'deg');
    knob.setAttribute('aria-label',label);
    knob.setAttribute('aria-valuenow',pct);
    knob.setAttribute('aria-valuetext',value);
    for(const b of box.querySelectorAll('button')) b.ariaLabel=(b.value==='1'?'Increase ':'Decrease ')+label;
  });
  $('undo').disabled=!current.turns.length;
}
function turn(k,delta) {
  if(current.turns.length>=4096) return statusLine('Edit limit reached. Save this copy or undo a turn.');
  const step=[page,k,delta];
  api.turn(...step);
  if(loop && !loop.original) loop.voice.turn(...step);
  current.turns.push(step);

  redraw();
}
for(let i=0;i<4;i++) {
  const box=document.createElement('div');
  box.className='dial';
  box.innerHTML='<small></small><div class="knob" tabindex="0" role="slider"></div><b></b><button value="-1">−</button><button value="1">+</button>';
  const knob=box.querySelector('.knob');
  let y;
  knob.onpointerdown=e=>{knob.setPointerCapture(e.pointerId); y=e.clientY};
  knob.onpointermove=e=>{
    if(!knob.hasPointerCapture(e.pointerId)) return;
    const dy=Math.trunc((y-e.clientY)/(e.shiftKey?9:2));
    if(dy) { turn(i,Math.max(-12,Math.min(12,dy))); y=e.clientY; }
  };
  knob.onkeydown=e=>{
    const d={ArrowUp:1,ArrowRight:1,ArrowDown:-1,ArrowLeft:-1}[e.key];
    if(d){ e.preventDefault(); turn(i,d); }
  };
  for(const b of box.querySelectorAll('button')) b.onclick=()=>turn(i,Number(b.value));
  $('dials').append(box);
  dials.push({box,knob});
}
function openPatch(patch) {
  const next=checked(patch);
  if(current && JSON.stringify(current)!==saved && !confirm('Discard the unsaved variation?')) {
    $('engine').value=engine.name;
    $('preset').value=current.preset;
    return;
  }
  applyPatch(api,patch);
  engine=next;
  current=patch;
  saved=JSON.stringify(current);
  $('engine').value=engine.name;
  $('preset').replaceChildren(...engine.bank.map((p,i)=>new Option(p,i)));
  $('preset').value=patch.preset;
  $('name').value=patch.name;
  page=patch.turns.at(-1)?.[0] ?? engine.pages.keys().next().value;
  $('pages').replaceChildren();
  for(const [id,title] of engine.pages) {
    const button=document.createElement('button');
    button.value=id;
    button.textContent=title;
    button.onclick=()=>{page=id; redraw()};
    $('pages').append(button);
  }
  redraw();
  syncControls();
  refreshLoop();
  statusLine('Loaded '+patch.name+' · '+engine.name);
  return true;
}
$('restore').onclick=()=>{
  const factory=base(engine,current.preset);
  if(!confirm('Reset the working sound to '+factory.name+'? Saved copies and FM-1 slots stay intact.')) return;
  current=factory;
  $('name').value=current.name;
  applyPatch(api,current);
  syncControls();
  refreshLoop();
  redraw();
  statusLine('Restored '+current.name+' in the editor only.');
};
$('undo').onclick=()=>{
  page=current.turns.pop()[0];
  applyPatch(api,current);
  syncControls();
  refreshLoop();

  redraw();
};
$('name').oninput=()=>{current.name=$('name').value};
function safely(fn) {
  return async()=>{try{await fn()}catch(err){statusLine(err.message)}};
}
let loop, generation=0;
function stop() {
  generation++;
  player?.stop();
  player=null;
  releasePads();
  if(loop) {
    clearInterval(loop.timer);
    clearInterval(loop.light);
    for(const node of loop.nodes) node.stop();
    loop=null;
  }
  $('stop').disabled=true;
}
function startLoop(original) {
  const name=$('note').value;
  const {api:voice}=studio();
  applyPatch(voice,{...current,name:'Preview'},original);
  const generate=sequencer(voice,name);
  stream(voice,original,generate,false);
  statusLine((original?'Original':'Live edit')+' · '+$('note').selectedOptions[0].text);
}
function stream(voice,original,generate,live) {
  const run={voice,original,nodes:new Set(),live};
  let next=audio.currentTime+0.006;
  const frames=live?512:2048;
  function pump() {
    // Limit scheduling to about a tenth of a second so edits respond promptly.
    if(loop!==run) return;
    if(live && !activeNotes.size && audio.currentTime-run.last>4) { stop(); return; }
    if(next<audio.currentTime) next=audio.currentTime+0.004;
    voice.bpm(Number($('tempo').value));
    const through=audio.currentTime+(live?0.035:0.09);
    while(next<through) {
      const raw=generate(frames,Number($('tempo').value));
      const b=audio.createBuffer(2,frames,44100);
      for(let i=0;i<2;i++) {
        const channel=b.getChannelData(i);
        for(let j=0;j<frames;j++) channel[j]=raw[j*2+i]/65536;
      }
      const node=audio.createBufferSource();
      node.buffer=b;
      node.connect(audio.destination);
      run.nodes.add(node);
      node.onended=()=>run.nodes.delete(node);
      node.start(next);
      next+=b.duration;
    }
  }
  loop=run;
  if(live) queueMicrotask(pump); else pump();
  run.timer=setInterval(pump,live?10:20);
  run.last=audio.currentTime;
  if(live || voice.arp(0)) run.light=setInterval(()=>pulse(voice.sounding()),32);
}
function refreshLoop() {
  if(loop?.live) { stop(); return; }
  if(loop) { stop(); startLoop(false); $('stop').disabled=false; }
}
$('stop').onclick=()=>{stop(); statusLine('Stopped')};
$('note').onchange=()=>{
  const continuous=Object.hasOwn(phrases,$('note').value);
  if(loop?.live) return;
  if(loop) { if(continuous) refreshLoop(); else stop(); }
};
document.addEventListener('visibilitychange',()=>{if(document.hidden) stop()});
async function play(original) {
  stop();
  const ticket=generation;
  audio ??= new AudioContext();
  await audio.resume();
  if(ticket!==generation) return;
  $('stop').disabled=false;
  if(Object.hasOwn(phrases,$('note').value)) return startLoop(original);
  const raw=render({...current,name:'Preview'},Number($('note').value),original,Number($('tempo').value));
  const buffer=audio.createBuffer(2,65536,44100);
  let peak=0;
  for(let i=0;i<2;i++){
    const channel=buffer.getChannelData(i);
    for(let j=0;j<channel.length;j++){
      peak=Math.max(peak,Math.abs(raw[j*2+i]));
      channel[j]=raw[j*2+i]/65536*Math.min(1,(65535-j)/512);
    }
  }
  player=audio.createBufferSource();
  player.buffer=buffer;
  player.connect(audio.destination);
  player.start();
  statusLine(peak ? (original?'Original · '+engine.bank[current.preset]:'Edited · '+current.name) :
    'Silent preview. Check levels or choose a built-in source.');
}
$('play').onclick=safely(()=>play(false));
$('compare').onclick=safely(()=>play(true));
const prefix='doinua.workshop.'+revision+'.';
function library(selected) {
  const entries=Object.keys(localStorage).filter(k=>k.startsWith(prefix)).sort().reverse();
  $('library').replaceChildren();
  for(const key of entries) {
    try {
      const p=JSON.parse(localStorage.getItem(key));
      checked(p);
      $('library').add(new Option(p.name+' · '+p.engine+' · '+new Date(Number(key.slice(prefix.length))).toLocaleString(),key));
    } catch { continue; }
  }
  if(selected) $('library').value=selected;
  const empty=!$('library').length;
  $('open').disabled=$('delete').disabled=empty;
  if(empty) $('library').add(new Option('No saved copies',''));
}
$('save').onclick=safely(()=>{
  checked(current);
  let n=Date.now();
  while(localStorage.getItem(prefix+n)!==null) n++;
  localStorage.setItem(prefix+n,JSON.stringify(current));
  saved=JSON.stringify(current);
  library(prefix+n);
  statusLine('Saved a local copy of '+current.name);
});
$('open').onclick=safely(()=>openPatch(JSON.parse(localStorage.getItem($('library').value))));
$('delete').onclick=safely(()=>{
  if(!confirm('Delete this saved copy? '+$('library').selectedOptions[0].text)) return;
  localStorage.removeItem($('library').value);
  library();
  statusLine('Removed the saved copy. The editor is unchanged.');
});
function download(patch) {
  checked(patch);
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([JSON.stringify(patch)],{type:'application/json'}));
  a.download=patch.name.replace(/[^a-z0-9 -]/gi,'_')+'.doinua.json';
  a.click();
  setTimeout(()=>URL.revokeObjectURL(a.href),30000);
}
$('export').onclick=safely(()=>download(current));
$('import').onclick=()=>$('file').click();
$('file').onchange=safely(async()=>{
  const file=$('file').files[0];
  $('file').value='';
  if(!file) return;
  if(file.size>100000) throw Error('Preset file too large.');
  const patch=JSON.parse(await file.text());
  checked(patch);
  openPatch({version:revision, name:patch.name, engine:patch.engine, preset:patch.preset, turns:patch.turns, payload:patch.payload,fx:patch.fx,arp:patch.arp});
});
/*KEYBOARD*/
for (const e of engines) $('engine').add(new Option(e.name,e.name));
$('engine').onchange=()=>openPatch(base(engines.find(e=>e.name===$('engine').value),0));
$('preset').onchange=()=>openPatch(base(engine,Number($('preset').value)));
openPatch(base(engines.find(e=>e.name==='Juno-106'),0));
safely(()=>library())();
