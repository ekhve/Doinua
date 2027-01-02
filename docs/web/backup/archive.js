// SPDX-License-Identifier: GPL-3.0-only
// D-503. A saved project has 120 logical bank pieces, settings and USER
// records, then three ADPCM streams. Nothing in this module issues a write.
import {crc32, CHUNK, KEYS} from '../samples/smx.js';

const caps = [19*4096,19*4096,27*4096];
const ids = [...Array.from({length:120},(_,i)=>i),252,253];
const u16 = (b,i) => b[i] | b[i+1]<<8;
const read32 = (b,i) => (u16(b,i) | u16(b,i+2)<<16) >>> 0;
const maxRecord = id => id===253 ? 2048 : id===252 ? 1024 : 800;
const fingerprint = data => crc32(new TextEncoder().encode(JSON.stringify(data)));
const check = (v,msg='Invalid or incomplete Doinua backup.') => { if (!v) throw Error(msg); };
function encode64(data) {
  let s = '';
  for (let i=0;i<data.length;i+=8192) s+=String.fromCharCode(...data.subarray(i,i+8192));
  return btoa(s);
}
function decode64(s,limit) {
  check(typeof s==='string' && s.length<=4*Math.ceil(limit/3));
  const bytes=Uint8Array.from(atob(s),c=>c.charCodeAt(0));
  check(bytes.length<=limit && encode64(bytes)===s);
  return bytes;
}
function validateMap(keys,index,used) {
  check(Array.isArray(keys) && keys.length<=(index===2 ? 0 : KEYS));
  let prev=-1, end=0;
  for (const {key,start,len} of keys) {
    check(Number.isInteger(key) && key>prev && key<KEYS);
    check(Number.isSafeInteger(start) && start>=0 && Number.isSafeInteger(len) && len>0 && start+len<=used*2);
    prev=key;
    end=Math.max(end,start+len);
  }
  if (index!==2) check(Math.ceil(end/2)===used);
}
function version(v) {
  check(Array.isArray(v) && v.length===7 && v.slice(0,4).join(',')==='8,255,1,120' &&
        [113,114].includes(v[4]) && v[5]===1 &&
        v.every(Number.isInteger) && [0,1].includes(v[6]),
        'Unsupported firmware or busy FM-1. Stop in Producer mode and wait for saves to finish.');
}
export function inspect(text) {
  check(text.length<=900000);
  const {project,crc}=JSON.parse(text);
  check(project?.format==='Doinua project 1' && fingerprint(project)===crc,'File damaged or unknown format.');
  version(project.version);
  check(Array.isArray(project.records) && project.records.length===ids.length);
  const records=project.records.map((r,i)=>decode64(r,maxRecord(ids[i])));
  check(Array.isArray(project.audio) && project.audio.length===3);
  const audio=project.audio.map(({data,keys,crc},i)=>{
    const bytes=decode64(data,caps[i]);
    check(crc32(bytes)===crc);
    validateMap(keys,i,bytes.length);
    return {keys,bytes};
  });
  return {version:project.version,records,audio};
}
async function records(ask,progress) {
  const v=Array.from(await ask(0x49,[4,255,0,0]));
  version(v);
  const rows=[];
  for(const id of ids) {
    let data,off=0;
    do {
      const b=await ask(0x49,[4,id,off&255,off>>8]);
      check(b.length>=6 && b[0]===8 && b[1]===id && u16(b,2)===off,'Record unavailable. Stop playback and wait for the FM-1 to finish saving.');
      const len=u16(b,4);
      check(len<=maxRecord(id) && len>=off && b.length===6+Math.min(62,len-off));
      if (!data) data=new Uint8Array(len);
      check(data.length===len);
      data.set(b.subarray(6),off);
      off+=b.length-6;
    } while(off<data.length);
    rows.push(encode64(data));
    progress(rows.length,ids.length);
  }
  return {version:v,records:rows};
}
async function directory(ask) {
  const b=await ask(0x40,[],6000);
  check(b.length===41 && b[0]===1 && b[1]===3);
  const slots=[];
  for(let i=0;i<3;i++) {
    const k=2+i*13,used=read32(b,k+4);
    check(read32(b,k)===caps[i] && used<=caps[i]);
    const m=await ask(0x41,[i]);
    check(m[0]===i && m[1]===b[k+12] && m.length===2+9*m[1]);
    const keys=[];
    for (let j=2;j<m.length;j+=9) keys.push({key:m[j],start:read32(m,j+1),len:read32(m,j+5)});
    validateMap(keys,i,used);
    slots.push({keys,used,crc:read32(b,k+8)});
  }
  return slots;
}
export async function capture(ask,progress=()=>{}) {
  const saved=await records(ask,(i,n)=>progress('Reading saved records',i,n));
  const slots=await directory(ask), audio=[];
  for (const [i,{keys,used,crc}] of slots.entries()) {
    const data=new Uint8Array(used);
    for(let off=0;off<used;off+=CHUNK) {
      const count=Math.min(CHUNK,used-off);
      const b=await ask(0x42,[i,off&255,off>>8&255,off>>16,0,count]);
      check(b.length===5+count && b[0]===i && read32(b,1)===off,'Wrong sample block. Please reconnect.');
      data.set(b.subarray(5),off);
      progress(i===2 ? 'Reading SAMPLE' : 'Reading MY KIT '+(i+1),off+count,used);
    }
    check(crc32(data)===crc,'Sample data changed. Leave the instrument idle and retry.');
    audio.push({keys,data:encode64(data),crc});
  }
  const after=await directory(ask);
  const again=await records(ask,(i,n)=>progress('Checking saved records',i,n));
  check(JSON.stringify(slots)===JSON.stringify(after) && JSON.stringify(saved)===JSON.stringify(again),
        'The project changed during backup. Wait for saves to finish and retry.');
  const project={format:'Doinua project 1',...saved,audio};
  const text=JSON.stringify({project,crc:fingerprint(project)});
  inspect(text);
  return text;
}
