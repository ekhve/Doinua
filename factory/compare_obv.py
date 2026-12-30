#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare the OberVave mixer, stereo side and status flags with a Git revision.

Run python3 factory/compare_obv.py origin/main from a candidate checkout.
Uses the same probe and host compiler for both trees. No device build required.
"""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def render(tree, exe):
    subprocess.run(['cc', '-O2', '-ffp-contract=off', '-I', tree / 'fm1kit/src',
                    '-I', tree / 'fm1kit/include', ROOT / 'factory/obv_render_probe.c',
                    '-o', exe, '-lm'], check=True)
    data = subprocess.check_output([exe])
    if not data or not any(data):
        raise SystemExit('Empty or silent OberVave probe')
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('revision')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)
        archive = subprocess.check_output(['git', 'archive', args.revision, 'fm1kit'], cwd=ROOT)
        subprocess.run(['tar', '-xf', '-', '-C', base], input=archive, check=True)
        ref = render(base, base / 'before')
        candidate = render(ROOT, base / 'after')
        if candidate != ref:
            at = next((i for i, (x, y) in enumerate(zip(ref, candidate)) if x != y),
                      min(len(ref), len(candidate)))
            raise SystemExit(f'OberVave probe differs at byte {at}')
        print(f'PASS: {len(ref) // 265:,} identical mix, side and status blocks')
        print('SHA256', hashlib.sha256(ref).hexdigest())


if __name__ == '__main__':
    main()
