#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Gate: the links between requirements, scenarios, executable checks and decisions hold.

  1. every requirement's "Verified by" names a scenario in features/fm1-scales.feature (or is a note in parentheses,
     for inspection), and its mode agrees with the scenario's tag (A: @auto; H, K: @manual)
  2. every scenario is tagged exactly one of @auto / @manual, and is cited by at least one requirement or is itself an
     approved requirement (@approved:owner or @approved:agent, with an existing @UC-nn)
  3. every @auto scenario is run: by an executable scenario in factory/scenarios/ (its "scenario" field is the title)
     or by a gate named in a @gate:<name> tag
  4. every executable scenario names an @auto scenario that exists
  5. every source (D-nnn, UC-nn, HAZ-nn) a requirement or a scenario cites exists in docs/PLATFORM.md, docs/DESIGN.md,
     docs/USE_CASES.md or docs/HAZARDS.md
  6. docs/TRACEABILITY.md, generated from all of the above (--write), is not stale
  7. every requirement sits in a feature chapter (## F-nn) and gives its rationale (Why), and every manual page a
     feature names exists (the owner, 2026-12-20: requirements by feature, with rationale and acceptance criteria)"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GATES = {"build", "unit", "oracle", "safety", "usb_midi", "usb_audio", "cpu", "vibe_fps", "smk37", "update"}
fails = []


def fail(msg):
    fails.append(msg)
    print("  FAIL", msg)


# scenarios
scen = {}
steps = {}                                  # a scenario's Given/When/Then lines: its acceptance criteria
tags = []
cur = None
for ln in (ROOT / "features" / "fm1-scales.feature").read_text().splitlines():
    s = ln.strip()
    if s.startswith("@"):
        tags += s.split()
    elif s.startswith(("Scenario:", "Scenario Outline:")):
        title = s.split(":", 1)[1].strip()
        if title in scen:
            fail(f"scenario title used twice: {title}")
        scen[title] = set(tags)
        steps[title] = []
        cur = title
        tags = []
    elif cur and s.split(" ", 1)[0] in ("Given", "When", "Then", "And", "But"):
        steps[cur].append(s)
    elif s and not s.startswith("#"):
        tags = [] if s.startswith("Feature:") else tags

# requirements
reqs = []
features = []                               # (id, title, manual pages) in order
feature = None
for ln in (ROOT / "docs" / "REQUIREMENTS.md").read_text().splitlines():
    fm = re.match(r"## (F-\d{2}) (.+)", ln)
    if fm:
        feature = fm.group(1)
        features.append([feature, fm.group(2).strip(), []])
        continue
    if ln.startswith("## "):
        feature = None
    if feature and "**Manual:**" in ln:
        features[-1][2] = re.findall(r"\]\((manual/[^)]+)\)", ln.split("**Manual:**", 1)[1])
    m = re.match(r"\|\s*(R-\d{3,4})\s*\|([^|]*)\|([^|]*)\|([^|]*)\|\s*([AHKIJ])\s*\|([^|]*)\|([^|]*)\|\s*$", ln)
    if m:
        reqs.append({"id": m.group(1), "why": m.group(3).strip(), "source": m.group(4).strip(), "mode": m.group(5),
                     "status": m.group(6).strip(), "by": m.group(7).strip(), "feature": feature})
        if not feature:
            fail(f"{m.group(1)}: not inside a feature chapter (## F-nn)")
        if not m.group(3).strip():
            fail(f"{m.group(1)}: no rationale in its Why column")
    elif re.match(r"\|\s*R-\d{3,4}\s*\|", ln):
        fail(f"requirement row not in the 7-column form (ID, Requirement, Why, Source, Mode, Status, Verified by): {ln[:60]}")
for fid, title, pages in features:
    for pg in pages:
        if not (ROOT / "docs" / pg).exists():
            fail(f"{fid}: its manual page docs/{pg} does not exist")
ids = [r["id"] for r in reqs]
for d in sorted({i for i in ids if ids.count(i) > 1}):
    fail(f"requirement id used twice: {d}")

# what exists
known = set()
for doc in ("PLATFORM.md", "DESIGN.md", "USE_CASES.md", "HAZARDS.md"):
    p = ROOT / "docs" / doc
    if p.exists():
        known |= set(re.findall(r"^\|\s*~*(D-\d{3})", p.read_text(), re.M))
        known |= set(re.findall(r"^#+\s*(UC-\d{2})", p.read_text(), re.M))
        known |= set(re.findall(r"^\|\s*(HAZ-\d{2})", p.read_text(), re.M))

cited = set()
for r in reqs:
    if not re.match(r"^(Draft|Approved \((agent|owner)\))$", r["status"]):
        fail(f"{r['id']}: status '{r['status']}' is not Draft, Approved (agent) or Approved (owner)")
    for src in re.findall(r"(?:D|UC|HAZ)-\d+", r["source"]):
        if src not in known:
            fail(f"{r['id']}: source {src} is not written anywhere")
    if r["by"].startswith("*(") or r["by"].startswith("("):
        if r["mode"] not in "IJ":
            fail(f"{r['id']}: mode {r['mode']} needs a scenario, not a note")
        continue
    if r["by"] not in scen:
        fail(f"{r['id']}: verified by '{r['by']}', which is not a scenario in the feature file")
        continue
    cited.add(r["by"])
    t = scen[r["by"]]
    if r["mode"] == "A" and "@auto" not in t:
        fail(f"{r['id']}: mode A but '{r['by']}' is not @auto")
    if r["mode"] in "HK" and "@manual" not in t:
        fail(f"{r['id']}: mode {r['mode']} but '{r['by']}' is not @manual")

impl = {}
for p in sorted((ROOT / "factory" / "scenarios").glob("*.json")):
    t = json.loads(p.read_text()).get("scenario")
    if not t:
        fail(f"{p.name}: no \"scenario\" field naming the feature scenario it implements")
    elif t not in scen:
        fail(f"{p.name}: implements '{t}', which is not a scenario in the feature file")
    elif "@auto" not in scen[t]:
        fail(f"{p.name}: implements '{t}', which is not @auto")
    else:
        impl.setdefault(t, []).append(p.name)

for title, t in scen.items():
    if ("@auto" in t) == ("@manual" in t):
        fail(f"'{title}': tag it exactly one of @auto / @manual")
    # agreed: cited by a requirement, or itself the requirement (the way of working, 2026-11-08): approved
    # (@approved:owner or @approved:agent) and tied to a use case (@UC-nn) that exists
    own = ("@approved:owner" in t or "@approved:agent" in t) and any(re.match(r"@UC-\d+$", x) for x in t)
    if title not in cited and not own:
        fail(f"'{title}': no requirement cites it, and it is not an approved scenario of a use case (behaviour nobody agreed to)")
    gates = {x.split(":", 1)[1] for x in t if x.startswith("@gate:")}
    for g in gates - GATES:
        fail(f"'{title}': unknown gate {g}")
    if "@auto" in t and title not in impl and not (gates & GATES):
        fail(f"'{title}': @auto but nothing runs it (no factory/scenarios/*.json, no @gate)")
    for src in (x[1:] for x in t if re.match(r"@(D|UC)-\d+$", x)):
        if src not in known:
            fail(f"'{title}': tag @{src} is not written anywhere")

# the matrix: docs/TRACEABILITY.md, generated (factory/trace.py --write), checked for staleness in every run
def matrix():
    stmt = {}
    for ln in (ROOT / "docs" / "REQUIREMENTS.md").read_text().splitlines():
        m = re.match(r"\|\s*(R-\d{3,4})\s*\|([^|]*)\|", ln)
        if m:
            stmt[m.group(1)] = m.group(2).strip()
    haz = []
    hp = ROOT / "docs" / "HAZARDS.md"
    if hp.exists():
        for ln in hp.read_text().splitlines():
            m = re.match(r"\|\s*(HAZ-\d{2})\s*\|([^|]*)\|[^|]*\|[^|]*\|\s*([^|]*)\|[^|]*\|\s*([^|]*)\|", ln)
            if m:
                haz.append((m.group(1), m.group(2).strip(), m.group(3).strip(), m.group(4).strip()))
    def runby(r):
        if r["by"].startswith("*(") or r["by"].startswith("("):
            return "inspection"
        t = scen.get(r["by"], set())
        if "@manual" in t:
            return "manual (owner)"
        parts = [f"`{f}`" for f in impl.get(r["by"], [])]
        parts += [f"gate `{x.split(':', 1)[1]}`" for x in sorted(t) if x.startswith("@gate:")]
        return ", ".join(parts) or "—"
    order = sorted(reqs, key=lambda r: int(r["id"][2:]))   # (by number: R-1000 after R-999, D-378)
    out = ["# fm1-scales — Traceability", "",
           "Generated by `factory/trace.py --write` from `REQUIREMENTS.md`, `HAZARDS.md`, `PLATFORM.md`,",
           "`features/fm1-scales.feature` and `factory/scenarios/`. Do not edit: `factory/check.sh` fails if it is stale.", "",
           f"{len(order)} requirements · {len(scen)} scenarios · {len(haz)} hazards", "",
           "## Requirements → verification", "",
           "| Req | Statement | Sources | Mode | Status | Verified by | Run by |", "|---|---|---|---|---|---|---|"]
    for r in order:
        out.append(f"| {r['id']} | {stmt.get(r['id'], '')} | {r['source']} | {r['mode']} | {r['status']} | "
                   f"{r['by']} | {runby(r)} |")
    out += ["", "## Features → requirements, acceptance criteria and manual", "",
            "Each requirement with its rationale and the steps of the scenario that verifies it (its acceptance criteria).",
            "A feature without manual pages is a gap in the manual.", ""]
    gaps = [f"{fid} {title}" for fid, title, pages in features if not pages]
    out += ["**Manual gaps:** " + ("; ".join(gaps) if gaps else "none") + "."]
    for fid, title, pages in features:
        fr = [r for r in reqs if r["feature"] == fid]
        out += ["", f"### {fid} {title}", "",
                "Manual: " + (", ".join(f"[{pg}]({pg})" for pg in pages) or "**none yet**") +
                f" · {len(fr)} requirements · " + ", ".join(f"{sum(1 for r in fr if r['mode'] == k)} {k}" for k in "AHKIJ" if any(r['mode'] == k for r in fr)), ""]
        for r in fr:
            out.append(f"- **{r['id']}** {stmt.get(r['id'], '')} *Why:* {r['why']}")
            if r["by"] in steps:
                out.append(f"  - *Verified by* “{r['by']}” ({runby(r)}):")
                out += [f"    - {st}" for st in steps[r["by"]]] or ["    - (no steps written)"]
            else:
                out.append(f"  - *Verified by* {r['by']}")
    out += ["", "## Hazards → mitigating requirements", "", "| Hazard | Severity | Status | Requirements |", "|---|---|---|---|"]
    for hid, name, sev, status in haz:
        rs = [r["id"] for r in order if hid in r["source"]]
        if not rs:
            fail(f"{hid}: no requirement mitigates it (a requirement's Source must name it)")
        out.append(f"| {hid} {name} | {sev} | {status.split(':')[0]} | {', '.join(rs) or '—'} |")
    out += ["", "## Decisions → requirements", "", "| Decision | Requirements |", "|---|---|"]
    for d in sorted({x for r in order for x in re.findall(r"D-\d{3}", r["source"])}):
        out.append(f"| {d} | {', '.join(r['id'] for r in order if d in r['source'])} |")
    out += ["", "## Scenarios → requirements", "", "| Scenario | Kind | Run by | Requirements |", "|---|---|---|---|"]
    for title, t in scen.items():
        kind = "automated" if "@auto" in t else "manual"
        rb = ", ".join([f"`{f}`" for f in impl.get(title, [])] + [f"gate `{x.split(':', 1)[1]}`" for x in sorted(t) if x.startswith("@gate:")])
        out.append(f"| {title} | {kind} | {rb or 'owner'} | {', '.join(r['id'] for r in order if r['by'] == title)} |")
    return "\n".join(out) + "\n"


tm = ROOT / "docs" / "TRACEABILITY.md"
text = matrix()
if "--write" in sys.argv:
    tm.write_text(text)
    print(f"  wrote {tm.relative_to(ROOT)}")
elif not tm.exists() or tm.read_text() != text:
    fail("docs/TRACEABILITY.md is stale: run factory/trace.py --write and commit it")

auto = sum("@auto" in t for t in scen.values())
print(f"{'PASS' if not fails else 'FAIL'}: trace, {len(reqs)} requirements, {len(scen)} scenarios "
      f"({auto} automated, {len(scen) - auto} manual), {len(fails)} broken links")
sys.exit(1 if fails else 0)
