#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The fonts leave out characters no text on the screen uses (D-338: tools/gen_font.py's DROPPED, ~2.3 KB of
flash). A glyph a font lacks draws as a gap, so this gate fails when a string or character literal in the
firmware's own code (apps/, fm1kit/src/ but the host's host.c) holds one of them. Names typed on the FM-1 use
presetpanel.c's ps_glyphs, which this also checks.
    python3 factory/glyphs.py"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
m = re.search(r"^DROPPED = '((?:[^'\\]|\\.)*)'", (ROOT / "tools" / "gen_font.py").read_text(), re.M)
if not m:
    raise SystemExit("glyphs: DROPPED not found in tools/gen_font.py")
DROPPED = set(m.group(1).encode().decode("unicode_escape"))

bad = []
files = sorted(p for d in ("apps", "fm1kit/src") for p in (ROOT / d).rglob("*") if p.suffix in (".c", ".h"))
for p in files:
    if p.name == "host.c":                   # the host simulator's own prints, never drawn
        continue
    s = p.read_text(errors="replace")
    s = re.sub(r"/\*.*?\*/", lambda x: "\n" * x.group(0).count("\n"), s, flags=re.S)
    s = re.sub(r"//[^\n]*", "", s)
    s = re.sub(r"^[ \t]*#[^\n]*", "", s, flags=re.M)   # includes, sections: not text
    for lit in re.finditer(r'"((?:[^"\\\n]|\\.)*)"|\'((?:[^\'\\\n]|\\.))\'', s):
        body = lit.group(1) if lit.group(1) is not None else lit.group(2)
        text = re.sub(r"\\x[0-9a-fA-F]{1,2}|\\[0-7]{1,3}", "", body)
        text = re.sub(r"\\(.)", r"\1", text)
        found = sorted(set(text) & DROPPED)
        if found:
            line = s.count("\n", 0, lit.start()) + 1
            bad.append(f"{p.relative_to(ROOT)}:{line}: {''.join(found)!r} in {lit.group(0)[:50]}")
for b in bad:
    print("FAIL:", b)
if bad:
    print("glyphs: the fonts lack these characters (tools/gen_font.py DROPPED, D-338); put them back there or "
          "write the text without them")
    sys.exit(1)
print(f"PASS: glyphs, no text in {len(files)} files uses the {len(DROPPED)} characters the fonts leave out")
