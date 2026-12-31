// SPDX-License-Identifier: GPL-3.0-only
//! Real update packages through a real update, on the emulator's chip (D-494; factory/update.py runs it).
//!
//!   fm1-update A.fwsc B.fwsc [C.fwsc ...] [--classic] [--cut N] [--flash-out FILE]
//!
//! A runs from its flash with a USB cable in. The computer's side is here: it asks who is there, sends the upgrade command
//! and answers the reads, as felucca-bsp's tools/fm1_install.py does. The firmware stages B's own update loader and resets.
//! What the chip's boot loader (SPL) does then is here too: a valid update record, in RAM or flash, starts the staged
//! loader, else the app starts. The loader is the package's own code: it asks for the package and writes it. Then B
//! starts and is asked who it is; then on to C.
//!
//! --chip M.fwsc: outside the app area the chip holds what this package installs (M-VAVE's: a real keyboard's boot area).
//! --cut-stage N: the power goes at the Nth write of the last hop's staging, before that.
//! --stage-out FILE: stop when the last package's loader is staged, and write those 20 KiB (0xBB000-0xBFFFF) to FILE.
//! --cut N: the Nth erase or program of the LAST hop's loader is cut half way and the power goes. The chip then starts
//! from what is in the flash alone, and the installer tries again.
//!
//! What is a model, not the real thing: the SPL (from felucca-bsp's description of it), the USB host, the flash's timing.
//! One line per event on stdout; "PASS"/"FAIL" are factory/update.py's to say, from `check` lines. Exit 1 when a hop fails.
use fm1_core::{Bus, Cpu};
use fm1_soc::{machine, Soc, FLASH_SIZE};

const RAM_BASE: u32 = 0x01c0_0000;
const RAM_SIZE: usize = 1 << 20;
const MAILBOX: u32 = 0x01c7_fd80; // 0x80 bytes that a reset leaves: the update-mode word and the update record (+8)
const USB_IRQ: u32 = 9;
const HZ: u64 = 240_000_000;

fn u32le(b: &[u8], o: usize) -> u32 { u32::from_le_bytes([b[o], b[o + 1], b[o + 2], b[o + 3]]) }
fn u16le(b: &[u8], o: usize) -> u16 { u16::from_le_bytes([b[o], b[o + 1]]) }
fn crc16(b: &[u8]) -> u16 {
    b.iter().fold(0u16, |mut c, &x| {
        c ^= (x as u16) << 8;
        for _ in 0..8 { c = if c & 0x8000 != 0 { (c << 1) ^ 0x1021 } else { c << 1 } }
        c
    })
}
fn text(b: &[u8]) -> String { b.iter().take_while(|&&c| c != 0 && c != 0xff).map(|&c| c as char).collect() }

// ---- the installer's wire format (tools/fm1_install.py) ----
fn pack7(d: &[u8]) -> Vec<u8> {
    let (mut out, mut acc, mut nb) = (vec![], 0u32, 0);
    for &b in d {
        acc |= (b as u32) << nb;
        nb += 8;
        while nb >= 7 { out.push((acc & 0x7f) as u8); acc >>= 7; nb -= 7 }
    }
    if nb > 0 { out.push((acc & 0x7f) as u8) }
    out
}
fn unpack7(d: &[u8]) -> Vec<u8> {
    let (mut out, mut acc, mut nb) = (vec![], 0u32, 0);
    for &b in d {
        acc |= ((b & 0x7f) as u32) << nb;
        nb += 7;
        while nb >= 8 { out.push(acc as u8); acc >>= 8; nb -= 8 }
    }
    out
}
fn frame(cmd: u8, body: &[u8]) -> Vec<u8> {
    let n = body.len();
    let mut u = vec![0, 0x59, cmd, n as u8, (n >> 8) as u8, (n >> 16) as u8];
    u.extend_from_slice(body);
    u.push(!body.iter().fold(0u8, |a, &b| a.wrapping_add(b)));
    let mut f = vec![0xf0];
    f.extend(pack7(&u));
    f.push(0xf7);
    f
}
fn parse(m: &[u8]) -> Option<(u8, Vec<u8>)> {
    if m.len() < 9 || m[0] != 0xf0 { return None }
    let u = unpack7(&m[1..m.len() - 1]);
    if u.len() < 7 || u[0] != 0 || u[1] != 0x59 { return None }
    let n = u[3] as usize | (u[4] as usize) << 8 | (u[5] as usize) << 16;
    (u.len() >= 6 + n).then(|| (u[2], u[6..6 + n].to_vec()))
}

