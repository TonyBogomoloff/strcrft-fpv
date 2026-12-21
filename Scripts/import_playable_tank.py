"""Import the authored hull/turret split and original UV textures. No licensed data in Git."""
import json
from pathlib import Path
import unreal
root=Path(__file__).resolve().parents[2]
source=root/'assets/converted/playable_tank'
folder='/Game/Imported/SC2/PlayableTank'
tools=unreal.AssetToolsHelpers.get_asset_tools(); lib=unreal.EditorAssetLibrary; ml=unreal.MaterialEditingLibrary
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
matpath=folder+'/M_Tank'
mat=unreal.load_asset(matpath) if lib.does_asset_exist(matpath) else tools.create_asset('M_Tank',folder,unreal.Material,unreal.MaterialFactoryNew())
ml.delete_all_material_expressions(mat)
for i,role in enumerate(['diffuse','emissive']):
 task=unreal.AssetImportTask()
 for k,v in dict(filename=str(source/(role+'.png')),destination_path=folder,destination_name='T_Tank_'+role,automated=True,replace_existing=True,save=True).items():task.set_editor_property(k,v)
 tools.import_asset_tasks([task])
 texture=next(o for o in task.get_objects() if isinstance(o,unreal.Texture2D))
 node=ml.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-350,i*230)
 node.set_editor_property('texture',texture)
 assert ml.connect_material_property(node,'RGB',unreal.MaterialProperty.MP_BASE_COLOR if role=='diffuse' else unreal.MaterialProperty.MP_EMISSIVE_COLOR)
rough=ml.create_material_expression(mat,unreal.MaterialExpressionConstant,-200,500);rough.set_editor_property('r',.65)
ml.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS);ml.recompile_material(mat);assert lib.save_asset(matpath,only_if_is_dirty=False)
treadpath=folder+'/M_Treads'
tread=unreal.load_asset(treadpath) if lib.does_asset_exist(treadpath) else tools.create_asset('M_Treads',folder,unreal.Material,unreal.MaterialFactoryNew())
ml.delete_all_material_expressions(tread)
task=unreal.AssetImportTask()
for k,v in dict(filename=str(source/'treads.png'),destination_path=folder,destination_name='T_Treads',automated=True,replace_existing=True,save=True).items(): task.set_editor_property(k,v)
tools.import_asset_tasks([task]); tex=next(o for o in task.get_objects() if isinstance(o,unreal.Texture2D))
node=ml.create_material_expression(tread,unreal.MaterialExpressionTextureSample,-350,0);node.set_editor_property('texture',tex)
ml.connect_material_property(node,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
rough=ml.create_material_expression(tread,unreal.MaterialExpressionConstant,-200,300);rough.set_editor_property('r',.85)
ml.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS);ml.recompile_material(tread);assert lib.save_asset(treadpath,only_if_is_dirty=False)
receipt=json.loads((source/'metadata.json').read_text());receipt['assets']=[]
for name in ['TankHull','TankTurret']:
 options=unreal.FbxImportUI()
 for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH,import_as_skeletal=False,import_mesh=True,import_animations=False,import_materials=False,import_textures=False).items(): options.set_editor_property(k,v)
 data=options.get_editor_property('static_mesh_import_data')
 for k,v in dict(combine_meshes=True,auto_generate_collision=False,convert_scene=True,convert_scene_unit=True,force_front_x_axis=False,import_uniform_scale=1.).items():data.set_editor_property(k,v)
 task=unreal.AssetImportTask()
 for k,v in dict(filename=str(source/(name+'.fbx')),destination_path=folder,destination_name=name,automated=True,replace_existing=True,replace_existing_settings=True,save=True,options=options,factory=unreal.FbxFactory()).items(): task.set_editor_property(k,v)
 tools.import_asset_tasks([task]); meshes=[o for o in task.get_objects() if isinstance(o,unreal.StaticMesh)];assert len(meshes)==1
 mesh=meshes[0]
 for index,slot in enumerate(mesh.get_editor_property('static_materials')):
  label=str(slot.get_editor_property('material_slot_name'))
  mesh.set_material(index,tread if 'Treads' in label else mat)
 assert lib.save_asset(mesh.get_path_name(),only_if_is_dirty=False)
 receipt['assets'].append(mesh.get_path_name())
receipt['success']=True
(root/'assets/playable-tank-import-receipt.json').write_text(json.dumps(receipt,indent=2))
unreal.log('PLAYABLE_TANK_IMPORT_OK '+str(receipt['assets']))
