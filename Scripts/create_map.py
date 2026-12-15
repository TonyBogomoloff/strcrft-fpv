import unreal
material_path = "/Game/Materials/M_Prototype"
if not unreal.EditorAssetLibrary.does_asset_exist(material_path):
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_Prototype", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Could not create prototype material")
    lib = unreal.MaterialEditingLibrary
    tint = lib.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -500, 0)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(0.25, 0.3, 0.35, 1))
    glow = lib.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -500, 220)
    glow.set_editor_property("parameter_name", "Glow")
    glow.set_editor_property("default_value", 0.0)
    multiply = lib.create_material_expression(material, unreal.MaterialExpressionMultiply, -250, 150)
    lib.connect_material_expressions(tint, "", multiply, "A")
    lib.connect_material_expressions(glow, "", multiply, "B")
    lib.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(multiply, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    roughness = lib.create_material_expression(material, unreal.MaterialExpressionConstant, -250, 300)
    roughness.set_editor_property("r", 0.8)
    lib.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
path = "/Game/Maps/Outpost"
subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not unreal.EditorAssetLibrary.does_asset_exist(path):
    if not subsystem.new_level(path):
        raise RuntimeError("Could not create Outpost level")
else:
    subsystem.load_level(path)
world = unreal.EditorLevelLibrary.get_editor_world()
starts = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.PlayerStart)
if not starts:
    unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0,0,120), unreal.Rotator(0,0,0))
subsystem.save_current_level()
unreal.log("SCPOV_MAP_READY " + path)
