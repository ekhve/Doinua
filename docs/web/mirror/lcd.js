// SPDX-License-Identifier: GPL-3.0-only
// D-501. Wait for one reply at a time. Never present a partially decoded scan.
export const SIDE = 240;
export async function scan(ask, tag, active = () => true) {
  const rgba = new Uint8ClampedArray(SIDE * SIDE * 4);
  let i = 0;
  while (i < SIDE * SIDE) {
    if (!active()) return null;
    const request = [i & 255, i >>> 8, tag];
    const b = await ask(0x4a, request);
    if (!active()) return null;
    if (request.some((v, k) => v !== b[k])) throw Error('Unexpected screen offset. Reconnect the FM-1.');
    if (b.length === 4 && b[3] === 0) return null;
    if (b.length < 6 || b.length > 135 || b.length % 3) throw Error('Invalid screen packet.');
    for (let k = 3; k < b.length; k += 3) {
      const end = i + b[k], c = b[k+1] | b[k+2] << 8;
      if (end === i || end > SIDE * SIDE) throw Error('Invalid pixel count.');
      const r = (c >>> 11) * 255 / 31 | 0, g = (c >>> 5 & 63) * 255 / 63 | 0, blue = (c & 31) * 255 / 31 | 0;
      for (; i < end; i++) {
        rgba[4*i] = r; rgba[4*i+1] = g; rgba[4*i+2] = blue; rgba[4*i+3] = 255;
      }
    }
  }
  return rgba;
}
