// SPDX-License-Identifier: GPL-3.0-only
// Generate the phone comparisons with the exact same bundle, blind order and levels.
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';
import {execFileSync} from 'node:child_process';
import {strict as assert} from 'node:assert';
const js=readFileSync('Tine.html','utf8').split('<script>')[1].split('</script>')[0];
const core=js.split('// Browser controls')[0];
const order=JSON.parse(js.match(/const order=(.*);/)[1]);
const {groupFor,voice,rate,weighted}=runInNewContext(core+';({groupFor,voice,rate,weighted})',{atob});
const labels=['mark-ii','funk-bass','soul-keys','trap-bell'];
for(let s=0;s<4;s++) {
  assert.deepEqual(order[s].slice().sort(),[0,1,2,3,4]);
  for(let mode=0;mode<3;mode++) {
    const group=groupFor(s,mode);
    for(const x of group) {
      assert(x.every(z=>Number.isFinite(z)&&Math.abs(z)<.781));
      assert(Math.abs(weighted(x)/weighted(group[0])-1)<1e-5);
      assert(Math.abs(x[x.length-1])<.00001);
    }
    if(mode && (s || mode===2)) continue;
    const lineup=mode?[5,...order[s]]:order[s];
    const slot=mode?6.5:Math.ceil(group[0].length/rate);
    const audio=new Float32Array(slot*rate*lineup.length);
    lineup.forEach((v,i)=>audio.set(group[v],slot*rate*i));
    const file=(mode?'reference':labels[s])+'.mp3';
    if(!process.argv.includes('--test')) {
      execFileSync('ffmpeg',['-loglevel','error','-y','-f','f32le',
      '-ar',String(rate),'-ac','1','-i','-','-metadata','title=Doinua Tine / '+file,
      '-metadata','comment=Mark II samples adapted from tim.kahn (https://freesound.org/people/tim.kahn/packs/3957/) CC BY 4.0 https://creativecommons.org/licenses/by/4.0/',
      '-codec:a','libmp3lame','-b:a','160k',file],{input:Buffer.from(audio.buffer)});
    }
    console.log(file,slot+' s per version');
  }
  for(let k=0;k<5;k++) for(const n of [32,43,55,64,76]) for(const v of [45,100,127]) {
    const x=voice(k,s,n,v,1.5);
    assert(x.every(Number.isFinite));
    assert(Math.abs(x[x.length-1])<.0001);
    // In the Mark II round check for octave jumps at steady state.
    if(!s) {
      const lag=Math.round(rate/(440*2**((n-69)/12)));
      let energy=0,delta=0,half=0;
      for(let j=rate/2;j<rate;j++) {
        energy+=x[j]**2;
        delta+=(x[j]-x[j+lag])**2;
        half+=(x[j]-x[j+(lag>>1)])**2;
      }
      assert(energy>1 && delta<.12*energy && half>energy,JSON.stringify({k,n,v,energy,delta,half}));
    }
  }
}
