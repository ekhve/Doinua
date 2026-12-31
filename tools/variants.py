#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The variability model (variants/features.json, D-248): which variant a build name means, its feature switches,
which variant a scenario runs on, and what a set of changed files touches (docs/VERIFICATION.md section 4).

A build name is an app (`companion`: its reference variant, Studio) or an app and a variant (`companion-learn`).

  tools/variants.py list                      the build names, reference first
  tools/variants.py all                       every build of every app (factory/check.sh)
  tools/variants.py tests                     the factory-only builds, for the scenarios that name them
  tools/variants.py defines BUILD             the -D switches for that build
  tools/variants.py scenario FILE...          the build each scenario runs on
  tools/variants.py doc > docs/VARIANTS.md    the model grouped by feature, with its variation points"""
import fnmatch
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MODEL = ROOT / "variants" / "features.json"


def problems(m):
    """What is wrong with the model: a variant with a feature but not what it stands on ("requires", D-490)."""
    out = []
    for name, v in m["variants"].items():
        have = set(v["features"])
        for k in v["features"]:
            if k not in m["features"]:
                out.append(f"{name}: no feature {k}")
                continue
            f = m["features"][k]
            out += [f"{name}: {k} needs {r}" for r in f.get("requires", []) if r not in have]
        out += [f"{name}: {k} is mandatory" for k, f in m["features"].items() if f.get("mandatory") and k not in have]
    return out


def model():
    m = json.loads(MODEL.read_text())
    bad = problems(m)
    if bad:
        raise SystemExit("variants: " + "; ".join(bad))
    return m


def resolve(build):
    """(app, variant or None) for a build name; variant None: an app without a model (hello)."""
    m = model()
    if build == m["app"]:
        return build, next(k for k, v in m["variants"].items() if v.get("reference"))
    app, _, var = build.rpartition("-")
    if app == m["app"] and var in m["variants"]:
        return app, var
    return build, None


def builds():
    m = model()
    ref = next(k for k, v in m["variants"].items() if v.get("reference"))
    return [m["app"]] + [f"{m['app']}-{k}" for k, v in m["variants"].items() if k != ref and not v.get("factory_only")]


def all_builds():
    """Every build of every app: the model's variants, and each other app in apps/."""
    m = model()
    return builds() + sorted(p.name for p in (ROOT / "apps").iterdir() if p.is_dir() and p.name != m["app"])


def test_builds():
    """The factory-only builds (D-251): built for the scenarios that name them, never packaged."""
    m = model()
    return [f"{m['app']}-{k}" for k, v in m["variants"].items() if v.get("factory_only")]


def scenario_apps(path):
    """Every build a scenario runs on: its app and its reboots' (D-250)."""
    sc = json.loads(Path(path).read_text())
    rbs = sc.get("reboot", [])
    return [sc["app"]] + [rb["app"] for rb in (rbs if isinstance(rbs, list) else [rbs]) if "app" in rb]


def build_name(variant):
    m = model()
    return m["app"] if m["variants"][variant].get("reference") else f"{m['app']}-{variant}"


def engine_defines(build):
    """The engines a build leaves out, for the kit's engine dispatcher (engines.c) as well as the app (D-252), and the
    switches of the features the kit carries (D-313)."""
    app, var = resolve(build)
    m = model()
    off = m["variants"][var].get("engines_off", []) if var else []
    out = ["-DFM1_ENGINE_OFF_MASK=(" + "|".join(f"(1u<<KIT_ENGINE_{e})" for e in off) + ")"] if off else []
    have = set(m["variants"][var]["features"]) if var else set()
    # a feature marked "kit" reaches the kit's engine sources too (D-313: GLITCH, in synth.c): 0 where it is left out
    return out + [f"-DFM1_FEAT_{f['switch']}={1 if k in have else 0}" for k, f in m["features"].items() if f.get("kit")]


def defines(build):
    """The feature switches of a build: every switched feature, 1 when the variant has it, else 0."""
    app, var = resolve(build)
    if var is None:
        return []
    m = model()
    have = set(m["variants"][var]["features"])
    out = [f"-DFM1_FEAT_{f['switch']}={1 if k in have else 0}" for k, f in m["features"].items() if "switch" in f]
    out.append(f'-DFM1_VARIANT_NAME="{m["variants"][var]["name"]}"')
    return out + engine_defines(build)              # the engines this build leaves out (D-251)


def identity(build):
    """The package identity a build carries, when its variant has its own (D-299: Learn, FM-1_1302); else None."""
    app, var = resolve(build)
    return model()["variants"][var].get("identity") if var else None


def board(build):
    """The keyboard a build is for: "fm1", or the variant's own ("smk37", D-491)."""
    app, var = resolve(build)
    return model()["variants"][var].get("board", "fm1") if var else "fm1"


def factory_only(build):
    app, var = resolve(build)
    return bool(var and model()["variants"][var].get("factory_only"))


def scenario_features(path):
    m = model()
    name = Path(path).name
    return [k for k, f in m["features"].items() if any(fnmatch.fnmatch(name, g) for g in f.get("scenarios", []))]


