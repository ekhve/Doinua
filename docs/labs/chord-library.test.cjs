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
const model = section('const NAMES_S','const VOICINGS') +
  section('const MODES','const IDEA_STYLES') +
  section('const BLACK_COL','function knobDefs') +
  section('function progChord','let autoNow');

test('all pad mappings, Follow, scale tables and new progression fit', () => {
  new vm.Script(section('<script>', '</script>').slice(8));
  vm.runInNewContext(model + `
let demoBassNow=1,demoMelNow=4;
if (WHITE_ORDER.length!==14 || PROGS.length!==126 || auditionScales.length!==29) throw Error('catalogue');
let count=0;
for(let minor of [false,true])for(let tonic=0;tonic<12;tonic++){
 key={minor,tonic};
 for(st.prog=0;st.prog<PROGS.length;st.prog++){
  for(let [pos,i] of WHITE_ORDER.entries()){
    let p=padSlot(i),n=progLen(st.prog);
    if(!p.ch.label||!p.ch.notes.every(Number.isFinite))throw Error(st.prog);
    if(st.prog<4 && p.ch.deg!==padDeg(i))throw Error('degree');
    if(st.prog>=4 && !p.extra && (p.step===null||p.ch.label!==progChord(st.prog,p.step).label))throw Error('step');
    if(p.extra && p.entry.kind==='fill' && !p.ch.notes.every(inKey))throw Error('extra');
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

for(const [id, tonic, expected] of [[124,4,'F#m7 G#m7 Amaj7 B'],[125,2,'F#m F#m7 Dmaj7 Dmaj9 Gmaj7 Gmaj9 Bm7']]) {
 key={tonic,minor:false};
 const result=PROGS[id].steps.map(s=>stepChord(s,PROGS[id]).label).join(' ');
 if (result.replaceAll('♯','#')!==expected) throw Error(result);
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

if(count!==42336) throw Error('coverage');
`);
});

test('compact score preserves IDs, names and chord tones in both modes', () => {
  vm.runInNewContext(model + `
    // Lab estimate only. One 16-bit offset per group of six. Each group
    // starts with its name, then up to six names followed by terminated scores.
    // The top bit marks the last step. Low three bits store the degree.
    const colours = ['none','7','9','sus2','sus4','add9'];
    const first = 52, groups = 13, perGroup = 6;
    if (PROGS.length !== first + (groups-1) * perGroup + 2 || PROGS[first] !== newSets[0])
      throw Error('existing progression IDs moved');
    const data = Array(groups*2).fill(0);
    function writeName(name) {
      for (const c of name) {
        const value = c.charCodeAt(0);
        if (value < 32 || value > 126) throw Error(name);
        data.push(value);
      }
      data.push(0);
    }
    for (let id=first;id<PROGS.length;id++) {
      const row = PROGS[id], i = id-first;
      if (i%perGroup === 0) {
        data[i/perGroup*2] = data.length & 255;
        data[i/perGroup*2+1] = data.length >> 8;
        writeName(row.style);
      }
      writeName(row.name);
      if (!row.steps.length || row.steps.length > 8) throw Error(row.name);
      row.steps.forEach(({d,c},j) => {
        if (!Number.isInteger(d) || d<0 || d>6 || !colours.includes(c)) throw Error(row.name);
        data.push(d | (colours.indexOf(c)<<3) | (j+1===row.steps.length ? 128 : 0));
      });
    }
    const bytes = Uint8Array.from(data);
    function read(id) {
      const i = id-first, offset = 2*Math.floor(i/perGroup);
      let at = bytes[offset] | (bytes[offset+1]<<8);
      function take() {
        if (at >= bytes.length) throw Error('score bounds');
        return bytes[at++];
      }
      function name() {
        let s='', c;
        while ((c=take())) s+=String.fromCharCode(c);
        return s;
      }
      const style = name();
      for (let j=0;j<=i%perGroup;j++) {
        const title = name(), steps=[];
        let value;
        do {
          value = take();
          steps.push(D(value&7,colours[(value&127)>>3]));
        } while (!(value&128));
        if (j===i%perGroup) return {style,name:title,steps};
      }
    }
    for (let id=first;id<PROGS.length;id++) {
      const decoded=read(id);
      if (JSON.stringify(decoded)!==JSON.stringify(PROGS[id])) throw Error('ID '+id);
      for (const minor of [false,true]) for (let tonic=0;tonic<12;tonic++) {
        key={minor,tonic};
        decoded.steps.forEach((s,j) => {
          const a=stepChord(s,decoded), b=progChord(id,j);
          if (a.label!==b.label || a.notes.join()!==b.notes.join()) throw Error(decoded.name);
        });
      }
    }
    console.log('74 additional progressions, packed data bytes:',bytes.length);
  `, {console});
});

if (process.env.CHORD_FIRMWARE) test('firmware and lab agree on every pad, written step and NEXT key', () => {
  const actual = fs.readFileSync(process.env.CHORD_FIRMWARE, "utf8").trim().split('\n');
  vm.runInNewContext(model + `
    function symbol(ch) {
      return mod(ch.notes[0])*4096 + ch.notes.reduce((mask,n)=>mask|(1<<mod(n-ch.notes[0])),0);
    }
    let i = 0;
    for(let m=0;m<2;m++)for(let t=0;t<12;t++)for(let p=4;p<PROGS.length;p++){
      key={minor:!!m,tonic:t};
      st.prog=p;
      const row=[m,t,p,...progPads().pads.map(entry=>symbol(entry.ch))];
      for(let j=0;j<PROGS[p].steps.length;j++){
        row.push(symbol(progChord(p,j)));
        for(st.lastOct of [-12,0])row.push(padOfStep(j));
      }
      if(row.join(' ')!==actual[i++])throw Error('Firmware mismatch in '+p+' tonic '+t+' minor '+m);
    }
    if(i!==actual.length)throw Error('Unexpected firmware set count');
  `, {actual});
});
