#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Gate: what keeps an SMK-37 recoverable, on the SMK-37 build in the emulator (D-491). factory/safety.py's checks for the
FM-1, for the other keyboard; safety.py itself is the FM-1's and does not change.

  factory/smk37.py [APP]     (after tools/build.py APP; default companion-smk37)

  1. the update loader is the reviewed one (factory/loader-smk37.sha256)
  2. with a USB cable: it enumerates by a name with SMK-37 in it, answers the installer's handshake, and leaves for update
     mode on the UBOOT soft key and on OCTAVE- + OCTAVE+ held 5 s (not at 2 s)
  3. the normal build neither resets nor asks for update mode, and its identity is in the image
  4. flash: from a chip where every byte outside the app is known, a run that plays, saves chords and a song writes only
     this board's windows (fm1kit/src/board_smk37.h): not the calibration, the pairing, the stock presets nor the boot head
  5. the first boot over another firmware's data empties Doinua's windows once, and the next boot keeps them
  6. with the Bluetooth radio started (a test build, D-493): no reset, and every way into update mode still works
  7. the boot guard: a test build that crashes 1 s after boot asks for the chip's update mode on its third boot (R-036)
Updates between firmwares: factory/update.py. Not covered: the chip's own ROM update mode."""
import hashlib
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import variants                                  # noqa: E402

EMU = ROOT / "third_party" / "fm1-emu" / "target" / "release" / "fm1-live"
app = sys.argv[1] if len(sys.argv) > 1 else "companion-smk37"
out = ROOT / "build" / app
fwsc = out / f"{app}.fwsc"
work = ROOT / "work" / "smk37"
(work / "work").mkdir(parents=True, exist_ok=True)
fails = []


def gate(ok, what):
    print(f"  {'ok  ' if ok else 'FAIL'} {what}")
    if not ok:
        fails.append(what)


def emu(*args, keys="", send="", pkg=None, **more):
    env = dict(os.environ, FM1_NO_PLAY="1", **more)
    if keys:
        env["FM1_BENCH_KEYS"] = keys
    if send:
        env["FM1_USB_SEND"] = send
    r = subprocess.run([str(EMU), "--fwsc", str(pkg or fwsc), *map(str, args)], env=env, capture_output=True, text=True, cwd=work)
    return r.stdout + r.stderr


def detached(log):
    m = re.search(r"\[\s*(\d+) ms\] usb: Detached", log)
    return int(m.group(1)) if m else None


got = hashlib.sha256((out / "loader" / "loader.bin").read_bytes()).hexdigest()
gate(got == (ROOT / "factory" / "loader-smk37.sha256").read_text().split()[0], "the SMK-37's update loader is the reviewed one")

log = emu("--usb", "--shot", 2500, send="1500:F0003245000000407FF7")
gate(re.search(r'usb: Configured \{ product: "[^"]*SMK-37', log) is not None, "enumerates on USB as an SMK-37")
gate(re.search(r"usb in:\s+f0 00 32 45", log) is not None, "answers the installer's handshake (the update entry)")
at = detached(emu("--usb", "--shot", 2500, send="1500:F02224357DF7"))
gate(at is not None and 1500 <= at <= 1700, f"the UBOOT soft key takes it off USB into update mode ({at} ms)")
at = detached(emu("--usb", "--shot", 6000, keys="1000:octave-,1000:octave+,3000:octave-^,3000:octave+^"))
gate(at is None, "OCTAVE- + OCTAVE+ held 2 s does not enter update mode")
at = detached(emu("--usb", "--shot", 7000, keys="1000:octave-,1000:octave+"))
gate(at is not None and 5900 <= at <= 6300, f"OCTAVE- + OCTAVE+ held 5 s enters update mode ({at} ms)")

log = emu("--shot", 9000, FM1_RESET_TRACE="1", FM1_DUMP="01c7fd80")
m = re.search(r"dump 0x1c7fd80: ((?:[0-9a-f]{8} ?){4})", log)
words = b"".join(int(w, 16).to_bytes(4, "little") for w in (m.group(1).split() if m else []))
gate(m is not None and "chip reset at" not in log and not words.startswith(b"usb_update_mode"), "the normal build neither resets nor asks for update mode")
gate((variants.identity(app) or "-").encode() in (out / f"{app}.bin").read_bytes(), f"package identity {variants.identity(app)} is in the image")

# the flash: the windows this board's code may write, from the header the firmware is built with
head = (ROOT / "fm1kit" / "src" / "board_smk37.h").read_text()
define = {m[0]: int(m[1], 16) for m in re.findall(r"#define (KIT_\w+_(?:LO|HI)) (0x[0-9A-Fa-f]+)u", head)}
OURS = [(define[f"KIT_{n}_LO"], define[f"KIT_{n}_HI"]) for n in ("STORE", "PADS", "BANK", "OWNER")]
STAGING = (0xBB000, 0xC0000)                                      # the update's: ota_boot_cleanup empties what an update left
APP_END, FLASH_END = 0x9D000, 0x100000
chip = work / "chip.bin"
for f in work.glob("chip*"):
    f.unlink()
