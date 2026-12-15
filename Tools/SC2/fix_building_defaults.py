import bpy,sys,json
from pathlib import Path
from mathutils import Vector
sys.path.insert(0,"/mnt/avalanche_old/starcraft-pov/tools")
import m3studio
m3studio.register()
r=Path("/mnt/avalanche_old/starcraft-pov/assets/converted")
for n in ("barracks","supplydepot","bunker"):
 bpy.ops.wm.open_mainfile(filepath=str(r/n/(n+".blend")))
 rig=next(o for o in bpy.data.objects if o.type=="ARMATURE")
 defaults=bpy.data.actions.get("Armature_DEFAULTS"); assert defaults
 removed=[]
 for o in list(bpy.data.objects):
  if o.type=="MESH" and (not o.m3_mesh_export or (n=="barracks" and o.name!="Mesh") or (n=="supplydepot" and o.name!="Mesh.001")):
   removed.append(o.name);bpy.data.objects.remove(o,do_unlink=True)
 added=0
 for action in bpy.data.actions:
  if action==defaults: continue
  keys={(f.data_path,f.array_index) for f in action.fcurves}
  for f in defaults.fcurves:
   if not f.data_path.startswith("pose.bones[") or (f.data_path,f.array_index) in keys:continue
   new=action.fcurves.new(f.data_path,index=f.array_index)
   new.keyframe_points.insert(0,f.evaluate(0)).interpolation="CONSTANT";added+=1
 rig.animation_data.action=defaults;bpy.context.scene.frame_set(0)
 rig.animation_data.action=bpy.data.actions["Armature_Stand_full"];bpy.context.scene.frame_set(0);bpy.context.view_layer.update()
 bpy.ops.wm.save_as_mainfile(filepath=str(r/n/(n+".blend")))
 bpy.ops.export_scene.fbx(filepath=str(r/n/(n+".fbx")),object_types={"ARMATURE","MESH"},add_leaf_bones=False,armature_nodetype="NULL",bake_anim=True,bake_anim_use_all_actions=True,bake_anim_use_nla_strips=False,axis_forward="-Y",axis_up="Z")
 rig.animation_data.action=bpy.data.actions["Armature_Stand_full"];bpy.context.scene.frame_set(0)
 meshes=[o for o in bpy.data.objects if o.type=="MESH"]
 deps=bpy.context.evaluated_depsgraph_get();coords=[o.matrix_world@Vector(v) for o in meshes for v in o.evaluated_get(deps).bound_box]
 lo=Vector(tuple(min(v[i] for v in coords) for i in range(3)));hi=Vector(tuple(max(v[i] for v in coords) for i in range(3)));center=(lo+hi)*.5
 for o in meshes:
  mat=bpy.data.materials.new(n+"_preview");mat.use_nodes=True
  tex=mat.node_tree.nodes.new("ShaderNodeTexImage");tex.image=bpy.data.images.load(str(r/"textures"/(n+"_diffuse.png")),check_existing=True)
  mat.node_tree.links.new(tex.outputs["Color"],mat.node_tree.nodes.get("Principled BSDF").inputs["Base Color"]);o.data.materials.clear();o.data.materials.append(mat)
 bpy.ops.object.camera_add(location=center+Vector((7,-10,7)))
 cam=bpy.context.object;cam.rotation_euler=(center-cam.location).to_track_quat("-Z","Y").to_euler();cam.data.type="ORTHO";cam.data.ortho_scale=max(hi-lo)*1.6
 scene=bpy.context.scene;scene.camera=cam;scene.render.engine="CYCLES";scene.cycles.samples=8;scene.cycles.device="CPU"
 scene.render.resolution_x=512;scene.render.resolution_y=512;scene.render.resolution_percentage=100
 scene.world.color=(.4,.4,.4)
 bpy.ops.object.light_add(type="AREA",location=center+Vector((2,-4,7)));bpy.context.object.data.energy=1000;bpy.context.object.data.size=6
 scene.render.filepath=str(r/n/"stand-preview.png");bpy.ops.render.render(write_still=True)
 receipt={"removed_meshes":removed,"default_channels_added":added,"stand_bounds_min":list(lo),"stand_bounds_max":list(hi),"stand_dimensions":list(hi-lo)}
 (r/n/"clean-stand.json").write_text(json.dumps(receipt,indent=2));print("CLEAN_STAND",n,receipt,flush=True)
