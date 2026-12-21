from pathlib import Path
import json,math
from PIL import Image
r=Path("/mnt/avalanche_old/starcraft-pov/assets");m=json.loads((r/"converted/gameplay-death-materials-source.json").read_text())
for name,data in m.items():
 for slot,maps in data["materials"].items():
  for role,ref in list(maps.items()):
   filename=ref.replace("\\","/").rsplit("/",1)[-1].lower();files=list((r/"library").rglob(filename));assert files,(name,ref)
   im=Image.open(files[0]).convert("RGBA");out=r/"converted/textures"/(files[0].stem+("_rgb" if role=="normal" else "")+".png")
   if role=="normal":
    print(filename,im.getextrema())
    rgb=Image.new("RGB",im.size);rgb.putdata([(a,g,round((math.sqrt(max(0,1-(a/127.5-1)**2-(g/127.5-1)**2))*.5+.5)*255)) for red,g,b,a in im.getdata()]);rgb.save(out);maps["normal_encoding"]="rgb_tangent"
   else:im.save(out)
   maps[role]=str(out)
(r/"converted/gameplay-death-textures.json").write_text(json.dumps(m,indent=2))

