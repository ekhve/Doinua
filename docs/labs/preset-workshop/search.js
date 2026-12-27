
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
  progress('');
}
$('pitch').onchange=cancelSearch;
$('wav').onchange=async()=>{
  cancelSearch();
  const id=searchId;
  reference=null;
  $('search').disabled=$('reference').disabled=true;
  const file=$('wav').files[0];
  if(!file) return;
  try {
    if(file.size>12*1024*1024) throw Error('Choose a WAV under 12 MB.');
    const bytes=await file.arrayBuffer();
    const tag=i=>String.fromCharCode(...new Uint8Array(bytes,i,4));
    if(bytes.byteLength<44||tag(0)!=='RIFF'||tag(8)!=='WAVE') throw Error('Choose a RIFF WAV file.');
    const decoded=await new OfflineAudioContext(1,1,44100).decodeAudioData(bytes);
    if(id!==searchId) return;
    const mono=new Float32Array(decoded.length);
    for(let ch=0;ch<decoded.numberOfChannels;ch++){
      const channel=decoded.getChannelData(ch);
      for(let i=0;i<mono.length;i++) mono[i]+=channel[i]/decoded.numberOfChannels;
    }
    const target=fingerprint(mono);
    if(!target) throw Error('No audible signal. Try a louder single note.');
    reference={decoded,target};
    $('search').disabled=$('reference').disabled=false;
    progress('Ready. Set the recorded pitch for a fair comparison.');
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
const yieldUI=()=>new Promise(resolve=>setTimeout(resolve,0));
async function searchSounds() {
  if($('search').textContent==='Cancel') { cancelSearch(); return; }
  cancelSearch();
  stop();
  const id=searchId, note=Number($('pitch').value), target=reference.target;
  $('search').textContent='Cancel';
  const ranked=[];
  let count=0;
  for(const e of engines) {
    let best={score:Infinity};
    for(let i=0;i<e.bank.length;i++) {
      if(id!==searchId) return;
      const patch=base(e,i), score=distance(target,patch,note);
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
    for(const [page,label] of e.pages) {
      if(!['FILTER','ENV','A.ENV','TONE','OSC MIX'].includes(label)) continue;
      for(let k=0;k<4;k++) {
        const start=best.patch;
        for(const d of [-10,10]) {
          if(id!==searchId) return;
          const patch={...start,turns:[...start.turns,[page,k,d]]};
          const score=distance(target,patch,note);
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
  progress('Closest per engine, best first. Tap to load and hear a suggestion. Compare with Play WAV.');
}
$('search').onclick=async()=>{
  const before=searchId;
  try { await searchSounds(); }
  catch(err) { progress(err.message); }
  finally { if(searchId===before+1) $('search').textContent='Find matches'; }
};
