// SPDX-License-Identifier: GPL-3.0-only
// node factory/web/test_archive.mjs [path to app-host]
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {mkdtempSync,readFileSync,rmSync,writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {frame,unframe,crc32,encode,RATE} from '../../docs/web/samples/smx.js';
import {capture,inspect} from '../../docs/web/backup/archive.js';

const dir=mkdtempSync(join(tmpdir(),'archive-'));
const host=process.argv[2] || 'build/companion/app-host';
const key=(cmd,b)=>Buffer.from(frame(cmd,b)).toString('hex');
const cache=new Map(),wireReplies={};
// A short, damped test pulse per key (a pitch sweep like Samples' test kick).
const span=2206;
const pcm=encode(Int16Array.from({length:27*span},(_,i)=>{
  const t=(i%span)/RATE, hz=65+Math.floor(i/span)*19;
  return 12000*Math.sin(2*Math.PI*hz*t)*Math.exp(-55*t);
}));
function read(requests) {
  const file=join(dir,'requests');
  const sent=requests.map(([cmd,b])=>key(cmd,b));
  const le=v=>[v&255,v>>8&255,v>>16&255,v>>>24];
  const map=[0,27];
  for(let i=0;i<27;i++)map.push(i,...le(i*span),...le(span));
  const setup=['1250:'+key(67,[0,...le(pcm.length)])];
  for(let i=0;i<pcm.length;i+=128)
    setup.push((2650+5*(i/128))+':'+key(69,[...le(i),...pcm.slice(i,i+128)]));
  setup.push('4050:'+key(70,le(crc32(pcm))),'4250:'+key(72,map));
  writeFileSync(file,[...setup,...sent.map(w=>'16001:'+w)].join(';'));
  execFileSync(host,['--out',dir,'--ms','16100','--keys','900:e1:+1,1750:HOME,1810:HOME^'],{
    env:{...process.env,FM1_USB_SEND:'@'+file},stdio:'ignore'
  });
  const replies=readFileSync(join(dir,'usb_sysex.txt'),'utf8').trim().split('\n').filter(line=>line.startsWith('16001 '));
  assert.equal(replies.length,sent.length);
  for(const [i,line] of replies.entries()){
    const wire=Buffer.from(line.slice(line.indexOf(' ')+1).replaceAll(' ',''),'hex');
    wireReplies[sent[i]]=[...wire];
    const msg=unframe(wire);
    assert.equal(msg.cmd,requests[i][0]);
    cache.set(sent[i],msg.body);
  }
}
try {
  const ids=[...Array.from({length:120},(_,i)=>i),252,253];
  read([[73,[4,255,0,0]],...ids.map(id=>[73,[4,id,0,0]]),[64,[]],...[0,1,2].map(i=>[65,[i]])]);
  const ask=(cmd,b)=>{
    const data=cache.get(key(cmd,b));
    assert.ok(data,'unplanned USB command '+cmd+' '+b);
    return data;
  };
  assert.deepEqual([...ask(73,[4,255,0,0])].slice(0,4),[8,255,1,120]);
  const more=[];
  for(const id of ids){
    const row=ask(73,[4,id,0,0]);
    for(let i=62;i<row[4]+256*row[5];i+=62) more.push([73,[4,id,i&255,i>>8]]);
  }
  const info=Buffer.from(ask(64,[]));
  for(let i=0;i<3;i++){
    const n=info.readUInt32LE(6+i*13);
    for(let j=0;j<n;j+=128) more.push([66,[i,j&255,j>>8&255,j>>16,0,Math.min(128,n-j)]]);
  }
  if(more.length) read(more);
  const text=await capture(ask);
  if (process.argv[4]) writeFileSync(process.argv[4],JSON.stringify(wireReplies));
  const {records,audio}=inspect(text);
  if (process.argv[3]) writeFileSync(process.argv[3],text);
  console.log('Host archive:',records.filter(r=>r.length).length,'nonempty records, audio bytes',audio.map(a=>a.bytes.length));
  assert.equal(audio[0].keys.length,27);
  assert.deepEqual(audio[0].bytes,pcm);
  assert.ok(records.some(r=>r.length));
  assert.throws(()=>inspect(text.slice(0,-1)));
  assert.throws(()=>inspect(text.replace('"format"', '"damaged"')));
  await assert.rejects(capture((cmd,b)=>cmd===73 ? [0] : ask(cmd,b)));
  let pass=0;
  await assert.rejects(capture((cmd,b)=>{
    if(cmd===73 && b[1]===255) pass++;
    if(pass===2 && cmd===73 && b[1]===0) return Uint8Array.of(8,0,0,0,1,0,5);
    return ask(cmd,b);
  }),/changed/);
  // A full keyboard occupies more than a normal READ reply.
  const bytes=Uint8Array.from({length:129},(_,i)=>i);
  function full(cmd,b){
    if(cmd===64){
      const f=Buffer.from(info);
      f.writeUInt32LE(129,6);f.writeUInt32LE(crc32(bytes),10);f[14]=27;return f;
    }
    if(cmd===65 && !b[0]){
      const map=Buffer.alloc(245);map[1]=27;
      for(let i=0;i<27;i++){map[2+9*i]=i;map.writeUInt32LE(i*9,3+9*i);map.writeUInt32LE(i===26?24:9,7+9*i);}
      return map;
    }
    if(cmd===66 && !b[0])return Uint8Array.from([...b.slice(0,5),...bytes.slice(b[1],b[1]+b[5])]);
    return ask(cmd,b);
  }
  assert.equal(inspect(await capture(full)).audio[0].keys.length,27);
  await assert.rejects(capture((cmd,b)=>cmd===66 && !b[0]?full(cmd,b).slice(0,-1):full(cmd,b)));
  console.log('PASS: archive round trip, 27 keys, bad file, unsupported firmware, changed and truncated transfers');
} finally {rmSync(dir,{recursive:true,force:true});}
