// node --test docs/labs/arp-grooves.test.cjs
const fs = require('node:fs');
const test = require('node:test');
const html = fs.readFileSync(__dirname + '/arp-lab.html','utf8');
const model = html.slice(html.indexOf('const RATES'),html.indexOf('const DRUMS'));
test('one-shot ARP timing, dynamics, triplets and bar boundaries', () => {
  new Function(model + `
const counts = [12,11,13,16,11,11];
if (RHYTHMS.length !== 28) throw Error('catalogue');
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
