// node --test docs/labs/chord-pads.test.cjs
// Exercise the lab's own pad events and intercept the MIDI notes before Web Audio.
const test = require('node:test');
const assert = require('node:assert/strict');
const vm = require('node:vm');
const html = require('node:fs').readFileSync(__dirname + '/chord-lab.html', 'utf8');
function part(start, end) {
  const i = html.indexOf(start), j = html.indexOf(end, i);
  assert(i >= 0 && j > i, start);
  return html.slice(i, j);
}
function pads() {
  const context = { performance, noteOn: m => m, noteOff() {}, startAudio() {}, showScale() {}, flash() {},
    autoPage: () => false, padsPage: () => true, feelOf: () => [0,1], lastHeld: [], MOVES: {} };
  return vm.runInNewContext(
    part('const NAMES_S', 'function lightNear') +
    part('const MODES', 'const IDEA_STYLES') +
    part('const BLACK_COL', 'function knobDefs') +
    part('function progChord', 'let autoNow') +
    part('function press(i)', '// ---------------------------------------------------------------- SELECT') +
    '({key,st,press,release,chooseProgression,WHITE_ORDER,PROGS})', context);
}

test('F major, Rolled: the six roots in the firmware scenario, including AGAIN and NEXT', () => {
  const {key,st,press,release,chooseProgression} = pads();
  key.tonic = 5;
  st.feel = 3;
  chooseProgression(4);
  const roots = [0,2,4,26,24,7].map(i => {
    press(i);
    const root = st.held.get(i)[0];
    release(i);
    return root;
  });
  assert.deepEqual(roots, [53,60,62,62,58,65]);
});

test('Two-step alternatives leave NEXT on the loop, and Mine stays unchanged', () => {
  const {st,press,release,chooseProgression} = pads();
  chooseProgression(10);
  for (const i of [0,4,5,24]) { press(i); release(i); }
  assert.equal(st.padNow.deg, 3);
  const before = JSON.stringify(st.mine);
  chooseProgression(1);
  press(2);
  release(2);
  assert.equal(JSON.stringify(st.mine), before);
});

test('Every degree rises in its register across the 24 keys', () => {
  const {key,st,press,release,WHITE_ORDER} = pads();
  for (const minor of [false,true]) for (let tonic = 0; tonic < 12; ++tonic) {
    Object.assign(key,{minor,tonic});
    const roots = WHITE_ORDER.map(i => {
      press(i);
      const root = st.held.get(i)[0];
      release(i);
      return root;
    });
    for (let i = 1; i < roots.length; ++i) {
      assert([1,2].includes(roots[i] - roots[i-1]));
      if (i >= 7) assert.equal(roots[i] - roots[i-7], 12);
    }
  }
});

test('LOCK applies a held seventh to NEXT, then releases without changing the saved step', () => {
  const {st,press,release,chooseProgression} = pads();
  chooseProgression(4);
  press(8);
  press(25);
  release(8);
  press(24);
  release(24);
  assert.equal(st.padNow.label, 'Cmaj7');
  press(25);
  chooseProgression(4);
  press(24);
  release(24);
  assert.equal(st.padNow.label, 'C');
});

test('Neo soul in D minor names the flat ninth and flags borrowed major sevenths', () => {
  const {key,st,press,release,chooseProgression} = pads();
  key.tonic = 2;
  key.minor = true;
  chooseProgression(8);
  press(0);
  assert.equal(st.padNow.outside, true);
  release(0);
  press(4);
  assert.equal(st.padNow.label, 'Em7b5(b9)');
  assert.equal(st.padNow.outside, false);
  release(4);
});
