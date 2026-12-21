import sys,json,re
from pathlib import Path
import bpy
sys.path.insert(0,"/mnt/avalanche_old/starcraft-pov/tools")
import m3studio
m3studio.register()
r=Path("/mnt/avalanche_old/starcraft-pov/assets")
report={}
for unit in ("marine","zergling","hydralisk"):
 name=unit+"death";source=next((r/"library").rglob(name+".m3"))
 bpy.ops.object.select_all(action="SELECT");bpy.ops.object.delete(use_global=False)
 for a in list(bpy.data.actions):bpy.data.actions.remove(a)
 getattr(bpy.ops.m3,"import")(filepath=str(source),get_rig=True,get_anims=True,get_mesh=True,get_effects=False)
 rig=next(o for o in bpy.context.scene.objects if o.type=="ARMATURE")
 refs={m.bl_handle:m for m in rig.m3_materialrefs};layers={m.bl_handle:m for m in rig.m3_materiallayers}
 mats={};removed=[]
 for o in list(bpy.context.scene.objects):
  if o.type!="MESH":continue
  if not o.m3_mesh_export:bpy.data.objects.remove(o,do_unlink=True);continue
  assert len(o.m3_mesh_batches)==1
  ref=refs[o.m3_mesh_batches[0].material.handle]
  col=getattr(rig,ref.mat_type);mat=next(x for x in col if x.bl_handle==ref.mat_handle)
  maps={}
  for role,key in (("diffuse","diff"),("normal","norm"),("emissive","emis1")):
   h=getattr(mat,"layer_"+key,"");layer=layers.get(h)
   if layer and layer.color_bitmap:maps[role]=layer.color_bitmap
  # Only surface geometry with a verified body/gore diffuse; particle effects are handled separately.
  if not maps.get("diffuse") or not any(x in maps["diffuse"].lower() for x in ("marine_","zergling_","hydralisk_","zerg_guts","zerg_blood_bones")):
   removed.append(dict(mesh=o.name,material=ref.name,maps=maps));bpy.data.objects.remove(o,do_unlink=True);continue
  slot="SC2_"+re.sub("[^A-Za-z0-9_]","_",ref.name)
  mats[slot]=maps
  bm=bpy.data.materials.get(slot) or bpy.data.materials.new(slot);o.data.materials.clear();o.data.materials.append(bm)
 defaults=next(a for a in bpy.data.actions if a.name.endswith("_DEFAULTS"))
 for a in bpy.data.actions:
  if a==defaults:continue
  keys={(f.data_path,f.array_index) for f in a.fcurves}
  for f in defaults.fcurves:
   if f.data_path.startswith("pose.bones[") and (f.data_path,f.array_index) not in keys:
    a.fcurves.new(f.data_path,index=f.array_index).keyframe_points.insert(0,f.evaluate(0)).interpolation="CONSTANT"
 rig.animation_data.action=defaults;bpy.context.scene.frame_set(0)
 bpy.context.view_layer.objects.active=rig;bpy.ops.object.mode_set(mode="EDIT")
 roots=[b for b in rig.data.edit_bones if b.parent is None]
 rt=rig.data.edit_bones.new("SC2Root");rt.head=(0,0,0);rt.tail=(0,1,0)
 for b in roots:b.parent=rt;b.use_connect=False
 bpy.ops.object.mode_set(mode="OBJECT")
 rig.name=name+"_Rig";rig.data.name=name+"_Skeleton"
 rig.animation_data.action=next(a for a in bpy.data.actions if a.name=="Armature_Death_full");bpy.context.scene.frame_set(0)
 out=r/"converted"/name;out.mkdir(exist_ok=True)
 bpy.ops.wm.save_as_mainfile(filepath=str(out/(name+".blend")))
 bpy.ops.export_scene.fbx(filepath=str(out/(name+".fbx")),object_types={"ARMATURE","MESH"},add_leaf_bones=False,armature_nodetype="NULL",bake_anim=True,bake_anim_use_all_actions=True,bake_anim_use_nla_strips=False,axis_forward="-Y",axis_up="Z")
 report[name]={"source":str(source),"fbx":str(out/(name+".fbx")),"materials":mats,"excluded_effect_meshes":removed,"actions":[a.name for a in bpy.data.actions],"bones":len(rig.data.bones)}
 (r/"converted/gameplay-death-materials-source.json").write_text(json.dumps(report,indent=2))
 print("DEATH_EXPORT",name,report[name],flush=True)

