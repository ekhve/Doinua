// SPDX-License-Identifier: GPL-3.0-only
// The web installer's checks (D-138), run by factory/check.sh after the build:
//   - fm1pkg.js reads Doinua's package as felucca-bsp's fm1_install.py does (identity, the logical image), and the
//     return to stock refuses it
//   - the emulated Doinua's real answers to the two identity questions: the page sees FM-1_1301, not FM-1_130
//   - a whole install through fm1ota.js on a fake FM-1 that answers with those bytes: every byte served is the
//     package's, and it ends on FM-1_1301; a cut cable and no FM-1 end in their errors
//   - make_site.py's page: the modules inlined, the package pinned (size, SHA-256)
//   node tools/webinstaller/test_installer.mjs
import { readFileSync, mkdtempSync, existsSync, mkdirSync } from "node:fs";
import { execFileSync, spawnSync } from "node:child_process";
import { join, dirname } from "node:path";
import { tmpdir } from "node:os";
import { fileURLToPath } from "node:url";
import { productOf, logicalImage, validateStockPackage, sha256hex } from "./fm1pkg.js";
import { Updater, pack7, unpack7 } from "./fm1ota.js";

const HERE = dirname(fileURLToPath(import.meta.url)), ROOT = join(HERE, "..", "..");
const PKG = join(ROOT, "build", "companion", "Doinua.fwsc");
let fails = 0;
const ok = (c, what) => { console.log(`  ${c ? "ok  " : "FAIL"} ${what}`); if (!c) fails++; };
const eq = (a, b) => a.length === b.length && a.every((x, i) => x === b[i]);

const raw = new Uint8Array(readFileSync(PKG));
ok(productOf(raw) === "FM-1_1301", `the package's identity: ${productOf(raw)}`);
const ref = execFileSync("python3", ["-c", `import sys; sys.path.insert(0, sys.argv[1]); import fm1_install as f
sys.stdout.buffer.write(f.logical_image(open(sys.argv[2], "rb").read()))`, join(ROOT, "third_party", "felucca-bsp", "tools"), PKG], { maxBuffer: 1 << 26 });
ok(eq(logicalImage(raw), new Uint8Array(ref)), "logicalImage == felucca-bsp fm1_install.py logical_image (every byte served)");
ok(await validateStockPackage(raw).then(() => false, () => true), "the return to stock refuses Doinua's package");

// the emulated firmware's answers to HS_QUERY and HS_FULL
const HS = [0xF0, 0x00, 0x32, 0x45, 0x00, 0x00, 0x00, 0x40, 0x7F, 0xF7];
const HS_FULL = [0xF0, 0x00, 0x32, 0x45, 0x08, 0x00, 0x00, 0x40, 0x00, 0x7E, 0x01, 0xF7];
const UPGRADE = [0xF0, 0x22, 0x24, 0x35, 0x7F, 0xF7];
const hex = (b) => b.map((x) => x.toString(16).padStart(2, "0")).join("").toUpperCase();
const wd = join(ROOT, "work", "webinstaller");
mkdirSync(join(wd, "work"), { recursive: true });
const emu = spawnSync(join(ROOT, "third_party", "fm1-emu", "target", "release", "fm1-live"),
  ["--fwsc", join(ROOT, "build", "companion", "companion.fwsc"), "--usb", "--shot", "2500"],
  { cwd: wd, env: { ...process.env, FM1_USB_SEND: `1500:${hex(HS)};1800:${hex(HS_FULL)}` }, encoding: "utf8" });
const replies = [...(emu.stdout + emu.stderr).matchAll(/usb in:\s+(f0 00 32 45[0-9a-f ]*f7)/g)].map((m) => m[1].split(" ").map((x) => parseInt(x, 16)));
const ident = (r) => r ? String.fromCharCode(...unpack7(r.slice(1, -1)).slice(6, 33)).split("\0")[0] : null;
ok(replies.length === 2 && ident(replies[0]) === "FM-1_130" && ident(replies[1]) === "FM-1_1301",
  `the emulated firmware answers FM-1_130, then in full ${ident(replies[1])}`);

/* an FM-1 on WebMIDI that answers with the firmware's own bytes: identity, then "device asks, host answers" reads
   (after Felucca's web/test_web.mjs FakeFM1) */
