// SPDX-License-Identifier: GPL-3.0-only
// Synthetic references only. The matcher sees the waveform, key and gate.
const examples=[
  {id:'brass',name:'Brass · noisy control',note:60,hold:32768},
  {id:'bass',name:'Bass · edited patch',note:45,hold:32768},
  {id:'tine',name:'Tine · independent FM',note:64,hold:32768},
  {id:'reed',name:'Reeds · detuned pair',note:57,hold:11008}
];
function exampleAudio(example,note=example.note,hold=example.hold) {
  const {id}=example;
  if(id==='brass'||id==='bass') {
    const e=engines.find(e=>e.name===(id==='brass'?'Juno-106':'Bass Something 2'));
    const patch=base(e,0);
    if(id==='bass') patch.turns=[[17,0,-12],[17,1,6],[19,1,-7]];
    const dry=probeMono(patch,note,hold);
    let seed=217;
    return Float32Array.from(dry,(_,i)=>{
      seed=(Math.imul(seed,1664525)+1013904223)>>>0;
      return i<600 ? 0 : 0.53*dry[i-600]+(seed/4294967296-0.5)*0.00015;
    });
  }
  const hz=440*2**((note-69)/12);
  return Float32Array.from({length:65536},(_,i)=>{
    const t=i/44100, phase=2*Math.PI*hz*t, tail=Math.max(0,i-hold)/44100;
    if(id==='tine') {
      const bell=Math.sin(phase+1.6*Math.exp(-10*t)*Math.sin(3.01*phase));
      return 0.6*bell*(1-Math.exp(-700*t))*Math.exp(-2.8*t-14*tail);
    }
    const attack=(1-Math.exp(-240*t))*(0.62+0.38*Math.exp(-25*t));
    let reeds=0;
    for(let h=1;h<=18 && hz*h<16000;h++) {
      const bite=1+2*Math.exp(-(((h*hz-2800)/900)**2));
      reeds+=bite*(Math.sin(h*phase)+Math.sin(h*phase*2**(12/1200)))/h;
    }
    return 0.16*reeds*attack*Math.exp(-55*tail);
  });
}
