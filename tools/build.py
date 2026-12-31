#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build an fm1kit app: the host simulator, the FM-1 firmware and its installable package.

  tools/build.py [APP]            APP = a folder in apps/ (default: hello)
  tools/build.py APP --host-only  no JieLi toolchain needed: just the PC build

  JIELI_TOOLCHAIN  JieLi Linux toolchain (default: ~/.jieli/toolchain; tools/setup.sh fetches it)
  AC79_SDK         JieLi AC79 SDK checkout, for three files the package carries (default: ~/fw-AC79_AIoT_SDK)

Outputs in build/APP/: app-host (PC), APP.bin (firmware app), ota.bin (the update loader),
APP.fwsc (the package an FM-1 installs). Every check below stops the build when it fails."""
import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import variants  # noqa: E402  (the variability model, D-248)


def src_app(build):
    """The app folder a build name is made from: companion-learn is apps/companion as Learn (D-248)."""
    return variants.resolve(build)[0]

KIT = ROOT / "fm1kit"
BSP = ROOT / "third_party" / "felucca-bsp"
PRODUCT = "FM-1_1301"                     # the identity the installer sees (device.c FM1KIT_PRODUCT)
CFLAGS = ["-Os", "-ffunction-sections", "-fno-builtin", "-Wall", "-Wno-unused-function"]
# The firmware's own code (never the loader: factory/loader.sha256) without the compiler's interprocedural register
# allocation (D-193): JieLi clang 4.0.1 has it on, and in smp.c it kept a value in r3 across kit_smp_write, which
# fl_write uses as scratch, so a take ran its ring past its end and the FM-1 reset (#96).
APP_CFLAGS = CFLAGS + ["-mllvm", "-enable-ipra=false"]
APP_APP = [f if f != "-Os" else "-Oz" for f in APP_CFLAGS] + ["-mllvm", "-inline-threshold=5"]   # D-208, D-285, D-292 (-Oz): the app (screens, pages) inlines less, for size; fm1kit, audio included, as before
# The Juno and BS2 engines compute in single-precision float on the AC79 FPU.
# (-mcpu=r3 -mfprev1, the SDK's flags; without them clang emits soft-float calls this link has no library for).
# The FPU is used on the audio path alone, so no other code's float state can be disturbed.
FPU_FLAGS = {src: ["-mcpu=r3", "-mfprev1", "-ffp-contract=off"] for src in ("juno.c", "bs2.c", "device.c", "engines.c")}   # device.c: usb.c's audio input resampler (D-130)
FPU_FLAGS["bs2.c"] = FPU_FLAGS["bs2.c"] + ["-fno-inline-functions"]   # D-422: BS2 is one voice a track, far under the CPU budget; its helpers once each save 6 KB of flash
ENGINE_SRCS = ("engines.c", "bs2.c", "juno.c", "obervave.c", "synth.c")   # the files a variant's "engines_off" reaches (D-252; synth.c: Grain's samples, D-300)
SIZE_SRCS = ("app.c", "store.c", "bank.c", "pads.c")   # D-330: never on the audio path or in a frame; built as the app is
PORTABLE = ["core.c", "gfx.c", "synth.c", "music.c", "engines.c", "store.c", "bank.c", "bs2.c", "obervave.c", "juno.c", "fxbus.c", "midi.c", "player.c", "image.c", "seq.c", "smp.c", "load.c", "pads.c"]
ENGINES = ROOT / "third_party" / "felucca-engines"
APP_BASE = 0x02000120
APP_SLOT = 0x8DFBC                        # the app area's size (fm1pkg.py APP_SLOT)
RAM_LIMIT = 96 * 1024
POOL_LIMIT = 0x54000
LOADER_LOAD = 0x01C0A800                  # where the SPL loads the update loader
LOADER_NAME = b"usb_hid_ota.bin"          # the file name the SPL looks for
SDK_SHA256 = {                            # AC79NN_SDK_V1.2.1_2023-12-13, as Felucca checks them
    "cpu/wl82/tools/uboot.boot": "4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4",
    "cpu/wl82/tools/cfg_tool.bin": "276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b",
    "cpu/wl82/tools/cfg/eq_cfg_hw.bin": "41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d",
}


def run(*cmd, **kw):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, **kw)
    if r.returncode:
        sys.stderr.write(r.stdout + r.stderr)
        raise SystemExit(f"build: failed: {' '.join(str(c) for c in cmd[:3])} ...")
    return r.stdout


def generate(gen):
    gen.mkdir(parents=True, exist_ok=True)
    if not (gen / "fe_tables.h").exists():
        print(run(sys.executable, ENGINES / "tools" / "gen_engine_tables.py", gen / "fe_tables.h").strip())
    names, banks = gen / "kit_engine_names.h", [KIT / "src" / "juno" / "juno_bank.h", KIT / "src" / "obervave" / "bank.h"]
    if not names.exists() or names.stat().st_mtime < max(p.stat().st_mtime for p in banks + [ROOT / "tools" / "gen_engine_names.py"]):
        print(run(sys.executable, ROOT / "tools" / "gen_engine_names.py", names).strip())   # D-252
    for script, out in (("gen_font.py", "kit_font_data.h"), ("gen_tables.py", "kit_tables.h")):
        target = gen / out
        src = ROOT / "tools" / script
        if not target.exists() or target.stat().st_mtime < src.stat().st_mtime:
            print(run(sys.executable, src, target).strip())


def app_font(app, out):
    """the app's own HUGE characters (D-209): apps/<app>/font_huge.txt -> build/<app>/gen/kit_font_data.h, found before
    the shared one (build/gen), so the 96-pixel size carries only the glyphs that app draws"""
    chars = ROOT / "apps" / src_app(app) / "font_huge.txt"
    target = out / "gen" / "kit_font_data.h"
    if not chars.exists():
        target.unlink(missing_ok=True)
        return
    src = ROOT / "tools" / "gen_font.py"
    target.parent.mkdir(parents=True, exist_ok=True)
    if not target.exists() or target.stat().st_mtime < max(src.stat().st_mtime, chars.stat().st_mtime):
        print(run(sys.executable, src, target, chars).strip())


def app_assets(app, out):
    """the app's images (D-028): apps/<app>/assets/*.png -> build/<app>/gen/app_assets.h"""
    target = out / "gen" / "app_assets.h"
    print(run(sys.executable, ROOT / "tools" / "gen_images.py", ROOT / "apps" / src_app(app) / "assets", target).strip())
    return out / "gen"


