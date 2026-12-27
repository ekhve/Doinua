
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
  $('compareRow').hidden=true;
  for(const button of $('compareRow').children) button.onclick=null;
  progress('');
}
$('pitch').onchange=$('holdTime').onchange=cancelSearch;
function selectExample(selected) {
  for(const b of $('examples').querySelectorAll('button')) b.setAttribute('aria-pressed',b===selected);
}
for(const example of examples) {
  const b=document.createElement('button');
  b.textContent=example.name;
  b.setAttribute('aria-pressed',false);
  b.onclick=safely(async()=>{
    stop();
    cancelSearch();
    selectExample(b);
    $('wav').value='';
    const mono=exampleAudio(example);
    const decoded=new AudioBuffer({length:mono.length,sampleRate:44100,numberOfChannels:1});
    decoded.copyToChannel(mono,0);
    reference={decoded,clip:mono.slice(onset(mono))};
    $('pitch').value=example.note;
    $('holdTime').value=example.hold;
    $('search').disabled=$('reference').disabled=false;
    const detected=detectNote(mono,onset(mono));
    progress('Played '+noteName(example.note)+(detected===null?'':' · detected '+noteName(detected))+
      '. Choose Find matches to search the full bank.');
    $('reference').click();
  });
  $('examples').append(b);
}
$('wav').onchange=async()=>{
  selectExample(null);
  stop();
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
    const start=onset(mono);
    if(start<0) throw Error('No audible signal. Try a louder single note.');
    const pitch=detectNote(mono,start);
    reference={decoded,clip:mono.slice(start,start+65536)};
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
  const id=searchId, note=Number($('pitch').value);
  $('search').textContent='Cancel';
  const hold=Number($('holdTime').value);
  const result=await rankSounds(reference.clip,note,hold,progress,yieldUI,()=>id!==searchId);
  if(!result || id!==searchId) return;
  const {bank,ranked}=result;
  ranked.forEach(({patch,e},i)=>{
    const b=document.createElement('button');
    b.textContent=(i+1)+' · '+e.name+' / '+patch.name+(patch.turns.length||patch.fx?' • tuned':'');
    b.onclick=()=>{
      if(openPatch(structuredClone(patch))) {
        if(patch.turns.length||patch.fx) saved=JSON.stringify(base(e,patch.preset));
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
  $('compareRow').hidden=false;
  Array.from($('compareRow').children).forEach((button,i)=>{
    button.hidden=!ranked[i];
    if(ranked[i]) button.onclick=safely(()=>compareBest(ranked[i].patch,note,hold));
  });
  progress(bank.length+' sounds across '+engines.length+' engines. Compare plays the reference, then the numbered match. Select a result to edit it.');
}
$('search').onclick=async()=>{
  const before=searchId;
  try { await searchSounds(); }
  catch(err) { progress(err.message); }
  finally { if(searchId===before+1) $('search').textContent='Find matches'; }
};
