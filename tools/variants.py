#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The variability model (variants/features.json, D-248): which variant a build name means, its feature switches,
which variant a scenario runs on, and what a set of changed files touches (docs/VERIFICATION.md section 4).

A build name is an app (`companion`: its reference variant, Studio) or an app and a variant (`companion-learn`).

  tools/variants.py list                      the build names, reference first
  tools/variants.py all                       every build of every app (factory/check.sh)
  tools/variants.py tests                     the factory-only builds, for the scenarios that name them
  tools/variants.py defines BUILD             the -D switches for that build
  tools/variants.py scenario FILE...          the build each scenario runs on"""
import fnmatch
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MODEL = ROOT / "variants" / "features.json"


def model():
    return json.loads(MODEL.read_text())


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


def defines(build):
    """The feature switches of a build: every switched feature, 1 when the variant has it, else 0."""
    app, var = resolve(build)
    if var is None:
        return []
    m = model()
    have = set(m["variants"][var]["features"])
    out = [f"-DFM1_FEAT_{f['switch']}={1 if k in have else 0}" for k, f in m["features"].items() if "switch" in f]
    out.append(f'-DFM1_VARIANT_NAME="{m["variants"][var]["name"]}"')
    off = m["variants"][var].get("engines_off", [])
    if off:                                         # the engines this build leaves out (D-251)
        out.append("-DFM1_ENGINE_OFF_MASK=(" + "|".join(f"(1u<<KIT_ENGINE_{e})" for e in off) + ")")
    return out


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
    else:
        sys.exit(__doc__)
