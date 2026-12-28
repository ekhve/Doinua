// SPDX-License-Identifier: GPL-3.0-only
// Read only pitched note events from Standard MIDI Files. No MIDI port involved.
function readMidi(bytes) {
  let pos=0, end=bytes.length, tempoTick=Infinity, bpm=120, count=0;
  const parts=[];
  function requireBytes(n) {
    if(pos+n>end) throw Error('Incomplete MIDI event or chunk.');
  }
  function number(n) {
    requireBytes(n);
    let value=0;
    while(n--) value=value*256+bytes[pos++];
    return value;
  }
  function variable() {
    let v=0;
    for(let i=0;i<4;i++) {
      const b=number(1);
      v=v*128+(b&127);
      if(b<128) return v;
    }
    throw Error('Invalid MIDI length or time.');
  }
  if(number(4)!==0x4d546864 || number(4)!==6) throw Error('Choose a standard MIDI file.');
  const format=number(2), tracks=number(2), ppq=number(2);
  if(format>1 || !tracks || tracks>128 || (!format && tracks!==1) || !ppq || ppq>=32768)
    throw Error('Use MIDI type 0 or 1 with beat timing and up to 128 tracks.');
  for(let track=1;track<=tracks;track++) {
    end=bytes.length;
    if(number(4)!==0x4d54726b) throw Error('Missing MIDI track.');
    const length=number(4);
    requireBytes(length);
    end=pos+length;
    let tick=0, running=0, name='';
    const channels=new Map(), held=new Map();
    while(pos<end) {
      tick+=variable();
      let status=number(1);
      if(status<128) {
        if(!running) throw Error('Missing MIDI status.');
        status=running;
        pos--;
      }
      running=status<240?status:0;
      if(status===255 || status===240 || status===247) {
        const type=status===255?number(1):-1, size=variable();
        requireBytes(size);
        if(type===3) name=new TextDecoder().decode(bytes.subarray(pos,pos+Math.min(size,64))).trim();
        if(type===81 && size===3 && tick<tempoTick) {
          const us=bytes[pos]*65536+bytes[pos+1]*256+bytes[pos+2];
          if(us) { bpm=Math.round(60000000/us); tempoTick=tick; }
        }
        pos+=size;
        if(type===47) { pos=end; break; }
        continue;
      }
      if(status>=240) throw Error('Unsupported MIDI event.');
      const kind=status>>4, channel=(status&15)+1;
      const pitch=number(1), velocity=(kind===12 || kind===13)?0:number(1);
      if(pitch>127 || velocity>127) throw Error('Invalid MIDI data.');
      if(channel===10 || (kind!==8 && kind!==9)) continue;
      const key=channel*128+pitch;
      if(held.has(key)) {
        held.get(key).off=tick;
        held.delete(key);
      }
      if(kind===9 && velocity) {
        if(++count>50000) throw Error('Choose a shorter file (50,000 notes maximum).');
        const note={tick,off:null,pitch,velocity};
        if(!channels.has(channel)) channels.set(channel,[]);
        channels.get(channel).push(note);
        held.set(key,note);
      }
    }
    for(const note of held.values()) note.off=tick;
    for(const [ch,notes] of channels)
      parts.push({label:(name || 'Track '+track)+' · Ch '+ch+' · '+notes.length+' notes',notes});
  }
  if(!parts.length) throw Error('No pitched notes found. Drum channel 10 is skipped.');
  return {parts,ppq,bpm};
}

// Start on the first occupied 4/4 bar. Retrigger repeated keys without a stale note-off.
function midiWindow(notes,ppq,octave) {
  const bar=Math.floor(notes[0].tick/(4*ppq)), start=bar*4*ppq;
  const slots=new Map();
  let shifted=0, clipped=0, outside=0, merged=0;
  for(const {tick,off,pitch,velocity} of notes) {
    const n=pitch+octave*12;
    if(tick>=start+8*ppq || n<0 || n>127) { outside++; continue; }
    const a=4*(tick-start)/ppq, b=4*(off-start)/ppq;
    const at=Math.min(31,Math.round(a)), until=Math.max(at+1,Math.round(b));
    if(a!==at || b!==until) shifted++;
    if(b>32) clipped++;
    const key=128*at+n, prev=slots.get(key);
    if(prev) merged++;
    slots.set(key,[at,Math.max(prev?.[1]||0,Math.min(32,until)-at),Math.max(prev?.[2]||0,velocity),n]);
  }
  const events=[...slots.values()], last=new Map();
  for(const event of events) {
    const [at,,,n]=event, prev=last.get(n);
    if(prev && prev[0]+prev[1]>at) prev[1]=at-prev[0];
    last.set(n,event);
  }
  return {events,bar,shifted,clipped,outside,merged};
}
