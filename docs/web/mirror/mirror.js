// SPDX-License-Identifier: GPL-3.0-only
import {FM1} from '../samples/smx.js';
import {scan,SIDE} from './lcd.js';

const el = id => document.getElementById(id);
const canvas = document.querySelector('canvas'), ctx = canvas.getContext('2d');
const connect = el('connect'), pause = el('pause'), save = el('save');
let current, shown = false, tag = 0;
const demo = new Image();
demo.onload = () => {
  if (!shown) { ctx.drawImage(demo,0,0); save.disabled = false; }
};
demo.src = 'example.png';
function status(label, message) {
  el('state').textContent = label;
  el('message').textContent = message;
}
el('display').onclick = () => document.body.classList.toggle('zoom');
document.addEventListener('keydown', e => { if (e.key === 'Escape') document.body.classList.remove('zoom'); });
save.onclick = () => {
  const a = document.createElement('a');
  a.href = canvas.toDataURL('image/png');
  a.download = shown ? 'Doinua-LCD.png' : 'Doinua-demo.png';
  a.click();
};
function stop(reason) {
  if (current) {
    current.input.onmidimessage = null;
    current.access.onstatechange = null;
    current = null;
  }
  pause.disabled = true;
  pause.textContent = 'Pause';
  connect.textContent = 'Connect FM-1';
  status(shown ? 'LAST FRAME' : 'DEMO', reason);
}
function pick(ports) {
  const list = [...ports.values()].filter(p => p.state === 'connected' && /felucca|fm-?1\b|doinua/i.test(p.name));
  if (list.length !== 1) throw Error('Connect exactly one FM-1 with a USB data cable and try again.');
  return list[0];
}
function toggle() {
  if (!current) return;
  current.paused = !current.paused;
  current.revision++;
  pause.textContent = current.paused ? 'Resume' : 'Pause';
  if (current.paused) status('PAUSED', 'The instrument keeps playing. Save this frame or resume.');
  else status('READING', 'Waiting for a complete scan…');
}
pause.onclick = toggle;
document.addEventListener('visibilitychange', () => {
  if (document.hidden && current && !current.paused) toggle();
});
async function stream(session) {
  const {input,output} = session;
  const device = new FM1(wire => output.send(wire));
  input.onmidimessage = event => device.receive(event.data);
  while (current === session) {
    const rev = session.revision;
    const active = () => current === session && !session.paused && session.revision === rev;
    let delay = 150;
    if (active()) {
      const start = performance.now();
      const rgba = await scan((cmd,body) => device.ask(cmd,body), tag++ & 255, active);
      if (active()) {
        if (rgba) {
          ctx.putImageData(new ImageData(rgba,SIDE,SIDE),0,0);
          shown = true;
          save.disabled = false;
          pause.disabled = false;
          status('LIVE', 'Last scan · ' + Math.round(performance.now()-start) + ' ms');
          delay = 80;
        } else {
          status('WAITING', 'Recording or kit transfer in progress. The view will resume automatically.');
          delay = 900;
        }
      }
    }
    await new Promise(resolve => setTimeout(resolve,delay));
  }
}
connect.onclick = async () => {
  if (current) { stop('Disconnected.'); return; }
  let session;
  connect.disabled = true;
  try {
    if (!navigator.requestMIDIAccess) throw Error('Web MIDI is unavailable here. Use desktop Chrome or Edge over HTTPS.');
    const access = await navigator.requestMIDIAccess({sysex:true});
    const input = pick(access.inputs), output = pick(access.outputs);
    session = current = {input,output,access,paused:false,revision:0};
    access.onstatechange = () => {
      if (input.state !== 'connected' || output.state !== 'connected') stop('USB disconnected.');
    };
    connect.textContent = 'Disconnect';
    connect.disabled = false;
    status('READING', 'Waiting for a complete scan…');
    await stream(session);
  } catch (e) {
    if (session === current || !session) stop(e.message.includes('did not answer') ?
      'No screen reply. Check the cable and that the firmware supports the mirror.' : e.message);
  } finally { connect.disabled = false; }
};
