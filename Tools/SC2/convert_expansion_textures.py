from pathlib import Path
from PIL import Image
import json
r=Path('/mnt/avalanche_old/starcraft-pov/assets');m=json.loads((r/'converted/expansion-source.json').read_text());result={}
for name,data in m.items():
 for maps in data['materials'].values():
  for role,ref in list(maps.items()):
   filename=ref.replace('\\','/').rsplit('/',1)[-1].lower();files=list((r/'library').rglob(filename));assert files,(name,ref)
   out=r/'converted/textures'/('expansion_'+files[0].stem+'.png');Image.open(files[0]).convert('RGBA').save(out);maps[role]=str(out)
 result[name]={**next(iter(data['materials'].values())),'materials':data['materials']}
(r/'converted/expansion-textures.json').write_text(json.dumps(result,indent=2))
