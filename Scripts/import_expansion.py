"""Scoped expansion import; validates skeletons and authored clip durations."""
import unreal,runpy,json
from pathlib import Path
R=Path('/mnt/avalanche_old/starcraft-pov');A=R/'assets/converted'
h=runpy.run_path(str(R/'project/Scripts/import_sc2.py'));h['assign_materials'].__globals__['MANIFEST']=A/'expansion-textures.json'
L=unreal.EditorAssetLibrary;T=unreal.AssetToolsHelpers.get_asset_tools();receipt={}
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
for key,data in json.loads((A/'expansion-source.json').read_text()).items():
 entry={};h['import_unit'](key,entry);name=key.capitalize();folder='/Game/Imported/SC2/'+name
 mesh=unreal.load_asset(folder+'/'+name);skeleton=mesh.get_editor_property('skeleton');assert skeleton
 opt=unreal.FbxImportUI()
 for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION,import_mesh=False,import_animations=True,skeleton=skeleton,import_materials=False,import_textures=False).items():opt.set_editor_property(k,v)
 for k,v in dict(convert_scene=True,convert_scene_unit=True,force_front_x_axis=False,import_uniform_scale=1.).items():opt.get_editor_property('anim_sequence_import_data').set_editor_property(k,v)
 for label,info in data['clips'].items():
  task=unreal.AssetImportTask()
  for k,v in dict(filename=info['fbx'],destination_path=folder+'/GameplaySources',destination_name=label+'Source',automated=True,replace_existing=True,save=True,options=opt,factory=unreal.FbxFactory()).items():task.set_editor_property(k,v)
  T.import_asset_tasks([task]);found=[x for x in task.get_objects() if isinstance(x,unreal.AnimSequence)];assert len(found)==1
  src=found[0];assert src.get_editor_property('skeleton')==skeleton
  assert abs(src.get_play_length()-info['duration'])<.04,(key,label,src.get_play_length(),info['duration'])
  target=folder+'/'+label
  if L.does_asset_exist(target):L.delete_asset(target)
  obj=L.duplicate_asset(src.get_path_name(),target);h['require_save'](target);h['require_save'](src.get_path_name())
 entry['validated_clips']=data['clips'];receipt[key]=entry
(R/'assets/expansion-import-receipt.json').write_text(json.dumps(receipt,indent=2));unreal.log_warning('SCPOV_EXPANSION_ASSETS_PASS')
