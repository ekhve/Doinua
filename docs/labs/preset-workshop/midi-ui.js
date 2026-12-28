// SPDX-License-Identifier: GPL-3.0-only
{
  let song, request=0;
  function preview() {
    const notes=song.parts[$('midiPart').selectedIndex].notes;
    const {events,bar,shifted,clipped,outside,merged}=midiWindow(notes,song.ppq,Number($('midiOct').value));
    if(!events.length) {
      $('midiOct').value='0';
      preview();
      $('midiError').textContent='That octave is out of range. Reset to the recorded pitch.';
      return;
    }
    $('midiError').textContent='';
    phrases.midi=events;
    $('note').value='midi';
    $('note').onchange();
    const pitches=events.map(e=>e[3]), lo=Math.min(...pitches), hi=Math.max(...pitches);
    const every=Math.min(13,96/(hi-lo+1));
    const roll=$('midiRoll');
    roll.replaceChildren();
    function rect(x,y,width,height,fill) {
      const r=document.createElementNS(roll.namespaceURI,'rect');
      for(const [k,v] of Object.entries({x,y,width,height,fill,rx:1})) r.setAttribute(k,v);
      roll.append(r);
    }
    for(let i=0;i<32;i++) rect(i*24,0,i%4?1:2,112,i===16?'var(--amber)':i%4?'#1a2543':'var(--line)');
    for(const [at,len,v,n] of events)
      rect(at*24+2,56+(hi+lo-2*n-1)*every/2,len*24-3,every*0.88,v>=100?'var(--amber)':'var(--cyan)');
    $('midiStats').textContent='Bars '+(bar+1)+'–'+(bar+2)+' · '+events.length+' notes · '+noteName(lo)+'–'+noteName(hi)+
      ' · '+shifted+' snapped · '+clipped+' shortened at end · '+merged+' merged · '+outside+' excluded';
    $('midiTools').hidden=false;
  }
  $('midiPart').onchange=$('midiOct').onchange=preview;
  $('midiPlay').onclick=safely(()=>{ $('note').value='midi'; return play(false); });
  $('midiStop').onclick=()=>$('stop').click();
  $('midiFile').onchange=async()=>{
    const file=$('midiFile').files[0], id=++request;
    if(!file) return;
    $('midiFile').value='';
    try {
      if(file.size>2*1024*1024) throw Error('Choose a MIDI file under 2 MB.');
      const bytes=new Uint8Array(await file.arrayBuffer());
      if(id!==request) return;
      song=readMidi(bytes);
      stop();
      $('midiName').textContent=file.name;
      $('midiPart').replaceChildren(...song.parts.map((p,i)=>new Option(p.label,i)));
      $('midiOct').value='0';
      if(!Object.hasOwn(phrases,'midi')) $('note').querySelector('optgroup').append(new Option('MIDI loop','midi'));
      const bpm=Math.max(40,Math.min(240,song.bpm));
      $('tempo').querySelector('[data-file]')?.remove();
      if(!$('tempo').querySelector('[value="'+bpm+'"]')) {
        const option=new Option(bpm+' BPM',bpm);
        option.dataset.file='true';
        $('tempo').add(option);
      }
      $('tempo').value=bpm;
      $('midiTempo').textContent='Starting tempo '+bpm+' BPM'+(song.bpm!==bpm?' (limited from '+song.bpm+')':'');
      preview();
    } catch(e) {
      $('midiError').textContent=e.message+(song?' Previous loop kept.':'');
    }
  };
}
