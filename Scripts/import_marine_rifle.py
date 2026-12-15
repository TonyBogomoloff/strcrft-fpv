"""Import the verified separate Marine rifle component as a static FPS mesh."""
import json
from pathlib import Path
import unreal
root=Path(__file__).resolve().parents[2]
source=root/'assets/converted/marine_rifle/marine_rifle.fbx'
receipt_path=root/'assets/unreal-rifle-import-receipt.json'
folder='/Game/Imported/SC2/MarineRifle'
name='MarineRifle'
receipt={'source':str(source),'success':False}
try:
    if not source.is_file(): raise RuntimeError('Verified rifle FBX missing')
    unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX 0')
    options=unreal.FbxImportUI()
    for key,value in {'automated_import_should_detect_type':False,'mesh_type_to_import':unreal.FBXImportType.FBXIT_STATIC_MESH,
                      'import_as_skeletal':False,'import_mesh':True,'import_animations':False,'import_materials':False,'import_textures':False}.items():
        options.set_editor_property(key,value)
    data=options.get_editor_property('static_mesh_import_data')
    for key,value in {'combine_meshes':True,'auto_generate_collision':False,'convert_scene':True,'convert_scene_unit':True,
                      'force_front_x_axis':False,'import_uniform_scale':1.0}.items():data.set_editor_property(key,value)
    task=unreal.AssetImportTask()
    for key,value in {'filename':str(source),'destination_path':folder,'destination_name':name,'automated':True,
                      'replace_existing':True,'replace_existing_settings':True,'save':True,'options':options,'factory':unreal.FbxFactory()}.items():task.set_editor_property(key,value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    meshes=[obj for obj in task.get_objects() if isinstance(obj,unreal.StaticMesh)]
    if len(meshes)!=1:raise RuntimeError('Expected exactly one newly imported StaticMesh')
    mesh=meshes[0]
    expected=folder+'/'+name+'.'+name
    if mesh.get_path_name()!=expected:raise RuntimeError('Unexpected imported rifle path '+mesh.get_path_name())
    material=unreal.load_asset('/Game/Imported/SC2/Marine/Materials/M_Body')
    if not material:raise RuntimeError('Marine original UV material missing; run import_sc2.py first')
    mesh.set_material(0,material)
    if not unreal.EditorAssetLibrary.save_asset(expected,only_if_is_dirty=False):raise RuntimeError('Could not save rifle mesh')
    receipt.update(success=True,asset=expected,material=material.get_path_name(),extraction_metadata=str(source.with_name('metadata.json')))
    unreal.log('SC2_RIFLE_IMPORT_COMPLETE '+expected)
except Exception as exc:
    receipt['error']=str(exc)
    raise
finally:
    receipt_path.write_text(json.dumps(receipt,indent=2)+'\n')
