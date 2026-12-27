// SPDX-License-Identifier: GPL-3.0-only
// USER slots are stable identifiers. The displayed order can change on refresh.
const userRecords=new Map();
let port, input, pending=false, cancelling=false;
function userPatch(record) {
  const [slot,id,p,n,len]=record;
  const e=engines.find(x=>x.e===id);
  if(!slot || !e || !n || n>12 || record.length!==5+n+len)
    throw Error('Unsupported USER record. Check firmware compatibility.');
  const patch=base(e,p===255?e.bank.length-1:p);
  patch.name=String.fromCharCode(...record.slice(5,5+n));
  patch.payload=Array.from(record.slice(5+n));
  checked(patch);
  return patch;
}
function encodeUser(patch,slot=1) {
  const e=checked(patch), name=patch.name.trim();
  if(!/^[ -~]{1,12}$/.test(name)) throw Error('Use 1–12 printable ASCII characters for the USER name.');
  const {api:voice}=studio();
  applyPatch(voice,patch);
  const n=voice.capture();
  if(!n) throw Error('This patch cannot be saved on the FM-1.');
  let data=new Uint8Array(voice.memory.buffer,voice.payload(),n);
  // The workshop cannot hear MY KIT. Its fallback voice must never replace
  // a saved sample link, even when the synth underneath has been edited.
  if(patch.payload && !patch.turns.length && !patch.fx) data=patch.payload;
  else if(patch.payload?.[0]&0x40) {
    if(!(data[0]&0x40)) throw Error('Cannot preserve the vocoder settings.');
    data.set(patch.payload.slice(-6),n-6);
  }
  return [slot,e.e,patch.preset===e.bank.length-1?255:patch.preset,name.length,data.length,
    ...new TextEncoder().encode(name),...data];
}
const message=s=>$('message').textContent=s;
function usbControls() {
  $('connect').disabled=pending;
  $('slots').disabled=pending;
  $('copy').disabled=pending || !port;
  for(const id of ['replace','backup','read']) $(id).disabled=pending || !port || !userRecords.size;
}
function usbAction(fn) {
  return async()=>{
    if(pending) return;
    pending=true;
    usbControls();
    try { await fn(); }
    catch(err) { message(err.message+' Refresh before trying again.'); port=null; }
    finally { pending=false; $('cancel').disabled=true; usbControls(); }
  };
}
async function scan() {
  const next=new Map();
  for(let i=0;i<=255;i++) {
    const reply=await port.ask(0x49,[0,i]);
    if(reply[0]===2) break;
    if(reply[0]!==1 || next.has(reply[1]) || i===255) throw Error('Could not read the USER catalogue.');
    const record=reply.slice(1);
    userPatch(record);
    next.set(record[0],record);
  }
  userRecords.clear();
  $('slots').replaceChildren();
  for(const [slot,record] of next) {
    userRecords.set(slot,record);
    $('slots').add(new Option('USER '+slot+' · '+userPatch(record).name,slot));
  }
  if(!next.size) $('slots').add(new Option('No saved USER sounds',''));
}
$('connect').onclick=usbAction(async()=>{
  if(!navigator.requestMIDIAccess) throw Error('Web MIDI requires a supported browser and secure context.');
  const midi=await navigator.requestMIDIAccess({sysex:true});
  const only=map=>{
    const candidates=[...map.values()].filter(p=>p.state==='connected' && /felucca|fm-?1\b/i.test(p.name));
    if(candidates.length!==1) throw Error('Connect exactly one FM-1.');
    return candidates[0];
  };
  if(input) input.onmidimessage=null;
  input=only(midi.inputs);
  const output=only(midi.outputs);
  const link=new transport.FM1(w=>output.send(w));
  input.onmidimessage=event=>link.receive(event.data);
  port=link;
  message('Reading USER sounds…');
  await scan();
  message(output.name+' · '+userRecords.size+' USER sounds');
});
const selected=()=>userRecords.get(Number($('slots').value));
$('read').onclick=safely(()=>{
  const patch=userPatch(selected());
  if(openPatch(patch) && (patch.payload[0]&0x40) && (patch.payload.at(-6)&63))
    message('MY KIT link preserved. The browser previews the built-in voice.');
});
$('backup').onclick=safely(()=>download(userPatch(selected())));
$('cancel').onclick=()=>{cancelling=true};
async function sendUser(replace) {
  const previous=replace?selected():null;
  const slot=previous?.[0]??1;
  let record;
  try { record=encodeUser(current,slot); }
  catch(err) { message(err.message); return; }
  const action=replace?'Replace USER '+slot+' · '+userPatch(previous).name+' with ':'Save new USER sound ';
  if(!confirm(action+current.name+'? Confirm on the instrument to finish.')) return;
  const token=crypto.getRandomValues(new Uint8Array(1))[0];
  cancelling=false;
  let response=await port.ask(0x49,[1,token,...record,...(previous||[])]);
  const dest=response[1];
  const deadline=Date.now()+90000;
  while(response[0]===3 || response[0]===4) {
    if(Date.now()>deadline) throw Error('Timed out. Check the FM-1 before retrying.');
    const waiting=response[0]===3;
    $('cancel').disabled=!waiting;
    message(waiting?'Check USER '+dest+' on the FM-1. HOME confirms. Another button cancels.':'Saving USER '+dest+'…');
    await new Promise(resolve=>setTimeout(resolve,250));
    response=await port.ask(0x49,[waiting && cancelling?3:2,token]);
  }
  if(response[0]===6) { message('Cancelled. No USER sound was written.'); return; }
  if(response[0]!==5 || !dest || response[1]!==dest || (replace && dest!==slot))
    throw Error('Save refused or unconfirmed. Stop playback and check the destination.');
  await scan();
  const actual=userRecords.get(dest);
  record[0]=dest;
  if(!actual || actual.length!==record.length || record.some((b,i)=>actual[i]!==b))
    throw Error('Read-back did not match. Check the device.');
  $('slots').value=dest;
  message('Verified USER '+dest+' · '+userPatch(actual).name);
}
$('copy').onclick=usbAction(()=>sendUser(false));
$('replace').onclick=usbAction(()=>sendUser(true));
usbControls();
