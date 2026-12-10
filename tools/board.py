#!/usr/bin/env python3
"""Draw docs/BOARD.md as one HTML page (D-219): a column per "## " section, a card per "### " heading, and the
card's "- **Field:** text" lines as its fields. Usage: tools/board.py docs/BOARD.md out/index.html"""
import html
import re
import sys

COLOURS = {"In progress": "#4f8cff", "In review (you)": "#ff9f43", "Backlog": "#8a94a6", "Later": "#5b6475",
           "Done": "#2ecc71"}


def inline(text):
    text = html.escape(text, quote=False)
    text = re.sub(r"\[([^\]]+)\]\((https?://[^)\s]+)\)", r'<a href="\2">\1</a>', text)
    text = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", text)
    return re.sub(r"`([^`]+)`", r"<code>\1</code>", text)


def parse(source):
    title, intro, columns = "Board", [], []
    for line in source.splitlines():
        if line.startswith("# "):
            title = line[2:].strip()
        elif line.startswith("## "):
            columns.append({"name": line[3:].strip(), "cards": []})
        elif line.startswith("### ") and columns:
            columns[-1]["cards"].append({"title": line[4:].strip(), "fields": []})
        elif m := re.match(r"- \*\*([^*:]+):\*\*\s*(.*)", line):
            if columns and columns[-1]["cards"]:
                columns[-1]["cards"][-1]["fields"].append((m.group(1), m.group(2)))
        elif line.strip() and not columns:
            intro.append(line.strip())
    return title, " ".join(intro), columns


def render(title, intro, columns):
    out = []
    for col in columns:
        colour = COLOURS.get(col["name"], "#8a94a6")
        cards = []
        for card in col["cards"]:
            fields = "".join(f'<dt>{inline(k)}</dt><dd>{inline(v)}</dd>' for k, v in card["fields"])
            cards.append(f'<article><h3>{inline(card["title"])}</h3><dl>{fields}</dl></article>')
        out.append(f'<section style="--c:{colour}"><h2>{inline(col["name"])} <span>{len(col["cards"])}</span></h2>'
                   + "".join(cards) + "</section>")
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>{html.escape(title)}</title>
<style>
:root {{ --bg:#0e1017; --card:#171a24; --ink:#e8eaf0; --dim:#9aa3b5; --line:#262b3a; }}
@media (prefers-color-scheme: light) {{ :root {{ --bg:#f4f5f8; --card:#fff; --ink:#1b1f2a; --dim:#5b6475; --line:#dfe3ea; }} }}
* {{ box-sizing:border-box; }}
body {{ margin:0; background:var(--bg); color:var(--ink); font:15px/1.45 system-ui, -apple-system, sans-serif; }}
header {{ padding:20px 16px 8px; max-width:1600px; margin:auto; }}
h1 {{ margin:0 0 6px; font-size:22px; }}
header p {{ margin:0; color:var(--dim); font-size:13px; max-width:70ch; }}
main {{ display:grid; grid-template-columns:repeat(auto-fit, minmax(280px, 1fr)); gap:16px; padding:16px;
        max-width:1600px; margin:auto; align-items:start; }}
@media (min-width: 1100px) {{ main {{ grid-template-columns:repeat({len(columns)}, minmax(0, 1fr)); }} }}
h2 {{ font-size:14px; text-transform:uppercase; letter-spacing:.06em; margin:0 0 10px; padding-bottom:6px;
      border-bottom:3px solid var(--c); display:flex; justify-content:space-between; }}
h2 span {{ color:var(--dim); }}
article {{ background:var(--card); border:1px solid var(--line); border-left:4px solid var(--c); border-radius:8px;
           padding:10px 12px; margin-bottom:10px; }}
h3 {{ margin:0 0 6px; font-size:15px; }}
dl {{ margin:0; }}
dt {{ color:var(--dim); font-size:11px; text-transform:uppercase; letter-spacing:.05em; margin-top:6px; }}
dd {{ margin:0; font-size:14px; }}
a {{ color:inherit; }}
code {{ font-size:13px; }}
</style></head>
<body><header><h1>{html.escape(title)}</h1><p>{inline(intro)}</p></header>
<main>{''.join(out)}</main></body></html>
"""


if __name__ == "__main__":
    src, dst = sys.argv[1], sys.argv[2]
    with open(src, encoding="utf-8") as f:
        page = render(*parse(f.read()))
    with open(dst, "w", encoding="utf-8") as f:
        f.write(page)
