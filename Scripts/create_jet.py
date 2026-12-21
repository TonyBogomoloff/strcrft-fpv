import unreal as u
L=u.MaterialEditingLibrary
path='/Game/Materials/M_Jet'
m=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Jet','/Game/Materials',u.Material,u.MaterialFactoryNew())
L.delete_all_material_expressions(m)
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided',True)
def node(t): return L.create_material_expression(m,t)
v=node(u.MaterialExpressionVertexColor)
mul=node(u.MaterialExpressionMultiply)
mul.set_editor_property('const_b',6.)
assert L.connect_material_expressions(v,'',mul,'A')
assert L.connect_material_property(mul,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert L.connect_material_property(v,'A',u.MaterialProperty.MP_OPACITY)
L.recompile_material(m)
assert u.EditorAssetLibrary.save_asset(path,only_if_is_dirty=False)
