from pathlib import Path
from PIL import Image
import math,json
r=Path('/mnt/avalanche_old/starcraft-pov/assets/converted');m=json.loads((r/'textures-manifest.json').read_text())
for unit,d in m.items():
 p=Path(d.get('normal_raw',d['normal']));im=Image.open(p).convert('RGBA');out=Image.new('RGB',im.size)
 out.putdata([(a,g,round((math.sqrt(max(0,1-(a/127.5-1)**2-(g/127.5-1)**2))*.5+.5)*255)) for red,g,b,a in im.getdata()])
 dest=p.with_name(p.stem+'_rgb.png');out.save(dest);d['normal_raw']=str(p);d['normal']=str(dest)
(r/'textures-manifest.json').write_text(json.dumps(m,indent=2))
(r/'normal-conversion.json').write_text(json.dumps({'source':'SC2 DXT5nm AG; measured R=255, B=0 for all 7 normals','decode':'RGB = (A, G, sqrt(max(0, 1-X*X-Y*Y))*0.5+0.5), X=A*2-1, Y=G*2-1','flip_green':False,'visual_orientation_verified':False},indent=2))