/// A package, as the installer serves it and as the emulator unpacks it
struct Pkg { name: String, image: Vec<u8>, stock: fm1_soc::Stock, raw: Vec<u8>, fast: bool, vendor: bool }
fn package(path: &str) -> Pkg {
    let file = std::fs::read(path).unwrap_or_else(|e| fatal(&format!("{path}: {e}")));
    let (blocks, _) = fm1_soc::fwsc::container(&file);
    let mut image = vec![];
    for i in 0..blocks { image.extend_from_slice(&file[i * 0x30..i * 0x30 + 0x2f]) }
    image.extend_from_slice(&file[blocks * 0x30..]);
    let raw = fm1_soc::fwsc::raw_flash(&file).unwrap_or_else(|e| fatal(&e));
    let stock = fm1_soc::stock_from_package(&file, None).unwrap_or_else(|e| fatal(&e));
    let fast = image.windows(16).any(|w| w == b"FELUCCA-LOADER-1");
    let vendor = ["_015", "_016"].iter().any(|v| stock.identity.ends_with(v));
    Pkg { name: stock.identity.clone(), image, stock, raw, fast, vendor }
}
fn fatal(s: &str) -> ! { println!("error {s}"); std::process::exit(2) }

struct Chip { cpu: Cpu, cpu1: Option<Cpu>, soc: Soc, tick: bool, usb_irq: u32 }
enum End { Reset, Cut, Time, Done }

/// The power-on or reset: the SPL. `p`: a package of the firmware the app area should hold (its key and layout only: the
/// bytes come from `flash`). Returns the chip and, when an update record was found, the loader's name from it.
fn spl(p: &Pkg, flash: &[u8], mailbox: Option<&[u8]>) -> (Chip, Option<String>) {
    let rec_ok = |r: &[u8]| r.len() >= 80 && u16le(r, 0) == crc16(&r[2..80]) && u32le(r, 72) != 0;
    let mut rec = mailbox.map(|m| m[8..].to_vec()).filter(|r| rec_ok(r));
    if rec.is_none() {
        let all: Vec<usize> = (0x4000..FLASH_SIZE).step_by(0x1000).map(|s| s + 0xf00).filter(|&a| rec_ok(&flash[a..a + 80])).collect();
        if all.len() > 1 { println!("note {} update records in the flash: {:x?}", all.len(), all) }
        rec = all.first().map(|&a| flash[a..a + 112].to_vec());
    }
    let mut soc = Soc::new(RAM_SIZE, p.stock.xip.clone());
    soc.periph.hz = HZ;
    soc.periph.cycle_ticks = 1;
    soc.periph.skip_idle = true;
    let params = RAM_BASE + 0x7fc00;
    soc.write32(params, params + 0x40);
    let mut cpu = Cpu::new(p.stock.entry);
    cpu.user = true;
    cpu.regs[0] = params;
    let mut name = None;
    cpu.regs[0] = fm1_soc::stock_boot(&mut soc, &p.stock.flash, params, p.stock.board);
    soc.sfc_boot(p.stock.key, p.stock.app_end);
    soc.restore_flash(flash);
    if let Some(r) = rec {
        let at = u32le(&r, 72) as usize;
        let (load, img) = unwrap_loader(&flash[at..]).unwrap_or_else(|e| fatal(&format!("the staged loader at {at:#x}: {e}")));
        for (i, b) in img.iter().enumerate() { soc.write8(load + i as u32, *b) }
        cpu.pc = load;
        name = Some(text(&r[8..40]));
        println!("spl update record: loader '{}' from {at:#x}, {} B at {load:#x}", text(&r[8..40]), img.len());
        for (i, b) in r.iter().enumerate() { soc.write8(MAILBOX + 8 + i as u32, *b) } // (the loader reads its name there)
    } else {
        let mut h = flash[0x4000..0x4020].to_vec();
        let mut k = p.stock.key; // the app area's head, scrambled with the chip key
        for b in h.iter_mut() { *b ^= k as u8; k = (k << 1) ^ if k & 0x8000 != 0 { 0x1021 } else { 0 } }
        if crc16(&h[2..32]) != u16le(&h, 0) { fatal("the app area's head is broken and there is no update record: the chip's own update mode") }
        println!("spl app");
    }
    soc.usb_plug();
    let name_none = name.is_none();
    (Chip { cpu, cpu1: None, soc, tick: false, usb_irq: if p.vendor && name_none { USB_IRQ } else { 0 } }, name)
}

