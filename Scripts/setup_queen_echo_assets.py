"""Import a 240-triangle body proxy and one pause-aware GPU-fading instanced material."""
from pathlib import Path
import json
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
lib = unreal.EditorAssetLibrary
assets = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
options = unreal.FbxImportUI()
options.automated_import_should_detect_type = False
options.import_as_skeletal = False
options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
options.import_materials = options.import_textures = options.import_animations = False
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.auto_generate_collision = False
task = unreal.AssetImportTask()
task.filename = str(root / 'SourceArt/Derived/BeeQueen/QueenBodyEcho.fbx')
task.destination_path = '/Game/Pigsty/Accessories/QueenStinger'
task.automated = task.replace_existing = task.save = True
task.options = options
assets.import_asset_tasks([task])
mesh = next((lib.load_asset(p) for p in task.imported_object_paths if isinstance(lib.load_asset(p), unreal.StaticMesh)), None)
if not mesh: raise RuntimeError('Missing queen body proxy')
name = 'M_QueenEcho'
path = '/Game/Pigsty/FX/' + name
mat = lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name, '/Game/Pigsty/FX', unreal.Material, unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(mat)
mat.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property('two_sided', False)
mel.set_material_usage(mat, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
def node(kind, **props):
    n = mel.create_material_expression(mat, getattr(unreal, kind))
    for k, v in props.items(): n.set_editor_property(k, v)
    return n
def link(a, b, pin=''):
    if not mel.connect_material_expressions(a, '', b, pin): raise RuntimeError('Echo material connection failed: '+pin)
birth = node('MaterialExpressionPerInstanceCustomData', data_index=0, const_default_value=0)
strength = node('MaterialExpressionPerInstanceCustomData', data_index=1, const_default_value=0)
time = node('MaterialExpressionTime', ignore_pause=False)
age = node('MaterialExpressionSubtract');link(time, age, 'A');link(birth, age, 'B')
progress = node('MaterialExpressionDivide', const_b=.34);link(age, progress, 'A')
clamp = node('MaterialExpressionSaturate');link(progress, clamp)
fade = node('MaterialExpressionOneMinus');link(clamp, fade)
opacity = node('MaterialExpressionMultiply');link(fade, opacity, 'A');link(strength, opacity, 'B')
interpolated = node('MaterialExpressionVertexInterpolator');link(opacity, interpolated)
mel.connect_material_property(interpolated, '', unreal.MaterialProperty.MP_OPACITY)
tint = node('MaterialExpressionConstant3Vector', constant=unreal.LinearColor(.055, .003, .11, 1))
mel.connect_material_property(tint, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(mat)
lib.save_loaded_asset(mat, False)
mesh.set_material(0, mat)
lib.save_loaded_asset(mesh, False)
report = json.loads((root / 'Saved/Validation/queen_stinger_geometry.json').read_text())
report.update({'asset': '/Game/Pigsty/Accessories/QueenStinger/QueenStinger.QueenStinger', 'empowered_materials': ['M_QueenEmpoweredBee', 'M_QueenEmpoweredCrown', 'M_QueenEmpoweredPlain'], 'original_bee_and_crown_uvs_retained': True, 'face_cover': 'Original crown only; no additional mask', 'echo': json.loads((root / 'Saved/Validation/queen_echo_geometry.json').read_text())})
(root / 'Saved/Validation/queen_blink_assets.json').write_text(json.dumps(report, indent=2)+'\n')
unreal.log('PIGSTY_QUEEN_ECHO_ASSETS_READY')
