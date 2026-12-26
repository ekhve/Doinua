# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import base64, hashlib
here = Path(__file__).resolve().parent
wasm = (here.parents[2]/'build/preset-workshop/editor.wasm').read_bytes()
js = (here/'workshop.js').read_text().replace('WASM_DATA',base64.b64encode(wasm).decode()).replace('WASM_REVISION',hashlib.sha256(wasm).hexdigest()[:16])
(here/'Doinua.html').write_text((here/'layout.html').read_text().replace('/*WORKSHOP*/',js))