/// The staged loader: the head the old firmware puts there (LOADER.BIN, its flash address, length), then the package's
/// inner head (load address) and LZ4 blocks [compressed length, plain length][data]
fn unwrap_loader(b: &[u8]) -> Result<(u32, Vec<u8>), String> {
    if crc16(&b[2..32]) != u16le(b, 0) { return Err("its head's CRC is wrong".into()) }
    let body = b.get(32..u32le(b, 8) as usize).ok_or("its length")?;
    if crc16(&body[2..32]) != u16le(body, 0) { return Err("its inner head's CRC is wrong".into()) }
    let (size, load) = (u32le(body, 4) as usize, u32le(body, 8));
    let (mut out, mut i) = (vec![], 32);
    while out.len() < size {
        let (c, d) = (u32le(body, i) as usize, u32le(body, i + 4) as usize);
        let src = &body[i + 8..i + 8 + c];
        let end = out.len() + d;
        lz4(src, &mut out);
        if out.len() != end { return Err(format!("a block unpacks to another length ({} not {end})", out.len())) }
        i += 8 + c;
    }
    if crc16(&out) != u16le(body, 2) { return Err("the unpacked code's CRC is wrong".into()) }
    Ok((load, out))
}
fn lz4(s: &[u8], out: &mut Vec<u8>) {
    let mut i = 0;
    let more = |i: &mut usize, mut n: usize| { if n == 15 { loop { let b = s[*i]; *i += 1; n += b as usize; if b != 255 { break } } } n };
    while i < s.len() {
        let t = s[i] as usize;
        i += 1;
        let n = more(&mut i, t >> 4);
        out.extend_from_slice(&s[i..i + n]);
        i += n;
        if i >= s.len() { break }
        let off = s[i] as usize | (s[i + 1] as usize) << 8;
        i += 2;
        let m = more(&mut i, t & 15) + 4;
        assert!(off > 0 && off <= out.len()); // (M-VAVE's blocks refer back to the ones before)
        for _ in 0..m { out.push(out[out.len() - off]) }
    }
}

fn machine_vec(n: u32) -> u32 { fm1_soc::VEC_BASE + 4 * n }
impl Chip {
    fn ms(&self) -> u64 { self.soc.periph.ms() }
    /// ~0.2 ms; Some at a reset (nothing of the next start runs) or a power cut
    fn step(&mut self) -> Option<End> {
        let r0 = self.soc.resets;
        let Chip { cpu, cpu1, soc, tick, usb_irq } = self;
        let jit = cpu.jit_on;
        let slice = if *usb_irq != 0 { 5_000 } else { 50_000 };
        if let Err(e) = machine::run_dual(cpu1, soc, slice, RAM_SIZE, jit, |s, k| if s.resets != r0 { Ok(k) } else { machine::run_blocks(cpu, s, k, tick) }) {
            println!("error the processor stopped: {e}");
            return Some(End::Time);
        }
        self.usb_signal();
        if self.soc.flash.cut() { return Some(End::Cut) }
        (self.soc.resets != r0 || self.soc.read32(0x10000) & 0x10 != 0).then_some(End::Reset) // PR_PWR or the watchdog; PWR_CON
    }
    /// M-VAVE's firmware waits for the USB interrupt, which the emulator does not raise: its handler is called here, often
    fn usb_signal(&mut self) {
        let n = self.usb_irq;
        if n == 0 { return }
        let nib = self.soc.periph.icfg[(n >> 3) as usize] >> ((n & 7) * 4) & 15;
        let (prio, h) = ((nib >> 1) as u8, self.soc.read32(machine_vec(n)));
        if nib & 1 != 0 && h != 0 && self.cpu.irq_ready(prio) { self.cpu.interrupt(h, prio) }
    }
    fn mailbox(&mut self) -> Vec<u8> { (0..0x80).map(|i| self.soc.read8(MAILBOX + i)).collect() }
    /// Run until it answers who it is; None after `max` ms or a reset
    fn identity(&mut self, max: u64) -> Option<String> {
        let (mut next, mut once) = (0, false); // (M-VAVE's restarts once on a chip with no settings)
        while self.ms() < max {
            match self.step() {
                Some(End::Reset) if !once => { println!("note it reset itself at {} ms, before it answered", self.ms()); once = true }
                Some(_) => { println!("note it reset at {} ms before it answered", self.ms()); return None }
                None => {}
            }
            if self.soc.usb.product().is_some() && self.ms() >= next {
                self.soc.usb.midi_send(&[0xf0, 0, 0x32, 0x45, 0, 0, 0, 0x40, 0x7f, 0xf7]);
                next = self.ms() + 300;
            }
            for m in self.soc.usb.midi_take() {
                if let Some((0x11, b)) = parse(&m) { return Some(text(&b)) }
            }
        }
        None
    }
    fn run_ms(&mut self, ms: u64) -> Option<End> {
        let end = self.ms() + ms;
        while self.ms() < end { if let Some(e) = self.step() { return Some(e) } }
        None
    }
    /// The installer: the upgrade command, then every read answered until the chip resets
    fn upgrade(&mut self, p: &Pkg, fast: bool, max: u64) -> (End, u32, Option<u32>) {
        let (mut reads, mut finish, end) = (0, None, self.ms() + max);
        if fast { self.soc.usb.midi_send(&frame(0x31, &[1, 0, 16])); self.run_ms(30); }
        self.soc.usb.midi_send(&[0xf0, 0x22, 0x24, 0x35, 0x7f, 0xf7]);
        let mut last = self.ms();
        while self.ms() < end {
            if let Some(e) = self.step() { return (e, reads, finish) }
            for m in self.soc.usb.midi_take() {
                let Some((0x30, b)) = parse(&m) else { continue };
                let (addr, n) = (u32le(&b, 1), b[5] as usize | (b[6] as usize) << 8 | (b[7] as usize) << 16);
                let data: Vec<u8> = match addr {
                    0xe000_0000 | 0xf000_0000 => { finish = Some(addr); b"success\0".to_vec() }
                    0xd000_0000..=0xdfff_ffff => { // the fast install's table: a CRC16 and a CRC-32 a sector
                        let off = (addr & 0x0fff_ffff) as usize;
                        (0..n / 6).flat_map(|k| { let s = &p.image[off + k * 4096..(off + (k + 1) * 4096).min(p.image.len())];
                            let (a, c) = (crc16(s), crc32(s)); [a as u8, (a >> 8) as u8, c as u8, (c >> 8) as u8, (c >> 16) as u8, (c >> 24) as u8] }).collect()
                    }
                    _ => { let a = addr as usize; let mut v = p.image.get(a..(a + n).min(p.image.len())).unwrap_or(&[]).to_vec(); v.resize(n, 0xff); v }
                };
                let mut body = vec![b[0]];
                body.extend_from_slice(&addr.to_le_bytes());
                body.extend_from_slice(&[data.len() as u8, (data.len() >> 8) as u8, 0]);
                body.extend_from_slice(&data);
                self.soc.usb.midi_send(&frame(0x30, &body));
                reads += 1;
                last = self.ms();
            }
            if self.ms() > last + 15_000 { println!("note it stopped asking after {reads} reads"); break }
        }
        (End::Time, reads, finish)
    }
}
fn crc32(b: &[u8]) -> u32 {
    !b.iter().fold(!0u32, |mut c, &x| { c ^= x as u32; for _ in 0..8 { c = (c >> 1) ^ (0xedb8_8320 & (c & 1).wrapping_neg()) } c })
}

