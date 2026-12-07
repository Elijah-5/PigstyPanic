"""Preserve original hive UVs while shifting queen wax to a purple royal palette."""
import unreal
lib = unreal.EditorAssetLibrary
assets = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
texture = lib.load_asset('/Game/Pigsty/Models/13_beehive/Textures/Meshy_AI_Golden_Honey_Hive_20261205_texture')
if not texture: raise RuntimeError('Original hive base texture is missing')
for name, strength, glow in [('M_QueenWax', .48, .08), ('M_RoyalWax', .80, .17)]:
    path = '/Game/Pigsty/Materials/' + name
    mat = lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name, '/Game/Pigsty/Materials', unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    def node(kind, **props):
        n = mel.create_material_expression(mat, getattr(unreal, kind))
        for k, v in props.items(): n.set_editor_property(k, v)
        return n
    def link(a, b, pin='', output=''):
        if not mel.connect_material_expressions(a, output, b, pin): raise RuntimeError('Invalid royal wax connection')
    image = node('MaterialExpressionTextureSample', texture=texture)
    grey = node('MaterialExpressionDotProduct')
    weights = node('MaterialExpressionConstant3Vector', constant=unreal.LinearColor(.3, .59, .11, 1))
    link(image, grey, 'A', 'RGB')
    link(weights, grey, 'B')
    tint = node('MaterialExpressionConstant3Vector', constant=unreal.LinearColor(.23, .045, .42, 1) if name=='M_EmperorWax' else unreal.LinearColor(.46, .12, .74, 1))
    purple = node('MaterialExpressionMultiply')
    link(grey, purple, 'A'); link(tint, purple, 'B')
    mix = node('MaterialExpressionLinearInterpolate', const_alpha=strength)
    link(image, mix, 'A', 'RGB'); link(purple, mix, 'B')
    mel.connect_material_property(mix, '', unreal.MaterialProperty.MP_BASE_COLOR)
    light = node('MaterialExpressionMultiply', const_b=glow)
    link(purple, light, 'A')
    mel.connect_material_property(light, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rough = node('MaterialExpressionConstant', r=.65)
    mel.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mat)
    lib.save_loaded_asset(mat, False)
unreal.log('PIGSTY_ROYAL_WAX_READY: original UVs retained, queen and royal purple wax')