def scenario_build(path):
    """The build a scenario runs on: the reference variant, unless only other variants have one of its features."""
    m = model()
    app = json.loads(Path(path).read_text()).get("app", m["app"])
    if resolve(app)[0] != m["app"]:
        return app                                  # another app (hello): no variants
    feats = scenario_features(path)
    ref = next(k for k, v in m["variants"].items() if v.get("reference"))
    for f in feats:
        if f not in m["variants"][ref]["features"]:
            return next(build_name(k) for k, v in m["variants"].items() if f in v["features"])
    return m["app"]


def doc():
    """docs/VARIANTS.md: the model grouped by feature, each with its variation point, files, scenarios and the
    requirements those scenarios check (docs/TRACEABILITY.md) and the decisions they carry (features/fm1-scales.feature)."""
    import glob, re
    m = model()
    feat_file = (ROOT / "features" / "fm1-scales.feature").read_text().splitlines()
    tags_of, tags = {}, []
    for line in feat_file:
        t = line.strip()
        if t.startswith("@"):
            tags += t.split()
        elif t.startswith("Scenario"):
            tags_of[t.split(":", 1)[1].strip()] = [x[1:] for x in tags if re.match(r"@(R|D)-\d+$", x)]
            tags = []
        elif t and not t.startswith("#"):
            tags = []
    shipped = {k: v for k, v in m["variants"].items() if not v.get("factory_only")}
    out = ["# Variants by feature", "",
           "Generated by `python3 tools/variants.py doc > docs/VARIANTS.md` from `variants/features.json` (the "
           "variability model, D-248), `features/fm1-scales.feature` and `docs/TRACEABILITY.md`. Do not edit by hand: change the model and "
           "regenerate. How a change is verified per variant: `docs/VERIFICATION.md`.", "",
           "## Which feature goes in which firmware", "",
           "| Feature | Variation point | " + " | ".join(v["name"] for v in shipped.values()) + " |",
           "|---|---|" + "---|" * len(shipped)]
    for k, f in m["features"].items():
        vp = "mandatory" if f.get("mandatory") else f"`FM1_FEAT_{f['switch']}`"
        out.append(f"| {f['name']} | {vp} | " + " | ".join("yes" if k in v["features"] else "–"
                                                            for v in shipped.values()) + " |")
    out += ["", "## Engines", "", "Variation point: a variant's `engines_off` (`FM1_ENGINE_OFF_MASK`, D-251, D-252). An "
            "engine that is off is left out of that build's code and not offered; a song that uses it plays the Basic piano on that track and keeps the sound "
            "(R-656). Engines not named here are in every variant.", "",
            "| Variant | For | Engines left out |", "|---|---|---|"]
    for k, v in m["variants"].items():
        name = v["name"] + (" (factory test build)" if v.get("factory_only") else "")
        out.append(f"| {name} (`{build_name(k)}`) | {v['for']} | {', '.join(v.get('engines_off', [])) or 'none'} |")
    out += ["", "## The features", ""]
    for k, f in m["features"].items():
        out += [f"### {f['name']}", ""]
        out.append("- **Variation point:** " + ("none, in every variant" if f.get("mandatory")
                   else f"`FM1_FEAT_{f['switch']}` (0/1), switched at its boundary in `apps/companion/app.c`"))
        if f.get("requires"):
            out.append("- **Needs:** " + ", ".join(m["features"][r]["name"] for r in f["requires"]))
        out.append("- **In:** " + (", ".join(v["name"] for v in shipped.values() if k in v["features"]) or "no variant yet"))
        out.append("- **Files:** " + (", ".join(f"`{x}`" for x in f["files"]) or "none yet"))
        scen = sorted({Path(p).name for g in f.get("scenarios", []) for p in glob.glob(str(ROOT / "factory" / "scenarios" / g))})
        if scen:
            out.append(f"- **Scenarios:** {len(scen)} (" + ", ".join(f"`{g}`" for g in f["scenarios"]) + ")")
            ids = set()
            for p in scen:
                title = json.loads((ROOT / "factory" / "scenarios" / p).read_text()).get("scenario")
                ids.update(tags_of.get(title, []))
            key = lambda x: (x[0], int(x[2:]))
            trace = (ROOT / "docs" / "TRACEABILITY.md").read_text().splitlines()
            ids.update(r.split("|")[1].strip() for r in trace if re.match(r"\| R-\d+ \|", r)
                       and any(f"`{p}`" in r for p in scen))
            for kind, label in (("R", "Requirements"), ("D", "Decisions")):
                got = sorted((i for i in ids if i[0] == kind), key=key)
                if got:
                    out.append(f"- **{label}:** " + ", ".join(got))
        elif f.get("mandatory"):
            out.append("- **Scenarios:** every scenario not claimed by another feature")
        out.append("")
    out += ["## Shared code", "",
            "fm1kit, the engines and every file no feature claims are compiled the same in every variant (D-249): a "
            "change there runs everything (`factory/impact.py`). Both variants share one flash layout, sample area "
            "and song format.", ""]
    return "\n".join(out)


if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else "list"
    if cmd == "list":
        print("\n".join(builds()))
    elif cmd == "all":
        print("\n".join(all_builds()))
    elif cmd == "tests":
        print("\n".join(test_builds()))
    elif cmd == "defines":
        print(" ".join(defines(sys.argv[2])))
    elif cmd == "scenario":
        for p in sys.argv[2:]:
            print(scenario_build(p), p)
    elif cmd == "doc":
        print(doc())
    else:
        sys.exit(__doc__)