/// Which 4 KiB sectors differ, as ranges
fn changed(a: &[u8], b: &[u8]) -> String {
    let mut out: Vec<(usize, usize)> = vec![];
    for s in (0..FLASH_SIZE).step_by(4096).filter(|&s| a[s..s + 4096] != b[s..s + 4096]) {
        match out.last_mut() { Some(l) if l.1 == s => l.1 += 4096, _ => out.push((s, s + 4096)) }
    }
    out.iter().map(|(a, b)| format!("{a:x}-{b:x}")).collect::<Vec<_>>().join(" ")
}

fn main() {
    let (mut pk, mut classic, mut cut, mut cut_stage, mut fout, mut stage, mut chip_of) = (vec![], false, None, None, None, None, None);
    let mut a = std::env::args().skip(1);
    while let Some(x) = a.next() {
        match x.as_str() {
            "--classic" => classic = true,
            "--cut" => cut = a.next().and_then(|v| v.parse::<u32>().ok()),
            "--flash-out" => fout = a.next(),
            "--cut-stage" => cut_stage = a.next().and_then(|v| v.parse::<u32>().ok()),
            "--chip" => chip_of = a.next().map(|f| package(&f)),
            "--stage-out" => stage = a.next(),
            _ => pk.push(package(&x)),
        }
    }
    if pk.len() < 2 { fatal("fm1-update A.fwsc B.fwsc [C.fwsc ...]") }
    for p in &pk { println!("package {} key {:#06x} app end {:#x}", p.name, p.stock.key, p.stock.app_end) }
    let mut flash = pk[0].stock.flash.clone();
    if let Some(c) = &chip_of { // the keyboard's own flash outside the app area: another package's, as it came from M-VAVE
        flash = c.stock.flash.clone();
        flash[0x4000..pk[0].stock.app_end].copy_from_slice(&pk[0].stock.flash[0x4000..pk[0].stock.app_end]);
    }
    let mut start = Some(spl(&pk[0], &flash, None));
    for h in 1..pk.len() {
        let (old, new) = (&pk[h - 1], &pk[h]);
        println!("hop {} -> {}", old.name, new.name);
        let (mut chip, rec) = start.take().unwrap();
        let was = chip.identity(9_000);
        if was.is_none() || rec.is_some() { fail(&format!("{} does not run or answer", old.name)) }
        println!("app '{}' answers at {} ms", was.unwrap(), chip.ms());
        chip.run_ms(3000);
        let before = chip.soc.flash.mem.clone();
        println!("app wrote {}", changed(&flash, &before));
        if h == pk.len() - 1 { if let Some(n) = cut_stage.take() { // the power goes while the old firmware stages the loader
            chip.soc.flash.cut_at = Some(chip.soc.flash.ops + n);
            if !matches!(chip.upgrade(new, false, 120_000).0, End::Cut) { fail("the cut was not reached") }
            println!("cut the power went at write {n} of the staging");
            let left = chip.soc.flash.mem.clone();
            let (c, rec) = spl(old, &left, None);
            chip = c;
            if rec.is_some() { fail("a half staged loader was started") }
            if chip.identity(20_000).is_none() { fail("the old firmware does not start again") }
            println!("app the old firmware is back");
            chip.run_ms(3000);
        } }
        let (end, reads, fin) = chip.upgrade(new, false, 120_000);
        if !matches!(end, End::Reset) || fin != Some(0xe000_0000) { fail(&format!("{} did not take {} ({reads} reads, finish {fin:x?})", old.name, new.name)) }
        println!("taken {reads} reads, reset at {} ms", chip.ms());
        let mut mb = Some(chip.mailbox());
        flash = chip.soc.flash.mem.clone();
        println!("staged {}", changed(&before, &flash));
        let staged = flash.clone();
        if let (Some(f), true) = (&stage, h == pk.len() - 1) { std::fs::write(f, &flash[0xbb000..0xc0000]).unwrap(); println!("done staging only"); return }
        let mut cut_now = if h == pk.len() - 1 { cut } else { None };
        let mut tries = 0;
        loop {
            tries += 1;
            let (mut l, rec) = spl(old, &flash, mb.as_deref());
            if rec.is_none() { if tries > 1 { println!("note the record is gone: the update was finished"); break } fail("the update record was not found: the loader does not start") }
            l.soc.flash.cut_at = cut_now;
            let id = l.identity(20_000);
            if id.is_none() { fail("the loader does not answer") }
            println!("loader '{}' answers at {} ms", id.unwrap(), l.ms());
            let (end, reads, fin) = l.upgrade(new, new.fast && !classic, 600_000);
            flash = l.soc.flash.mem.clone();
            match end {
                End::Cut => { println!("cut the power went at write {} after {reads} reads", l.soc.flash.ops); mb = None; cut_now = None; continue }
                End::Reset if fin == Some(0xf000_0000) => { println!("written {reads} reads, {} writes, reset at {} ms", l.soc.flash.ops, l.ms()); mb = Some(l.mailbox()); break }
                End::Done | End::Reset | End::Time => fail(&format!("the loader did not finish ({reads} reads, finish {fin:x?})")),
            }
        }
        println!("loader wrote {}", changed(&staged, &flash));
        let n = new.raw.len().min(new.stock.app_end);
        println!("check app {}", if flash[0x4000..n] == new.raw[0x4000..n] { "ok" } else { "differs" });
        println!("check boot {}", if flash[..0x4000] == before[..0x4000] { "ok" } else { "differs" });
        println!("check calibration {}", if flash[0xc0000..0xc2000] == before[0xc0000..0xc2000] && flash[0xff000..] == before[0xff000..] { "ok" } else { "differs" });
        println!("check resources {}", if flash[0xc2000..0xff000] == before[0xc2000..0xff000] { "ok" } else { "differs" });
        start = Some(spl(new, &flash, mb.as_deref()));
    }
    let (mut chip, rec) = start.unwrap();
    let id = chip.identity(9_000);
    if id.is_none() || rec.is_some() { fail("the new firmware does not run") }
    println!("app '{}' answers at {} ms", id.unwrap(), chip.ms());
    if chip.run_ms(5000).is_some() { fail("the new firmware reset") }
    println!("app wrote {}", changed(&flash, &chip.soc.flash.mem));
    println!("done");
    if let Some(f) = fout { std::fs::write(f, &chip.soc.flash.mem).unwrap() }
}
fn fail(s: &str) -> ! { println!("failed {s}"); std::process::exit(1) }