def build_host(app, out, gen):
    cc = os.environ.get("CC", "cc")
    srcs = [KIT / "src" / f for f in PORTABLE] + [KIT / "src" / "host.c"]
    exe = out / "app-host"
    flags = ["-O2", "-g", "-Wall", "-Wextra", "-Wno-unused-parameter", "-std=gnu11", f"-I{out / 'gen'}",
             f"-I{KIT / 'include'}", f"-I{KIT / 'src'}", f"-I{gen}", f"-I{ENGINES / 'src'}"]
    if variants.board(app) == "smk37":          # a controller too: the sound switch (D-492)
        flags.append("-DKIT_SOUND_SWITCH=1")
    appo = out / "app-host-app.o"               # the variant's switches reach the app's code only (D-249)
    run(cc, *flags, *variants.defines(app), "-c", ROOT / "apps" / src_app(app) / "app.c", "-o", appo)
    engo = []                                   # the kit's engines, with those the variant leaves out (D-252)
    for f in ENGINE_SRCS:
        engo.append(out / f"app-host-{f[:-2]}.o")
        run(cc, *flags, *variants.engine_defines(app), "-c", KIT / "src" / f, "-o", engo[-1])
    run(cc, *flags, *[f for f in srcs if f.name not in ENGINE_SRCS], appo, *engo, "-o", exe)
    print(f"host     {exe}")


# ---- device ----

def toolchain():
    tc = Path(os.environ.get("JIELI_TOOLCHAIN", Path.home() / ".jieli" / "toolchain"))
    if not (tc / "pi32v2" / "bin" / "clang").exists():
        raise SystemExit(f"build: no JieLi toolchain in {tc} (tools/setup.sh fetches it; or --host-only)")
    return tc


def product(app):
    """The identity the installer sees: the variant's own (D-299), else PRODUCT."""
    return variants.identity(app) or PRODUCT


def cc(tc, *args):
    return run(tc / "pi32v2" / "bin" / "clang", "-target", "pi32v2", *args)


