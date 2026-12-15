"""Run inside Unreal Editor Python; imports the named SC2 FBX files.

Use the legacy FBX factory so FbxImportUI options and destination_name apply.
Set SC2_IMPORT_UNITS=bunker or a comma-separated subset to merge a scoped retry.
Runtime soft-loaded assets must also be included in the project's cook settings.
"""
import hashlib
import json
import os
import re
from datetime import datetime, timezone
from pathlib import Path

import unreal

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "assets" / "converted"
RECEIPT = ROOT / "assets" / "unreal-import-receipt.json"
UNITS = ("zergling", "marine", "medivac", "hydralisk", "ultralisk", "firebat", "bunker", "barracks", "supplydepot")
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
LIBRARY = unreal.EditorAssetLibrary
MATERIALS = unreal.MaterialEditingLibrary
MANIFEST = SOURCE / "textures-manifest.json"


def require_save(path):
    if not LIBRARY.save_asset(path, only_if_is_dirty=False):
        raise RuntimeError("Could not save asset: " + path)


def warning(entry, message):
    entry.setdefault("warnings", []).append(message)
    unreal.log_warning("SC2_IMPORT " + message)


def import_texture(path, folder, role):
    source = Path(path)
    if not source.is_file():
        return None
    name = "T_" + re.sub(r"[^A-Za-z0-9_]", "_", source.stem) + "_" + role
    task = unreal.AssetImportTask()
    for key, value in {
        "filename": str(source), "destination_path": folder, "destination_name": name,
        "automated": True, "replace_existing": True, "replace_existing_settings": True,
        "save": True,
    }.items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    results = [obj for obj in task.get_objects() if isinstance(obj, unreal.Texture2D)]
    if len(results) != 1:
        raise RuntimeError("PNG import failed: " + str(source))
    texture = results[0]
    texture.set_editor_property("srgb", role != "normal")
    texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP
                                if role == "normal" else unreal.TextureCompressionSettings.TC_DEFAULT)
    require_save(texture.get_path_name())
    return texture


def create_body_material(unit, label, maps, folder, entry):
    safe_label = re.sub(r"[^A-Za-z0-9_]", "_", label)
    material_path = folder + "/Materials/M_" + safe_label
    material = unreal.load_asset(material_path) if LIBRARY.does_asset_exist(material_path) else None
    if material is None:
        material = TOOLS.create_asset("M_" + safe_label, folder + "/Materials", unreal.Material,
                                      unreal.MaterialFactoryNew())
    if not isinstance(material, unreal.Material):
        raise RuntimeError("Cannot create material: " + material_path)
    MATERIALS.delete_all_material_expressions(material)
    MATERIALS.set_base_material_usage(material, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH, True)
    info = {"path": material_path, "textures": {}, "status": "textured"}
    diffuse = maps.get("diffuse")
    if not diffuse or not Path(diffuse).is_file():
        warning(entry, unit + "/" + label + ": diffuse PNG missing, using prototype tint")
        info["status"] = "fallback_tint_missing_diffuse"
        color = MATERIALS.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -300, 0)
        tint = (.26, .055, .31) if unit in ("zergling", "hydralisk", "ultralisk") else (.10, .22, .29)
        color.set_editor_property("constant", unreal.LinearColor(*tint, 1.0))
        if not MATERIALS.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR):
            raise RuntimeError("Cannot connect fallback color")
    else:
        roles = (("diffuse", unreal.MaterialProperty.MP_BASE_COLOR),
                 ("emissive", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
                 ("normal", unreal.MaterialProperty.MP_NORMAL))
        for index, (role, prop) in enumerate(roles):
            path = maps.get(role)
            if not path:
                continue
            if role == "normal" and maps.get("normal_encoding") != "rgb_tangent":
                warning(entry, unit + "/" + label + ": optional normal skipped; packing not verified")
                info["textures"][role] = {"source": path, "status": "skipped_unverified_encoding"}
                continue
            texture = import_texture(path, folder + "/Textures", role)
            if not texture:
                warning(entry, unit + "/" + label + ": optional " + role + " PNG missing")
                info["textures"][role] = {"source": path, "status": "missing"}
                continue
            expression = MATERIALS.create_material_expression(material, unreal.MaterialExpressionTextureSample,
                                                              -450, index * 240)
            expression.set_editor_property("texture", texture)
            expression.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
                                           if role == "normal" else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
            if not MATERIALS.connect_material_property(expression, "RGB", prop):
                raise RuntimeError("Cannot connect " + role + " texture")
            info["textures"][role] = {"source": path, "path": texture.get_path_name(), "status": "connected"}
    roughness = MATERIALS.create_material_expression(material, unreal.MaterialExpressionConstant, -250, 800)
    roughness.set_editor_property("r", 0.65)
    if not MATERIALS.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS):
        raise RuntimeError("Cannot connect roughness")
    MATERIALS.recompile_material(material)
    require_save(material_path)
    entry.setdefault("materials", []).append(info)
    return material


