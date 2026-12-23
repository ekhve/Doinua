// The Samples page's protocol module (docs/web/samples/smx.js) against the host simulator (D-332): a kit built and
// framed by the page loads into MY KIT 2, the FM-1 answers yes, the CRC and the keys are accepted, and a read gives the
// same bytes back. node factory/web/test_smx.mjs [build/companion/app-host]
import { execFileSync } from "node:child_process";
import { mkdtempSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import * as smx from "../../docs/web/samples/smx.js";

const host = process.argv[2] || "build/companion/app-host";
let fails = 0;
const ok = (c, m) => { console.log(`  ${c ? "ok  " : "FAIL"} ${m}`); fails += !c; };

// framing round trip, and one frame the firmware's tests use (factory/scenarios: INFO)
const hex = (a) => Array.from(a, (b) => b.toString(16).padStart(2, "0")).join("").toUpperCase();
ok(hex(smx.frame(0x40)) === "F0003201020000407FF7", "INFO frames as the firmware's scenarios do");
const body = Uint8Array.from({ length: 133 }, (_, i) => (i * 37) & 255);
const back = smx.unframe(smx.frame(0x45, Array.from(body)));
ok(back && back.cmd === 0x45 && hex(back.body) === hex(body), "a WRITE frame decodes back to its body");
ok(smx.crc32(new TextEncoder().encode("123456789")) === 0xcbf43926, "CRC-32 is zlib's (check value)");

// a kit: two sounds on F3 and A3
const tone = (n, f, a) => Int16Array.from({ length: n }, (_, i) => Math.round(a * Math.sin(2 * Math.PI * f * i / smx.RATE) * Math.exp(-i / (n / 3))));
const kit = smx.buildKit([{ key: 0, samples: tone(3000, 110, 20000) }, { key: 4, samples: tone(1501, 880, 12000) }]);
ok(kit.bytes.length === 2251 && kit.keys[1].start === 3000, "two sounds in one stream: 4501 samples, 2251 bytes");
const dec = smx.decode(kit.bytes, 3000, 1501);
let err = 0;
const src = tone(1501, 880, 12000);
for (let i = 30; i < 1501; i++) err = Math.max(err, Math.abs(dec[i] - src[i]));   // IMA takes a few samples to follow an onset
ok(err < 1500, `the second sound decodes from the middle of the stream (worst error ${err} after 30 samples)`);

// the load, timed as a page would send it, on the host simulator
const sends = [], at = (ms, w) => sends.push(`${ms}:${hex(w)}`);
at(1200, smx.frame(0x43, [1, ...[kit.bytes.length & 255, kit.bytes.length >> 8, 0, 0]]));
let t = 2000, off = 0;
for (; off < kit.bytes.length; off += smx.CHUNK, t += 20) at(t, smx.frame(0x45, [off & 255, off >> 8, 0, 0, ...kit.bytes.subarray(off, off + smx.CHUNK)]));
const c = smx.crc32(kit.bytes);
at(t + 100, smx.frame(0x46, [c & 255, (c >>> 8) & 255, (c >>> 16) & 255, c >>> 24]));
const set = [1, 2];
for (const k of kit.keys) set.push(k.key, k.start & 255, (k.start >> 8) & 255, 0, 0, k.len & 255, (k.len >> 8) & 255, 0, 0);
at(t + 200, smx.frame(0x48, set));
const reads = [];
for (let o = 0; o < 256; o += 128) { reads.push(o); at(t + 300 + o, smx.frame(0x42, [1, o & 255, o >> 8, 0, 0, 128])); }
const dir = mkdtempSync(join(tmpdir(), "smx-"));
writeFileSync(join(dir, "send.txt"), sends.join(";"));
const log = execFileSync(host, ["--ms", String(t + 800), "--keys", "900:e1:+3,1500:HOME,1550:HOME^", "--out", dir],
  { env: { ...process.env, FM1_USB_SEND: "@" + join(dir, "send.txt") }, encoding: "utf8" });
const replies = [];
for (const ln of log.split("\n")) {
  const m = ln.match(/usb in:\s+(f0( [0-9a-f]{2})* f7)\s*$/);
  if (m) replies.push(smx.unframe(Uint8Array.from(m[1].split(" "), (x) => parseInt(x, 16))));
}
const of = (cmd) => replies.filter((r) => r && r.cmd === cmd);
ok(of(0x43).length === 1 && of(0x43)[0].body[0] === 1, "the FM-1 asks and HOME says yes");
ok(of(0x45).length === Math.ceil(kit.bytes.length / 128) && of(0x45).every((r) => r.body[0] === 1), "every block taken");
ok(of(0x46).length === 1 && of(0x46)[0].body[0] === 1, "the CRC read back from the flash is the page's");
ok(of(0x48).length === 1 && of(0x48)[0].body[0] === 1, "the keys are taken");
const got = of(0x42).map((r) => hex(r.body.subarray(5))).join("");
ok(got === hex(kit.bytes.subarray(0, 256)), "a read gives the same bytes back");
console.log(`${fails ? "FAIL" : "PASS"}: the Samples page's protocol, ${fails} failed`);
process.exit(fails ? 1 : 0);
