// MY KIT over USB, the computer's side (D-332, docs/SAMPLES-USB.md). Used by the Samples page and by
// factory/web/test_smx.mjs, which plays a load against the host simulator.

export const RATE = 22050;                    // the FM-1's sample slots: IMA ADPCM, 4 bits a sample
export const SLOTS = ["MY KIT 1", "MY KIT 2", "SAMPLE"];
export const KEYS = 27;                       // F3 .. G5
const NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
export const keyName = (k) => NAMES[(53 + k) % 12] + (Math.floor((53 + k) / 12) - 1);
export const CHUNK = 128;

// ---- framing: F0, 8-to-7 of [00 59 cmd len24 body ~sum], F7 (felucca-bsp chip/ota.c) ----
export function frame(cmd, body = []) {
  const n = body.length;
  let sum = 0;
  for (const b of body) sum = (sum + b) & 255;
  const m = [0, 0x59, cmd, n & 255, (n >> 8) & 255, (n >> 16) & 255, ...body, ~sum & 255];
  const out = [0xf0];
  let acc = 0, nb = 0;
  for (const b of m) {
    acc |= b << nb; nb += 8;
    while (nb >= 7) { out.push(acc & 0x7f); acc >>>= 7; nb -= 7; }
  }
  if (nb) out.push(acc & 0x7f);
  out.push(0xf7);
  return Uint8Array.from(out);
}

export function unframe(w) {                  // an F0..F7 message: {cmd, body} or null
  if (w[0] !== 0xf0 || w[w.length - 1] !== 0xf7) return null;
  const d = [];
  let acc = 0, nb = 0;
  for (let i = 1; i < w.length - 1; i++) {
    acc |= (w[i] & 0x7f) << nb; nb += 7;
    if (nb >= 8) { d.push(acc & 255); acc >>>= 8; nb -= 8; }
  }
  if (d.length < 7 || d[0] !== 0 || d[1] !== 0x59) return null;
  const n = d[3] | d[4] << 8 | d[5] << 16;
  if (n + 7 !== d.length) return null;
  let sum = 0;
  for (let i = 6; i < 6 + n; i++) sum = (sum + d[i]) & 255;
  if ((~sum & 255) !== d[6 + n]) return null;
  return { cmd: d[2], body: Uint8Array.from(d.slice(6, 6 + n)) };
}

const u32 = (v) => [v & 255, (v >>> 8) & 255, (v >>> 16) & 255, (v >>> 24) & 255];
const rd32 = (b, o) => (b[o] | b[o + 1] << 8 | b[o + 2] << 16 | b[o + 3] << 24) >>> 0;

// ---- CRC-32, zlib's ----
const CRC = new Uint32Array(256).map((_, n) => {
  let c = n;
  for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
  return c;
});
export function crc32(bytes) {
  let c = 0xffffffff;
  for (const b of bytes) c = CRC[(c ^ b) & 255] ^ (c >>> 8);
  return (c ^ 0xffffffff) >>> 0;
}

// ---- IMA ADPCM, as fm1kit/src/smp.c ----
const STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
  107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
  1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
  7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767];
const IDX = [-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8];

function decode1(s, nib) {
  const step = STEP[s.idx];
  let d = step >> 3;
  if (nib & 4) d += step;
  if (nib & 2) d += step >> 1;
  if (nib & 1) d += step >> 2;
  let p = s.pred + (nib & 8 ? -d : d);
  s.pred = p > 32767 ? 32767 : p < -32768 ? -32768 : p;
  s.idx = Math.min(88, Math.max(0, s.idx + IDX[nib]));
  return s.pred;
}

export function encode(samples) {             // Int16Array at RATE: one continuous stream from step 0, low nibble first
  const out = new Uint8Array((samples.length + 1) >> 1);
  const s = { pred: 0, idx: 0 };
  for (let i = 0; i < samples.length; i++) {
    let step = STEP[s.idx], diff = samples[i] - s.pred, nib = 0;
    if (diff < 0) { nib = 8; diff = -diff; }
    if (diff >= step) { nib |= 4; diff -= step; }
    step >>= 1;
    if (diff >= step) { nib |= 2; diff -= step; }
    step >>= 1;
    if (diff >= step) nib |= 1;
    decode1(s, nib);
    out[i >> 1] |= i & 1 ? nib << 4 : nib;
  }
  return out;
}

