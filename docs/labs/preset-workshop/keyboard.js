// SPDX-License-Identifier: GPL-3.0-only
// Physical layout F3..G5. Desktop lower row plays the pickup to middle C.
const shortcuts='ZSXDCFVQ2W3ER5T6Y7UI9O0P[=]';
const names=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'];
const noteName=n=>names[n%12]+(Math.floor(n/12)-1);
const pads=[], activeNotes=new Map(), presses=new Map();
const velocities=new Map(), pedal=new Set(), deferred=new Set();
let playingMode='keys', octave=0, hold=false;
const arpFields=['order','rate','span','gate','pattern'];
for(const [i,count] of [[1,13],[2,7],[5,28]]) {
  for(let k=0;k<count;k++) $(arpFields[i-1]).add(new Option(text(api.arpName(i,k)),k));
}
for(let n=1;n<=4;n++) $('span').add(new Option(n,n));
[15,30,50,75,98].forEach((value,i)=>$('gate').add(new Option(value+'%',i)));
names.forEach((v,i)=>$('root').add(new Option(v,i)));
for(let i=0;api.scaleName(i);i++) $('scale').add(new Option(text(api.scaleName(i)),i));
const isOn=id=>$(id).getAttribute('aria-pressed')==='true';
function syncControls() {
  const enabled=!!api.arp(0);
  $('arp').setAttribute('aria-pressed',enabled);
  $('arpControls').hidden=!enabled;
  $('gate').length=5;
  if(api.arp(7)) $('gate').add(new Option(Math.round(api.arp(7)*100/128)+'% preset',5));
  arpFields.forEach((name,i)=>$(name).value=api.arp(i+1));
  $('arpinfo').textContent=current.arp?'Custom ARP · workshop only':api.arp(6)?'Factory ARP':'';
  fxInputs.forEach((input,i)=>{
    input.value=api.fx(i);
    input.previousElementSibling.value=input.value;
  });
}
function changeArp() {
  current.arp=[Number(isOn('arp')),...arpFields.map(id=>Number($(id).value))];
  api.configure(...current.arp);
  syncControls();
  if(loop?.live) {
    // Retrigger the held tones with the new clock without losing a held chord.
    const notes=[...activeNotes.keys()];
    for(const n of notes) loop.voice.key(n,0);
    loop.voice.configure(...current.arp);
    for(const n of notes) loop.voice.key(n,velocities.get(n));
  } else refreshLoop();
}
$('arp').onclick=()=>{
  $('arp').setAttribute('aria-pressed',!isOn('arp'));
  changeArp();
};
for(const id of arpFields) $(id).onchange=changeArp;
const fxInputs=['Drive','Chorus','Delay','Reverb','Crush','Tone','Dirt mix'].map(name=>{
  const label=document.createElement('label');
  label.textContent=name;
  const output=document.createElement('output');
  const input=document.createElement('input');
  input.type='range';
  input.max=127;
  input.setAttribute('aria-label',name);
  input.oninput=()=>{
    output.value=input.value;
    current.fx=fxInputs.map(x=>Number(x.value));
    api.setFx(...current.fx);
    if(loop && !loop.original) loop.voice.setFx(...current.fx);
  };
  label.append(output,input);
  $('effects').append(label);
  return input;
});
$('fxbutton').onclick=()=>{
  $('effects').hidden=!$('effects').hidden;
  $('fxbutton').setAttribute('aria-expanded',!$('effects').hidden);
};
function degree(n) { return api.degree(Number($('scale').value),Number($('root').value),n); }
function tones(n) {
  if(playingMode==='keys') return [n];
  if(!degree(n)) return [];
  if(playingMode==='scaleMode') return [n];
  const notes=[n];
  for(let j=1;notes.length<Number($('voicing').value) && j<=24;j++) {
    if(degree(n+j) && (degree(n+j)-degree(n)+7)%7===notes.length*2) notes.push(n+j);
  }
  return notes;
}
function chordName(notes) {
  const [n,t,f,s]=notes;
  if(s && s-n===9 && f-n===6) return names[n%12]+'°7';
  const quality=f-n===6?(s?'ø':'°'):f-n===8?'+':t-n===3?'m':'';
  return names[n%12]+quality+(s?s-n===11?'M7':'7':'');
}
function releasePads() {
  presses.clear();
  velocities.clear();
  pedal.clear();
  deferred.clear();
  activeNotes.clear();
  for(const pad of pads) pad.classList.remove('held','pulse');
  $('playing').textContent='Play the pads or type the letters · Esc stops';
}
function pulse(note) {
  for(const pad of pads) pad.classList.toggle('pulse',pad.note===note);
}
function illuminate() {
  for(const pad of pads) pad.classList.toggle('held',activeNotes.has(pad.note));
  const notes=[...activeNotes.keys()].sort((a,b)=>a-b);
  $('playing').textContent=notes.length ? notes.map(noteName).join('  ·  ') : 'Play the pads or type the letters · Esc stops';
}
function release(id) {
  const notes=presses.get(id);
  if(!notes) return;
  presses.delete(id);
  for(const note of notes) {
    const count=activeNotes.get(note)-1;
    if(count) activeNotes.set(note,count);
    else {
      activeNotes.delete(note);
      velocities.delete(note);
      if(loop?.live) loop.voice.key(note,0);
    }
  }
  if(loop?.live) loop.last=audio.currentTime;
  illuminate();
}
function strike(id,pad,velocity=96) {
  if(!pad || pad.disabled) return;
  const notes=tones(pad.note).filter(n=>n<=127);
  if(!notes.length) return;
  if(!loop?.live) {
    const down=[...pedal];
    stop();
    for(const channel of down) pedal.add(channel);
    audio ??=new AudioContext({latencyHint:'interactive'});
    const {api:voice}=studio();
    applyPatch(voice,{...current,name:'Preview'});
    stream(voice,false,n=>new Int16Array(voice.memory.buffer,voice.block(n),2*n),true);
    $('stop').disabled=false;
  }
  if(audio.state!=='running') audio.resume().catch(err=>{ stop(); statusLine(err.message); });
  if(hold) id=String(id).startsWith('midi:') ? id+':held' : 'hold'+pad.note;
  if(presses.has(id)) { if(hold) release(id); return; }
  if(new Set([...activeNotes.keys(),...notes]).size>16) {
    statusLine('Release a few notes first. The ARP holds up to 16 notes.');
    return;
  }
  presses.set(id,notes);
  for(const n of notes) {
    if(!activeNotes.has(n)) {
      velocities.set(n,velocity);
      loop.voice.key(n,velocity);
    }
    activeNotes.set(n,(activeNotes.get(n)||0)+1);
  }
  illuminate();
}
const narrow=matchMedia('(max-width:720px)');
narrow.addEventListener('change',()=>layoutKeys(false));
function layoutKeys(reset=true) {
  if(reset && loop?.live) stop();
  const chords=playingMode==='chordMode';
  $('root').hidden=$('scale').hidden=playingMode==='keys';
  $('voicing').hidden=!chords;
  for(const opt of $('scale').options) {
    opt.disabled=chords && !Array.from({length:12},(_,n)=>api.degree(Number(opt.value),0,n)).includes(7);
  }
  if($('scale').selectedOptions[0].disabled) $('scale').value=0;
  $('oct').textContent='Oct '+(octave>0?'+':'')+octave;
  $('lower').disabled=octave===-2;
  $('higher').disabled=octave===2;
  let white=0;
  pads.forEach((pad,i)=>{
    const n=pad.note=53+i+12*octave, black=names[n%12].includes('♯');
    const notes=tones(n);
    if(narrow.matches && i===12) white=0;
    pad.disabled=!notes.length;
    pad.classList.toggle('black',black);
    pad.classList.toggle('root',playingMode!=='keys' && degree(n)===1);
    pad.style.gridColumn=(white*2+(black?0:1))+' / span 2';
    pad.style.gridRow=(black?1:2)+(narrow.matches && i>=12?2:0);
    if(!black) white++;
    const label=notes.length>1?chordName(notes):noteName(n);
    pad.firstElementChild.textContent=label;
    pad.title=notes.length?notes.map(noteName).join(' '):'Outside scale';
    pad.setAttribute('aria-label',label+' · '+shortcuts[i]);
  });
}
for(let i=0;i<27;i++) {
  const pad=document.createElement('button');
  pad.className='pad';
  pad.append(document.createElement('span'),document.createElement('kbd'));
  pad.lastElementChild.textContent=shortcuts[i];
  pad.onpointerdown=e=>{
    if(e.button!==0) return;
    e.preventDefault();
    pad.setPointerCapture(e.pointerId);
    strike(e.pointerId,pad);
  };
  pad.onpointerup=pad.onlostpointercapture=pad.onpointercancel=e=>release(e.pointerId);
  pad.onkeydown=e=>{
    if(e.code==='Space'||e.code==='Enter') {
      e.preventDefault();
      if(!e.repeat) strike(e.code,pad);
    }
  };
  pad.oncontextmenu=e=>e.preventDefault();
  pads.push(pad);
  $('keybed').append(pad);
}
const modes=['keys','scaleMode','chordMode'];
for(const id of modes) $(id).onclick=()=>{
  playingMode=id;
  for(const button of modes) $(button).setAttribute('aria-pressed',id===button);
  layoutKeys();
};
for(const id of ['root','scale','voicing']) $(id).onchange=layoutKeys;
$('lower').onclick=()=>{ octave--; layoutKeys(); };
$('higher').onclick=()=>{ octave++; layoutKeys(); };
$('hold').onclick=()=>{
  if(loop?.live) stop();
  hold=!hold;
  $('hold').setAttribute('aria-pressed',hold);
};
window.addEventListener('keydown',e=>{
  if(e.code==='Escape') { stop(); return; }
  if(e.ctrlKey||e.altKey||e.metaKey||e.target.matches('input:not([type=range]),textarea,[contenteditable]')) return;
  const i=e.key.length===1 ? shortcuts.indexOf(e.key.toUpperCase()) : -1;
  if(i<0) return;
  e.preventDefault();
  if(!e.repeat) strike(e.code,pads[i]);
});
window.addEventListener('keyup',e=>release(e.code));
window.addEventListener('blur',()=>{ if(loop?.live) stop(); });
layoutKeys();

