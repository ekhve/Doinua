// Run with node --test docs/labs/grain-source.test.cjs
const test = require('node:test');
const assert = require('node:assert/strict');
const html = require('node:fs').readFileSync(__dirname + '/grain-lab.html', 'utf8');
const script = html.split('<script>')[1].split('</script>')[0];
test('a locked recording can use factory recipes without the audition bank', () => {
  const buttons = [];
  const nodes = {presets:{append:b=>buttons.push(b)}, demo:{options:[],selectedOptions:[{textContent:'Keys'}]}};
  const document = {getElementById:id=>nodes[id] ||= {}, querySelectorAll:()=>[], createElement:()=>({})};
  const state = new Function('document', script + `
    audition = () => {};
    return {source:()=>sample, load:pcm=>{sample=pcm;}};
  `)(document);
  const lock = nodes['keep-source'];
  const recording = new Float32Array([0,.2,.1,0]);
  state.load(recording);
  const factory = buttons.filter(b=>['Felt Clouds','Hymn'].includes(b.textContent));
  assert.equal(factory.length,2);
  assert.ok(factory.every(b=>b.disabled));
  lock.checked = true;
  lock.onchange?.();
  for (const button of buttons) {
    assert.ok(!button.disabled,button.textContent);
    button.onclick();
    assert.equal(state.source(),recording);
  }
  lock.checked = false;
  lock.onchange?.();
  assert.ok(factory.every(b=>b.disabled));
  buttons.find(b=>b.textContent==='Soft Keys').onclick();
  assert.ok(state.source()!==recording);
});
