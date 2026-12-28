# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import base64
here = Path(__file__).resolve().parent
wasm = (here.parents[2]/'build/preset-workshop/editor.wasm').read_bytes()
js = (here/'workshop.js').read_text().replace('WASM_DATA',base64.b64encode(wasm).decode())
js = (here/'midi.js').read_text() + (here/'phrases.js').read_text() + (here/'match.js').read_text() + (here/'examples.js').read_text() + js + (here/'search.js').read_text()
js += (here/'midi-ui.js').read_text()
js = js.replace('/*KEYBOARD*/',(here/'keyboard.js').read_text())
transport=(here/'../../web/samples/smx.js').read_text().replace('export ','')
js += '\nconst transport=(()=>{\n'+transport+'\nreturn {FM1};})();\n'+(here/'usb.js').read_text()
(here/'Doinua.html').write_text((here/'layout.html').read_text().replace('/*WORKSHOP*/',js))
