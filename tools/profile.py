#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Where the flash and the time go (D-338). Read-only: it builds nothing and changes nothing.

  tools/profile.py flash BUILD [N]       the linked image by source object and its N largest symbols (default 40);
                                         after tools/build.py BUILD
  tools/profile.py cpu BUILD [FROM TO]   time on the emulated FM-1 by function, both cores: fm1-emu's FM1_TPROF
                                         samples PCs every 64 cycles between FROM and TO ms (default 2500..4500)
                                         while BUILD runs from power-on with no keys (companion-stress: the six-track
                                         dense song, factory/cpu_six.py); the main loop's waiting shows too, so read
                                         the audio's functions (renders, effects) against each other

The cycle weights are fm1-emu's model of an FM-1 (crates/fm1-core op_cost8): a divide ~6.75 cycles, a call or a
return ~5, a multiply ~1.9. The CPU gates count ISR instructions, so a saved call shows in both."""
import bisect
import collections
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OBJDUMP = Path(os.environ.get("JIELI_TOOLCHAIN", Path.home() / ".jieli" / "toolchain")) / "common" / "bin" / "objdump"
EMU = ROOT / "third_party" / "fm1-emu" / "target" / "release" / "fm1-live"
SYM = re.compile(r"^([0-9a-f]{8,16})\s+(\S*)\s*(\S*)\s+(\S+)\s+([0-9a-f]{8,16})\s+(\S+)$")


def symbols(elf):
    """(address, section, size, name, is_function) of every sized symbol"""
    out = subprocess.run([str(OBJDUMP), "-t", str(elf)], capture_output=True, text=True, check=True).stdout
    for ln in out.splitlines():
        m = SYM.match(ln.strip())
        if m and int(m.group(5), 16) > 0:
            yield int(m.group(1), 16), m.group(4), int(m.group(5), 16), m.group(6), "F" in (m.group(2) + m.group(3))


def flash(build, n):
    b = ROOT / "build" / build
    owner = {}
    for o in sorted((b / "obj").glob("*.o")):
        for _, sec, _, name, _ in symbols(o):
            if sec != "*UND*":
                owner.setdefault(name, o.name)
    per, kind, rows = collections.Counter(), collections.Counter(), []
    for _, sec, size, name, _ in symbols(b / f"{build}.elf"):
        if not sec.startswith((".text", ".rodata", ".data")):
            continue
        o = owner.get(name, "?")
        k = "code" if "text" in sec else "const"
        per[o] += size
        kind[(o, k)] += size
        rows.append((size, name, o, sec))
    print(f"{build}: {sum(per.values())} B in named code and constants")
    for o, s in per.most_common(30):
        print(f"{s:8d}  {o:18s} code {kind[(o, 'code')]:7d}  const {kind[(o, 'const')]:7d}")
    print(f"\nthe {n} largest:")
    for size, name, o, sec in sorted(rows, reverse=True)[:n]:
        print(f"{size:8d}  {name:36s} {o:16s} {sec}")


def cpu(build, t0, t1):
    b = ROOT / "build" / build
    fs = sorted((a, s, name) for a, _, s, name, f in symbols(b / f"{build}.elf") if f)
    starts = [a for a, _, _ in fs]
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp) / "tprof.txt"
        (Path(tmp) / "work").mkdir()
        env = dict(os.environ, FM1_STRICT="1", FM1_BENCH_KEYS="", FM1_TPROF=f"{out},{t0},{t1}")
        subprocess.run([str(EMU), "--usb", "--fwsc", str(b / f"{build}.fwsc"), "--shot", str(t1 + 100)], cwd=tmp,
                       env=env, capture_output=True, text=True)
        if not out.exists():
            raise SystemExit("profile: fm1-emu wrote no samples (FM1_TPROF)")
        per, tot = [collections.Counter(), collections.Counter()], [0, 0]
        for ln in out.read_text().splitlines():
            p = ln.split()
            if len(p) != 3 or p[0] not in ("0", "1"):
                continue
            c, pc, k = int(p[0]), int(p[1], 16), int(p[2])
            i = bisect.bisect_right(starts, pc) - 1
            name = fs[i][2] if i >= 0 and pc < fs[i][0] + fs[i][1] else f"?{pc:#x}"
            per[c][name] += k
            tot[c] += k
    for c in (0, 1):
        if tot[c]:
            print(f"core {c}, {t0}..{t1} ms:")
            for name, k in per[c].most_common(40):
                print(f"  {100 * k / tot[c]:5.1f} %  {name}")


if __name__ == "__main__":
    a = sys.argv[1:]
    if len(a) >= 2 and a[0] == "flash":
        flash(a[1], int(a[2]) if len(a) > 2 else 40)
    elif len(a) >= 2 and a[0] == "cpu":
        cpu(a[1], int(a[2]) if len(a) > 2 else 2500, int(a[3]) if len(a) > 3 else 4500)
    else:
        raise SystemExit(__doc__)
