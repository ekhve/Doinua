// SPDX-License-Identifier: GPL-3.0-only
// Exercise the real preset workshop codec against the host USB and persistent store.
import {execFileSync} from 'node:child_process';
import {strict as assert} from 'node:assert';
import {mkdtempSync,readFileSync,writeFileSync} from 'node:fs';
import {join} from 'node:path';
import {tmpdir} from 'node:os';
import {runInNewContext} from 'node:vm';
import {frame,unframe} from '../../docs/web/samples/smx.js';

const lab=new URL('../../docs/labs/preset-workshop/',import.meta.url);
const script=readFileSync(new URL('Doinua.html',lab),'utf8').split('<script>')[1].split('// Browser controls')[0];
const codec=readFileSync(new URL('usb.js',lab),'utf8').split('const selected=')[0].split('const message=')[0];
const {encodeUser,userPatch,base,engines,render,studio,applyPatch}=runInNewContext(
  script+codec+';({encodeUser,userPatch,base,engines,render,studio,applyPatch})',{atob,TextDecoder,TextEncoder});
for(const e of engines){
  const patch=base(e,0);
  patch.name='USER';
  for(const [page] of e.pages) patch.turns.push([page,0,1]);
  const data=encodeUser(patch);
  const loaded=userPatch(data);
  assert.deepEqual(encodeUser(loaded),data,e.name);
}
const e=engines.find(x=>x.name==='FMini');
const patch=base(e,0);
patch.name='Bass A';
const first=encodeUser(patch);
// MY KIT 1, key 1, NEXT. The editor uses a preview voice but retains the link.
const voc=[...first,129,0,12,50,20,0];
voc[4]+=6;
voc[5+voc[3]]|=0x40;
const linked=userPatch(voc);
assert.deepEqual([...encodeUser(linked)],voc);
linked.turns.push([[...e.pages].find(x=>x[1]==='FILTER')[0],0,-10]);
assert.deepEqual([...encodeUser(linked)].slice(-6),voc.slice(-6));
patch.name='Bass B';
patch.turns.push([[...e.pages].find(x=>x[1]==='FILTER')[0],0,-10]);
const second=encodeUser(patch);
assert.notDeepEqual(render(userPatch(second),60,false),render(userPatch(first),60,false));
const host=process.argv[2]||'build/companion/app-host';
const dir=mkdtempSync(join(tmpdir(),'doinua-user-'));
console.log('USB test output',dir);
const wire=body=>Buffer.from(frame(0x49,body)).toString('hex');
const store=join(dir,'store');
function run(requests,keys='',duration=8100) {
  const script=requests.map(([at,...body])=>at+':'+wire(body)).join(';');
  const log=execFileSync(host,['--store',store,'--out',dir,'--ms',String(duration),'--keys',keys,'--snap','1250'],{
    env:{...process.env,FM1_USB_SEND:script},encoding:'utf8'});
  const replies=[];
  for(const m of log.matchAll(/usb in: (f0 [0-9a-f ]+ f7)/g)) replies.push([...unframe(Buffer.from(m[1].replaceAll(' ',''),'hex')).body]);
  return replies;
}
const home='1550:HOME,1620:HOME^';
const copy=[1000,1,7,...first], replace=[1000,1,8,...second,...first];
const read=[7800,0,0];
assert.deepEqual(run([copy,read],home),[[3,1],[2]],'disconnected browser cannot commit');
assert.deepEqual(run([copy,read]),[[3,1],[2]],'disconnect without HOME');
assert.deepEqual(run([copy,[1200,3,7],read],home),[[3,1],[6,1],[2]],'cancel before HOME');
assert.deepEqual(run([copy,[1800,2,7],[6600,2,7],read],home),[[3,1],[4,1],[5,1],[1,...first]],'new USER');
assert.deepEqual(run([read]),[[1,...first]],'persist after restart');
assert.deepEqual(run([replace,read],'1500:EDIT,1570:EDIT^'),[[3,1],[1,...first]],'other button cancels');
assert.deepEqual(run([replace,read],'2600:HOME,2650:HOME^'),[[3,1],[1,...first]],'expired request');
assert.deepEqual(run([replace,[1400,2,8],[1800,2,8],[6800,2,8],read],home),[[3,1],[3,1],[4,1],[5,1],[1,...second]],'replace and verify');
assert.deepEqual(run([replace,read],home),[[0],[1,...second]],'stale overwrite refused');
assert.deepEqual(run([[1000,1,7,...first.slice(0,-1)],read],home),[[0],[1,...second]],'truncated preset');
assert.deepEqual(run([copy,[1800,2,7],[6600,2,7],read,[7900,0,1]],home),[[3,2],[4,2],[5,2],[1,...second],[1,2,...first.slice(1)]],'copy preserves previous');
console.log('USB USER host scenarios passed');
if (host.includes('companion-learn')) {
  const juno=encodeUser(base(engines.find(x=>x.name==='Juno-106'),0));
  assert.deepEqual(run([[1000,1,7,...juno],read],home),[[0],[1,...second]],'unsupported Learn engine refused');
}

// Edit only FX on a previously saved USER. Verify the USB bytes after a
// confirmed overwrite, a fresh host process, and Companion's patch recall.
const fx=[19,36,53,70,87,104,121];
const edited=userPatch(second);
edited.fx=fx;
const revised=encodeUser(edited);
const fxStart=5+revised[3]+1;
assert.deepEqual([...revised.slice(fxStart,fxStart+7)],fx);
assert.deepEqual(run([[1000,1,9,...revised,...second],[1800,2,9],[6800,2,9],read],home),
  [[3,1],[4,1],[5,1],[1,...revised]],'replace FX only');
const [restarted]=run([read]);
assert.deepEqual(restarted,[1,...revised],'FX persist after restart');
const {api}=studio();
applyPatch(api,userPatch(restarted.slice(1)));
assert.deepEqual(fx.map((_,i)=>api.fx(i)),fx,'recall all seven track FX');
console.log('USB FX-only overwrite, restart and recall passed');