def assign_materials(unit, mesh, folder, entry):
    if MANIFEST.is_file():
        manifest = json.loads(MANIFEST.read_text())
    else:
        manifest = {}
        warning(entry, "Texture manifest missing: " + str(MANIFEST))
    maps = manifest.get(unit, {})
    body = create_body_material(unit, "Body", maps, folder, entry)
    slots = list(mesh.get_editor_property("materials"))
    if not slots:
        raise RuntimeError("Imported skeletal mesh has no material slots")
    # Current manifest has one body texture set per unit; optional per-name overrides are supported.
    overrides = maps.get("materials", {})
    assignment = []
    for index, slot in enumerate(slots):
        slot_name = str(slot.get_editor_property("material_slot_name"))
        imported_name = str(slot.get_editor_property("imported_material_slot_name"))
        override = overrides.get(slot_name, overrides.get(imported_name))
        material = create_body_material(unit, slot_name, override, folder, entry) if override else body
        slot.set_editor_property("material_interface", material)
        slots[index] = slot
        assignment.append({"index": index, "name": slot_name, "imported_name": imported_name,
                           "material": material.get_path_name(), "mapping": "named" if override else "body"})
    mesh.set_editor_property("materials", slots)
    require_save(mesh.get_path_name())
    entry["material_slots"] = assignment
    entry["material_graph_verified"] = False  # Compilation/visual verification happens in the real editor run.


def canonical_animation(folder, label, imported):
    suffix = "_armature_" + label.lower() + "_full"
    matches = [obj for obj in imported if isinstance(obj, unreal.AnimSequence)
               and obj.get_name().lower().endswith(suffix)]
    if len(matches) > 1:
        raise RuntimeError("Ambiguous " + label + " sequence: " + str([x.get_path_name() for x in matches]))
    if not matches:
        return {"status": "not_present_in_import"}
    source = matches[0]
    target = folder + "/" + label
    target_object = target + "." + label
    if source.get_path_name() != target_object:
        # Replacement is restricted to canonical aliases inside this unit's import folder.
        if LIBRARY.does_asset_exist(target) and not LIBRARY.delete_asset(target):
            raise RuntimeError("Could not replace canonical animation: " + target)
        result = LIBRARY.duplicate_asset(source.get_path_name(), target)
        if not result or not isinstance(result, unreal.AnimSequence):
            raise RuntimeError("Could not duplicate animation: " + target)
    require_save(target)
    return {"status": "saved", "path": target_object, "source": source.get_path_name()}


