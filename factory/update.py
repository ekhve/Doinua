#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Gate: an SMK-37 gets from one firmware to another and never ends without one, with the real packages (D-494).

  factory/update.py [APP] [--quick]      (after tools/build.py APP and factory/smk37.py APP, which makes the test builds)

factory/update/ (built here) runs a package's own firmware and its own update loader in the emulator, with the installer
and the chip's boot loader played by the driver:

  1. Doinua to another Doinua: taken, written, started; the boot area, the calibration, the pairing and the stock presets
     are as before
  2. the power goes in the middle of that: while the old firmware stages the loader (the old one starts again) and at several
     writes of the loader (it starts again by itself, takes the package once more and finishes)
  3. a package for an FM-1 is refused and nothing is staged
  4. (as chad37's installer does it, which the owner has: the classic transfer, not our fast one)
     with other people's packages in work/update/ (never in the repository; the known files only, by SHA-256):
     chad37.fwsc     chad37 0.3 to Doinua and back
     stock.fwsc      M-VAVE's own SMK-37 Elite_016: back to it, Doinua stages byte for byte what chad37 stages, which has
                     been done on a real Elite; and from it, M-VAVE's firmware reads Doinua's package as far as it reads chad37's

Not covered, the emulator cannot: M-VAVE's firmware past its first reads of any package, M-VAVE's loader (it needs the chip's
ROM), and the chip's own boot loader, which is modelled here from felucca-bsp's description."""
import hashlib
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
args = [a for a in sys.argv[1:] if not a.startswith("--")]
quick = "--quick" in sys.argv
app = args[0] if args else "companion-smk37"
own = ROOT / "build" / app / f"{app}.fwsc"
other = ROOT / "build" / f"{app}-testradio" / f"{app}.fwsc"
KNOWN = {"chad37": "6677bf6ece754b97d1ac4cf3eb9bf3785e032d32babdfe6bce973d00520a8c3c",
         "stock": "b2ee38abfef3ae922e4eecdb8a551e14345300ae6f270265feacd33b6ef99cb6"}
fails = []


def gate(ok, what, log=""):
    print(f"  {'ok  ' if ok else 'FAIL'} {what}", flush=True)
    if not ok:
        fails.append(what)
        print("       " + "\n       ".join(log.strip().splitlines()[-8:]))


target = ROOT / "work" / "fm1-update"
r = subprocess.run(["cargo", "build", "--release", "--offline", "--manifest-path", str(ROOT / "factory" / "update" / "Cargo.toml")],
                   env=dict(os.environ, CARGO_TARGET_DIR=str(target)), capture_output=True, text=True)
gate(r.returncode == 0, "the driver builds", r.stderr)
if r.returncode or not own.exists() or not other.exists():
    raise SystemExit("FAIL: update, build APP and run factory/smk37.py first")


def run(*a):
    r = subprocess.run([str(target / "release" / "fm1-update"), *map(str, a)], capture_output=True, text=True, cwd=ROOT / "work", timeout=900)
    return r.returncode, r.stdout + r.stderr


def whole(rc, log, cuts=0):
    """the update went through: everything protected as before, the app area the package's, and the new firmware answers"""
    checks = re.findall(r"^check (\w+) (\w+)", log, re.M)
    return (rc == 0 and log.rstrip().endswith("done") and {c[0] for c in checks} == {"app", "boot", "calibration", "resources"} and
            all(c[1] == "ok" for c in checks) and len(re.findall(r"^cut ", log, re.M)) == cuts)


have = {}
for n, sha in KNOWN.items():
    f = ROOT / "work" / "update" / f"{n}.fwsc"
    if f.exists() and hashlib.sha256(f.read_bytes()).hexdigest() == sha:
        have[n] = f
    else:
        print(f"  note  {n}: not run (work/update/{n}.fwsc is not there, or not the known file)")
chip = ["--chip", have["stock"]] if "stock" in have else []          # the keyboard's own boot area, when we have it

rc, log = run(own, other, *chip)
gate(whole(rc, log), "Doinua to another Doinua: written, started, nothing else touched", log)
m = re.search(r"^written \d+ reads, (\d+) writes", log, re.M)
total = int(m.group(1)) if m else 1000

jobs = []                                                             # (what, arguments, how the answer is judged)
points = [total // 2] if quick else [1, total // 4, total // 2, total - 30, total - 1]
for n in points:
    jobs.append((f"the power goes at write {n} of {total}: it finishes at the next start", [own, other, "--cut", n, *chip], lambda rc, log: whole(rc, log, 1)))
for n in ([5] if quick else [1, 5, 40]):
    jobs.append((f"the power goes at write {n} of the staging: the old firmware starts, and the update works after it",
                 [own, other, "--cut-stage", n, *chip], lambda rc, log: whole(rc, log, 1) and "app the old firmware is back" in log))
fm1 = next((f for f in (ROOT / "build" / b / f"{b}.fwsc" for b in ("companion-basic", "companion", "hello")) if f.exists()), None)
if fm1:
    jobs.append(("a package for an FM-1 is refused, nothing staged", [own, fm1], lambda rc, log: rc == 1 and "did not take FM-1" in log and "staged" not in log))
else:
    gate(False, "no FM-1 package in build/ to be refused (tools/build.py hello)")
tmp = Path(tempfile.mkdtemp(dir=ROOT / "work"))
if "chad37" in have:
    for a, b, t in ((have["chad37"], own, "chad37 to Doinua"), (own, have["chad37"], "Doinua to chad37")):
        jobs.append((f"{t}: written, started, nothing else touched", [a, b, *chip, "--classic"], whole))
if "stock" in have:
    jobs.append(("back to M-VAVE's: Doinua takes its package and stages its loader", [own, have["stock"], *chip, "--stage-out", tmp / "own"],
                 lambda rc, log: rc == 0 and "done staging only" in log))
    if "chad37" in have:
        jobs.append(("(chad37 does the same)", [have["chad37"], have["stock"], *chip, "--stage-out", tmp / "chad37"], lambda rc, log: rc == 0))
        reads = {}

        def first(name):
            def judge(rc, log):
                reads[name] = re.findall(r"^note it stopped asking after (\d+) reads", log, re.M)
                return "app 'SMK-37 Elite_016' answers" in log and reads[name] == ["5"]
            return judge
        jobs.append(("M-VAVE's firmware starts and reads Doinua's package, to the emulator's limit", [have["stock"], own], first("own")))
        jobs.append(("(and chad37's, to the same place)", [have["stock"], have["chad37"]], first("chad37")))
with ThreadPoolExecutor(max(1, min(4, os.cpu_count() or 1))) as pool:
    for (what, _, judge), (rc, log) in zip(jobs, pool.map(lambda j: run(*j[1]), jobs)):
        gate(judge(rc, log), what, log)
if {"stock", "chad37"} <= have.keys() and (tmp / "own").exists() and (tmp / "chad37").exists():
    gate((tmp / "own").read_bytes() == (tmp / "chad37").read_bytes(), "what they stage for M-VAVE's is the same, byte for byte")
for f in tmp.iterdir():
    f.unlink()
tmp.rmdir()
print(f"{'PASS' if not fails else 'FAIL'}: update, {len(fails)} failed")
sys.exit(1 if fails else 0)
