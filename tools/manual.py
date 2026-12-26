#!/usr/bin/env python3
"""Builds the user manual's two editions from its chapters (#287).

    python3 tools/manual.py           writes the chapter folders and both full books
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


def slug(title):
    return re.sub(r"[^\w\- ]", "", title.lower()).replace(" ", "-")


def chapters(edition, index):
    for part in index["parts"]:
        for chapter in part["chapters"]:
            if edition not in chapter.get("editions", EDITIONS):
                continue
            filename = chapter["file"]
            with open(os.path.join(SRC, filename)) as f:
                text = f.read()
            for other in EDITIONS.keys() - {edition}:
                text = re.sub(rf"<!-- {other} -->.*?<!-- /{other} -->\n?", "", text, flags=re.S)
            text = re.sub(rf"<!-- /?{edition} -->\n?", "", text, flags=re.S)
            text = text.replace("{{EDITION}}", EDITIONS[edition]).rstrip() + "\n"
            yield part["title"], filename, re.search(r"^## (.+)$", text, re.M)[1], text


def build(edition, index):
    """Make the one-page edition and a linked folder from the same source."""
    pages = list(chapters(edition, index))
    book, toc, contents = [], [], []
    destinations = {}
    folder = os.path.join(SRC, edition)
    full = f"MANUAL-{edition.upper()}.md"
    label = "Doinua " + EDITIONS[edition]
    intro = f"# {label} · Chapters\n\n[Both editions](../README.md) · [Interactive map](https://ekhve.github.io/Doinua/map/) · [All in one](../../{full})\n"
    last = None
    for part, filename, title, text in pages:
        if part != last:
            book.append(f"# {part}\n")
            toc.append(f"- **{part}**")
            contents.append(f"\n## {part}\n")
            destinations[slug(part)] = "README.md"
            last = part
        contents.append(f"- [{title}]({filename})")
        toc.append(f"  - [{title}](#{slug(title)})")
        for heading in re.findall(r"^##+ (.+)$", text, re.M):
            destinations.setdefault(slug(heading), filename)
        book.append(text.replace("](img/", "](manual/img/").replace("](../", "]("))
    head = (f"# {label}: the manual\n\n"
            f"<!-- Built by tools/manual.py from docs/manual/: edit the chapters there, not this file. -->\n\n"
            f"[Read one chapter at a time](manual/{edition}/README.md)\n\n")
    yield os.path.join(ROOT, "docs", full), head + "\n".join(toc) + "\n\n" + "\n".join(book)
    yield os.path.join(folder, "README.md"), intro + "\n".join(contents) + "\n"
    for i, (_, filename, title, text) in enumerate(pages):
        def link(match):
            anchor = match[1]
            target = destinations[anchor]
            return f"]({'' if target == filename else target}#{anchor})"

        nav = [f"[{label} · Chapters](README.md)"]
        if i:
            nav.append(f"[← Previous]({pages[i-1][1]})")
        if i + 1 < len(pages):
            nav.append(f"[Next →]({pages[i+1][1]})")
        bar = "   ·   ".join(nav)
        body = text.replace("](../", "](../../").replace("](img/", "](../img/")
        body = re.sub(r"\]\(#([^)]+)\)", link, body)
        yield os.path.join(folder, filename), f"<!-- Generated from ../{filename} -->\n{bar}\n\n{body}\n---\n\n{bar}\n"


def main():
    with open(os.path.join(SRC, "manual.json")) as f:
        index = json.load(f)
    with open(os.path.join(SRC, "shots.json")) as f:
        shots = {s["id"] for s in json.load(f)["shots"]}
    check = "--check" in sys.argv
    bad = []
    outputs = dict(page for edition in EDITIONS for page in build(edition, index))
    anchors = {path: {slug(h) for h in re.findall(r"^#+ (.+)$", body, re.M)}
               for path, body in outputs.items()}
    for out, text in outputs.items():
        for link in re.findall(r"\]\(([^ )]+)\)", text):
            if link.startswith(("https://", "http://")):
                continue
            name, _, anchor = link.partition("#")
            path = os.path.normpath(os.path.join(os.path.dirname(out), name)) if name else out
            if path not in outputs and not os.path.isfile(path):
                bad.append(f"{out}: missing {link}")
            if anchor and path in anchors and anchor not in anchors[path]:
                bad.append(f"{out}: unknown heading {link}")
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
            os.makedirs(os.path.dirname(out), exist_ok=True)
            with open(out, "w") as f:
                f.write(text)
            print("wrote", os.path.relpath(out, ROOT))
    for b in bad:
        print("FAIL", b)
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
