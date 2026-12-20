#!/usr/bin/env python3
"""Builds the user manual's two editions from its chapters (#287).

    python3 tools/manual.py           writes docs/MANUAL-STUDIO.md and docs/MANUAL-LEARN.md
    python3 tools/manual.py --check   fails if either is out of date, a picture is missing, or a picture has no shot

The chapters are docs/manual/*.md, in the order docs/manual/manual.json gives. Text only one edition has sits between
<!-- studio --> and <!-- /studio --> (or learn); a chapter only one edition has says so in manual.json. {{EDITION}}
becomes Studio or Learn. Pictures are written img/<id>.png in a chapter and made by tools/manual_shots.py.
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "docs", "manual")
EDITIONS = {"studio": "Studio", "learn": "Learn"}


def build(edition, index):
    other = [e for e in EDITIONS if e != edition]
    parts, toc = [], []
    for part in index["parts"]:
        chapters = [c for c in part["chapters"] if edition in c.get("editions", list(EDITIONS))]
        if not chapters:
            continue
        if part.get("title"):
            parts.append(f"# {part['title']}\n")
            toc.append(f"- **{part['title']}**")
        for c in chapters:
            with open(os.path.join(SRC, c["file"])) as f:
                text = f.read()
            for o in other:
                text = re.sub(rf"<!-- {o} -->.*?<!-- /{o} -->\n?", "", text, flags=re.S)
            text = re.sub(rf"<!-- /?{edition} -->\n?", "", text)
            text = text.replace("{{EDITION}}", EDITIONS[edition])
            text = re.sub(r"\]\(img/", "](manual/img/", text)
            parts.append(text.rstrip() + "\n")
            m = re.search(r"^## (.+)$", text, re.M)
            if m:
                anchor = re.sub(r"[^\w\- ]", "", m.group(1).lower()).replace(" ", "-")
                toc.append(f"  - [{m.group(1)}](#{anchor})")
    head = (f"# Doinua {EDITIONS[edition]}: the manual\n\n"
            f"<!-- Built by tools/manual.py from docs/manual/: edit the chapters there, not this file. -->\n\n"
            + "\n".join(toc) + "\n")
    return head + "\n" + "\n".join(parts)


def main():
    with open(os.path.join(SRC, "manual.json")) as f:
        index = json.load(f)
    with open(os.path.join(SRC, "shots.json")) as f:
        shots = {s["id"] for s in json.load(f)["shots"]}
    check = "--check" in sys.argv
    bad = []
    for edition in EDITIONS:
        out = os.path.join(ROOT, "docs", f"MANUAL-{edition.upper()}.md")
        text = build(edition, index)
        for pic in re.findall(r"\]\(manual/img/([^)]+)\.png\)", text):
            if pic not in shots:
                bad.append(f"{out}: img/{pic}.png has no shot in shots.json")
            elif not os.path.exists(os.path.join(SRC, "img", pic + ".png")):
                bad.append(f"{out}: img/{pic}.png is not made: run tools/manual_shots.py {pic}")
        if check:
            old = open(out).read() if os.path.exists(out) else ""
            if old != text:
                bad.append(f"{out} is out of date: run tools/manual.py")
        else:
            with open(out, "w") as f:
                f.write(text)
            print("wrote", os.path.relpath(out, ROOT))
    for b in bad:
        print("FAIL", b)
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
