import bpy,sys,json
from pathlib import Path
from mathutils import Vector
sys.path.insert(0,"/mnt/avalanche_old/starcraft-pov/tools")
import m3studio
m3studio.register()
r=Path("/mnt/avalanche_old/starcraft-pov/assets/converted/medivac");bpy.ops.wm.open_mainfile(filepath=str(r/"medivac.blend"))
rig=next(o for o in bpy.data.objects if o.type=="ARMATURE");removed=[];kept=[]
for o in list(bpy.data.objects):
 if o.type!="MESH":continue
 ref=next(x for x in rig.m3_materialrefs if x.bl_handle==o.m3_mesh_batches[0].material.handle)
 mat=next(x for x in getattr(rig,ref.mat_type) if x.bl_handle==ref.mat_handle)
 if ref.mat_type!="m3_materials_standard" or mat.blend_mode!="OPAQUE":
  removed.append({"mesh":o.name,"vertices":len(o.data.vertices),"material":ref.name,"type":ref.mat_type,"blend":getattr(mat,"blend_mode",None)});bpy.data.objects.remove(o,do_unlink=True)
 else:kept.append(o.name)
assert len(kept)==2
rig.animation_data.action=bpy.data.actions["Armature_DEFAULTS"];bpy.context.scene.frame_set(0)
rig.animation_data.action=bpy.data.actions["Armature_Stand_full"];bpy.context.scene.frame_set(0)
dg=bpy.context.evaluated_depsgraph_get();coords=[o.matrix_world@Vector(v) for o in bpy.data.objects if o.type=="MESH" for v in o.evaluated_get(dg).bound_box]
receipt={"removed":removed,"kept":kept,"bounds_min":[min(v[i] for v in coords) for i in range(3)],"bounds_max":[max(v[i] for v in coords) for i in range(3)],"skeleton_unchanged":True}
bpy.ops.export_scene.fbx(filepath=str(r/"medivac_clean.fbx"),object_types={"ARMATURE","MESH"},add_leaf_bones=False,armature_nodetype="NULL",bake_anim=False,axis_forward="-Y",axis_up="Z")
(r/"clean-body.json").write_text(json.dumps(receipt,indent=2));print(receipt)

