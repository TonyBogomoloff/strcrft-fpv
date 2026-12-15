from pathlib import Path
from PIL import Image,ImageStat
import json,math,struct
r=Path('/mnt/avalanche_old/starcraft-pov/assets');out=r/'converted'/'terrain';out.mkdir(parents=True,exist_ok=True);manifest={}
for role,name,tile in [('dirt','marsara_dirt',400),('rock','marsara_rocky',500),('sand','marsara_sand',600)]:
 diffuse=next((r/'raw').rglob(name+'.dds'));normal=next((r/'raw').rglob(name+'normal.dds'))
 im=Image.open(diffuse);dst=out/(name+'.png');im.save(dst)
 n=Image.open(normal).convert('RGBA');stats=ImageStat.Stat(n);print(role,n.size,stats.extrema)
 raw=out/(name+'normal_raw.png');n.save(raw)
 # SC2Mapster Texture_Files documents terrain normal X=A, Y=G. Blue is zero; red is auxiliary and preserved in raw.
 if stats.extrema[2] == (0,0) and 80 < stats.mean[1] < 180 and 80 < stats.mean[3] < 180:
  rgb=Image.new('RGB',n.size);rgb.putdata([(a,g,round((math.sqrt(max(0,1-(a/127.5-1)**2-(g/127.5-1)**2))*.5+.5)*255)) for red,g,b,a in n.getdata()]);encoding='rgb_tangent'
 else:raise RuntimeError('Unverified normal packing '+name)
 ndst=out/(name+'normal_rgb.png');rgb.save(ndst)
 manifest[role]={'diffuse':str(dst),'normal':str(ndst),'normal_raw':str(raw),'normal_encoding':encoding,'source_diffuse':str(diffuse.relative_to(r/'raw')),'source_normal':str(normal.relative_to(r/'raw')),'resolution':list(im.size),'tile_world_cm':tile,'roughness':.88,'metallic':0,'flip_green':False,'green_orientation_visual_verified':False}
(r/'converted'/'terrain-manifest.json').write_text(json.dumps(manifest,indent=2));print('TERRAIN_READY',len(manifest))

sky_files=list((r/'raw').rglob('marsaraskybox.dds'))
if sky_files:
 p=sky_files[0];b=p.read_bytes();im=Image.open(p);dest=out/'marsaraskybox.png';im.save(dest)
 caps2=struct.unpack_from('<I',b,112)[0]
 (r/'converted'/'skybox-reference.json').write_text(json.dumps({'source':str(p),'png':str(dest),'dimensions':list(im.size),'caps2':caps2,'cubemap':bool(caps2&0x200),'fourcc':b[84:88].decode('ascii'),'projection':'2:1 latitude-longitude panorama inferred from dimensions and prior visual inspection'},indent=2))