def import_unit(unit, entry):
    filename = SOURCE / unit / (unit + ".fbx")
    entry["source"] = str(filename)
    if not filename.is_file():
        entry["status"] = "skipped_missing_source"
        unreal.log_warning("SC2_IMPORT missing source: " + str(filename))
        return
    if filename.stat().st_size == 0:
        raise RuntimeError("Empty source FBX: " + str(filename))
    entry["bytes"] = filename.stat().st_size
    entry["sha256"] = hashlib.sha256(filename.read_bytes()).hexdigest()
    name = {"supplydepot": "SupplyDepot"}.get(unit, unit.capitalize())
    folder = "/Game/Imported/SC2/" + name
    entry["destination"] = folder + "/" + name + "." + name

    options = unreal.FbxImportUI()
    for key, value in {
        "automated_import_should_detect_type": False,
        "mesh_type_to_import": unreal.FBXImportType.FBXIT_SKELETAL_MESH,
        "import_as_skeletal": True,
        "import_mesh": True,
        "import_animations": True,
        "import_materials": False,
        "import_textures": False,
        "create_physics_asset": False,
    }.items():
        options.set_editor_property(key, value)
    for data_name in ("skeletal_mesh_import_data", "anim_sequence_import_data"):
        data = options.get_editor_property(data_name)
        data.set_editor_property("convert_scene", True)
        data.set_editor_property("convert_scene_unit", True)
        data.set_editor_property("force_front_x_axis", False)
        data.set_editor_property("import_uniform_scale", 1.0)

    task = unreal.AssetImportTask()
    for key, value in {
        "filename": str(filename), "destination_path": folder, "destination_name": name,
        "automated": True, "replace_existing": True, "replace_existing_settings": True,
        "save": True, "options": options, "factory": unreal.FbxFactory(),
    }.items():
        task.set_editor_property(key, value)
    TOOLS.import_asset_tasks([task])
    imported = list(task.get_objects())
    # Some editor versions populate paths rather than returning all result objects.
    objects = {obj.get_path_name(): obj for obj in imported if obj}
    for path in task.get_editor_property("imported_object_paths"):
        obj = unreal.load_asset(path)
        if obj:
            objects[obj.get_path_name()] = obj
    # Legacy FbxFactory registers animations/skeletons in their packages but does not
    # include them in AdditionalImportedObjects. Enumerate only this unit folder,
    # then explicitly save those dependencies so a commandlet exit retains them.
    for path in LIBRARY.list_assets(folder, recursive=False, include_folder=False):
        obj = unreal.load_asset(path)
        if isinstance(obj, (unreal.AnimSequence, unreal.Skeleton)):
            objects[obj.get_path_name()] = obj
            require_save(obj.get_path_name())
    imported = list(objects.values())
    animation_count = sum(isinstance(obj, unreal.AnimSequence) for obj in imported)
    entry["animation_count"] = animation_count
    if not animation_count:
        raise RuntimeError("FBX imported no animation sequences for " + unit)
    entry["imported_assets"] = [{"path": obj.get_path_name(), "class": obj.get_class().get_name()}
                                for obj in imported]
    meshes = [obj for obj in imported if isinstance(obj, unreal.SkeletalMesh)]
    if len(meshes) != 1:
        raise RuntimeError("Expected one imported skeletal mesh, got " + str(len(meshes)))
    mesh = meshes[0]
    if mesh.get_path_name() != entry["destination"]:
        target = folder + "/" + name
        if LIBRARY.does_asset_exist(target):
            raise RuntimeError("Importer returned unexpected mesh name and canonical path is occupied: " + target)
        if not LIBRARY.rename_asset(mesh.get_path_name(), target):
            raise RuntimeError("Failed to normalize skeletal mesh name")
    loaded = unreal.load_asset(entry["destination"])
    if not isinstance(loaded, unreal.SkeletalMesh):
        raise RuntimeError("Canonical skeletal mesh cannot be loaded")
    require_save(entry["destination"])
    entry["canonical_animations"] = {
        label: canonical_animation(folder, label, imported) for label in ("Walk", "Attack", "Stand")
    }
    assign_materials(unit, loaded, folder, entry)
    entry["status"] = "imported_with_warnings" if entry.get("warnings") else "imported"
    unreal.log("SC2_IMPORT imported " + unit + ": " + entry["destination"])


def main():
    # UE 5.5+ can route FBX through Interchange, which ignores destination_name/FbxImportUI.
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    requested = os.environ.get("SC2_IMPORT_UNITS", "").strip()
    selected = tuple(x.strip().lower() for x in requested.split(",") if x.strip()) if requested else UNITS
    if not selected or len(set(selected)) != len(selected) or any(x not in UNITS for x in selected):
        raise ValueError("SC2_IMPORT_UNITS must contain distinct known unit names")
    receipt = json.loads(RECEIPT.read_text()) if requested and RECEIPT.is_file() else {"units": {}}
    receipt["started_at"] = datetime.now(timezone.utc).isoformat()
    receipt["selected_units"] = list(selected)
    receipt["errors"] = []
    try:
        for unit in selected:
            entry = {}
            receipt["units"][unit] = entry
            try:
                import_unit(unit, entry)
            except Exception as exc:
                entry["status"] = "failed"
                entry["error"] = str(exc)
                receipt["errors"].append(unit + ": " + str(exc))
                unreal.log_error("SC2_IMPORT " + unit + ": " + str(exc))
    finally:
        receipt["finished_at"] = datetime.now(timezone.utc).isoformat()
        receipt["errors"] = [unit + ": " + row.get("error", "not imported")
                             for unit in UNITS
                             for row in [receipt["units"].get(unit, {})]
                             if row.get("status") not in ("imported", "imported_with_warnings")]
        receipt["success"] = not receipt["errors"]
        receipt["complete_without_warnings"] = receipt["success"] and all(
            row.get("status") == "imported" for row in receipt["units"].values())
        RECEIPT.parent.mkdir(parents=True, exist_ok=True)
        temporary = RECEIPT.with_suffix(".json.tmp")
        temporary.write_text(json.dumps(receipt, ensure_ascii=False, indent=2) + "\n")
        temporary.replace(RECEIPT)
    if receipt["errors"]:
        raise RuntimeError("SC2 import failed; see " + str(RECEIPT))
    marker = "SC2_IMPORT_COMPLETE" if receipt["complete_without_warnings"] else "SC2_IMPORT_COMPLETE_WITH_WARNINGS"
    unreal.log(marker + " " + str(RECEIPT))


if __name__ == "__main__":
    main()
