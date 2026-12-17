#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Every automated gate, in order; stops at the first failure. What CI runs, and what an agent runs
# before it calls a change done.
#   factory/check.sh [BUILD...]    (default: every build: each variant of the model (Studio, Learn) and each other app)
#   factory/check.sh --changed     only what this branch's changes need against origin/main (factory/impact.py, D-249,
#                                  docs/VERIFICATION.md section 4); a change the map does not know runs everything
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
IMPACT_FULL=1
IMPACT_TESTS=""
if [ "$1" = "--changed" ]; then
    shift
    python3 "$ROOT/factory/impact.py"
    eval "$(python3 "$ROOT/factory/impact.py" --sh)"
fi
if [ "$IMPACT_FULL" = 1 ]; then
    APPS="$*"
    [ -n "$APPS" ] || APPS="$(python3 "$ROOT/tools/variants.py" all)"
    IMPACT_BUILDS="$APPS"; IMPACT_UNIT=1; IMPACT_ORACLE=1; IMPACT_USB="$APPS"; IMPACT_SCENARIOS=all
    IMPACT_TESTS="$(python3 "$ROOT/tools/variants.py" tests)"   # factory-only builds a scenario reboots into (D-251)
    IMPACT_SMOKE_BUILDS=""; IMPACT_SMOKE=""; IMPACT_CPU=""; IMPACT_VIBE=""
    for a in $APPS; do      # the CPU sweep and Vibe on each app's reference variant (D-249: Studio's covers Learn's code)
        case "$a" in *-*) ;; *) IMPACT_CPU="$IMPACT_CPU $a"; IMPACT_VIBE="$IMPACT_VIBE $a" ;; esac
    done
fi
APPS="$IMPACT_BUILDS"
echo "== reqlint (requirement wording, docs/REQUIREMENTS-PLAYBOOK.md)"
python3 "$ROOT/factory/reqlint.py"
echo "== trace (requirements, scenarios, checks, decisions)"
python3 "$ROOT/factory/trace.py"
echo "== build"
python3 "$ROOT/factory/userkit.py"            # the user kit (R-137, R-138): before the real build, which follows
for a in $APPS $IMPACT_TESTS; do python3 "$ROOT/tools/build.py" "$a"; done
if [ "$IMPACT_UNIT" = 1 ]; then
echo "== unit tests (portable fm1kit code on the host)"
mkdir -p "$ROOT/work/unit"
for t in "$ROOT"/factory/unit/test_*.c; do
    n="$(basename "$t" .c)"
    m="${n#test_}"; m="${m%%_*}"                 # test_<module>[_...].c is linked with fm1kit/src/<module>.c
    x=""; [ "$m" = engines ] && x="$ROOT/fm1kit/src/bs2.c $ROOT/fm1kit/src/obervave.c $ROOT/fm1kit/src/juno.c $ROOT/fm1kit/src/fxbus.c"   # the Juno-106 (D-090), the bus (D-093)
    [ "$m" = synth ] && x="$ROOT/fm1kit/src/fxbus.c $ROOT/fm1kit/src/smp.c"   # the effects bus (D-093), the samples (D-133)
    cc -Wall -Wextra -O1 -I"$ROOT/fm1kit/include" -I"$ROOT/fm1kit/src" -I"$ROOT/build/gen" -I"$ROOT/third_party/felucca-engines/src" "$t" "$ROOT/fm1kit/src/$m.c" $x -lm -o "$ROOT/work/unit/$n"
    "$ROOT/work/unit/$n"
done
for t in "$ROOT"/factory/unit/test_*.sh; do sh "$t"; done
fi
if [ "$IMPACT_ORACLE" = 1 ]; then
echo "== music oracle (C port vs Sketchpad)"
python3 "$ROOT/factory/oracle/check.py"
fi
echo "== safety"
for a in $APPS; do python3 "$ROOT/factory/safety.py" "$a"; done
echo "== usb midi (out and in, emulated USB cable)"
for a in $IMPACT_USB; do python3 "$ROOT/factory/usb_midi.py" "$a"; done
echo "== usb audio (the FM-1 recorded over USB, emulated)"
for a in $IMPACT_USB; do python3 "$ROOT/factory/usb_audio.py" "$a"; done
echo "== scenarios (host simulator and emulated firmware; each on its feature's variant, D-249)"
if [ "$IMPACT_SCENARIOS" = all ]; then
    python3 "$ROOT/factory/run.py" --no-build
elif [ -n "$IMPACT_SCENARIOS" ]; then
    python3 "$ROOT/factory/run.py" --no-build $IMPACT_SCENARIOS
fi
if [ "$IMPACT_FULL" = 1 ]; then
    for a in $APPS; do      # the smoke set on each other variant (D-249)
        case "$a" in *-*) IMPACT_SMOKE_BUILDS="$IMPACT_SMOKE_BUILDS $a" ;; esac
    done
fi
if [ -n "$IMPACT_SMOKE_BUILDS" ]; then
    [ -n "$IMPACT_SMOKE" ] || IMPACT_SMOKE="$(python3 -c 'import sys; sys.path.insert(0, sys.argv[1]); import impact; print(" ".join(impact.smoke_files()))' "$ROOT/factory")"
    for a in $IMPACT_SMOKE_BUILDS; do
        echo "== smoke set on $a (@smoke)"
        python3 "$ROOT/factory/run.py" --no-build --app "$a" $IMPACT_SMOKE
    done
fi
echo "== cpu (every sound, 8 voices, cycle-modelled)"
for a in $IMPACT_CPU; do python3 "$ROOT/factory/cpu.py" "$a"; done
echo "== vibe frame rate (the Vibe scene, cycle-modelled, R-609)"
for a in $IMPACT_VIBE; do
    if [ -f "$ROOT/apps/$a/vibe.c" ]; then python3 "$ROOT/factory/vibe_fps.py" "$a"; fi
done
echo "== the sequencer's pages with the song (cycle-modelled, #223: R-609's 6 a second, cpu.py's USB budget)"
for a in $IMPACT_VIBE; do
    if [ "$a" = companion ]; then python3 "$ROOT/factory/page_timing.py" --gate; fi
done
