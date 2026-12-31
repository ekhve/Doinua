/* SPDX-License-Identifier: GPL-3.0-only */
'use strict';
const RATE = 44100;
const FORMATS = ['Current TAKE · 22.05 kHz ADPCM', 'Candidate · 44.1 kHz ADPCM',
                 'Reference · 44.1 kHz PCM'];
const pcm16 = x => Math.max(-32768, Math.min(32767, Math.round(x)));

function adpcmRoundtrip(pcm) {
  let pred = 0, index = 0;
  return Int16Array.from(pcm, sample => {
    const step = IMA_STEP[index];
    let diff = Math.abs(sample - pred), nib = sample < pred ? 8 : 0;
    for (let bit = 4, test = step; bit; bit >>= 1, test >>= 1) {
      if (diff >= test) { nib |= bit; diff -= test; }
    }
    const delta = (step >> 3) + (nib & 4 ? step : 0) +
                  (nib & 2 ? step >> 1 : 0) + (nib & 1 ? step >> 2 : 0);
    pred = pcm16(pred + (nib & 8 ? -delta : delta));
    index = Math.max(0, Math.min(88, index + IMA_IDX[nib]));
    return pred;
  });
}

function rms(x) {
  return Math.sqrt(x.reduce((sum, v) => sum + v * v, 0) / x.length);
}

function compare(pcm) {
  const size = pcm.length & ~1;
  if (size < 4) throw Error('Choose a longer section.');
  const ref = pcm.subarray(0, size);
  const averaged = Int16Array.from({length:size / 2}, (_, i) =>
    (ref[i * 2] + ref[i * 2 + 1]) >> 1);
  const low = adpcmRoundtrip(averaged);
  const current = Int16Array.from({length:size}, (_, i) => {
    const a = i >> 1;
    return i & 1 ? (low[a] + low[Math.min(a + 1, low.length - 1)]) >> 1 : low[a];
  });
  const clips = [current, adpcmRoundtrip(ref), ref];
  const levels = clips.map(rms);
  if (levels[2] < 1) throw Error('This section is silent. Try a different start time.');
  if (levels.some(v => v < 1)) throw Error('A codec lost this signal. Try another section for a level-matched comparison.');
  const target = Math.min(...clips.map((clip,i) =>
    Math.min(levels[i], 30000 * levels[i] / clip.reduce((p,v) => Math.max(p, Math.abs(v)), 0))));
  return clips.map((clip,i) => {
    const gain = target / levels[i];
    return Int16Array.from(clip, v => pcm16(v * gain));
  });
}

function waveBytes(pcm) {
  const data = new ArrayBuffer(44 + pcm.length * 2);
  const out = new DataView(data);
  const tag = (at, s) => [...s].forEach((ch,i) => out.setUint8(at + i, ch.charCodeAt(0)));
  const u32 = (at,v) => out.setUint32(at,v,true);
  const u16 = (at,v) => out.setUint16(at,v,true);
  tag(0,'RIFF'); u32(4,data.byteLength - 8); tag(8,'WAVE');
  tag(12,'fmt '); u32(16,16); u16(20,1); u16(22,1); u32(24,RATE);
  u32(28,RATE * 2); u16(32,2); u16(34,16);
  tag(36,'data'); u32(40,pcm.length * 2);
  pcm.forEach((v,i) => out.setInt16(44 + i * 2,v,true));
  return data;
}

function section(buffer, seconds) {
  const first = Math.max(0, Math.floor(seconds * RATE));
  const size = Math.min(5 * RATE, buffer.length - first);
  if (size < 4) throw Error('Start is past the end of the file.');
  const tracks = Array.from({length:buffer.numberOfChannels}, (_,i) => buffer.getChannelData(i));
  return Int16Array.from({length:size}, (_,i) =>
    pcm16(32768 * tracks.reduce((mix,ch) => mix + ch[first + i],0) / tracks.length));
}

function initUpload() {
  const el = id => document.getElementById(id);
  const player = el('upload-clips'), status = el('upload-status');
  let decoded, order, request = 0, urls = [];
  function clear() {
    for (const audio of player.querySelectorAll('audio')) audio.pause();
    for (const url of urls) URL.revokeObjectURL(url);
    urls = [];
    player.replaceChildren();
    el('upload-reveal').open = false;
    el('upload-reveal').hidden = true;
  }
  function draw() {
    clear();
    try {
      const start = Number(el('upload-start').value);
      const clips = compare(section(decoded,start));
      const legend = [];
      order.forEach((index,i) => {
        const label = 'ABC'[i], row = document.createElement('label');
        const url = URL.createObjectURL(new Blob([waveBytes(clips[index])],{type:'audio/wav'}));
        urls.push(url);
        const audio = document.createElement('audio');
        audio.controls = true;
        audio.src = url;
        audio.onplay = () => document.querySelectorAll('audio').forEach(other => {
          if (other !== audio) { other.pause(); other.currentTime = 0; }
        });
        const link = document.createElement('a');
        link.href = url;
        link.download = 'quality-' + label + '.wav';
        link.textContent = 'Save WAV';
        row.append(label,audio,link);
        player.append(row);
        legend.push(label + ' = ' + FORMATS[index]);
      });
      el('upload-formats').textContent = legend.join(' · ');
      el('upload-reveal').hidden = false;
      status.textContent = 'Ready · ' + (clips[0].length / RATE).toFixed(2) + ' s, level matched.';
    } catch (error) {
      status.textContent = error.message;
    }
  }
  el('upload-file').onchange = async () => {
    const id = ++request;
    const file = el('upload-file').files[0];
    decoded = null;
    clear();
    el('upload-render').disabled = true;
    if (!file) {
      status.textContent = '';
      return;
    }
    status.textContent = 'Opening ' + file.name + '…';
    try {
      const context = new OfflineAudioContext(1,1,RATE);
      const buffer = await context.decodeAudioData(await file.arrayBuffer());
      if (id !== request) return;
      decoded = buffer;
      // Keep the blind labels stable while moving between attacks and tails.
      order = [0,1,2];
      for (let i = order.length - 1; i > 0; i--) {
        const j = Math.floor(Math.random() * (i + 1));
        [order[i],order[j]] = [order[j],order[i]];
      }
      el('upload-start').value = '0';
      el('upload-start').max = Math.max(0,buffer.duration - .01);
      el('upload-render').disabled = false;
      draw();
    } catch {
      if (id === request) status.textContent = 'Could not open this audio file. Try a PCM WAV.';
    }
  };
  el('upload-render').onclick = () => { if (decoded) draw(); };
}
