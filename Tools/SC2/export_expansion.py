"""Export original base expansion assets and composed, bounded gameplay clips."""
import sys,json,re
from pathlib import Path
import bpy
R=Path('/mnt/avalanche_old/starcraft-pov');A=R/'assets'
sys.path.insert(0,str(R/'tools'))
import m3studio
m3studio.register()
catalog=json.loads((A/'all-animation-manifest.json').read_text());report={}
for unit in ('commandcenter','factory','engineeringbay','roach','baneling'):
 bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
 for a in list(bpy.data.actions):bpy.data.actions.remove(a)
 source=next((A/'library').rglob(unit+'.m3'))
 getattr(bpy.ops.m3,'import')(filepath=str(source),get_rig=True,get_anims=True,get_mesh=True,get_effects=False)
 rig=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
 for track in rig.animation_data.nla_tracks:track.mute=True
 refs={m.bl_handle:m for m in rig.m3_materialrefs};layers={m.bl_handle:m for m in rig.m3_materiallayers};mats={}
 for o in list(bpy.context.scene.objects):
  if o.type!='MESH':continue
  if not o.m3_mesh_export:bpy.data.objects.remove(o,do_unlink=True);continue
  ref=refs[o.m3_mesh_batches[0].material.handle];mat=next(x for x in getattr(rig,ref.mat_type) if x.bl_handle==ref.mat_handle)
  maps={}
  for role,key in (('diffuse','diff'),('emissive','emis1')):
   layer=layers.get(getattr(mat,'layer_'+key,''))
   if layer and layer.color_bitmap:maps[role]=layer.color_bitmap
  if ref.mat_type!='m3_materials_standard' or mat.blend_mode!='OPAQUE' or not maps.get('diffuse'):
   bpy.data.objects.remove(o,do_unlink=True);continue
  slot='SC2_'+re.sub('[^A-Za-z0-9_]','_',ref.name);mats[slot]=maps
  o.data.materials.clear();o.data.materials.append(bpy.data.materials.get(slot) or bpy.data.materials.new(slot))
 defaults=bpy.data.actions['Armature_DEFAULTS'];composed={}
 for label in ('Stand','Walk','Attack','Unburrow','Fidget'):
  base=bpy.data.actions.get('Armature_'+label+'_full')
  if not base:continue
  action=base.copy();keys={(f.data_path,f.array_index) for f in action.fcurves}
  for src in [a for a in bpy.data.actions if a!=base and a!=action and a.name.startswith('Armature_'+label+'_')]+[defaults]:
   for f in src.fcurves:
    if not f.data_path.startswith('pose.bones[') or (f.data_path,f.array_index) in keys:continue
    nf=action.fcurves.new(f.data_path,index=f.array_index);keys.add((f.data_path,f.array_index))
    if src==defaults:nf.keyframe_points.insert(0,f.evaluate(0)).interpolation='CONSTANT'
    else:
     for p in f.keyframe_points:
      q=nf.keyframe_points.insert(p.co.x,p.co.y);q.interpolation=p.interpolation
  composed[label]=action
 rig.animation_data.action=defaults;bpy.context.scene.frame_set(0)
 bpy.context.view_layer.objects.active=rig;bpy.ops.object.mode_set(mode='EDIT')
 roots=[b for b in rig.data.edit_bones if b.parent is None];rt=rig.data.edit_bones.new('SC2Root');rt.head=(0,0,0);rt.tail=(0,1,0)
 for b in roots:b.parent=rt;b.use_connect=False
 bpy.ops.object.mode_set(mode='OBJECT');rig.name=unit+'_Rig';rig.data.name=unit+'_Skeleton'
 for a in list(bpy.data.actions):
  if a not in composed.values():bpy.data.actions.remove(a)
 for label,a in composed.items():a.name='Armature_'+label+'_full'
 out=A/'converted'/unit;out.mkdir(parents=True,exist_ok=True)
 rig.animation_data.action=composed['Stand'];bpy.context.scene.frame_set(0)
 bpy.ops.wm.save_as_mainfile(filepath=str(out/(unit+'.blend')))
 bpy.ops.export_scene.fbx(filepath=str(out/(unit+'.fbx')),object_types={'ARMATURE','MESH'},add_leaf_bones=False,armature_nodetype='NULL',bake_anim=True,bake_anim_use_all_actions=True,bake_anim_use_nla_strips=False,axis_forward='-Y',axis_up='Z')
 report[unit]={'source':str(source),'materials':mats,'clips':{}}
 entry=next((x for x in catalog if x['name']==unit and x['source_kind']=='base'),None)
 for label,a in composed.items():
  rig.animation_data.action=a
  seq=next((s for s in entry['sequences'] if s['name']==label),None) if entry else None
  start,end=([round(seq['start_ms']*.03),round(seq['end_ms']*.03)] if seq else [0,max(1,round(a.frame_range[1]))])
  scene=bpy.context.scene;scene.frame_start=start;scene.frame_end=end;scene.frame_set(start)
  path=out/(label+'.fbx')
  bpy.ops.export_scene.fbx(filepath=str(path),object_types={'ARMATURE'},add_leaf_bones=False,armature_nodetype='NULL',bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,axis_forward='-Y',axis_up='Z')
  report[unit]['clips'][label]={'fbx':str(path),'duration':(end-start)/30.}
 (A/'converted/expansion-source.json').write_text(json.dumps(report,indent=2));print('EXPANSION_EXPORT',unit,flush=True)
