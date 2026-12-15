"""Import the original Mar Sara panorama as a hemisphere sky material."""
from pathlib import Path
import unreal
root = Path(__file__).resolve().parents[2]
task = unreal.AssetImportTask()
for key,value in dict(filename=str(root/"assets/converted/terrain/marsaraskybox.png"), destination_path="/Game/Environment/Sky", destination_name="T_MarSaraSky", automated=True, save=True, replace_existing=True).items():
    task.set_editor_property(key,value)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
textures=[x for x in task.get_objects() if isinstance(x,unreal.Texture2D)]
if len(textures)!=1: raise RuntimeError("Sky texture import failed")
texture=textures[0]
texture.set_editor_property("srgb",True)
texture.set_editor_property("address_y",unreal.TextureAddress.TA_CLAMP)
unreal.EditorAssetLibrary.save_loaded_asset(texture)
path="/Game/Materials/M_SC2Sky"
material=unreal.load_asset(path)
if not material:
    material=unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_SC2Sky","/Game/Materials",unreal.Material,unreal.MaterialFactoryNew())
material.set_editor_property("two_sided",True)
material.set_editor_property("shading_model",unreal.MaterialShadingModel.MSM_UNLIT)
material.set_editor_property("is_sky",True)
lib=unreal.MaterialEditingLibrary
lib.delete_all_material_expressions(material)
sample=lib.create_material_expression(material,unreal.MaterialExpressionTextureSample,-400,0)
sample.set_editor_property("texture",texture)
sample.set_editor_property("sampler_type",unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
if not lib.connect_material_property(sample,"RGB",unreal.MaterialProperty.MP_EMISSIVE_COLOR): raise RuntimeError("Sky connection failed")
lib.recompile_material(material)
if not unreal.EditorAssetLibrary.save_loaded_asset(material): raise RuntimeError("Sky save failed")
print("SCPOV_SKY_IMPORT_SUCCESS")
