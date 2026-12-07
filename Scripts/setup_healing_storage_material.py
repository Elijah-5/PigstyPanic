"""Create one shared translucent grey material for empty healing bottles."""
import unreal

lib = unreal.EditorAssetLibrary
path = '/Game/Pigsty/Materials/M_HealingBottleEmpty'
mat = lib.load_asset(path) if lib.does_asset_exist(path) else None
if not mat:
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_HealingBottleEmpty', '/Game/Pigsty/Materials', unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('two_sided', True)
mat.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE)
mel = unreal.MaterialEditingLibrary
mel.delete_all_material_expressions(mat)
color = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector)
color.constant = unreal.LinearColor(.42, .49, .47, 1)
mel.connect_material_property(color, '', unreal.MaterialProperty.MP_BASE_COLOR)
opacity = mel.create_material_expression(mat, unreal.MaterialExpressionConstant)
opacity.r = .42
mel.connect_material_property(opacity, '', unreal.MaterialProperty.MP_OPACITY)
rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant)
rough.r = .75
mel.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(mat)
lib.save_loaded_asset(mat)
unreal.log('PIGSTY_HEALING_STORAGE_MATERIAL_READY')
