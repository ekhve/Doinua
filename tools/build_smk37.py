#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build a variant whose "board" is smk37 (variants/features.json): the PC simulator, the firmware and its package for
the M-VAVE SMK-37 Elite (D-491, docs/SMK37_PORT.md). tools/build.py hands such a build over to this script.

  tools/build_smk37.py [BUILD]            default: companion-smk37
  tools/build_smk37.py BUILD --host-only
  tools/build_smk37.py BUILD --test-radio     (factory/smk37.py's: never for a keyboard)
  tools/build_smk37.py BUILD --test-fault MS  (the same: a firmware that crashes MS after boot, for the boot guard)

The FM-1's build is not touched: its felucca-bsp pin, its update loader (factory/loader.sha256) and its checks stay in
tools/build.py. This one takes felucca-bsp's SMK-37 board layer, a later commit of the same repository, laid out in
work/bsp-smk37, and has its own limits, its own loader (factory/loader-smk37.sha256) and its own package layout, read
back from the finished package before the build is called good."""
import argparse
import importlib.util
import re
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build as B  # noqa: E402
import variants  # noqa: E402

ROOT = B.ROOT
BSP_REV = "7d48fa9"                       # felucca-bsp, branch smk37-inhouse: boards/smk37 and the loader's SMK-37 build
BSP = ROOT / "work" / "bsp-smk37"
MODEL = "SMK-37 Elite"
BLE = ROOT / "third_party" / "fm1-base-ble"
APP_SLOT = 0x97FBC                        # loader/ldr_smk37.h LDR_APP_SLOT: the loader refuses any other
APP_END = 0x9D000                         # boards/smk37/fm1_flash.h FL_APP_HI
# the region table every SMK-37 package carries, as M-VAVE's own (after app.bin and cfg_tool.bin): offset, size, flags,
# reserved, index, name. Data other people keep there: BTIF is the Bluetooth pairing, USRTRIM the factory calibration
REGIONS = [(0x9D000, 0x23000, 0x12, 0x81, 0, bytes.fromhex("564d00ffffffffffffffffff00800000")),      # VM
           (0, APP_END, 0x92, 0x82, 0, bytes.fromhex("5052435400ffffffffffffff434f4445")),            # PRCT
           (0xC0000, 0x1000, 0x92, 0x82, 0, bytes.fromhex("4254494600ffffffffffffff4155544f")),       # BTIF
           (0xC1000, 0x1000, 0x92, 0x81, 0, bytes.fromhex("5553525452494d00ffffffffffffffff")),       # USRTRIM
           (0xC2000, 0x29000, 0x92, 0x81, 0, bytes.fromhex("555352464c41534800ffffffffffffff")),      # USRFLASH
           (0xF4000, 0xA000, 0x92, 0x81, 1, "USR")]


def bsp():
    """felucca-bsp at BSP_REV in work/bsp-smk37, from the submodule's repository (fetched there when it lacks it)"""
    stamp = BSP / ".rev"
    if stamp.exists() and stamp.read_text() == BSP_REV:
        return
    git = ["git", "-C", B.BSP]
    if subprocess.run([*git, "cat-file", "-e", BSP_REV + "^{commit}"], capture_output=True).returncode:
        B.run(*git, "fetch", "--quiet", "origin", "smk37-inhouse")
    BSP.mkdir(parents=True, exist_ok=True)
    tar = subprocess.run([*git, "archive", BSP_REV], capture_output=True, check=True).stdout
    subprocess.run(["tar", "x", "-C", BSP], input=tar, check=True)
    stamp.write_text(BSP_REV)


def board_dir(out):
    """the SMK-37's headers with the panel's commands beside them: fm1_lcd.h includes the fm1_lcd_hw.h next to it, so it
    is copied next to the SMK-37's. The pinned one: this panel takes no voltage or gamma tables (loader/ldr_screen.c)"""
    d = out / "gen" / "smk37"
    d.mkdir(parents=True, exist_ok=True)
    for f in (BSP / "boards" / "smk37").glob("*.h"):
        text = f.read_text().replace('"../../chip/', f'"{BSP}/chip/')
        (d / f.name).write_text(text)
    (d / "fm1_lcd.h").write_text((B.BSP / "boards" / "fm1" / "fm1_lcd.h").read_text())
    return d


def build_app(app, out, gen, tc, test_radio=False, test_fault=0):
    obj = out / "obj"
    obj.mkdir(parents=True, exist_ok=True)
    inc = [f"-I{p}" for p in (out / "gen", board_dir(out), BSP / "chip", B.KIT / "include", B.KIT / "src", gen, B.ENGINES / "src")]
    ld = out / "app.ld"
    text = (B.KIT / "app.ld").read_text()
    if text.count("LENGTH = 0x8DFBC") != 1:
        raise SystemExit("build_smk37: fm1kit/app.ld's XIP line is not as expected")
    ld.write_text(text.replace("LENGTH = 0x8DFBC", f"LENGTH = {APP_SLOT:#x}"))
    objs = []
    for s in ("crt0.S", "fm1_vec.S", "fm1_isr.S", "fm1_cpu1.S"):
        objs.append(obj / s.replace(".S", ".o"))
        B.cc(tc, "-c", BSP / "chip" / s, "-o", objs[-1])
    for src in [B.KIT / "src" / "device.c"] + [B.KIT / "src" / f for f in B.PORTABLE] + [ROOT / "apps" / B.src_app(app) / "app.c"]:
        o = obj / (src.stem + ".o")
        fl = B.APP_APP if src.name in B.SIZE_SRCS else B.APP_CFLAGS
        var = (variants.defines(app) if src.name == "app.c" else variants.engine_defines(app) if src.name in B.ENGINE_SRCS else [])
        test = ["-DKIT_BLE_TEST_START=1"] if test_radio else [f"-DFM1KIT_TEST_FAULT_MS={test_fault}u"] if test_fault else []
        board = ["-DKIT_SOUND_SWITCH=1"] if src.name in ("synth.c", "seq.c") else ["-DKIT_BOARD_SMK37=1", '-DFELUCCA_USB_PRODUCT="Doinua SMK-37"', *test] if src.name == "device.c" else []
        B.cc(tc, *fl, *B.FPU_FLAGS.get(src.name, []), f'-DFM1KIT_PRODUCT="{B.product(app)}"', *board, *var, *inc, "-c", src, "-o", o)
        objs.append(o)
    o = obj / "ble_radio.o"                   # Bluetooth MIDI (D-493): fm1-base's stack over felucca-bsp's radio
    (out / "gen" / "ble_rf_tables.h").write_text('#include "ble_rf_tables_v15.h"\n')   # felucca-bsp's own copy of the start-up table
    B.cc(tc, *B.APP_CFLAGS, "-DKIT_BLE_NOINIT=__attribute__((section(\".noinit\")))", f"-I{BLE}", *inc, "-c", B.KIT / "src" / "ble_radio.c", "-o", o)
    objs.append(o)
    elf = out / f"{app}.elf"
    B.run(tc / "pi32v2" / "bin" / "ld", "--gc-sections", "-e", "_start", "-T", ld, *objs, "-o", elf)
    for sec, name in ((".text", "text.bin"), (".data", "data.bin"), (".ram_text", "rt.bin")):
        B.run(tc / "common" / "bin" / "objcopy", "-O", "binary", "-j", sec, elf, obj / name)
    syms = B.run(tc / "common" / "bin" / "objdump", "-t", elf)
    sym = lambda n: int(re.search(rf"^([0-9a-f]+) .*\s{n}$", syms, re.M).group(1), 16)
    if sym("_start") != B.APP_BASE:
        raise SystemExit(f"build_smk37: _start at {sym('_start'):#x}, not {B.APP_BASE:#x}")
    img = bytearray((obj / "text.bin").read_bytes())
    for at, part in sorted([(sym("_rt_load"), (obj / "rt.bin").read_bytes()), (sym("_data_load"), (obj / "data.bin").read_bytes())]):
        if part:
            if at - B.APP_BASE < len(img):
                raise SystemExit("build_smk37: sections overlap")
            img += b"\xff" * (at - B.APP_BASE - len(img)) + part
    img += b"\xff" * (-len(img) % 4)
    ram, pool = sym("_bss_end") - sym("_data_start"), sym("_pool_end") - sym("_pool_start")
    for name, used, limit in (("image", len(img), APP_SLOT), ("RAM .data+.bss", ram, B.RAM_LIMIT), ("pool", pool, B.POOL_LIMIT)):
        print(f"  {'ok' if used <= limit else 'FAIL':5} {name} {used} B of {limit}")
        if used > limit:
            raise SystemExit(f"build_smk37: {name} too big")
    binp = out / f"{app}.bin"
    binp.write_bytes(img)
    print(f"app      {binp}  {len(img)} B")
    return binp


def build_loader(out, tc):
    """the SMK-37's update loader (loader.c with LDR_SMK37), wrapped by tools/build.py's own code"""
    keep_bsp, keep_cc = B.BSP, B.cc
    flags = ["-DLDR_SMK37", f'-DLDR_MODEL="{MODEL}"', f"-I{BSP / 'boards' / 'smk37'}"]
    B.BSP = BSP                             # its sources, and the board's headers before chip/'s
    B.cc = lambda t, *a: keep_cc(t, *flags, *a) if str(a[-3]).endswith("loader.c") else keep_cc(t, *a)
    try:
        ota, digest = B.build_loader(out, tc)
    finally:
        B.BSP, B.cc = keep_bsp, keep_cc
    pin = ROOT / "factory" / "loader-smk37.sha256"
    if not pin.exists() or pin.read_text().split()[0] != digest:
        raise SystemExit(f"build_smk37: the SMK-37's update loader is not the reviewed one ({digest}, factory/loader-smk37.sha256). "
                         "It is what keeps a keyboard updatable: a change to it is a reviewed decision, never a side effect.")
    return ota


def pkg_tool():
    """felucca-bsp's fm1pkg.py with the SMK-37's slot, app area and region table"""
    spec = importlib.util.spec_from_file_location("fm1pkg_smk37", B.BSP / "tools" / "fm1pkg.py")
    P = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(P)
    P.APP_SLOT, P.FLASH_SIZE = APP_SLOT, APP_END
    entry, seen = P.entry, []

    def smk_entry(dcrc, offset, size, flags, resvd, index, name, fill=0xFF):
        table = {0x93000: "VM", 0xE9000: "BTIF", 0xEA000: "USR"}
        if (offset, size) == (0, APP_END) or offset in table and dcrc == 0xFFFF:   # the FM-1's four: ours in the first's place
            seen.append(offset)
            return b"".join(entry(0xFFFF, *r) for r in REGIONS) if offset == 0x93000 else b""
        return entry(dcrc, offset, size, flags, resvd, index, name, fill)
    P.entry = smk_entry
    return P, seen


def read_back(P, raw, binp):
    """The package as the update reads it: the app in its slot and the region table, from the file's own bytes"""
    data = bytearray()
    for i in range(20):
        data += raw[i * 0x30:i * 0x30 + 0x2F]
    data += raw[20 * 0x30:]
    ents = bytearray(data[0x40:0x40 + 2 * 0x50])
    for o in (0, 0x50):
        P.enc(ents, o, 0x50)
    off, length = struct.unpack_from("<II", ents, 8)     # flash.bin's place and length
    fl = data[off:off + length]
    area = bytearray(fl[0x4000:])
    P.sfc(area, 0, len(area), 0, P.KEY)
    got = [struct.unpack_from("<HHIIBBH16s", area, 32 + 32 * k) for k in range(2 + len(REGIONS))]
    want = [(r[0], r[1]) for r in REGIONS]
    app = binp.read_bytes()
    if (length != APP_END or got[0][2:4] != (0x120, APP_SLOT) or [g[2:4] for g in got[2:]] != want or
            bytes(area[0x120:0x120 + len(app)]) != app):
        raise SystemExit("build_smk37: the package read back is not laid out for the SMK-37")


def package(app, out, binp, ota):
    import hashlib
    import os
    sdk = Path(os.environ.get("AC79_SDK", Path.home() / "fw-AC79_AIoT_SDK"))
    for rel, want in B.SDK_SHA256.items():
        if not (sdk / rel).exists() or hashlib.sha256((sdk / rel).read_bytes()).hexdigest() != want:
            raise SystemExit(f"build_smk37: {sdk / rel} is not the tested SDK file (tools/setup.sh fetches it)")
    ident = B.product(app)
    if not ident.startswith(MODEL + "_") or len(ident) > 20:
        raise SystemExit(f"build_smk37: identity {ident!r}: {MODEL}_ and digits, 20 characters at most")
    P, seen = pkg_tool()
    P.SDK = sdk
    image = P.flash_image(binp.read_bytes(), P.KEY)
    if seen != [0x93000, 0, 0xE9000, 0xEA000]:
        raise SystemExit("build_smk37: felucca-bsp's fm1pkg.py lays its region table out another way now")
    raw = P.ufw(image, ota.read_bytes(), ident)
    read_back(P, raw, binp)
    fwsc = out / f"{app}.fwsc"
    fwsc.write_bytes(raw)
    print(f"package  {fwsc}  {len(raw)} B, identity {ident} (a prototype: not for a keyboard before docs/SMK37_PORT.md's list)")


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("app", nargs="?", default="companion-smk37")
    ap.add_argument("--host-only", action="store_true")
    ap.add_argument("--test-radio", action="store_true", help="factory/smk37.py only: the radio's start without M-VAVE's clock, in build/BUILD-testradio")
    ap.add_argument("--test-fault", type=int, default=0, metavar="MS", help="factory/smk37.py only: a firmware that faults MS ms after boot, in build/BUILD-testfault")
    a = ap.parse_args(argv)
    if a.test_radio and a.test_fault:
        raise SystemExit("build_smk37: one test build at a time")
    if variants.board(a.app) != "smk37":
        raise SystemExit(f"build_smk37: {a.app} is not an SMK-37 build")
    out, gen = ROOT / "build" / (a.app + "-testradio" * a.test_radio + "-testfault" * bool(a.test_fault)), ROOT / "build" / "gen"
    out.mkdir(parents=True, exist_ok=True)
    B.prepare(a.app, out, gen)
    if not a.test_radio and not a.test_fault:
        B.build_host(a.app, out, gen)
    if a.host_only:
        return
    tc = B.toolchain()
    bsp()
    binp = build_app(a.app, out, gen, tc, a.test_radio, a.test_fault)
    package(a.app, out, binp, build_loader(out, tc))


if __name__ == "__main__":
    main()
