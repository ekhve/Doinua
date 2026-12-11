#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What a change runs (D-249, docs/VERIFICATION.md section 4): the changed files of a branch, mapped through the
variability model (variants/features.json) to the checks to run. Conservative: a file the map does not know means
everything, for every build.

  python3 factory/impact.py [--base origin/main] [FILE...]     prints the plan
  python3 factory/impact.py --sh [...]                          the plan as shell variables, for factory/check.sh --changed

Levels (VERIFICATION.md): L0 reqlint, trace, safety; L1 unit; L2 oracle; L3 scenarios; L4 USB; L5 CPU and Vibe."""
import argparse
import fnmatch
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import variants  # noqa: E402

SCEN = ROOT / "factory" / "scenarios"
FULL_PREFIXES = ("tools/", "factory/", ".github/", "third_party/", "variants/", "fm1kit/include/")
DOCS = re.compile(r"(^docs/|\.md$|^LICENSE|^\.gitignore$)")
AUDIO_PATH = re.compile(r"^fm1kit/src/(synth|fxbus|smp|juno|bs2|obervave|cf_va|fmini|engines|device|irq)")


def changed_files(base):
    out = subprocess.run(["git", "diff", "--name-only", f"{base}...HEAD"], cwd=ROOT, capture_output=True, text=True)
    if out.returncode:
        return None                                 # no base to compare with: everything
    files = set(out.stdout.split())
    st = subprocess.run(["git", "status", "--porcelain", "--untracked-files=all"], cwd=ROOT, capture_output=True, text=True)
    for ln in st.stdout.splitlines():
        p = ln[3:].split(" -> ")[-1]
        if not p.startswith(("build/", "work/")):
            files.add(p)
    return sorted(files)


def smoke_files():
    """The executable scenarios of the Gherkin scenarios tagged @smoke."""
    titles, tags = set(), []
    for ln in (ROOT / "features" / "fm1-scales.feature").read_text().splitlines():
        s = ln.strip()
        if s.startswith("@"):
            tags += s.split()
        elif s.startswith(("Scenario:", "Scenario Outline:")):
            if "@smoke" in tags:
                titles.add(s.split(":", 1)[1].strip())
            tags = []
    return sorted(str(p.relative_to(ROOT)) for p in SCEN.glob("*.json")
                  if json.loads(p.read_text()).get("scenario") in titles)


def plan(files):
    model = variants.model()
    builds = variants.all_builds()
    ref = variants.build_name(next(v for v, d in model["variants"].items() if d.get("reference")))
    everything = {"why": [], "full": True, "builds": builds + variants.test_builds(), "unit": True, "oracle": True,
                  "usb": builds, "scenarios": "all", "smoke": [], "cpu": [ref], "vibe": [ref]}
    if files is None:
        return dict(everything, why=["no base to compare with"])
    feat_of = {}
    for name, f in model["features"].items():
        for g in f.get("files", []):
            feat_of[g] = name
    why, scen, feats, shared, other_apps = [], set(), set(), [], set()
    code = False
    for p in files:
        if DOCS.search(p) and not p.startswith("features/"):
            continue                                # L0 only
        if p.startswith("features/"):
            continue                                # the trace gate (L0) checks the Gherkin
        m = re.match(r"factory/scenarios/(.+\.json)$", p)
        if m:
            if (ROOT / p).exists():
                scen.add(p)
            continue
        m = re.match(r"factory/approved/(.+?)(_reboot\d*)?_\d+\.png$", p)
        if m:
            if (SCEN / (m.group(1) + ".json")).exists():
                scen.add(f"factory/scenarios/{m.group(1)}.json")
            continue
        if p.startswith(FULL_PREFIXES):
            return dict(everything, why=[f"{p}: the factory, the build, the API or a dependency"])
        m = re.match(r"apps/([^/]+)/", p)
        if m and m.group(1) != model["app"]:
            other_apps.add(m.group(1)); code = True
            continue
        hit = next((n for g, n in feat_of.items() if fnmatch.fnmatch(p, g)), None)
        if hit and hit != "core" and not AUDIO_PATH.match(p):   # a feature's own file
            feats.add(hit); code = True
            why.append(f"{p}: feature {hit}")
            continue
        if p.startswith(("fm1kit/src/", f"apps/{model['app']}/")) or hit == "core":
            shared.append(p); code = True
            continue
        return dict(everything, why=[f"{p}: not in the map"])
    out = {"why": why, "full": False, "builds": [], "unit": code, "oracle": code, "usb": [],
           "scenarios": sorted(scen), "smoke": [], "cpu": [], "vibe": []}
    if shared:
        out["why"] += [f"{p}: shared code, everything in {ref}" for p in shared]
        kit = any(p.startswith("fm1kit/") for p in shared)   # fm1kit is every app's; the app's own code only its variants'
        out["builds"] = builds if kit else variants.builds()
        if kit:
            other_apps |= set(builds) - set(variants.builds())
        out["usb"] = [ref]
        out["scenarios"] = sorted(set(out["scenarios"]) | {str(p.relative_to(ROOT)) for p in SCEN.glob("*.json")
                                                            if variants.scenario_build(p) == ref})
        out["smoke"] = [b for b in variants.builds() if b != ref]
        out["cpu"], out["vibe"] = [ref], [ref]
    elif feats:
        out["builds"] = variants.builds()
        for p in SCEN.glob("*.json"):
            if set(variants.scenario_features(p)) & feats:
                out["scenarios"].append(str(p.relative_to(ROOT)))
        out["scenarios"] = sorted(set(out["scenarios"]))
        out["smoke"] = out["builds"]
        if any(AUDIO_PATH.match(p) for p in files):
            out["cpu"] = [ref]
        if "vibe" in feats:
            out["vibe"] = [ref]
    for a in sorted(other_apps):
        out["why"].append(f"apps/{a}: its build, safety and scenarios")
        out["builds"] = sorted(set(out["builds"]) | {a})
        if out["scenarios"] != "all":
            out["scenarios"] = sorted(set(out["scenarios"]) | {str(p.relative_to(ROOT)) for p in SCEN.glob("*.json")
                                                                if json.loads(p.read_text())["app"] == a})
    for s in (out["scenarios"] if out["scenarios"] != "all" else []):
        out["builds"] = sorted(set(out["builds"]) | set(variants.scenario_apps(ROOT / s)))
    if not out["why"] and not out["scenarios"]:
        out["why"] = ["docs and the Gherkin only: L0"]
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*")
    ap.add_argument("--base", default="origin/main")
    ap.add_argument("--sh", action="store_true")
    a = ap.parse_args()
    pl = plan(a.files or changed_files(a.base))
    smoke = smoke_files() if pl["smoke"] else []
    if a.sh:
        def q(v):
            return "'" + " ".join(v) + "'"
        print(f"IMPACT_FULL={1 if pl['full'] else 0}")
        print(f"IMPACT_BUILDS={q(pl['builds'])}")
        print(f"IMPACT_UNIT={1 if pl['unit'] else 0}")
        print(f"IMPACT_ORACLE={1 if pl['oracle'] else 0}")
        print(f"IMPACT_USB={q(pl['usb'])}")
        print(f"IMPACT_SCENARIOS={q(pl['scenarios']) if pl['scenarios'] != 'all' else 'all'}")
        print(f"IMPACT_SMOKE_BUILDS={q(pl['smoke'])}")
        print(f"IMPACT_SMOKE={q(smoke)}")
        print(f"IMPACT_CPU={q(pl['cpu'])}")
        print(f"IMPACT_VIBE={q(pl['vibe'])}")
        return
    print("== impact (D-249: what this change runs)")
    for w in pl["why"]:
        print("  " + w)
    if pl["full"]:
        print("  runs: everything, every build")
        return
    n = "all" if pl["scenarios"] == "all" else len(pl["scenarios"])
    print(f"  runs: L0; builds {' '.join(pl['builds']) or '-'}; unit {'yes' if pl['unit'] else 'no'}; "
          f"oracle {'yes' if pl['oracle'] else 'no'}; usb {' '.join(pl['usb']) or '-'}; scenarios {n}; "
          f"smoke in {' '.join(pl['smoke']) or '-'} ({len(smoke)}); cpu {' '.join(pl['cpu']) or '-'}; "
          f"vibe {' '.join(pl['vibe']) or '-'}")


if __name__ == "__main__":
    main()
