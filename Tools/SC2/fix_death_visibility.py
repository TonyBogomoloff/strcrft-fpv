import bpy,sys,json,math,os,shutil
from pathlib import Path
from mathutils import Vector
sys.path.insert(0,"/mnt/avalanche_old/starcraft-pov/tools")
import m3studio
m3studio.register()
r=Path("/mnt/avalanche_old/starcraft-pov/assets/converted")
for unit in (sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else ("marinedeath","zerglingdeath","hydraliskdeath")):
 path=r/unit/(unit+".blend");backup=r/unit/(unit+"-previsibility.blend")
 if os.environ.get("SC2_GATE_REFRESH")=="1":shutil.copy2(path,backup)
 bpy.ops.wm.open_mainfile(filepath=str(backup if backup.exists() else path))
 if not backup.exists():bpy.ops.wm.save_as_mainfile(filepath=str(backup))
 rig=next(o for o in bpy.data.objects if o.type=="ARMATURE");meshes=[o for o in bpy.data.objects if o.type=="MESH"]
 original=[b for b in rig.data.bones if b.name!="SC2Root"];names=[b.name for b in original];actions=list(bpy.data.actions)
 controls={}
 for o in meshes:
  h=o.m3_mesh_batches[0].bone.handle;controls[o.name]=next(b.name for b in rig.data.bones if b.bl_handle==h)
 rig.animation_data.action=None;bpy.context.view_layer.objects.active=rig
 bpy.ops.object.mode_set(mode="EDIT")
 maps={}
 for idx,o in enumerate(meshes):
  gate=rig.data.edit_bones.new("VisibilityGate_"+str(idx));gate.head=(0,0,0);gate.tail=(0,1,0);gate.parent=rig.data.edit_bones["SC2Root"]
  mapping={name:"V"+str(idx)+"_"+name for name in names};maps[o.name]=mapping
  for name in names:
   old=rig.data.edit_bones[name];new=rig.data.edit_bones.new(mapping[name]);new.head=old.head.copy();new.tail=old.tail.copy();new.roll=old.roll;new.use_deform=True
  for name in names:
   old=rig.data.edit_bones[name];rig.data.edit_bones[mapping[name]].parent=rig.data.edit_bones[mapping[old.parent.name]] if old.parent and old.parent.name in mapping else gate
 bpy.ops.object.mode_set(mode="OBJECT")
 for idx,o in enumerate(meshes):
  for group in o.vertex_groups:
   if group.name in maps[o.name]:group.name=maps[o.name][group.name]
 for action in actions:
  curves=list(action.fcurves)
  for idx,o in enumerate(meshes):
   mapping=maps[o.name]
   for f in curves:
    if not f.data_path.startswith("pose.bones[") or not f.data_path.endswith((".location",".rotation_quaternion",".rotation_euler",".scale")):continue
    old=f.data_path.split(chr(34))[1]
    if old not in mapping:continue
    nf=action.fcurves.new(f.data_path.replace(chr(34)+old+chr(34),chr(34)+mapping[old]+chr(34)),index=f.array_index)
    for pt in f.keyframe_points:
     np=nf.keyframe_points.insert(pt.co.x,pt.co.y);np.interpolation=pt.interpolation;np.handle_left_type=pt.handle_left_type;np.handle_right_type=pt.handle_right_type;np.handle_left=pt.handle_left;np.handle_right=pt.handle_right
   control='pose.bones["'+controls[o.name]+'"].m3_batching'
   fc=next((f for f in curves if f.data_path==control),None)
   assert fc or controls[o.name]=="SC2Root",(unit,action.name,control)
   start,end=action.frame_range
   for axis in range(3):
    gf=action.fcurves.new('pose.bones["VisibilityGate_'+str(idx)+'"].scale',index=axis)
    for frame in range(math.floor(start),math.ceil(end)+1):
     gf.keyframe_points.insert(frame,1. if (fc.evaluate(frame)>.5 if fc else True) else .000001).interpolation="CONSTANT"
 rig.animation_data.action=bpy.data.actions["Armature_Death_full"];bpy.context.scene.frame_set(0)
 bpy.ops.wm.save_as_mainfile(filepath=str(path))
 bpy.ops.export_scene.fbx(filepath=str(r/unit/(unit+".fbx")),object_types={"ARMATURE","MESH"},add_leaf_bones=False,armature_nodetype="NULL",bake_anim=False,axis_forward="-Y",axis_up="Z")
 report={"controls":controls,"bones":len(rig.data.bones),"pose_samples":{}}
 for action in actions:
  if not action.name.startswith("Armature_Death"):continue
  rig.animation_data.action=action
  for sec in (0,.5,1,2,3,4,6,9.9):
   bpy.context.scene.frame_set(round(sec*30));dg=bpy.context.evaluated_depsgraph_get();row=[]
   for idx,o in enumerate(meshes):
    visible=rig.pose.bones["VisibilityGate_"+str(idx)].scale.x>.5
    ev=o.evaluated_get(dg);coords=[o.matrix_world@Vector(v) for v in ev.bound_box]
    row.append({"mesh":o.name,"visible":visible,"zmin":min(v.z for v in coords),"zmax":max(v.z for v in coords)})
   report["pose_samples"][action.name+"@"+str(sec)]=row
 (r/unit/"visibility-receipt.json").write_text(json.dumps(report,indent=2));print("VISIBILITY_FIXED",unit,len(rig.data.bones),controls,flush=True)