emu("--bench", 1, "--flash", chip, FM1_FACTORY="1")               # a chip with this firmware on it
flash = bytearray(chip.read_bytes())
for i in range(APP_END, FLASH_END):                               # and another firmware's data everywhere else
    flash[i] = (i * 37 + (i >> 8) * 11) & 0xFF
before = bytes(flash)
chip.write_bytes(before)
keys = ("2500:k5@90,2500:k12@90,2800:chord,2900:a0:800,3000:a0:0,3100:chord^,3300:k5^,3300:k12^,"
        "3600:seq_rec,3650:seq_rec^,3700:seq_play,3750:seq_play^,4000:k9@90,4400:k9^,6000:seq_play,6050:seq_play^")
emu("--bench", 16000, "--flash", chip, keys=keys, FM1_FACTORY="1")
after = chip.read_bytes()
hit = sorted({i & ~0xFFF for i in range(len(before)) if before[i] != after[i]})
bad = [f"{s:#x}" for s in hit if not any(lo <= s < hi for lo, hi in [*OURS, STAGING])]
gate(bool(hit) and not bad, f"playing and saving writes only Doinua's own windows and the update's staging ({len(hit)} sectors)" + (f": also {bad}" if bad else ""))
lo, hi = define["KIT_OWNER_LO"], define["KIT_OWNER_LO"] + 16
gate(after[lo:hi] == b"SMK37DATADOINUA\0", "the owner tag is written")
pads = slice(define["KIT_PADS_LO"], define["KIT_PADS_HI"])
gate(b"FKPD" in after[pads], "the chord put on a pad is in the pads' record")
emu("--bench", 4000, "--flash", chip, FM1_FACTORY="1", keys="2500:k5@90,2600:k5^")
gate(chip.read_bytes()[pads] == after[pads], "the next boot keeps them")

# Bluetooth (D-493): the emulator has no radio and not M-VAVE's clock, so the normal build must refuse to start it (the
# scenarios show "did not start"). A build of its own skips that one check, and everything after it runs: the radio's
# whole start, its interrupts attached, and the ways out of it
r = subprocess.run([sys.executable, str(ROOT / "tools" / "build_smk37.py"), app, "--test-radio"], capture_output=True, text=True, cwd=ROOT)
radio = ROOT / "build" / (app + "-testradio") / f"{app}.fwsc"
gate(r.returncode == 0 and radio.exists(), "the radio's test build builds" + ("" if r.returncode == 0 else r.stderr[-400:]))
gate((ROOT / "build" / (app + "-testradio") / "obj" / "device.o").read_bytes() != (out / "obj" / "device.o").read_bytes(), "it is not the normal build: that one checks the supplies and the clock")
if r.returncode == 0:
    on = "2600:patch,3300:patch^,"                                # a controller: the radio starts
    log = emu("--shot", 9000, pkg=radio, keys=on + "5000:k5@90,5400:k5^", FM1_RESET_TRACE="1")
    gate("chip reset at" not in log and "panel.ppm at 9000 ms" in log, "the radio starts, and the keyboard goes on without a reset")
    log = emu("--usb", "--shot", 6500, pkg=radio, keys=on, send="5500:F0003245000000407FF7")
    gate(re.search(r"usb in:\s+f0 00 32 45", log) is not None, "with it on: the installer's handshake is answered")
    at = detached(emu("--usb", "--shot", 6500, pkg=radio, keys=on, send="5500:F02224357DF7"))
    gate(at is not None and 5500 <= at <= 5800, f"with it on: the UBOOT soft key ({at} ms)")
    at = detached(emu("--usb", "--shot", 11500, pkg=radio, keys=on + "5000:octave-,5000:octave+"))
    gate(at is not None and 9900 <= at <= 10400, f"with it on: OCTAVE- + OCTAVE+ held 5 s ({at} ms)")

# the boot guard, as factory/safety.py checks it on the FM-1: the crash is device.c's own (FM1KIT_TEST_FAULT_MS)
r = subprocess.run([sys.executable, str(ROOT / "tools" / "build_smk37.py"), app, "--test-fault", "1000"], capture_output=True, text=True, cwd=ROOT)
gate(r.returncode == 0, "the boot guard's test build builds" + ("" if r.returncode == 0 else r.stderr[-400:]))
for pkg, crash in ((ROOT / "build" / (app + "-testfault") / f"{app}.fwsc", True), (fwsc, False)):
    log = emu("--shot", 9000, pkg=pkg, FM1_RESET_TRACE="1", FM1_DUMP="01c7fd80")
    resets = len(re.findall(r"chip reset at \d+ ms", log))
    m = re.search(r"dump 0x1c7fd80: ((?:[0-9a-f]{8} ?){4})", log)
    box = b"".join(int(w, 16).to_bytes(4, "little") for w in m.group(1).split()).split(b"\0")[0].decode(errors="replace") if m else "?"
    if crash:
        gate(box == "usb_update_mode" and resets >= 3, f"a firmware that crashes at boot asks for update mode on its third boot ({resets} resets, mailbox '{box}')")
    else:
        gate(box == "" and resets == 0, f"the normal one does neither ({resets} resets, mailbox '{box}')")
print(f"{'PASS' if not fails else 'FAIL'}: smk37, {len(fails)} failed")
sys.exit(1 if fails else 0)
