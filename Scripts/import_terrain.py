"""Import verified SC2 terrain PNGs and create world-space ground/rock materials.

Manifest: {dirt|rock|sand: {diffuse: absolute PNG, normal: absolute PNG,
normal_encoding: rgb_tangent}}. No inferred normal swizzles or source names.
"""
import json
from datetime import datetime, timezone
from pathlib import Path
import unreal

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "assets/converted/terrain-manifest.json"
RECEIPT = ROOT / "assets/unreal-terrain-import-receipt.json"
DESTINATION = "/Game/Environment/Terrain"
LIB = unreal.EditorAssetLibrary
MAT = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def save(path):
    if not LIB.save_asset(path, only_if_is_dirty=False):
        raise RuntimeError("Failed to save " + path)


def texture(path, name, normal):
    task = unreal.AssetImportTask()
    for key, value in {"filename": str(path), "destination_path": DESTINATION,
                       "destination_name": name, "automated": True, "save": True,
                       "replace_existing": True, "replace_existing_settings": True}.items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    textures = [obj for obj in task.get_objects() if isinstance(obj, unreal.Texture2D)]
    if len(textures) != 1:
        raise RuntimeError("Could not import terrain texture " + str(path))
    result = textures[0]
    result.set_editor_property("srgb", not normal)
    result.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP
                               if normal else unreal.TextureCompressionSettings.TC_DEFAULT)
    result.set_editor_property("flip_green_channel", False)
    save(result.get_path_name())
    return result


def connect(source, target, target_input, output=""):
    if not MAT.connect_material_expressions(source, output, target, target_input):
        raise RuntimeError("Cannot connect terrain material input " + target_input)


def property_connection(source, prop, output=""):
    if not MAT.connect_material_property(source, output, prop):
        raise RuntimeError("Cannot connect terrain material property " + str(prop))


def build_material(name, textures, rock_textures=None):
    path = "/Game/Materials/" + name
    material = unreal.load_asset(path) if LIB.does_asset_exist(path) else None
    if material is None:
        material = TOOLS.create_asset(name, "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not isinstance(material, unreal.Material):
        raise RuntimeError("Could not create " + path)
    MAT.delete_all_material_expressions(material)
    position = MAT.create_material_expression(material, unreal.MaterialExpressionWorldPosition, -1000, 0)
    xy = MAT.create_material_expression(material, unreal.MaterialExpressionComponentMask, -800, 0)
    for channel, enabled in (("r", True), ("g", True), ("b", False), ("a", False)):
        xy.set_editor_property(channel, enabled)
    connect(position, xy, "Input")
    uv = MAT.create_material_expression(material, unreal.MaterialExpressionDivide, -600, 0)
    uv.set_editor_property("const_b", 600.0)
    connect(xy, uv, "A")
    for index, (role, prop) in enumerate((("diffuse", unreal.MaterialProperty.MP_BASE_COLOR),
                                        ("normal", unreal.MaterialProperty.MP_NORMAL))):
        if role not in textures:
            continue
        sample = MAT.create_material_expression(material, unreal.MaterialExpressionTextureSample, -350, index * 250)
        sample.set_editor_property("texture", textures[role])
        sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
                                   if role == "normal" else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        connect(uv, sample, "UVs")
        if role == "diffuse" and rock_textures is not None:
            rock = MAT.create_material_expression(material, unreal.MaterialExpressionTextureSample, -350, -300)
            rock.set_editor_property("texture", rock_textures["diffuse"])
            rock.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
            connect(uv, rock, "UVs")
            vertex_color = MAT.create_material_expression(material, unreal.MaterialExpressionVertexColor, -350, -500)
            blend = MAT.create_material_expression(material, unreal.MaterialExpressionLinearInterpolate, -100, 0)
            connect(sample, blend, "A", "RGB")
            connect(rock, blend, "B", "RGB")
            connect(vertex_color, blend, "Alpha", "R")
            property_connection(blend, prop)
        else:
            property_connection(sample, prop, "RGB")
    roughness = MAT.create_material_expression(material, unreal.MaterialExpressionConstant, -350, 600)
    roughness.set_editor_property("r", 0.9)
    property_connection(roughness, unreal.MaterialProperty.MP_ROUGHNESS)
    MAT.recompile_material(material)
    save(path)
    return path


def main():
    receipt = {"started_at": datetime.now(timezone.utc).isoformat(), "textures": {},
               "materials": {}, "warnings": [], "success": False, "world_uv_scale_cm": 600,
               "slope_blend": "vertex_color_red", "normal_source": "dirt", "visual_verified": False}
    try:
        manifest = json.loads(MANIFEST.read_text())
        imported = {}
        for kind in ("dirt", "rock", "sand"):
            maps = manifest.get(kind, {})
            info = {}
            receipt["textures"][kind] = info
            imported[kind] = {}
            diffuse = maps.get("diffuse")
            if not diffuse or not Path(diffuse).is_file():
                if kind in ("dirt", "rock"):
                    raise RuntimeError("Required " + kind + " diffuse PNG missing")
                receipt["warnings"].append("Optional sand diffuse PNG missing")
                continue
            for role in ("diffuse", "normal"):
                source = maps.get(role)
                if not source or not Path(source).is_file():
                    if role == "normal":
                        receipt["warnings"].append(kind + ": optional normal PNG missing")
                    continue
                if role == "normal" and maps.get("normal_encoding") != "rgb_tangent":
                    receipt["warnings"].append(kind + ": skipped unverified normal encoding")
                    continue
                result = texture(source, "T_" + kind.capitalize() + "_" + role.capitalize(), role == "normal")
                imported[kind][role] = result
                info[role] = {"source": source, "asset": result.get_path_name()}
        receipt["materials"]["terrain"] = build_material("M_Terrain", imported["dirt"], imported["rock"])
        receipt["materials"]["rock"] = build_material("M_Rock", imported["rock"])
        if "skybox" in manifest:
            receipt["skybox_reference"] = manifest["skybox"]
        receipt["success"] = True
    except Exception as exc:
        receipt["error"] = str(exc)
        raise
    finally:
        receipt["finished_at"] = datetime.now(timezone.utc).isoformat()
        RECEIPT.parent.mkdir(parents=True, exist_ok=True)
        temporary = RECEIPT.with_suffix(".json.tmp")
        temporary.write_text(json.dumps(receipt, ensure_ascii=False, indent=2) + "\n")
        temporary.replace(RECEIPT)
        for warning in receipt["warnings"]:
            unreal.log_warning("SC2_TERRAIN " + warning)
    unreal.log("SC2_TERRAIN_IMPORT_COMPLETE " + str(RECEIPT))


if __name__ == "__main__":
    main()
