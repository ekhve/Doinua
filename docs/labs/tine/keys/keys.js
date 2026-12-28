// SPDX-License-Identifier: GPL-3.0-only
const bank=BANK_DATA;
const moduleKeys=new WebAssembly.Module(Uint8Array.from(atob('WASM_DATA'),x=>x.charCodeAt(0)));
function engine(){
  const api=new WebAssembly.Instance(moduleKeys).exports;
  const ptr=Number(api.__heap_base), pcm=new Int16Array(api.memory.buffer,ptr,32);
  return {...api,read(){api.block(ptr);return pcm}};
}
function sequence(name,press) {
  const events=Array.from({length:32},()=>[]);
  for(const [at,len,velocity,...notes] of phrases[name]) for(const n of notes){
    events[at].push([n,velocity]);events[(at+len)%32].unshift([n,0]);
  }
  const stride=44100*15/({bass:104,chords:84,lead:92})[name];
  let step=0,left=0;
  return ()=>{
    if(left<16) {
      for(const [n,v] of events[step])press(n,v);
      step=(step+1)%32;
      left+=stride;
    }
    left-=32;
  };
}
// Browser controls
const $=id=>document.getElementById(id);
const synth=engine(), held=new Map(), playing=new Set(), sources=new Set();
let index=0,base=48,chord=false,loop=null,context,timer,next,job=0;
const shortcuts='awsedftgyhujkolp;';
const pads=[],dials=[];
const names=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'];
function highlight(){
  pads.forEach((pad,i)=>pad.classList.toggle('on',playing.has(base+i)));
  const notes=[...playing].map(n=>names[n%12]+(Math.floor(n/12)-1));
  $('status').textContent=notes.length?notes.join(' · '):'C'+(base/12-1)+' – C'+(base/12+1);
}
function key(n,v){
  synth.note(n,v);
  if(v) {
    playing.delete(n);
    if(playing.size===4)playing.delete(playing.values().next().value);
    playing.add(n);
  } else playing.delete(n);
  highlight();
}
function pump(){
  if(!loop&&!synth.active()){
    clearInterval(timer);timer=null;
    return;
  }
  if(next<context.currentTime)next=context.currentTime+.005;
  while(next<context.currentTime+.048) {
    const b=context.createBuffer(1,1024,44100),data=b.getChannelData(0);
    for(let i=0;i<1024;i+=32) {
      if(loop)loop();
      const p=synth.read();
      for(let j=0;j<32;j++)data[i+j]=p[j]/40960;
    }
    const node=context.createBufferSource();
    node.buffer=b;node.connect(context.destination);
    sources.add(node);node.onended=()=>sources.delete(node);
    node.start(next);next+=b.duration;
  }
}
async function start(){
  const token=++job;
  try {
    context??=new AudioContext();
    await context.resume();
    if(token!==job||timer)return;
    next=Math.max(next||0,context.currentTime+.005);
    timer=setInterval(pump,12);pump();
  } catch(e){$('status').textContent=e.message}
}
function setDial(i,v){
  const [box,slider,out]=dials[i];
  v=Math.min(100,Math.max(0,Math.round(v)));
  slider.value=v;out.textContent=i===6?(.5+v*.1).toFixed(1)+' Hz':v;
  box.style.setProperty('--arc',v*2.8+'deg');
  synth.control(i,v);
}
function resetDials(){bank[index][4].forEach((v,i)=>setDial(i,v))}
function silence(){
  job++;
  for(const node of sources)node.stop();
  sources.clear();
  clearInterval(timer);timer=null;next=0;
  loop=null;held.clear();playing.clear();
  synth.select(index);dials.forEach(([,s],i)=>synth.control(i,+s.value));
  $('play').textContent='Play loop';highlight();
}
function playLoop(){
  silence();loop=sequence($('phrase').value,key);
  $('play').textContent='Stop loop';start();
}
function choose(n){
  const running=!!loop;
  index=(n+bank.length)%bank.length;
  silence();
  const [name,group,desc,mode]=bank[index];
  $('bank').value=index;
  $('name').textContent=name;
  $('desc').textContent=desc;
  $('model').textContent=group+'  /  '+(mode===1?'Hybrid':mode+'-op FM');
  base=group==='Bass'?36:48;
  $('phrase').value=({Keys:'chords',Bass:'bass',Plucks:'lead'})[group];
  resetDials();highlight();
  if(running)playLoop();
}
function press(id,i){
  if(held.has(id))return;
  if(loop)silence();
  const notes=(chord?[0,3,7,10]:[0]).map(n=>base+i+n).filter(n=>n<=96);
  held.set(id,notes);
  for(const n of notes)key(n,+$('vel').value);
  start();
}
function lift(id){
  const notes=held.get(id);
  if(!notes)return;
  held.delete(id);
  for(const n of notes)if(![...held.values()].some(list=>list.includes(n)))key(n,0);
}
bank.forEach(([n,g],i)=>$('bank').add(new Option(String(i+1).padStart(2,'0')+'  '+n,i)));
$('bank').onchange=()=>choose(+$('bank').value);
$('prev').onclick=()=>choose(index-1);
$('next').onclick=()=>choose(index+1);
$('play').onclick=()=>loop?silence():playLoop();
$('phrase').onchange=()=>{if(loop)playLoop()};
$('reset').onclick=resetDials;
$('vel').oninput=()=>$('velocity').textContent=$('vel').value;
$('chord').onclick=()=>$('chord').setAttribute('aria-pressed',chord=!chord);
$('down').onclick=()=>{base=Math.max(24,base-12);highlight()};
$('up').onclick=()=>{base=Math.min(60,base+12);highlight()};
['Tone','Bite','Decay','Tail','Touch','Trem','Rate','Drive'].forEach((name,i)=>{
  const box=document.createElement('label');
  box.className='param';
  box.style.setProperty('--dial',['#ff9189','#ffd275','#7de1ef','#cbb1ff'][i%4]);
  box.innerHTML=name+'<span class="dial"></span><input aria-label="'+name+'" type="range"><output></output>';
  const [dial,slider,out]=box.children;
  dials.push([box,slider,out]);
  slider.oninput=()=>setDial(i,+slider.value);
  let y,v;
  dial.onpointerdown=e=>{
    e.preventDefault();dial.setPointerCapture(e.pointerId);
    y=e.clientY;v=+slider.value;
  };
  dial.onpointermove=e=>{if(dial.hasPointerCapture(e.pointerId))setDial(i,v+y-e.clientY)};
  $('controls').append(box);
});
function page(n){
  $('tone').setAttribute('aria-pressed',n===0);
  $('motion').setAttribute('aria-pressed',n===1);
  dials.forEach(([box],i)=>box.hidden=(i>>2)!==n);
}
$('tone').onclick=()=>page(0);
$('motion').onclick=()=>page(1);
page(0);
let white=0;
for(let i=0;i<=24;i++) {
  const pad=document.createElement('button'), black=names[i%12].includes('♯');
  pad.style.left=(white-(black?.31:0))*100/15+'%';
  pad.style.width=(black?.62:1)*100/15+'%';
  if(black)pad.className='black';else white++;
  pad.textContent=(shortcuts[i]||'').toUpperCase();
  pad.setAttribute('aria-label',names[i%12]+' key '+(i+1));
  pad.onpointerdown=e=>{e.preventDefault();pad.setPointerCapture(e.pointerId);press(e.pointerId,i)};
  pad.onlostpointercapture=pad.onpointerup=pad.onpointercancel=e=>lift(e.pointerId);
  pad.onkeydown=e=>{if(e.key===' '||e.key==='Enter')press('pad'+i,i)};
  pad.onkeyup=pad.onblur=()=>lift('pad'+i);
  $('keys').append(pad);pads.push(pad);
}
window.addEventListener('keydown',e=>{
  if(e.key==='Escape')silence();
  const i=shortcuts.indexOf(e.key.toLowerCase());
  if(i>=0&&!e.repeat&&!e.metaKey&&!e.ctrlKey&&!e.altKey&&e.target.tagName!=='SELECT'){
    e.preventDefault();press(e.code,i);
  }
});
window.addEventListener('keyup',e=>lift(e.code));
window.addEventListener('blur',silence);
document.addEventListener('visibilitychange',()=>{if(document.hidden)silence()});
choose(0);