// Controller input has no MIDI output and shares no handlers with USB transfer.
let midiAccess, controller;
function clearController(channel) {
  const prefix=channel===undefined?'midi:':'midi:'+channel+':';
  for(const id of presses.keys()) if(String(id).startsWith(prefix)) release(id);
  for(const id of deferred) if(id.startsWith(prefix)) deferred.delete(id);
  if(channel===undefined) pedal.clear();
  else pedal.delete(channel);
}
function receiveKey(event) {
  if(document.hidden || event.currentTarget!==controller) return;
  const [status,key,value]=event.data;
  const channel=status&15, command=status&240, id='midi:'+channel+':'+key;
  if(command===176) {
    if(key===120 || key===123) clearController(channel);
    if(key===64 || key===121) {
      if(key===64 && value>=64) pedal.add(channel);
      else {
        pedal.delete(channel);
        for(const pending of deferred) if(pending.startsWith('midi:'+channel+':')) {
          deferred.delete(pending);
          release(pending);
        }
      }
    }
  } else if(command===144 && value) {
    // Retrigger even if the previous strike is sustained by the pedal.
    deferred.delete(id);
    release(id);
    strike(id,{note:key},value);
  } else if(command===128 || command===144) {
    if(pedal.has(channel) && presses.has(id)) deferred.add(id);
    else release(id);
  }
}
function selectController() {
  controller?.removeEventListener('midimessage',receiveKey);
  clearController();
  controller=midiAccess?.inputs.get($('midiSource').value);
  controller?.addEventListener('midimessage',receiveKey);
  $('midiStatus').textContent=controller?'Listening · all channels':'Choose a keyboard';
}
function listControllers() {
  const selector=$('midiSource');
  const inputs=[...midiAccess.inputs.values()].filter(p=>p.state==='connected');
  selector.replaceChildren(new Option('Choose input',''));
  for(const p of inputs) selector.add(new Option(p.name || 'MIDI keyboard',p.id));
  if(controller && inputs.includes(controller)) selector.value=controller.id;
  else selectController();
  selector.hidden=!inputs.length;
  if(!inputs.length) $('midiStatus').textContent='Connect a MIDI keyboard';
}
$('midiSource').onchange=selectController;
$('midiEnable').onclick=async()=>{
  const button=$('midiEnable'), status=$('midiStatus');
  if(midiAccess) {
    midiAccess.removeEventListener('statechange',listControllers);
    midiAccess=null;
    selectController();
    $('midiSource').hidden=true;
    button.setAttribute('aria-pressed',false);
    status.textContent='MIDI input off';
    return;
  }
  if(!navigator.requestMIDIAccess) {
    status.textContent='Use a Web MIDI browser on HTTPS, such as Chrome.';
    return;
  }
  button.disabled=true;
  try {
    audio ??=new AudioContext({latencyHint:'interactive'});
    await audio.resume();
    midiAccess=await navigator.requestMIDIAccess({sysex:false});
    midiAccess.addEventListener('statechange',listControllers);
    button.setAttribute('aria-pressed',true);
    listControllers();
  } catch(err) {
    status.textContent='MIDI unavailable. '+err.message;
  } finally { button.disabled=false; }
};
