// SPDX-License-Identifier: GPL-3.0-only
// D-515. A kit draft lives entirely in the browser. Always budget the
// continuous stream (two samples per byte), not rounded durations per key.
import * as smx from './smx.js';
export const capacities=[19*4096,19*4096,27*4096];
export const roles=['Kick','Hat','Snare','Open hat','Clap','Shaker','Rim','Tom 1','Ghost','Tom 2','Perc','Tom 3'];
export const blank=()=>Array(smx.KEYS).fill(null);
export const limit=30*smx.RATE;
export function budget(pads,cap) {
  const count=pads.filter(Boolean).length;
  const samples=pads.reduce((n,p)=>n+(p?.samples.length||0),0);
  const bytes=Math.ceil(samples/2);
  return {count,samples,bytes,left:2*cap-samples,ok:count>0 && bytes<=cap};
}
export function pack(pads,cap) {
  if (!budget(pads,cap).ok) throw Error('Empty kit or too long for this slot.');
  return smx.buildKit(pads.flatMap((p,key)=>p?[{key,samples:p.samples}]:[]));
}
export function unpack({keys,bytes},slot) {
  const pads=blank(), pcm=smx.decode(bytes,0,bytes.length*2);
  if (slot===2 && pcm.length) return [{name:'Sample take',samples:pcm}];
  for (const {key,start,len} of keys) {
    if (key>=smx.KEYS || pads[key] || !len || start+len>pcm.length) throw Error('Invalid FM-1 pad map.');
    pads[key]={name:smx.SLOTS[slot]+' · '+smx.keyName(key),samples:pcm.slice(start,start+len)};
  }
  return pads;
}
function checksum(payload) {
  return smx.crc32(new TextEncoder().encode(JSON.stringify(payload)));
}
export function saveDraft(pads) {
  const data=pads.map(p=>{
    if (!p) return null;
    const raw=new Uint8Array(p.samples.buffer,p.samples.byteOffset,p.samples.byteLength);
    let s='';
    for(let i=0;i<raw.length;i+=8192) s+=String.fromCharCode(...raw.subarray(i,i+8192));
    return [p.name,btoa(s)];
  });
  const payload={format:'Doinua kit 1',rate:smx.RATE,data};
  return JSON.stringify({payload,crc:checksum(payload)});
}
export function openDraft(text) {
  const {payload:p,crc}=JSON.parse(text);
  if(p?.format!=='Doinua kit 1'||p.rate!==smx.RATE||!Array.isArray(p.data)||
     p.data.length!==smx.KEYS||crc!==checksum(p)) throw Error('Invalid or damaged kit file.');
  return p.data.map(item=>{
    if(item===null) return null;
    if(!Array.isArray(item)||item.length!==2||typeof item[0]!=='string'||item[0].length>256||
       typeof item[1]!=='string'||item[1].length>4*Math.ceil(limit*2/3)) throw Error('Invalid pad.');
    const a=Uint8Array.from(atob(item[1]),c=>c.charCodeAt(0));
    if(!a.length||a.length%2||a.length>2*limit) throw Error('Invalid pad audio.');
    return {name:item[0],samples:new Int16Array(a.buffer)};
  });
}
// Older SMX senders have space for 15 key records only. Check for the
// bounded sender in the archive build before requesting a larger reply.
const bounded=new WeakSet();
async function fullMap(device) {
  // Probe once per connection. The firmware rejects archive requests while
  // its two-second completion card is visible after a successful transfer.
  if(bounded.has(device)) return;
  const b=await device.ask(0x49,[4,255,0,0]);
  if(b.length!==7||b[0]!==8||b[1]!==255||b[2]!==1)
    throw Error('More than 15 sounds needs the D-503 firmware. Stop playback and retry.');
  bounded.add(device);
}
// Reject stale, incomplete and wrongly addressed replies before using them.
export class PlannerDevice extends smx.FM1 {
  async ask(cmd,body=[],timeout) {
    const b=await super.ask(cmd,body,timeout);
    const valid=cmd===0x40 ? b.length===41 && b[1]===3 :
      cmd===0x41 ? b[0]===body[0] && b[1]<=27 && b.length===2+9*b[1] :
      cmd===0x42 ? b.length===5+body[5] && body.slice(0,5).every((v,i)=>v===b[i]) :
      cmd===0x45 ? b.length===5 && b[0]===1 &&
        new DataView(b.buffer,b.byteOffset).getUint32(1,true)===
        new DataView(Uint8Array.from(body.slice(0,4)).buffer).getUint32(0,true)+body.length-4 :
      cmd===0x49 || (b.length===1 && b[0]<=1);
    if(!valid) throw Error('Unexpected FM-1 response.');
    return b;
  }
}
export async function snapshot(device,progress=()=>{}) {
  const {version,slots}=await device.info();
  if(version!==1||slots.length!==3||slots.some((s,i)=>s.cap!==capacities[i]||s.used>s.cap||s.keys>smx.KEYS))
    throw Error('Unrecognised sample layout. No transfer started.');
  if(slots.some(s=>s.keys>15)) await fullMap(device);
  const images=[];
  for(const [i,s] of slots.entries()){
    const keys=await device.keys(i);
    if(keys.length!==s.keys) throw Error('The key map changed. Read again.');
    const bytes=await device.read(i,s.used,(n,total)=>progress(i,n,total));
    if(smx.crc32(bytes)!==s.crc) throw Error('Audio changed during the read. Read again.');
    const pads=unpack({keys,bytes},i);
    images.push({...s,keys,bytes,pads});
  }
  return images;
}
export async function transfer(device,slot,pads,original,progress) {
  if(slot!==0&&slot!==1) throw Error('SAMPLE is read only.');
  const kit=pack(pads,original.cap);
  if(kit.keys.length>15) await fullMap(device);
  const before=await device.info();
  const s=before.slots[slot];
  if(s?.keys>15) await fullMap(device);
  if(before.version!==1||s?.cap!==original.cap||s.used!==original.used||s.crc!==original.crc||
     s.keys!==original.keys.length||JSON.stringify(await device.keys(slot))!==JSON.stringify(original.keys))
    throw Error('The destination has changed. Read again before replacing it.');
  await device.load(slot,kit,progress);
  const data=await snapshot(device);
  const actual=data[slot];
  if(actual.used!==kit.bytes.length || actual.bytes.some((b,i)=>kit.bytes[i]!==b) ||
     JSON.stringify(actual.keys)!==JSON.stringify(kit.keys))
    throw Error('Verification failed. Read the FM-1 again before continuing.');
  return data;
}
