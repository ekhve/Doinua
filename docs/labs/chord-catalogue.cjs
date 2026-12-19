// node docs/labs/chord-catalogue.cjs [path/to/sketchpad] > docs/labs/chord-catalogue.md
const fs = require('node:fs');
const vm = require('node:vm');
const html = fs.readFileSync(__dirname + '/chord-lab.html', 'utf8');
function section(start, end) {
  const i = html.indexOf(start), j = html.indexOf(end, i);
  if (i < 0 || j < 0) throw Error(start);
  return html.slice(i,j);
}
  const model = section('const NAMES_S','const VOICINGS') +
    section('const MODES','const IDEA_STYLES') +
    section('const BLACK_COL','function knobDefs') +
    section('function progChord','let autoNow');
const { scales, rows, play, info } = vm.runInNewContext(model + `
({
  scales: auditionScales,
  info(id,minor) {
    key = {tonic:0,minor};
    return libraryInfo(PROGS[id]);
  },
  rows: PROGS.map((p,id) => ({id, name:p.name, group:p.style || 'Sketchpad', special:p.special})),
  play(id, tonic, minor) {
    key = {tonic,minor};
    return PROGS[id].steps.map(s => stepChord(s,PROGS[id]));
  }
})`);
const library = rows.filter(r => !r.special);
const describe = (id,minor) => play(id,0,minor).map(c => c.label + (c.outside ? '*' : '')).join(' → ');
// --export writes the portable, tonic-relative score to stdout.
// Regenerate in Sketchpad with node chord-catalogue.cjs --export > progressions.json
function score() {
  return library.map(({id}) => {
    const {name,group,mood} = info(id,false);
    if (!mood) throw Error('Missing mood for '+group+' '+name);
    const record = {id,name,group,mood};
    for (const mode of ['major','minor']) {
      const {complexity,chords} = info(id,mode==='minor');
      const steps = chords.map(({notes,label,outside}) => {
        const root = notes[0];
        const intervals = notes.map(n => n-root);
        return {root:root%12, sym:label.replace(/^[A-G][#b]?/,''), intervals, outside};
      });
      record[mode] = {complexity,steps};
    }
    return record;
  });
}
if (process.argv[2] === '--export') {
  console.log('[\n'+score().map(row => JSON.stringify(row)).join(',\n')+'\n]');
  process.exitCode = 0;
  return;
}
async function check(root) {
  const path = require('node:path');
  const assert = require('node:assert/strict');
  const {SCALES} = await import(path.resolve(root,'core/scales.mjs'));
  const {CHORD_SETS,buildSet} = await import(path.resolve(root,'core/chordsets.mjs'));
  assert.equal(SCALES.length,scales.length);
  const saved = JSON.parse(fs.readFileSync(path.resolve(root,'progressions.json'),'utf8'));
  assert.deepEqual(saved,JSON.parse(JSON.stringify(score())));
  for (const row of saved) for (const mode of ['major','minor']) for(let t=0;t<12;t++) {
    const actual = play(row.id,t,mode==='minor');
    row[mode].steps.forEach(({root,intervals,outside},i) => {
      const ch = actual[i];
      assert.deepEqual(intervals.map(n => (t+root+n)%12),Array.from(ch.notes,n => n%12));
      assert.equal(outside,ch.outside);
    });
  }
  for (const s of SCALES) {
    const row = scales.find(([name]) => name === s.name);
    assert.ok(row, s.name);
    assert.deepEqual([...row[2]], s.iv, s.name);
    assert.equal(row[1], ['major','minor','neutral'].indexOf(s.mode), s.name);
  }
  const pcs = notes => [...new Set(Array.from(notes,n => (n%12+12)%12))].sort((a,b)=>a-b);
  for (const set of CHORD_SETS) {
    const row = library.find(r => (r.group === 'Sketchpad' ? r.name : r.group+' '+r.name) === set.name);
    assert.ok(row,set.name);
    for(let t=0;t<12;t++) {
      const expected = buildSet(set,t).progressionChords;
      const actual = play(row.id,t,set.mode==='minor');
      assert.equal(actual.length,expected.length);
      expected.forEach((c,i) => {
        assert.equal((actual[i].notes[0]+12)%12,c.rootPc,set.name);
        assert.deepEqual(pcs(actual[i].notes),pcs(c.notes),set.name+' step '+(i+1));
      });
    }
  }
  console.error('Verified', SCALES.length, 'scales and', CHORD_SETS.length, 'sets in all roots');
}
if (process.argv[2]) check(process.argv[2]).catch(e => { console.error(e); process.exitCode=1; });
console.log('# Doinua chord lab catalogue\n');
console.log(library.length+' progressions. IDs are lab indices. An asterisk marks a chord containing a note outside the selected major or natural minor scale. Sketchpad sets use the relative key when modes differ.\n');
console.log('| ID | Group | Name | C major | C minor |\n|---:|---|---|---|---|');
for(const r of library) console.log('| '+[r.id,r.group,r.name,describe(r.id,false),describe(r.id,true)].join(' | ')+' |');
console.log('\n## Scale auditions\n\n| Lab index | Scale | Mode | Semitones above tonic |\n|---:|---|---|---|');
scales.forEach(([name,mode,iv],i) => console.log('| '+[i,name,['Major','Minor','Neutral'][mode],iv.join(' ')].join(' | ')+' |'));