export function decode(bytes, start, len) {   // samples start .. start+len of a slot's stream, as the FM-1 plays them
  const s = { pred: 0, idx: 0 }, out = new Int16Array(len);
  for (let i = 0; i < start + len && (i >> 1) < bytes.length; i++) {
    const v = decode1(s, (bytes[i >> 1] >> ((i & 1) * 4)) & 15);
    if (i >= start) out[i - start] = v;
  }
  return out;
}

// ---- a kit: sounds on keys, one after another in one stream ----
export function buildKit(sounds) {           // [{key, samples: Int16Array}] -> {bytes, keys: [{key, start, len}]}
  let total = 0;
  for (const s of sounds) total += s.samples.length;
  const all = new Int16Array(total), keys = [];
  let at = 0;
  for (const s of sounds) {
    all.set(s.samples, at);
    keys.push({ key: s.key, start: at, len: s.samples.length });
    at += s.samples.length;
  }
  return { bytes: encode(all), keys };
}

// ---- the FM-1 over Web MIDI (or any send/receive pair) ----
export class FM1 {
  constructor(send) {                         // send(Uint8Array); call .receive(Uint8Array) with what comes in
    this.send = send;
    this.waiting = [];
  }
  receive(w) {
    const f = unframe(w);
    if (!f) return;
    const i = this.waiting.findIndex((x) => x.cmd === f.cmd);
    if (i >= 0) { const [x] = this.waiting.splice(i, 1); clearTimeout(x.timer); x.resolve(f.body); }
  }
  ask(cmd, body = [], ms = 2000) {
    return new Promise((resolve, reject) => {
      const x = { cmd, resolve };
      x.timer = setTimeout(() => {
        this.waiting.splice(this.waiting.indexOf(x), 1);
        reject(new Error(`the FM-1 did not answer (0x${cmd.toString(16)})`));
      }, ms);
      this.waiting.push(x);
      this.send(frame(cmd, body));
    });
  }
  async info() {
    const b = await this.ask(0x40);
    const slots = [];
    for (let s = 0; s < b[1]; s++) {
      const o = 2 + 13 * s;
      slots.push({ cap: rd32(b, o), used: rd32(b, o + 4), crc: rd32(b, o + 8), keys: b[o + 12] });
    }
    return { version: b[0], slots };
  }
  async keys(slot) {
    const b = await this.ask(0x41, [slot]), keys = [];
    for (let i = 0; i < b[1]; i++) {
      const o = 2 + 9 * i;
      keys.push({ key: b[o], start: rd32(b, o + 1), len: rd32(b, o + 5) });
    }
    return keys;
  }
  async read(slot, bytes, progress = () => {}) {
    const out = new Uint8Array(bytes);
    for (let off = 0; off < bytes; off += CHUNK) {
      const n = Math.min(CHUNK, bytes - off);
      const b = await this.ask(0x42, [slot, ...u32(off), n]);
      out.set(b.subarray(5, 5 + n), off);
      progress(off + n, bytes);
    }
    return out;
  }
  // a load: the FM-1 asks first (up to a minute), then the bytes, the CRC and the keys
  async load(slot, kit, progress = () => {}) {
    progress("ask", 0, kit.bytes.length);
    const yes = await this.ask(0x43, [slot, ...u32(kit.bytes.length)], 65000);
    if (!yes[0]) throw new Error("The FM-1 said no (or it is busy, or the kit does not fit).");
    try {
      for (let off = 0; off < kit.bytes.length; off += CHUNK) {
        const r = await this.ask(0x45, [...u32(off), ...kit.bytes.subarray(off, off + CHUNK)]);
        if (!r[0]) throw new Error("The FM-1 refused a block.");
        progress("send", Math.min(off + CHUNK, kit.bytes.length), kit.bytes.length);
      }
      const end = await this.ask(0x46, u32(crc32(kit.bytes)), 5000);
      if (!end[0]) throw new Error("What arrived differs from what was sent: MY KIT is empty. Try again.");
      const body = [slot, kit.keys.length];
      for (const k of kit.keys) body.push(k.key, ...u32(k.start), ...u32(k.len));
      const set = await this.ask(0x48, body);
      if (!set[0]) throw new Error("The FM-1 refused the keys.");
      progress("done", kit.bytes.length, kit.bytes.length);
    } catch (e) {
      this.send(frame(0x47));                 // CANCEL: the FM-1 ends the load (the kit stays empty)
      throw e;
    }
  }
}
