from pathlib import Path
from PIL import Image
import json
r=Path('/mnt/avalanche_old/starcraft-pov/assets')
for p in (r/'raw').rglob('*.dds'):
 target=r/'converted/textures'/(p.stem.lower()+'.png')
 if not target.exists():Image.open(p).save(target)
m=json.loads((r/'converted/textures-manifest.json').read_text());print('MISSING',[p for d in m.values() for p in d.values() if not Path(p).exists()])
for p in sorted((r/'converted').glob('*/metadata.json')):
 d=json.loads(p.read_text());print(p.parent.name,'DIMENSIONS',d['objects'],'ACTIONS',len(d['actions']))
