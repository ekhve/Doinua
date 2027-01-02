// SPDX-License-Identifier: GPL-3.0-only
// Run with node factory/web/test_mirror.mjs [path to app-host].
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {mkdtempSync,readFileSync,rmSync,writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {frame,unframe} from '../../docs/web/samples/smx.js';
import {scan,SIDE} from '../../docs/web/mirror/lcd.js';

const dir = mkdtempSync(join(tmpdir(),'mirror-'));
try {
  const host = process.argv[2] || 'build/companion/app-host';
  function run(requests) {
    const file = join(dir,'requests');
    writeFileSync(file, requests.join(';'));
    execFileSync(host,['--out',dir,'--ms','1550','--snap','1501'],{
      env:{...process.env,FM1_USB_SEND:'@'+file},stdio:'ignore'
    });
  }
  run([]);
  const pixels = SIDE*SIDE;
  const rgb = readFileSync(join(dir,'lcd_1501.ppm')).subarray(-3*pixels);
  const same = (i,j) => rgb[3*i]===rgb[3*j] && rgb[3*i+1]===rgb[3*j+1] && rgb[3*i+2]===rgb[3*j+2];
  const asks = [];
  for (let i=0; i<pixels;) {
    asks.push('1501:'+Buffer.from(frame(74,[i&255,i>>8,9])).toString('hex'));
    for (let n=0; n<44 && i<pixels; n++) {
      const first=i++;
      while (i<pixels && i-first<255 && same(first,i)) i++;
    }
  }
  run(asks);
  const replies = readFileSync(join(dir,'usb_sysex.txt'),'utf8').trim().split('\n');
  assert.equal(replies.length,asks.length);
  const image = await scan(async (cmd,body) => {
    const packet=unframe(Buffer.from(replies.shift().slice(5).replaceAll(' ',''),'hex'));
    assert.equal(packet.cmd,cmd);
    assert.deepEqual([...packet.body.slice(0,3)],body);
    return packet.body;
  },9);
  assert.deepEqual(Buffer.from(image.filter((_,k)=>k%4!==3)),rgb);
  assert.equal(replies.length,0);
  assert.equal(await scan(async()=>[0,0,9,0],9),null);
  for (const bad of [[0,0,9],[0,0,9,0,0,0],[0,0,8,1,1,1],[1,0,9,1,0,0],[0,0,9,2,3]])
    await assert.rejects(scan(async()=>bad,9));
  assert.equal(await scan(async()=>assert.fail(),9,()=>false),null);
  console.log('PASS: all LCD pixels match across',asks.length,'USB packets. Busy, cancellation and malformed packets checked.');
} finally { rmSync(dir,{recursive:true,force:true}); }
