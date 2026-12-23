// node --test docs/labs/arp-grooves.test.cjs
const fs = require('node:fs');
const test = require('node:test');
const html = fs.readFileSync(__dirname + '/arp-lab.html','utf8');
const model = html.slice(html.indexOf('const RATES'),html.indexOf('const DRUMS'));
test('one-shot ARP timing, dynamics, triplets and bar boundaries', () => {
  new Function(model + `
const counts = [12,11,13,16,11,11,9,7,10,9,6,14];
if (RHYTHMS.length !== 34) throw Error('catalogue');
for (let r=0; r<RHYTHMS.length; r++) {
  for (let rate=0; rate<RATES.length; rate++) {
    let last = -1, count = 0;
    for (let k=0; k<32; k++) {
      const hits = hitsAt(r,k,rate);
      const old = LEVEL[RHYTHMS[r][1][k%16]];
      if (r<22 && (hits.length !== Number(old>0) ||
          old && (hits[0].velocity!==old || hits[0].offset!==k%2*.12))) throw Error('legacy rhythm');
      if (k>=16 && JSON.stringify(hits)!==JSON.stringify(hitsAt(r,k-16,rate))) throw Error('repeat');
      for (const h of hits) {
        const at = k+h.offset;
        if (!(at>last && at<32 && h.velocity>0 && h.velocity<=1)) throw Error('timing or level');
        if (r>=22 && RATES[rate][0].endsWith('T') && hits.length===1 && h.offset!==0) throw Error('triplet');
        last=at;
        count++;
      }
    }
    if (r>=22 && count!==2*counts[r-22]) throw Error('hit count');
  }
}
for (const [r,thousandths] of [[22,160],[23,80],[26,40],[27,100]]) {
  const k = [1,3,5,7,9,11,13,15].find(i => hitsAt(r,i,3).length);
  if (Math.round(1000*hitsAt(r,k,3)[0].offset)!==thousandths) throw Error('swing');
}
if (hitsAt(24,6,3)[0].offset>=0 || hitsAt(24,1,3)[0].offset<=0) throw Error('loose timing');
for (const [start,n] of [[6,4],[14,6]]) {
  const roll = hitsAt(25,start,3).concat(hitsAt(25,start+1,3));
  if (roll.length!==n || roll.some((h,i) => h.length!==2/n ||
      h.offset!==(i%(n/2))/(n/2) || i>0 && h.velocity<=roll[i-1].velocity)) throw Error('roll');
}
`)();
});

test('C groove events match the lab over two cycles and all firmware rates', t => {
  const {execFileSync} = require('node:child_process');
  const assert = require('node:assert/strict');
  const dir = fs.mkdtempSync(require('node:path').join(require('node:os').tmpdir(), 'arp-'));
  t.after(() => fs.rmSync(dir, {recursive:true, force:true}));
  const bin = dir + '/events';
  execFileSync('cc', ['-std=c11','-Wall','-Wextra','-Werror','-I',__dirname+'/../../apps/companion',__dirname+'/arp-events.c','-o',bin]);
  const lines = execFileSync(bin,{encoding:'utf8'}).trim().split('\n');
  const hitsAt = new Function(model + 'return hitsAt;')();
  for (let r=22;r<34;r++) for (let rate=0;rate<7;rate++) for (let k=0;k<32;k++) {
    const hits = hitsAt(r,k,rate);
    const expected = [hits.length,...hits.flatMap(h => [Math.round(h.offset*1000),Math.round(h.velocity*100),Math.round(1/h.length)])];
    assert.equal(lines.shift(),expected.join(' '), JSON.stringify({r,rate,k}));
  }
  assert.equal(lines.length,0);
});

test('slow Trap Burst waits for each hit and stops after release', () => {
  const scheduler = html.slice(html.indexOf('let timer ='),html.indexOf('const keysEl'));
  new Function(model + scheduler + `
    const ac = {currentTime:0}, st = {rhythm:25,rate:0,gate:0,on:true,holdT:0};
    const startAudio=()=>{}, drumsTrk=()=>true, order=n=>n;
    let held=true, pump;
    const source=()=>held?[0,1]:[];
    const setInterval=f=>(pump=f,1), clearInterval=()=>{}, setTimeout=()=>{};
    const performance={now:()=>ac.currentTime*1000};
    const events=[];
    function blip(n,v,d,w) { events.push([n,ac.currentTime+w]); }
    run();
    for(let i=1;i<=185;i++) { ac.currentTime=i*.02; pump(); }
    held=false;
    ac.currentTime+=.02;
    pump();
    if(timer || events.length!==4 || events.some(([note,time],i)=>
      note!==i%2 || Math.abs(time-(.03+i*1.2))>1e-6)) throw Error(JSON.stringify(events));
  `)();
});
