#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""After building Companion, audit page edits, INIT and USER payloads across every pitched sound."""
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools.build import PORTABLE

build = ROOT / "build" / "companion"
cc = os.environ.get("CC", "cc")
include_paths = (ROOT, ROOT / "fm1kit/include", ROOT / "fm1kit/src", ROOT / "build/gen",
                 build / "gen", ROOT / "third_party/felucca-engines/src")
flags = ["-O1", *(f"-I{path}" for path in include_paths)]
host = build / "sound-edit-audit-host.o"
program = build / "sound-edit-audit"
subprocess.run([cc, *flags, "-Dmain=host_driver", "-c", ROOT / "fm1kit/src/host.c", "-o", host], check=True)
subprocess.run([cc, *flags, ROOT / "factory/sound_edit_audit.c", host,
                *(ROOT / "fm1kit/src" / name for name in PORTABLE), "-o", program], check=True)
subprocess.run([program], check=True)
