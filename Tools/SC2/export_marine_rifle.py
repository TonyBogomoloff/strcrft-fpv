import bpy,json,math
import numpy as np
from pathlib import Path
from mathutils import Vector
root=Path('/mnt/avalanche_old/starcraft-pov')
out=root/'assets/converted/marine_rifle';out.mkdir(exist_ok=True)
rig=bpy.data.objects['marine_Rig'];body=bpy.data.objects['Mesh']
for track in rig.animation_data.nla_tracks:track.mute=True
rig.animation_data.action=bpy.data.actions['Armature_Stand_full'];bpy.context.scene.frame_set(0)
bpy.context.view_layer.update()
adj={v.index:set() for v in body.data.vertices}
for edge in body.data.edges:
 a,b=edge.vertices;adj[a].add(b);adj[b].add(a)
remaining=set(adj);candidates=[]
while remaining:
 stack=[remaining.pop()];component=set(stack)
 while stack:
  for n in adj[stack.pop()]:
   if n in remaining:remaining.remove(n);component.add(n);stack.append(n)
 if all(any(body.vertex_groups[g.group].name=='BoneHandR' and g.weight>.999 for g in body.data.vertices[i].groups) for i in component):candidates.append(component)
assert len(candidates)==1,'Weapon component ambiguous'
indices=sorted(candidates[0]);assert len(indices)==42
obj=body.evaluated_get(bpy.context.evaluated_depsgraph_get());evaluated=obj.to_mesh()
coords=np.array([list(body.matrix_world@evaluated.vertices[i].co) for i in indices])
center=coords.mean(axis=0);values,vectors=np.linalg.eigh(np.cov((coords-center).T));forward=Vector(vectors[:,np.argmax(values)])
muzzle=rig.matrix_world@rig.pose.bones['Ref_Weapon'].head
if forward.dot(muzzle-Vector(center))<0:forward=-forward
up=Vector((0,0,1));up=(up-forward*up.dot(forward)).normalized();side=up.cross(forward).normalized();up=forward.cross(side).normalized()
new_coords=[Vector(((Vector(c)-Vector(center)).dot(forward),(Vector(c)-Vector(center)).dot(side),(Vector(c)-Vector(center)).dot(up))) for c in coords]
length=max(v.x for v in new_coords)-min(v.x for v in new_coords)
scale=.90/length
new_coords=[v*scale for v in new_coords]
remap={old:new for new,old in enumerate(indices)}
polygons=[p for p in evaluated.polygons if all(i in remap for i in p.vertices)]
mesh=bpy.data.meshes.new('MarineGaussRifle');mesh.from_pydata(new_coords,[],[[remap[i] for i in p.vertices] for p in polygons]);mesh.update()
for original_layer in evaluated.uv_layers:
 layer=mesh.uv_layers.new(name=original_layer.name)
 for new_poly,old_poly in zip(mesh.polygons,polygons):
  for new_loop,old_loop in zip(new_poly.loop_indices,old_poly.loop_indices):layer.data[new_loop].uv=original_layer.data[old_loop].uv
weapon=bpy.data.objects.new('MarineGaussRifle',mesh);bpy.context.collection.objects.link(weapon)
for p in mesh.polygons:p.use_smooth=True
obj.to_mesh_clear()
for o in bpy.data.objects:
 o.select_set(False)
 if o!=weapon:o.hide_render=True
weapon.select_set(True);bpy.context.view_layer.objects.active=weapon
bpy.context.scene.unit_settings.system='METRIC';bpy.context.scene.unit_settings.scale_length=1
bpy.ops.export_scene.fbx(filepath=str(out/'marine_rifle.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False,add_leaf_bones=False,use_mesh_modifiers=True)
mat=bpy.data.materials.new('MarineDiffusePreview');mat.use_nodes=True
image=bpy.data.images.load(str(root/'assets/converted/textures/marine_diffuse_blood.png'))
node=mat.node_tree.nodes.new('ShaderNodeTexImage');node.image=image
bsdf=mat.node_tree.nodes.get('Principled BSDF');mat.node_tree.links.new(node.outputs['Color'],bsdf.inputs['Base Color']);bsdf.inputs['Roughness'].default_value=.6
weapon.data.materials.append(mat)
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=24;scene.cycles.use_denoising=True
scene.render.resolution_x=1000;scene.render.resolution_y=600;scene.render.resolution_percentage=100
scene.world.color=(.12,.12,.12)
cam_data=bpy.data.cameras.new('PreviewCamera');cam=bpy.data.objects.new('PreviewCamera',cam_data);bpy.context.collection.objects.link(cam);cam.location=(1.15,-1.5,.9);cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=1.3;scene.camera=cam
for loc,energy,size in [((0,-2,3),350,3),((-1,1,1),250,2)]:
 data=bpy.data.lights.new('Softbox','AREA');data.energy=energy;data.size=size;l=bpy.data.objects.new('Softbox',data);bpy.context.collection.objects.link(l);l.location=loc;l.rotation_euler=(-l.location).to_track_quat('-Z','Y').to_euler()
scene.render.filepath=str(out/'preview.png');bpy.ops.wm.save_as_mainfile(filepath=str(out/'marine_rifle.blend'));bpy.ops.render.render(write_still=True)
receipt={'source':'marine.blend','component_vertices':indices,'source_weight':'BoneHandR=1.0','faces':len(polygons),'uv_layers':len(mesh.uv_layers),'dimensions_m':list(weapon.dimensions),'forward_axis':'+X','up_axis':'+Z','normalization':'PCA long axis signed toward Ref_Weapon; 90cm length','preview':str(out/'preview.png')}
(out/'metadata.json').write_text(json.dumps(receipt,indent=2));print('RIFLE_EXPORT',receipt)
