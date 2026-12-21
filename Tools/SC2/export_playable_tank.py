"""Bake the tank's mobile Stand pose; split hull/turret by authored bone weights.
Original meshes/textures and generated FBX remain outside Git.
"""
import sys,json
from pathlib import Path
import bpy
from mathutils import Vector
ROOT=Path('/mnt/avalanche_old/starcraft-pov')
sys.path.insert(0,str(ROOT/'tools'))
import m3studio
m3studio.register()
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
source=next((ROOT/'assets/library').rglob('tank.m3'))
getattr(bpy.ops.m3,'import')(filepath=str(source),get_rig=True,get_anims=True,get_mesh=True,get_effects=False)
for o in list(bpy.context.scene.objects):
 if o.type=='MESH' and not o.m3_mesh_export: bpy.data.objects.remove(o,do_unlink=True)
rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
for track in rig.animation_data.nla_tracks: track.mute=True
# Compose defaults into Stand so hidden siege-only geometry stays collapsed.
stand=bpy.data.actions['Armature_Stand_full'].copy()
keys={(f.data_path,f.array_index) for f in stand.fcurves}
for f in bpy.data.actions['Armature_DEFAULTS'].fcurves:
 if f.data_path.startswith('pose.bones[') and (f.data_path,f.array_index) not in keys:
  stand.fcurves.new(f.data_path,index=f.array_index).keyframe_points.insert(0,f.evaluate(0))
rig.animation_data.action=stand
for o in list(bpy.context.scene.objects):
 if o.type!='MESH': continue
 ref=next(x for x in rig.m3_materialrefs if x.bl_handle==o.m3_mesh_batches[0].material.handle)
 mat=next(x for x in getattr(rig,ref.mat_type) if x.bl_handle==ref.mat_handle)
 if ref.mat_type!='m3_materials_standard' or mat.blend_mode!='OPAQUE': bpy.data.objects.remove(o,do_unlink=True)
bpy.context.scene.frame_set(0); bpy.context.view_layer.update()
turret_bone=rig.data.bones['Ref_TurretZ']
turret_bones={turret_bone.name}|{b.name for b in turret_bone.children_recursive}
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
points=[]
for o in meshes:
 ev=o.evaluated_get(bpy.context.evaluated_depsgraph_get()); m=ev.to_mesh()
 points.extend(o.matrix_world@v.co for v in m.vertices); ev.to_mesh_clear()
minz=min(v.z for v in points); scale=4.2/(max(v.y for v in points)-min(v.y for v in points))
def convert(v): return Vector((-v.y*scale,v.x*scale,(v.z-minz)*scale))
pivot=convert(rig.matrix_world@rig.pose.bones['Ref_TurretZ'].head)
muzzle=convert(rig.matrix_world@((rig.pose.bones['Ref_Weapon 01'].head+rig.pose.bones['Ref_Weapon 02'].head)*.5))
out=ROOT/'assets/converted/playable_tank'; out.mkdir(parents=True,exist_ok=True)
receipt={'source':str(source),'pose':'Stand','pivot_cm':list(pivot*100),'muzzle_cm':list(muzzle*100),'parts':{}}
for part in ['TankHull','TankTurret']:
 verts=[]; faces=[]; uvs=[]; materials=[]
 for o in meshes:
  ev=o.evaluated_get(bpy.context.evaluated_depsgraph_get()); m=ev.to_mesh()
  ref=next(x for x in rig.m3_materialrefs if x.bl_handle==o.m3_mesh_batches[0].material.handle)
  print('TANK_MATERIAL',o.name,ref.name,flush=True)
  material_index=1 if 'tread' in ref.name.lower() else 0
  weights={v.index:sum(g.weight for g in v.groups if o.vertex_groups[g.group].name in turret_bones) for v in m.vertices}
  for p in m.polygons:
   belongs=sum(weights.get(i,0) for i in p.vertices)/len(p.vertices)>.5
   if belongs!=(part=='TankTurret') or p.area<1e-10: continue
   face=[]; uv=[]
   for idx,loop in zip(p.vertices,p.loop_indices):
    v=convert(o.matrix_world@m.vertices[idx].co)
    if part=='TankTurret': v-=pivot
    face.append(len(verts)); verts.append(v)
    uv.append(tuple(m.uv_layers.active.data[loop].uv) if m.uv_layers.active else (0,0))
   faces.append(face); uvs.append(uv); materials.append(material_index)
  ev.to_mesh_clear()
 assert len(faces)>100,(part,len(faces))
 mesh=bpy.data.meshes.new(part); mesh.from_pydata(verts,[],faces); mesh.update()
 mesh.materials.append(bpy.data.materials.get('Body') or bpy.data.materials.new('Body')); mesh.materials.append(bpy.data.materials.get('Treads') or bpy.data.materials.new('Treads'))
 for p,idx in zip(mesh.polygons,materials): p.material_index=idx
 uv=mesh.uv_layers.new(name='UVMap')
 for p,coords in zip(mesh.polygons,uvs):
  p.use_smooth=True
  for l,c in zip(p.loop_indices,coords): uv.data[l].uv=c
 obj=bpy.data.objects.new(part,mesh); bpy.context.collection.objects.link(obj)
 bpy.ops.object.select_all(action='DESELECT'); obj.select_set(True); bpy.context.view_layer.objects.active=obj
 bpy.ops.export_scene.fbx(filepath=str(out/(part+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False)
 receipt['parts'][part]={'vertices':len(verts),'faces':len(faces),'dimensions_m':list(obj.dimensions)}
 bpy.data.objects.remove(obj,do_unlink=True)
(out/'metadata.json').write_text(json.dumps(receipt,indent=2))
print('PLAYABLE_TANK_EXPORT',json.dumps(receipt),flush=True)
