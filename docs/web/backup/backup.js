// SPDX-License-Identifier: GPL-3.0-only
import {capture,inspect} from './archive.js';
import {FM1,crc32,decode,keyName,SLOTS,RATE} from '../samples/smx.js';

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
// ZIP store method. Filenames come from the fixed slot labels and validated
// key numbers. At most 55 entries, all well within the ZIP32 limits.
function zip(files) {
  const local=[],central=[];
  let offset=0,size=0;
  for (const {path,render} of files) {
    const name=new TextEncoder().encode(path),data=new Uint8Array(render());
    const header=new DataView(new ArrayBuffer(30));
    header.setUint32(0,0x04034b50,true);
    header.setUint16(4,20,true);
    header.setUint16(12,33,true); // 1980-01-01, no timestamp in the project
    header.setUint32(14,crc32(data),true);
    header.setUint32(18,data.length,true);
    header.setUint32(22,data.length,true);
    header.setUint16(26,name.length,true);
    const entry=new DataView(new ArrayBuffer(46));
    entry.setUint32(0,0x02014b50,true);
    entry.setUint16(4,20,true);
    new Uint8Array(entry.buffer,6,26).set(new Uint8Array(header.buffer,4));
    entry.setUint32(42,offset,true);
    local.push(header,name,data);
    central.push(entry,name);
    offset+=30+name.length+data.length;
    size+=46+name.length;
  }
  const end=new DataView(new ArrayBuffer(22));
  end.setUint32(0,0x06054b50,true);
  end.setUint16(8,files.length,true);
  end.setUint16(10,files.length,true);
  end.setUint32(12,size,true);
  end.setUint32(16,offset,true);
  return new Blob([...local,...central,end],{type:'application/zip'});
}
const player=el('player');
let current=null;
function stopPreview() {
  player.pause();
  if (current) {
    URL.revokeObjectURL(player.src);
    player.removeAttribute('src');
    player.load();
    current.textContent='Listen';
    current=null;
  }
}
player.onended=stopPreview;
async function preview(button,render) {
  const stopping=current===button;
  stopPreview();
  if (stopping) return;
  current=button;
  button.textContent='Stop';
  player.src=URL.createObjectURL(new Blob([render()],{type:'audio/wav'}));
  try {await player.play();}
  catch(e) {
    if (current===button && e.name!=='AbortError') {
      stopPreview();
      say('Playback unavailable. Save the WAV to hear it.');
    }
  }
}
function show(text) {
  const {version,records,audio}=inspect(text);
  const sum=rows=>rows.reduce((s,r)=>s+r.length,0);
  el('summary').textContent=(version[6]?'Learn':'Studio')+' · '+sum(records.slice(0,120))+' song bytes · '+
    records[120].length+' settings bytes · '+records[121].length+' USER bytes';
  el('content').replaceChildren();
  const files=[];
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
      const label=document.createElement('span'),duration=document.createElement('span');
      label.textContent=name;
      duration.className='duration';
      duration.textContent=(len/RATE).toFixed(2)+' s';
      label.append(duration);
      row.append(label);
      const render=()=>wav(decode(bytes,start,len));
      const path=i===2?'SAMPLE.wav':SLOTS[i]+'/'+String(key+1).padStart(2,'0')+' '+keyName(key)+'.wav';
      files.push({path,render});
      const listen=document.createElement('button');
      listen.className='listen';
      listen.textContent='Listen';
      listen.onclick=()=>preview(listen,render);
      button.className='wav';
      button.textContent='Save WAV';
      button.onclick=()=>download(name+'.wav',render(),'audio/wav');
      row.append(listen,button);
      el('content').append(row);
    }
  });
  el('bundle').hidden=!files.length;
  el('bundle').onclick=()=>download('Doinua-audio.zip',zip(files),'application/zip');
  el('save').onclick=()=>download('Doinua-'+new Date().toISOString().replaceAll(':','-')+'.json',text,'application/json');
  el('results').hidden=false;
}
async function run(fn) {
  stopPreview();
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
