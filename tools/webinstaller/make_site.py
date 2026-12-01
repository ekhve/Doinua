#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the web installer site (D-138): the page with Felucca's installer modules inlined and the package pinned.

  tools/webinstaller/make_site.py PACKAGE.fwsc VERSION OUT_DIR

  OUT_DIR/index.html     the installer (tools/webinstaller/index.html; fm1pkg.js and fm1ota.js inlined; the package's
                         size, SHA-256 and identity: the page checks them before it writes anything)
  OUT_DIR/Doinua.fwsc    the package
  OUT_DIR/LICENSE, LICENSES/   Doinua's terms (GPL-3.0; the package holds felucca-bsp's loader, MPL-2.0, and
                         JieLi SDK files, Apache-2.0)
The package must be Doinua's own (identity FM-1_1301, D-009): any other stops here."""
import hashlib
import json
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
BLOCKS, BLK, KEEP = 20, 0x30, 0x2F
PRODUCT = "FM-1_1301"


def product_of(raw):
    return "".join(chr((m - i - 1) & 0xFF) for i in range(BLOCKS) if (m := raw[i * BLK + KEEP]) != 0x7D)


def module(name):
    return re.sub(r"^export\s+", "", (HERE / name).read_text(), flags=re.M)


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    pkg, version, out = Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3])
    raw = pkg.read_bytes()
    if product_of(raw) != PRODUCT:
        sys.exit(f"make_site: {pkg} is {product_of(raw)!r}, not Doinua ({PRODUCT})")
    out.mkdir(parents=True, exist_ok=True)
    meta = {"version": version, "product": PRODUCT, "pkg": "Doinua.fwsc", "size": len(raw),
            "sha256": hashlib.sha256(raw).hexdigest()}
    page = (HERE / "index.html").read_text()
    page = page.replace("/* %%MODULES%% */", module("fm1pkg.js") + "\n" + module("fm1ota.js"))
    page = page.replace("/* %%META%% */ null", json.dumps(meta))
    if "%%" in page:
        sys.exit("make_site: a placeholder was left in the page")
    (out / "index.html").write_text(page)
    shutil.copyfile(pkg, out / "Doinua.fwsc")
    shutil.copyfile(ROOT / "LICENSE", out / "LICENSE")
    shutil.copytree(ROOT / "LICENSES", out / "LICENSES", dirs_exist_ok=True)
    print(f"site: {out} (Doinua {version}, {len(raw)} B, sha256 {meta['sha256'][:16]}...)")


if __name__ == "__main__":
    main()
