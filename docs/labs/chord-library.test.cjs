// Run from the repository root with node --test docs/labs/chord-library.test.cjs
const test = require('node:test');
const fs = require('node:fs');
const vm = require('node:vm');
const html = fs.readFileSync(__dirname + '/chord-lab.html', 'utf8');
function section(start, end) {
  const i = html.indexOf(start), j = html.indexOf(end, i);
  if (i < 0 || j < 0) throw Error(start);
  return html.slice(i,j);
}
test('all pad mappings, Follow, scale tables and new progression fit', () => {
  new vm.Script(section('<script>', '</script>').slice(8));
  const model = section('const NAMES_S','const VOICINGS') +
    section('const MODES','const IDEA_STYLES') +
    section('const BLACK_COL','function knobDefs') +
    section('function progChord','let autoNow');
  vm.runInNewContext(model + `
let demoBassNow=1,demoMelNow=4;
if (WHITE_ORDER.length!==14 || PROGS.length!==124 || auditionScales.length!==29) throw Error('catalogue');
let count=0;
for(let minor of [false,true])for(let tonic=0;tonic<12;tonic++){
 key={minor,tonic};
 for(st.prog=0;st.prog<PROGS.length;st.prog++){
  for(let [pos,i] of WHITE_ORDER.entries()){
    let p=padSlot(i),n=progLen(st.prog);
    if(!p.ch.label||!p.ch.notes.every(Number.isFinite))throw Error(st.prog);
    if(st.prog<4 && p.ch.deg!==padDeg(i))throw Error('degree');
    if(st.prog>=4 && !p.extra && (p.step!==pos%n||p.ch.label!==progChord(st.prog,pos%n).label))throw Error('step');
    if(p.extra && !p.ch.notes.every(inKey))throw Error('extra');
    count++;
  }
 }
 for(let d=0;d<7;d++){
  demoBassNow=demoMelNow=d;
  if(progChord(2,0).deg!==d||!progChord(3,0).notes.map(pc12).includes(mod(degPc(d))))throw Error('follow');
 }
}
for (key.minor of [false,true]) for(key.tonic=0;key.tonic<12;key.tonic++) {
 const catalogue = PROGS.slice(4).map(libraryInfo);
 if (new Set(catalogue.map(x => x.group)).size !== 26) throw Error('missing group');
 for (const {mood,complexity,chords} of catalogue) {
   const size = Math.max(...chords.map(c => new Set(c.notes.map(pc12)).size));
   if (!mood || complexity !== (size<=3?'Up to 3 tones':size===4?'4 tones':'5+ tones'))
     throw Error('missing or incorrect filter');
 }
 const seen=new Set();
 for(const p of PROGS.slice(4)){
   const notes = p.steps.map(step => {
     if (step.sym !== undefined && !SYM[step.sym]) throw Error('missing symbol in ' + p.name);
     const ch = stepChord(step,p);
     const intervals = [...new Set(ch.notes.map(n => mod(n-ch.notes[0])))].sort((a,b) => a-b);
     const suffix = ch.label.slice(pcName(ch.notes[0]).length);
     if (!ch.label.startsWith(pcName(ch.notes[0])) ||
         !TPL.some(([name, iv]) => name === suffix && iv.join() === intervals.join()))
       throw Error('wrong chord name in ' + p.name + ' ' + ch.label);
     if (ch.outside !== !ch.notes.every(inKey)) throw Error('wrong key indicator in ' + p.name);
     return ch.notes.map(pc12).join(',');
   }).join('|');
   if(newSets.includes(p)&&(seen.has(notes)||!scaleFit(scale(),p))) throw Error(p.name);
   seen.add(notes);
 }
 for(const [,mode,iv] of auditionScales) {
   if(iv[0]!==0||iv.some((v,i)=>v>=12||(i&&v<=iv[i-1])))throw Error('scale');
 }
}

// Replaying Mine must preserve the identity of repeated roots and their colours.
key = {tonic:0,minor:false};
st.prog = 1;
st.mine = [mkDeg(0,"7"), mkDeg(0,"add9")];
if (padSlot(0).ch.label !== "Cmaj7" || padSlot(2).ch.label !== "Cadd9" ||
    padSlot(2).step !== 1 || !padSlot(4).extra || padSlot(4).step !== null)
  throw Error("Mine identity or suggestion");
st.lock = "sus4";
if (padStep(1).label !== "Csus4") throw Error("NEXT ignored LOCK");
st.black.add(1);
if (padSlot(2).ch.label !== "Csus2" || padStep(1).label !== "Csus2")
  throw Error("held colour precedence");
st.black.clear();
st.lock = null;
if (padStep(1).label !== "Cadd9") throw Error("Mine rewritten");

if(count!==41664) throw Error('coverage');
`);
});