class FakeFM1 {
  constructor(image, { unplugAfter = Infinity } = {}) {
    this.image = image; this.unplugAfter = unplugAfter; this.served = 0; this.bad = 0;
    this.access = { inputs: new Map(), outputs: new Map() };
    this.boot("run", "FM-1");
  }
  boot(state, name) {
    this.state = state; this.waiting = null; this.queue = [];
    for (const m of [this.access.inputs, this.access.outputs]) { for (const p of m.values()) p.state = "disconnected"; m.clear(); }
    const id = Math.random().toString(36).slice(2);
    this.input = { id: "i" + id, name, state: "connected", onmidimessage: null, open: async () => {} };
    this.output = { id: "o" + id, name, state: "connected", open: async () => {}, send: (d) => {
      if (this.output.state !== "connected") throw new Error("InvalidStateError");
      setTimeout(() => this.rx(Array.from(d)), 1);
    } };
    this.access.inputs.set(this.input.id, this.input);
    this.access.outputs.set(this.output.id, this.output);
  }
  tx(bytes) { const i = this.input; setTimeout(() => { if (i.state === "connected" && i.onmidimessage) i.onmidimessage({ data: Uint8Array.from(bytes) }); }, 1); }
  ident(text) {
    const t = [...new TextEncoder().encode(text)];
    return [0xF0, ...pack7([0, 0x59, 0x11, 0, 0, 0, ...t, ...new Array(28 - t.length).fill(0)]), 0xF7];
  }
  rx(d) {
    if (eq(d, HS)) this.tx(this.state === "run" ? replies[0] : this.ident("ota-FM-1_130"));
    else if (eq(d, HS_FULL)) { if (this.state === "run") this.tx(replies[1]); }   /* the loader does not answer it */
    else if (eq(d, UPGRADE)) {
      const n = Math.ceil(this.image.length / 512);
      this.queue = this.state === "ota"
        ? [...Array.from({ length: n }, (_, k) => [k * 512, Math.min(512, this.image.length - k * 512)]), [0xF0000000, 8]]
        : [[0, 64], [0x40, 160], [0x1000, 512], [0xE0000000, 8]];
      this.next();
    } else if (this.waiting) {
      const u = unpack7(d.slice(1, -1));
      const [addr, len] = this.waiting;
      const got = u.slice(14, 14 + (addr >= 0xE0000000 ? 8 : len));
      const want = addr >= 0xE0000000 ? [...new TextEncoder().encode("success"), 0] : Array.from(this.image.subarray(addr, addr + len));
      if (!eq(got, want)) this.bad++;
      this.waiting = null;
      this.served++;
      if (this.served >= this.unplugAfter) { this.input.state = this.output.state = "disconnected"; return; }
      if (addr === 0xE0000000) setTimeout(() => this.boot("ota", "FM-1 Update"), 300);
      else if (addr === 0xF0000000) setTimeout(() => this.boot("run", "FM-1"), 300);
      else this.next();
    }
  }
  next() {
    const r = this.queue.shift();
    if (!r) return;
    this.waiting = r;
    const [addr, len] = r;
    const u = [0, 0x59, 0x30, 0, 0, 0, 0, addr & 0xFF, (addr >>> 8) & 0xFF, (addr >>> 16) & 0xFF, (addr >>> 24) & 0xFF, len & 0xFF, len >> 8, 0];
    let s = 0;
    for (let i = 6; i < 14; i++) s += u[i];
    u.push(~s & 0xFF);
    this.tx([0xF0, ...pack7(u), 0xF7]);
  }
}

const image = logicalImage(raw);
const dev = new FakeFM1(image);
const steps = [];
const got = await new Updater(dev.access).install(image, "FM-1_1301", (k) => steps.push(k)).catch((e) => e);
ok(got === "FM-1_1301" && dev.bad === 0 && steps.at(-1) === "done",
  `install: Doinua -> update mode -> Doinua, ${dev.served} reads, ${dev.bad} wrong, ends on ${got && got.message || got}`);
const dev2 = new FakeFM1(image, { unplugAfter: 30 });
dev2.boot("ota", "FM-1 Update");
ok(await new Updater(dev2.access).resume(image) === false, "a cable cut during the write stops the install (resume later)");
const e3 = await new Updater({ inputs: new Map(), outputs: new Map() }).install(image, "FM-1_1301").then(() => null, (x) => x);
ok(e3 && e3.code === "notfound", "no FM-1: 'notfound'");

// the site make_site.py makes
const site = mkdtempSync(join(tmpdir(), "doinua-site-"));
execFileSync("python3", [join(HERE, "make_site.py"), PKG, "test", site]);
const page = readFileSync(join(site, "index.html"), "utf8");
const meta = JSON.parse(page.match(/const META = (\{.*?\});/)[1]);
ok(meta.product === "FM-1_1301" && meta.size === raw.length && meta.sha256 === await sha256hex(raw) && existsSync(join(site, "Doinua.fwsc")),
  "make_site: the page pins the package it serves (size, SHA-256, identity)");
ok(!/^export /m.test(page) && page.includes("class Updater") && page.includes("HS_FULL") && !page.includes("%%"),
  "make_site: the modules inlined, with the full identity step");

console.log(fails ? `FAIL: web installer, ${fails} failed` : "PASS: web installer, 0 failed");
process.exit(fails ? 1 : 0);
