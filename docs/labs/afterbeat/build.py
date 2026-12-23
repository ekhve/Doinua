# SPDX-License-Identifier: GPL-3.0-only
"""Assemble a standalone browser file, without network or third-party assets."""
import json
from pathlib import Path
import re
import subprocess

here = Path(__file__).resolve().parent
score = json.loads(subprocess.check_output(['node', here.parent/'chord-catalogue.cjs', '--export']))
source = (here.parents[2]/'fm1kit/src/smp.c').read_text()
table = json.loads('['+re.search(r'IMA_STEP\[89\] = \{([^}]+)', source).group(1)+']')
assert len(table)==89 and len(score)==122
data = 'const score='+json.dumps(score,separators=(',',':'))+', table='+json.dumps(table)+';\n'
page = (here/'page.html').read_text().replace('/* DATA */',data).replace('/* MUSIC */',(here/'music.js').read_text()).replace('/* UI */',(here/'ui.js').read_text())
(here/'Doinua.html').write_text(page)
