// SPDX-License-Identifier: GPL-3.0-only
// Generate the page's actual USB requests and replay host responses through
// the same client. HOME only appears once, for the complete replacement.
import assert from 'node:assert/strict';
import {mkdtempSync,writeFileSync,readFileSync,rmSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import * as smx from '../../web/samples/smx.js';
import * as kit from '../../web/samples/kit.js';
const pads=kit.blank().map((_,i)=>({name:'hit '+i,samples:Int16Array.from({length:101+i},(_,n)=>n*71)}));
const cap=kit.capacities[1],packed=kit.pack(pads,cap);
assert.deepEqual(kit.openDraft(kit.saveDraft(pads)),pads);
assert.throws(()=>kit.openDraft(kit.saveDraft(pads).replace('hit','bad')));
const empty={cap,used:0,crc:0,keys:[]};
await assert.rejects(kit.transfer({},2,pads,empty),/read only/);
await assert.rejects(kit.transfer({ask:()=>[0]},1,pads,empty),/15 sounds/);
await assert.rejects(kit.transfer({info:()=>({version:1,slots:[{cap,used:4}]})},0,[pads[0]],empty),/changed/);
assert.throws(()=>kit.pack([{samples:new Int16Array(cap*2+1)}],cap));
const dir=mkdtempSync(join(tmpdir(),'kit-planner-'));
const hex=w=>Buffer.from(w).toString('hex');
const le=n=>[n&255,n>>>8&255,n>>>16&255,n>>>24];
const requests=[];
function add(at,cmd,body=[]){requests.push(hex(smx.frame(cmd,body)));times.push(at);}
const times=[];
add(1200,0x49,[4,255,0,0]);add(1210,0x40);add(1220,0x41,[1]);
add(1300,0x43,[1,...le(packed.bytes.length)]);
for(let i=0;i<packed.bytes.length;i+=128)add(2500+i,0x45,[...le(i),...packed.bytes.slice(i,i+128)]);
add(4300,0x46,le(smx.crc32(packed.bytes)));
add(4400,0x48,[1,27,...packed.keys.flatMap(k=>[k.key,...le(k.start),...le(k.len)])]);
add(4500,0x40);
for(let s=0;s<3;s++){
  add(4600+s*50,0x41,[s]);
  if(s===1) for(let i=0;i<packed.bytes.length;i+=128)
    add(4650+i/128,0x42,[1,...le(i),Math.min(128,packed.bytes.length-i)]);
}
try{
  const path=join(dir,'requests');
  writeFileSync(path,requests.map((w,i)=>(times[i]+15000)+':'+w).join(';'));
  execFileSync('build/companion/app-host',['--out',dir,'--ms','20000','--keys','900:e1:+1,16750:HOME,16810:HOME^'],
    {env:{...process.env,FM1_USB_SEND:'@'+path},stdio:'ignore'});
  const replies=readFileSync(join(dir,'usb_sysex.txt'),'utf8').trim().split('\n')
    .map(line=>Buffer.from(line.slice(line.indexOf(' ')+1).replaceAll(' ',''),'hex'));
  assert.equal(replies.length,requests.length);
  let i=0;
  const device=new kit.PlannerDevice(w=>{
    assert.equal(hex(w),requests[i]);
    device.receive(replies[i++]);
  });
  const result=await kit.transfer(device,1,pads,empty);
  assert.equal(i,requests.length);
  assert.deepEqual(result[1].bytes,packed.bytes);
  assert.equal(result[1].pads.filter(Boolean).length,27);
  if(process.argv[2]) writeFileSync(process.argv[2],JSON.stringify({
    requests,replies:replies.map(w=>[...w])
  }));
  console.log('PASS: 27 pads, one HOME, exact host readback, stale target, size guards, read-only SAMPLE and draft checksum');
}finally{rmSync(dir,{recursive:true,force:true});}
