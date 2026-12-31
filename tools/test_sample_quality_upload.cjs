// Run with node tools/test_sample_quality_upload.cjs
const fs = require('node:fs');
const path = require('node:path');
const src = name => fs.readFileSync(path.join(__dirname,name),'utf8');
const tables = src('gen_images.py').match(/IMA_(?:STEP|IDX) = \[[^\]]+\]/g)
  .map(line => 'const ' + line + ';').join('\n');

async function checkUpload() {
  const elements = {};
  const el = id => elements[id] ||= {
    append() {}, replaceChildren() {}, querySelectorAll() { return []; }
  };
  const doc = {getElementById:el, createElement:() => ({append() {}})};
  const samples = Float32Array.from({length:4410}, (_,i) => .5 * Math.sin(i/15));
  class Decoder {
    decodeAudioData() {
      return {duration:.1, length:samples.length, numberOfChannels:1, getChannelData:()=>samples};
    }
  }
  let draws = 0;
  const math = Object.create(Math);
  math.random = () => draws++ < 2 ? 0 : .99;
  const url = {createObjectURL:()=>'preview', revokeObjectURL() {}};
  const api = new Function('document','OfflineAudioContext','Math','URL','Blob',
    tables + src('sample_quality_upload.js') + '\nreturn {initUpload,compare};'
  )(doc, Decoder, math, url, class {});
  api.initUpload();
  const file = el('upload-file');
  file.files = [{name:'hat.wav', arrayBuffer:async () => new ArrayBuffer(0)}];
  await file.onchange();
  const formats = () => el('upload-formats').textContent;
  const first = formats();
  if (!first || el('upload-reveal').hidden) throw Error('first audition failed');
  el('upload-start').value = '.02';
  el('upload-render').onclick();
  if (formats() !== first || el('upload-reveal').hidden) throw Error('excerpt changed blind labels');
  await file.onchange();
  if (formats() === first) throw Error('new file did not shuffle');
  for (const [pcm,message] of [[new Int16Array(64),'silent'],
      [Int16Array.from({length:64}, (_,i) => i%2 ? 500 : -500),'codec lost']]) {
    let error = '';
    try { api.compare(pcm); } catch (e) { error = e.message; }
    if (!error.includes(message)) throw Error('incorrect silence diagnosis');
  }
}
checkUpload().catch(error => { console.error(error); process.exitCode = 1; });
