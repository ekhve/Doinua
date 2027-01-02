"""Bundle the same modules for a single-file, no-server kit planner."""
from pathlib import Path
import re
here=Path(__file__).resolve().parent
src=here.parents[1]/'web/samples'
def bundle(name):
    code=(src/(name+'.js')).read_text()
    exports=re.findall(r'^export (?:async )?(?:function|class|const) (\w+)',code,re.M)
    code=re.sub(r'^import .*?;$','',code,flags=re.M).replace('export ','')
    if not exports:
        return code
    return 'const '+name+'=(()=>{\n'+code+'\nreturn {'+','.join(exports)+'};})();\n'
page=(src/'planner.html').read_text()
(here/'Doinua-Kits.html').write_text(page.replace('src="planner.js">','>\n'+''.join(map(bundle,['smx','kit','planner']))))
