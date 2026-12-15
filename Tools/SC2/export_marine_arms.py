# Reuse the exact evaluated pose and normalization basis used for the verified rifle.
from pathlib import Path
script=Path(__file__).with_name('export_marine_rifle.py').read_text()
exec(script.split('obj.to_mesh_clear()')[0])
arm_out=root/'assets/converted/marine_arms';arm_out.mkdir(exist_ok=True)
allowed={'BoneHandR'}
selected={v.index for v in body.data.vertices if v.index not in indices and sum(g.weight for g in v.groups if body.vertex_groups[g.group].name in allowed)>=.5}
arm_polys=[p for p in evaluated.polygons if all(i in selected for i in p.vertices)]
arm_indices=sorted({i for p in arm_polys for i in p.vertices});assert len(arm_indices)>=8
mapping={old:new for new,old in enumerate(arm_indices)}
arm_coords=[]
for i in arm_indices:
 p=body.matrix_world@evaluated.vertices[i].co-Vector(center)
 arm_coords.append(Vector((p.dot(forward),p.dot(side),p.dot(up)))*scale)
arm_mesh=bpy.data.meshes.new('MarineArms');arm_mesh.from_pydata(arm_coords,[],[[mapping[i] for i in p.vertices] for p in arm_polys]);arm_mesh.update()
for original_layer in evaluated.uv_layers:
 layer=arm_mesh.uv_layers.new(name=original_layer.name)
 for new_poly,old_poly in zip(arm_mesh.polygons,arm_polys):
  for new_loop,old_loop in zip(new_poly.loop_indices,old_poly.loop_indices):layer.data[new_loop].uv=original_layer.data[old_loop].uv
arms=bpy.data.objects.new('MarineArms',arm_mesh);bpy.context.collection.objects.link(arms)
for p in arm_mesh.polygons:p.use_smooth=True
obj.to_mesh_clear()
for o in bpy.data.objects:
 o.select_set(False)
 if o not in (weapon,arms):o.hide_render=True
arms.select_set(True);bpy.context.view_layer.objects.active=arms
bpy.context.scene.unit_settings.system='METRIC';bpy.context.scene.unit_settings.scale_length=1
bpy.ops.export_scene.fbx(filepath=str(arm_out/'marine_arms.fbx'),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False,add_leaf_bones=False,use_mesh_modifiers=True)
mat=bpy.data.materials.new('MarineDiffusePreview');mat.use_nodes=True
image=bpy.data.images.load(str(root/'assets/converted/textures/marine_diffuse_blood.png'))
node=mat.node_tree.nodes.new('ShaderNodeTexImage');node.image=image
bsdf=mat.node_tree.nodes.get('Principled BSDF');mat.node_tree.links.new(node.outputs['Color'],bsdf.inputs['Base Color']);bsdf.inputs['Roughness'].default_value=.6
arms.data.materials.append(mat);weapon.data.materials.append(mat)
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=24;scene.cycles.use_denoising=True
scene.render.resolution_x=1000;scene.render.resolution_y=600;scene.render.resolution_percentage=100
scene.world.color=(.12,.12,.12)
cam_data=bpy.data.cameras.new('PreviewCamera');cam=bpy.data.objects.new('PreviewCamera',cam_data);bpy.context.collection.objects.link(cam);cam.location=(1.15,-1.5,.9);cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=1.5;scene.camera=cam
for loc,energy,size in [((0,-2,3),350,3),((-1,1,1),250,2)]:
 data=bpy.data.lights.new('Softbox','AREA');data.energy=energy;data.size=size;l=bpy.data.objects.new('Softbox',data);bpy.context.collection.objects.link(l);l.location=loc;l.rotation_euler=(-l.location).to_track_quat('-Z','Y').to_euler()
scene.render.filepath=str(arm_out/'preview.png');bpy.ops.wm.save_as_mainfile(filepath=str(arm_out/'marine_arms.blend'));bpy.ops.render.render(write_still=True)
cam.data.type='PERSP';cam.data.angle=math.radians(95);cam.location=(-.49,-.20,.25);cam.rotation_euler=Vector((1,0,0)).to_track_quat('-Z','Y').to_euler();scene.render.filepath=str(arm_out/'preview_fps.png');bpy.ops.render.render(write_still=True)
receipt={'source':'marine.blend','vertices':arm_indices,'selection':'bounded right gauntlet faces fully majority-weighted BoneHandR excluding rifle; left shield hand omitted','faces':len(arm_polys),'uv_layers':len(arm_mesh.uv_layers),'dimensions_m':list(arms.dimensions),'center':list(center),'basis_forward':list(forward),'basis_side':list(side),'basis_up':list(up),'scale':scale,'shared_normalization':'exact same Stand_full frame0 transform as marine_rifle','bounds_m':[[min(v[a] for v in arm_coords),max(v[a] for v in arm_coords)] for a in range(3)]}
(arm_out/'metadata.json').write_text(json.dumps(receipt,indent=2));print('ARMS_EXPORT',receipt)
