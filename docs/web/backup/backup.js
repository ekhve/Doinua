// SPDX-License-Identifier: GPL-3.0-only
import {capture,inspect} from './archive.js';
import {FM1,decode,keyName,SLOTS,RATE} from '../samples/smx.js';

const el=id=>document.getElementById(id);
const say=text=>el('message').textContent=text;
function download(name,data,type) {
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([data],{type}));
  a.download=name;
  a.click();
  setTimeout(()=>URL.revokeObjectURL(a.href),30000);
}
function wav(pcm) {
  const n=pcm.length*2,v=new DataView(new ArrayBuffer(44+n));
  const tag=(i,s)=>[...s].forEach((c,j)=>v.setUint8(i+j,c.charCodeAt(0)));
  tag(0,'RIFF'); v.setUint32(4,36+n,true); tag(8,'WAVEfmt ');
  v.setUint32(16,16,true); v.setUint16(20,1,true); v.setUint16(22,1,true);
  v.setUint32(24,RATE,true); v.setUint32(28,2*RATE,true);
  v.setUint16(32,2,true); v.setUint16(34,16,true);
  tag(36,'data'); v.setUint32(40,n,true);
  pcm.forEach((value,i)=>v.setInt16(44+2*i,value,true));
  return v.buffer;
}
function show(text) {
  const {version,records,audio}=inspect(text);
  const sum=rows=>rows.reduce((s,r)=>s+r.length,0);
  el('summary').textContent=(version[6]?'Learn':'Studio')+' · '+sum(records.slice(0,120))+' song bytes · '+
    records[120].length+' settings bytes · '+records[121].length+' USER bytes';
  el('content').replaceChildren();
  audio.forEach(({keys,bytes},i)=>{
    const rows=i===2 && bytes.length ? [{start:0,len:bytes.length*2}] : keys;
    if (!rows.length) {
      const row=document.createElement('div');
      row.textContent=SLOTS[i]+' · Empty';
      el('content').append(row);
    }
    for (const {key,start,len} of rows) {
      const row=document.createElement('div'),button=document.createElement('button');
      const name=SLOTS[i]+(i===2?'':' · '+keyName(key));
      row.textContent=name+' · '+(len/RATE).toFixed(2)+' s';
      button.textContent='Save WAV';
      button.onclick=()=>download(name+'.wav',wav(decode(bytes,start,len)),'audio/wav');
      row.append(button);
      el('content').append(row);
    }
  });
  el('save').onclick=()=>download('Doinua-'+new Date().toISOString().replaceAll(':','-')+'.json',text,'application/json');
  el('results').hidden=false;
}
async function run(fn) {
  el('results').hidden=true;
  el('start').disabled=el('open').disabled=true;
  try {await fn();}
  catch(e) {say('Stopped. '+e.message);}
  finally {
    el('start').disabled=el('open').disabled=false;
    el('progress').hidden=true;
  }
}
el('open').onclick=()=>el('file').click();
el('file').onchange=()=>run(async()=>{
  const file=el('file').files[0];
  el('file').value='';
  if (!file) return;
  if (file.size>900000) throw Error('This file is too large for a Doinua project.');
  show(await file.text());
  say('File checks passed. Nothing was sent to the FM-1.');
});
el('start').onclick=()=>run(async()=>{
  if (!navigator.requestMIDIAccess) throw Error('Use Chrome or Edge with Web MIDI over HTTPS.');
  say('Allow MIDI and SysEx to read the FM-1.');
  const access=await navigator.requestMIDIAccess({sysex:true});
  const pick=ports=>{
    const candidates=[...ports.values()].filter(p=>p.state==='connected' && /felucca|fm-?1\b|doinua/i.test(p.name));
    if(candidates.length!==1) throw Error('Connect exactly one FM-1 and retry.');
    return candidates[0];
  };
  const input=pick(access.inputs),output=pick(access.outputs);
  const device=new FM1(wire=>output.send(wire));
  input.onmidimessage=e=>device.receive(e.data);
  try {
    const text=await capture((...args)=>device.ask(...args),(phase,n,total)=>{
      el('progress').hidden=false;
      el('progress').max=total;
      el('progress').value=n;
      say(phase+' · '+Math.floor(100*n/total)+'%');
    });
    show(text);
    say('Read and verified. Choose Download backup to keep the file.');
  } finally { input.onmidimessage=null; }
});