def build_app(app, out, gen, tc, defines=()):
    obj = out / "obj"
    obj.mkdir(parents=True, exist_ok=True)
    inc = [f"-I{out / 'gen'}", f"-I{BSP / 'chip'}", f"-I{BSP / 'boards' / 'fm1'}", f"-I{KIT / 'include'}", f"-I{KIT / 'src'}", f"-I{gen}", f"-I{ENGINES / 'src'}"]
    objs = []
    for s in ("crt0.S", "fm1_vec.S", "fm1_isr.S", "fm1_cpu1.S"):   # fm1_cpu1.S: the second core's entry and stacks (D-247)
        o = obj / (s.replace(".S", ".o"))
        cc(tc, "-c", BSP / "chip" / s, "-o", o)
        objs.append(o)
    for src in [KIT / "src" / "device.c"] + [KIT / "src" / f for f in PORTABLE] + [ROOT / "apps" / src_app(app) / "app.c"]:
        o = obj / (src.stem + ".o")
        fl = APP_APP if src.name in SIZE_SRCS else APP_CFLAGS   # the app's own code and fm1kit's cold files for size (D-208, D-330)
        var = (variants.defines(app) if src.name == "app.c"      # the variant's switches: the app's code only (D-249),
               else variants.engine_defines(app) if src.name in ENGINE_SRCS else [])   # and its engines (D-252)
        cc(tc, *fl, *FPU_FLAGS.get(src.name, []), f'-DFM1KIT_PRODUCT="{product(app)}"', *defines, *var, *inc, "-c", src, "-o", o)
        objs.append(o)
    elf = out / f"{app}.elf"
    # --gc-sections (D-145, the owner 2026-12-04): kit functions an app never calls are left out, as in the loader;
    # _start (crt0) is the root, and the vectors and interrupt code are reached from it
    run(tc / "pi32v2" / "bin" / "ld", "--gc-sections", "-e", "_start", "-T", KIT / "app.ld", *objs, "-o", elf)
    for sec, name in ((".text", "text.bin"), (".data", "data.bin"), (".ram_text", "rt.bin")):
        run(tc / "common" / "bin" / "objcopy", "-O", "binary", "-j", sec, elf, obj / name)
    syms = run(tc / "common" / "bin" / "objdump", "-t", elf)
    sym = lambda n: int(re.search(rf"^([0-9a-f]+) .*\s{n}$", syms, re.M).group(1), 16)
    if sym("_start") != APP_BASE:
        raise SystemExit(f"build: _start at {sym('_start'):#x}, not {APP_BASE:#x}")
    img = bytearray((obj / "text.bin").read_bytes())
    for at, part in sorted([(sym("_rt_load"), (obj / "rt.bin").read_bytes()), (sym("_data_load"), (obj / "data.bin").read_bytes())]):
        if part:
            if at - APP_BASE < len(img):
                raise SystemExit("build: sections overlap")
            img += b"\xff" * (at - APP_BASE - len(img)) + part
    img += b"\xff" * (-len(img) % 4)
    ram = sym("_bss_end") - sym("_data_start")
    pool = sym("_pool_end") - sym("_pool_start")
    checks = [("image", len(img), APP_SLOT), ("RAM .data+.bss", ram, RAM_LIMIT), ("pool", pool, POOL_LIMIT)]
    for name, used, limit in checks:
        ok = used <= limit
        print(f"  {'ok' if ok else 'FAIL':5} {name} {used} B of {limit}")
        if not ok:
            raise SystemExit(f"build: {name} too big")
    binp = out / f"{app}.bin"
    binp.write_bytes(img)
    print(f"app      {binp}  {len(img)} B")
    return binp


def crc16(d, c=0):
    for b in d:
        c ^= b << 8
        for _ in range(8):
            c = ((c << 1) ^ 0x1021) if c & 0x8000 else c << 1
        c &= 0xFFFF
    return c


def ldr_head(dcrc, a, b, attr, name):
    body = struct.pack("<HIIBBH16s", dcrc, a, b, attr, 0, 0, name)
    return struct.pack("<H", crc16(body)) + body


def build_loader(out, tc):
    """felucca-bsp's update loader, unchanged, wrapped as the SPL expects: outer JLFS head + inner
    head (load address) + LZ4 blocks [clen u32][dlen u32][block]."""
    import lz4.block
    ldr = out / "loader"
    ldr.mkdir(parents=True, exist_ok=True)
    inc = [f"-I{BSP / 'chip'}", f"-I{BSP / 'boards' / 'fm1'}"]
    cc(tc, "-c", BSP / "loader" / "crt0_ldr.S", "-o", ldr / "crt0_ldr.o")
    cc(tc, *CFLAGS, *inc, "-c", BSP / "loader" / "loader.c", "-o", ldr / "loader.o")
    elf = ldr / "loader.elf"
    run(tc / "pi32v2" / "bin" / "ld", "--gc-sections", "-e", "_start", "-T", BSP / "loader" / "loader.ld",
        ldr / "crt0_ldr.o", ldr / "loader.o", "-o", elf)
    run(tc / "common" / "bin" / "objcopy", "-O", "binary", "-j", ".text", elf, ldr / "loader.bin")
    for ln in run(tc / "common" / "bin" / "objdump", "-h", elf).splitlines():   # nothing may run from XIP
        p = ln.split()
        if len(p) > 4 and p[1].startswith(".") and int(p[3], 16) >= 0x02000000 and int(p[2], 16):
            raise SystemExit(f"loader: section {p[1]} at {p[3]} is outside RAM")
    image = (ldr / "loader.bin").read_bytes()
    if not image or len(image) > 0x14000:
        raise SystemExit("loader: image empty or too big")
    blocks = bytearray()
    for i in range(0, len(image), 4096):
        raw = image[i:i + 4096]
        c = lz4.block.compress(raw, store_size=False, mode="high_compression")
        if len(c) > 4096 or lz4.block.decompress(c, uncompressed_size=len(raw)) != raw:
            raise SystemExit(f"loader: block {i // 4096} does not compress below 4096 B")
        blocks += struct.pack("<II", len(c), len(raw)) + c
    inner = ldr_head(crc16(image), len(image), LOADER_LOAD, 0, LOADER_NAME)
    body = inner + bytes(blocks)
    ota = ldr_head(crc16(body), 0x20, len(body), 0x41, LOADER_NAME) + body
    (out / "ota.bin").write_bytes(ota)
    digest = hashlib.sha256(image).hexdigest()
    print(f"loader   {out / 'ota.bin'}  {len(ota)} B (image sha256 {digest[:16]}...)")
    return out / "ota.bin", digest


