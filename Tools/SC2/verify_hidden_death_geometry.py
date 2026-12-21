import bpy,json
from pathlib import Path
from mathutils import Vector
r=Path("/mnt/avalanche_old/starcraft-pov/assets/converted")
for n in ("marinedeath","zerglingdeath","hydraliskdeath"):
 bpy.ops.wm.open_mainfile(filepath=str(r/n/(n+".blend")));rig=next(o for o in bpy.data.objects if o.type=="ARMATURE");meshes=[o for o in bpy.data.objects if o.type=="MESH"];maxdiag=0;count=0
 for a in bpy.data.actions:
  if not a.name.startswith("Armature_Death"):continue
  rig.animation_data.action=a
  for frame in (0,15,90):
   bpy.context.scene.frame_set(frame);dg=bpy.context.evaluated_depsgraph_get()
   for idx,o in enumerate(meshes):
    if rig.pose.bones["VisibilityGate_"+str(idx)].scale.x<.5:
     coords=[Vector(v) for v in o.evaluated_get(dg).bound_box];diagonal=(Vector(tuple(max(v[i] for v in coords) for i in range(3)))-Vector(tuple(min(v[i] for v in coords) for i in range(3)))).length;maxdiag=max(maxdiag,diagonal);count+=1
 assert maxdiag<.0001,(n,maxdiag)
 print("HIDDEN_COLLAPSE_PASS",n,count,maxdiag)

