// SPDX-License-Identifier: GPL-3.0-only
// Run the exact offline bundle, including the embedded copy of Studio.
import {readFileSync} from 'node:fs';
import {strict as assert} from 'node:assert';
import {runInNewContext} from 'node:vm';
const html=readFileSync(new URL('Doinua.html',import.meta.url),'utf8');
const core=html.split('<script>')[1].split('// Browser controls')[0];
const {api,engines,base,checked,applyPatch,render,text}=runInNewContext(
  core+';({api,engines,base,checked,applyPatch,render,text})',{atob,TextDecoder});
assert.equal(engines.length,13);
let total=0;
for (const e of engines) {
  for (let p=0;p<e.bank.length;p++) {
    const patch=base(e,p);
    applyPatch(api,patch);
    for(const [page,label] of e.pages){
      api.draw(page);
      assert.equal(text(api.label(8)),label);
      assert.ok(text(api.label(0)),e.name+' '+label);
    }
    const sound=render(patch,60,false);
    assert.ok(sound.some(v=>Math.abs(v)>10),e.name+' '+e.bank[p]);
    total++;
  }
  const patch=base(e,0);
  const note=e.name==="Basic" ? 188 : 60; // Cm exposes mono versus poly.
  const original=render(patch,note,true);
  assert.ok(original.some(x=>Math.abs(x)>100),e.name);
  for(const [page] of e.pages){
    for(let k=0;k<4;k++) {
      patch.turns.push([page,k,1]);
    }
  }
  const edited=render(patch,note,false);
  const imported=render(JSON.parse(JSON.stringify(patch)),note,false);
  assert.deepEqual(imported,edited);
  assert.deepEqual(render(patch,note,true),original);
  for(const turns of [[[31,0,1]],[[0,-1,1]],[[0,0,9999]],[[0,null,0]]])
    assert.throws(()=>checked({...patch,turns}));
  assert.throws(()=>checked({...patch,version:'other'}));
  assert.notDeepEqual(edited,original,e.name);
  console.log(e.name,e.bank.length,'sounds,',e.pages.size,'pages');
}
console.log(total,'factory and INIT sounds');
