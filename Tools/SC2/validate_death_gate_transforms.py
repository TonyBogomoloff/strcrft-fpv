import bpy,sys,json
from pathlib import Path
r=Path("/mnt/avalanche_old/starcraft-pov/assets/converted")
for unit in ("marinedeath","zerglingdeath","hydraliskdeath"):
 bpy.ops.wm.open_mainfile(filepath=str(r/unit/(unit+".blend")))
 rig=next(o for o in bpy.data.objects if o.type=="ARMATURE");bpy.context.view_layer.objects.active=rig;rig.animation_data.action=None
 bpy.ops.object.mode_set(mode="EDIT")
 for b in rig.data.edit_bones:
  if b.name.startswith("V") and "_" in b.name and b.name.split("_",1)[0][1:].isdigit():
   original=rig.data.edit_bones[b.name.split("_",1)[1]];b.head=original.head.copy();b.tail=original.tail.copy();b.roll=original.roll
 bpy.ops.object.mode_set(mode="OBJECT")
 maxerr=0.
 for a in bpy.data.actions:
  if not a.name.startswith("Armature_Death"):continue
  rig.animation_data.action=a;bpy.context.scene.frame_set(90);bpy.context.view_layer.update()
  for b in rig.pose.bones:
   if b.name.startswith("V") and "_" in b.name and b.name.split("_",1)[0][1:].isdigit():
    idx=b.name.split("_",1)[0][1:];original=rig.pose.bones[b.name.split("_",1)[1]]
    if rig.pose.bones["VisibilityGate_"+idx].scale.x>.5:
     maxerr=max(maxerr,max(abs(x-y) for row1,row2 in zip(b.matrix,original.matrix) for x,y in zip(row1,row2)))
 assert maxerr<1e-4,(unit,maxerr)
 rig.animation_data.action=bpy.data.actions["Armature_Death_full"];bpy.context.scene.frame_set(0)
 bpy.ops.wm.save_as_mainfile(filepath=str(r/unit/(unit+".blend")))
 bpy.ops.export_scene.fbx(filepath=str(r/unit/(unit+".fbx")),object_types={"ARMATURE","MESH"},add_leaf_bones=False,armature_nodetype="NULL",bake_anim=False,axis_forward="-Y",axis_up="Z")
 (r/unit/"gate-transform-validation.json").write_text(json.dumps({"max_visible_pose_matrix_error":maxerr},indent=2));print("GATE_TRANSFORM_VALID",unit,maxerr,flush=True)

