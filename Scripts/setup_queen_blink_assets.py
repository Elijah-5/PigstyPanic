"""Import the 32-triangle stinger and purple materials, retaining bee/crown UV detail."""
from pathlib import Path
import json
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
lib = unreal.EditorAssetLibrary
assets = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
dest = '/Game/Pigsty/Accessories/QueenStinger'
options = unreal.FbxImportUI()
options.automated_import_should_detect_type = False
options.import_as_skeletal = False
options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
options.import_materials = False
options.import_textures = False
options.import_animations = False
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.auto_generate_collision = False
task = unreal.AssetImportTask()
task.filename = str(root / 'SourceArt/Derived/BeeQueen/QueenStinger.fbx')
task.destination_path = dest
task.automated = True
task.replace_existing = True
task.save = True
task.options = options
assets.import_asset_tasks([task])
mesh = next((lib.load_asset(p) for p in task.imported_object_paths if isinstance(lib.load_asset(p), unreal.StaticMesh)), None)
if not mesh: raise RuntimeError('Queen stinger import failed')

def purple_material(name, texture=None, stinger=False):
    path = '/Game/Pigsty/Materials/' + name
    mat = lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name, '/Game/Pigsty/Materials', unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    def node(kind, **props):
        n = mel.create_material_expression(mat, getattr(unreal, kind))
        for k, v in props.items(): n.set_editor_property(k, v)
        return n
    def link(a, b, pin='', output=''):
        if not mel.connect_material_expressions(a, output, b, pin): raise RuntimeError(name + ': bad material connection ' + pin)
    if texture:
        sample = node('MaterialExpressionTextureSample', texture=texture)
        shade = node('MaterialExpressionDotProduct')
        weights = node('MaterialExpressionConstant3Vector', constant=unreal.LinearColor(.3, .59, .11, 1))
        link(sample, shade, 'A', 'RGB'); link(weights, shade, 'B')
    elif stinger:
        uv = node('MaterialExpressionTextureCoordinate')
        shade = node('MaterialExpressionComponentMask', r=False, g=True, b=False, a=False)
        link(uv, shade)
    else:
        shade = node('MaterialExpressionConstant', r=.65)
    dark = node('MaterialExpressionConstant3Vector', constant=unreal.LinearColor(.11, .008, .25, 1))
    light = node('MaterialExpressionConstant3Vector', constant=unreal.LinearColor(.64, .17, 1, 1))
    mix = node('MaterialExpressionLinearInterpolate')
    link(dark, mix, 'A'); link(light, mix, 'B'); link(shade, mix, 'Alpha')
    mel.connect_material_property(mix, '', unreal.MaterialProperty.MP_BASE_COLOR)
    glow = node('MaterialExpressionMultiply', const_b=.55 if stinger else .30)
    link(mix, glow, 'A')
    mel.connect_material_property(glow, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rough = node('MaterialExpressionConstant', r=.35 if stinger else .55)
    mel.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mat)
    lib.save_loaded_asset(mat, False)
    return mat

bee_texture = lib.load_asset('/Game/Pigsty/Models/14_bee/Textures/Meshy_AI_Sunny_Bumblejoy_20261205_texture')
crown_texture = lib.load_asset('/Game/Pigsty/Accessories/BeeCrown/Meshy_AI_Honeywing_Crown_20261205_texture')
if not bee_texture or not crown_texture: raise RuntimeError('Missing original bee / crown texture')
stinger = purple_material('M_QueenStinger', stinger=True)
purple_material('M_QueenEmpoweredBee', bee_texture)
purple_material('M_QueenEmpoweredCrown', crown_texture)
purple_material('M_QueenEmpoweredPlain')
for i in range(max(1, mesh.get_num_sections(0))): mesh.set_material(i, stinger)
lib.save_loaded_asset(mesh)
report = json.loads((root / 'Saved/Validation/queen_stinger_geometry.json').read_text())
report.update({'face_cover': 'Original crown only; no additional mask', 'asset': mesh.get_path_name(), 'empowered_materials': ['M_QueenEmpoweredBee', 'M_QueenEmpoweredCrown', 'M_QueenEmpoweredPlain'], 'original_bee_and_crown_uvs_retained': True})
echo_report = root / 'Saved/Validation/queen_echo_geometry.json'
if echo_report.exists(): report['echo'] = json.loads(echo_report.read_text())
(root / 'Saved/Validation/queen_blink_assets.json').write_text(json.dumps(report, indent=2) + '\n')
unreal.log('PIGSTY_QUEEN_BLINK_ASSETS_READY')
