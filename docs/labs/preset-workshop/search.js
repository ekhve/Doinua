
// SPDX-License-Identifier: GPL-3.0-only
let reference, searchId=0;
const progress=msg=>$('progress').textContent=msg;
for(let n=24;n<=96;n++) {
  const label=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'][n%12]+(Math.floor(n/12)-1);
  $('pitch').add(new Option(label,n,false,n===60));
}
function cancelSearch() {
  searchId++;
  $('search').textContent='Find matches';
  $('matches').replaceChildren();
  $('ab').hidden=true;
  $('ab').onclick=null;
  progress('');
}
$('pitch').onchange=$('holdTime').onchange=cancelSearch;
$('wav').onchange=async()=>{
  cancelSearch();
  const id=searchId;
  reference=null;
  $('search').disabled=$('reference').disabled=true;
  const file=$('wav').files[0];
  if(!file) return;
  try {
    if(file.size>12*1024*1024) throw Error('Choose an audio file under 12 MB.');
    const bytes=await file.arrayBuffer();
    const tag=i=>String.fromCharCode(...new Uint8Array(bytes,i,4));
    if(/\.wav$/i.test(file.name) && (bytes.byteLength<44||tag(0)!=='RIFF'||tag(8)!=='WAVE')) throw Error('Choose a RIFF WAV file.');
    const decoded=await new OfflineAudioContext(1,1,44100).decodeAudioData(bytes)
      .catch(()=>{throw Error('Cannot decode this audio. Try a PCM WAV.');});
    if(id!==searchId) return;
    const mono=new Float32Array(decoded.length);
    for(let ch=0;ch<decoded.numberOfChannels;ch++){
      const channel=decoded.getChannelData(ch);
      for(let i=0;i<mono.length;i++) mono[i]+=channel[i]/decoded.numberOfChannels;
    }
    const target=fingerprint(mono);
    if(!target) throw Error('No audible signal. Try a louder single note.');
    const start=onset(mono), pitch=detectNote(mono,start);
    reference={decoded,target,clip:mono.slice(start,start+65536)};
    $('pitch').value=pitch??60;
    $('search').disabled=$('reference').disabled=false;
    progress(pitch===null?'Pitch unclear. Select the note you played.':
      'Detected '+$('pitch').selectedOptions[0].text+'. Change it if needed.');
  } catch(err) { if(id===searchId) progress(err.message); }
};
$('reference').onclick=safely(async()=>{
  stop();
  const ticket=generation;
  const buffer=reference.decoded;
  audio ??= new AudioContext();
  await audio.resume();
  if(ticket!==generation) return;
  const gain=audio.createGain();
  gain.gain.value=0.4;
  gain.connect(audio.destination);
  player=audio.createBufferSource();
  player.buffer=buffer;
  player.connect(gain);
  player.start();
  $('stop').disabled=false;
});
// Compare the winning timbre at the tested pitch without touching the editor.
async function compareBest(patch,note,hold) {
  stop();
  const ticket=generation, clip=reference.clip;
  audio ??=new AudioContext();
  await audio.resume();
  if(ticket!==generation) return;
  const mono=probeMono(patch,note,hold);
  const a=onset(mono);
  if(a<0) throw Error('Match is silent.');
  const gap=17640;
  const buffer=audio.createBuffer(1,clip.length+gap+mono.length-a,44100);
  const out=buffer.getChannelData(0);
  function put(x,offset) {
    let peak=0.00001;
    for(const v of x) peak=Math.max(peak,Math.abs(v));
    for(let i=0;i<x.length;i++)
      out[offset+i]=0.35*x[i]/peak*Math.min(1,(x.length-1-i)/220);
  }
  put(clip,0);
  put(mono.subarray(a),clip.length+gap);
  player=audio.createBufferSource();
  player.buffer=buffer;
  player.connect(audio.destination);
  player.start();
  $('stop').disabled=false;
}
const yieldUI=()=>new Promise(resolve=>setTimeout(resolve,0));
async function searchSounds() {
  if($('search').textContent==='Cancel') { cancelSearch(); return; }
  cancelSearch();
  stop();
  const id=searchId, note=Number($('pitch').value), target=reference.target;
  $('search').textContent='Cancel';
  const hold=Number($('holdTime').value);
  const ranked=[];
  let count=0;
  for(const e of engines) {
    let best={score:Infinity};
    for(let i=0;i<e.bank.length;i++) {
      if(id!==searchId) return;
      const patch=base(e,i), score=distance(target,patch,note,hold);
      if(score<best.score) best={patch,score,e};
      progress('Comparing '+(++count)+' · '+e.name+' · '+e.bank[i]);
      await yieldUI();
    }
    if(best.patch) ranked.push(best);
  }
  // Tune each of the top three in a bounded coordinate search. Keep only improvements.
  ranked.sort((a,b)=>a.score-b.score);
  for(const best of ranked.slice(0,3)) {
    const {e}=best;
    progress('Fine-tuning '+e.name+' · '+best.patch.name);
    for(const step of [10,3]) for(const [page,label] of e.pages) {
      if(!['FILTER','ENV','A.ENV','TONE','OSC MIX','F.ENV','AMP','SUB'].includes(label)) continue;
      for(let k=0;k<4;k++) {
        const start=best.patch;
        for(const d of [-step,step]) {
          if(id!==searchId) return;
          const patch={...start,turns:[...start.turns,[page,k,d]]};
          const score=distance(target,patch,note,hold);
          if(score<best.score) Object.assign(best,{patch,score});
          await yieldUI();
        }
      }
    }
  }
  if(id!==searchId) return;
  ranked.sort((a,b)=>a.score-b.score);
  ranked.forEach(({patch,e},i)=>{
    const b=document.createElement('button');
    b.textContent=(i+1)+' · '+e.name+' / '+patch.name+(patch.turns.length?' • tuned':'');
    b.onclick=()=>{
      if(openPatch(structuredClone(patch))) {
        if(patch.turns.length) saved=JSON.stringify(base(e,patch.preset));
        if(!Object.hasOwn(phrases,$('note').value)) {
          if(!$('note').querySelector('option[value="'+note+'"]')) $('note').add(new Option($('pitch').selectedOptions[0].text,note));
          $('note').value=note;
        }
        $('play').click();
      }
    };
    $('matches').append(b);
  });
  if(!ranked.length) { progress('No audible matches. Try another note.'); return; }
  $('ab').hidden=false;
  $('ab').onclick=safely(()=>compareBest(ranked[0].patch,note,hold));
  progress(count+' sounds across '+engines.length+' engines. Compare plays your recording, then the best match. Select a result to edit it.');
}
$('search').onclick=async()=>{
  const before=searchId;
  try { await searchSounds(); }
  catch(err) { progress(err.message); }
  finally { if(searchId===before+1) $('search').textContent='Find matches'; }
};
