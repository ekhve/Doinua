"""Generate a local, single-file copy of the mirror from the Pages sources."""
from base64 import b64encode
from pathlib import Path
import re

here = Path(__file__).resolve().parent
web = here.parents[1] / "web"
mirror = web / "mirror"
html = (mirror / "index.html").read_text()
demo = b64encode((mirror / "example.png").read_bytes()).decode()
js = "\n".join(p.read_text() for p in (web / "samples/smx.js", mirror / "lcd.js", mirror / "mirror.js"))
js = re.sub(r"^import .*?;$", "", js, flags=re.MULTILINE).replace("'example.png'", "'data:image/png;base64," + demo + "'")
(here / "Doinua-Mirror.html").write_text(html.replace('src="mirror.js">', ">\n" + js + "\n"))

backup = web / 'backup'
js = "\n".join(p.read_text() for p in (web / "samples/smx.js", backup / "archive.js", backup / "backup.js"))
js = re.sub(r"^import .*?;$", "", js, flags=re.MULTILINE)
html = (backup / "index.html").read_text()
(here / "Doinua-Backup.html").write_text(html.replace('src="backup.js">', ">\n" + js + "\n"))