def package(app, out, binp, ota):
    sdk = Path(os.environ.get("AC79_SDK", Path.home() / "fw-AC79_AIoT_SDK"))
    for rel, want in SDK_SHA256.items():
        f = sdk / rel
        if not f.exists():
            raise SystemExit(f"build: no JieLi AC79 SDK in {sdk} (tools/setup.sh fetches it)")
        if hashlib.sha256(f.read_bytes()).hexdigest() != want:
            raise SystemExit(f"build: {rel} is not the tested SDK file")
    fwsc = out / f"{app}.fwsc"
    run(sys.executable, BSP / "tools" / "fm1pkg.py", binp, ota, fwsc, "--product", product(app), "--sdk", sdk)
    print(f"package  {fwsc}  {fwsc.stat().st_size} B, identity {product(app)}")
    _, var = variants.resolve(app)
    if src_app(app) == "companion" and var and not out.name.endswith("-testfault") and not variants.factory_only(app):
        # the product, under its name (D-128): the same bytes the gates test; one a variant (D-248, D-250)
        rev = re.search(r'"(.+)"', (out / "gen" / "build_version.h").read_text()).group(1)
        for old in out.glob("Doinua*.fwsc"):
            old.unlink()
        named = out / f"Doinua-{variants.model()['variants'][var]['name']}-{rev}.fwsc"
        named.write_bytes(fwsc.read_bytes())
        print(f"package  {named}  (the same file, the product's name)")
    return fwsc


def prepare(app, out, gen):
    """what both boards' builds generate first: the tables, the fonts, the images, the revision"""
    generate(gen)
    app_font(app, out)
    app_assets(app, out)
    if src_app(app) == "companion":
        revision = subprocess.run(["git", "rev-parse", "--short=8", "HEAD"], cwd=ROOT,
                                  capture_output=True, text=True).stdout.strip()
        if not re.fullmatch(r"[0-9a-f]{8,40}", revision):
            revision = "unknown"
        (out / "gen" / "build_version.h").write_text(f'#define DOINUA_BUILD_VERSION "{revision[:8]}"\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("app", nargs="?", default="hello")
    ap.add_argument("--host-only", action="store_true")
    ap.add_argument("--test-fault", type=int, metavar="MS",
                    help="factory only: a firmware that faults MS ms after boot, into build/APP-testfault/ (never shipped)")
    a = ap.parse_args()
    if not (ROOT / "apps" / src_app(a.app) / "app.c").exists():
        raise SystemExit(f"build: no apps/{a.app}/app.c (nor a variant of an app, variants/features.json)")
    if variants.board(a.app) == "smk37":        # another keyboard, another flash map and package: never this script's (D-491)
        if a.test_fault:
            raise SystemExit("build: no --test-fault build for the SMK-37 yet")
        raise SystemExit(subprocess.run([sys.executable, Path(__file__).with_name("build_smk37.py"), a.app,
                                         *(["--host-only"] if a.host_only else [])]).returncode)
    if not (BSP / "chip").exists():
        raise SystemExit("build: third_party/felucca-bsp is empty (git submodule update --init)")
    out = ROOT / "build" / (a.app + ("-testfault" if a.test_fault else ""))
    gen = ROOT / "build" / "gen"
    out.mkdir(parents=True, exist_ok=True)
    prepare(a.app, out, gen)
    build_host(a.app, out, gen)
    if a.host_only:
        return
    tc = toolchain()
    defines = [f"-DFM1KIT_TEST_FAULT_MS={a.test_fault}u"] if a.test_fault else []
    binp = build_app(a.app, out, gen, tc, defines)
    ota, digest = build_loader(out, tc)
    pinned = (ROOT / "factory" / "loader.sha256").read_text().split()[0] if (ROOT / "factory" / "loader.sha256").exists() else None
    if pinned and pinned != digest:
        raise SystemExit("build: the update loader changed (factory/loader.sha256). It is what keeps an FM-1 "
                         "updatable: a change to it is a reviewed decision, never a side effect.")
    package(a.app, out, binp, ota)


if __name__ == "__main__":
    main()
