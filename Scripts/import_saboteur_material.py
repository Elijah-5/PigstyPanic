"""Import the repaired saboteur as a staged art asset, without changing enemies."""
from pathlib import Path
import json
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
source = root/'SourceArt/Incoming/18_saboteur'
derived = root/'SourceArt/Derived/18_saboteur'
dest = '/Game/Pigsty/Models/18_saboteur'
lib = unreal.EditorAssetLibrary
assets = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary

def import_asset(path, name, options=None):
    task = unreal.AssetImportTask()
    task.filename = str(path)
    task.destination_path = dest
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    if options:
        task.options = options
    assets.import_asset_tasks([task])
    if not task.imported_object_paths:
        raise RuntimeError('No imported asset: '+str(path))
    return lib.load_asset(task.imported_object_paths[0])

options = unreal.FbxImportUI()
options.automated_import_should_detect_type = False
options.import_as_skeletal = False
options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
options.import_materials = False
options.import_textures = False
options.import_animations = False
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.auto_generate_collision = False
options.static_mesh_import_data.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
mesh = import_asset(derived/'Saboteur_HeatReady.fbx', 'SM_Saboteur_HeatReady', options)
textures = {}
for name, path, srgb, compression, max_size in [
    ('Base', derived/'Saboteur_BaseColor_Fixed.png', True, unreal.TextureCompressionSettings.TC_DEFAULT, 2048),
    ('Normal', derived/'Saboteur_Normal_Fixed.png', False, unreal.TextureCompressionSettings.TC_NORMALMAP, 1024),
    ('Roughness', derived/'Saboteur_Roughness_Fixed.png', False, unreal.TextureCompressionSettings.TC_MASKS, 1024),
    ('Metallic', next(source.glob('*_metallic.png')), False, unreal.TextureCompressionSettings.TC_MASKS, 1024),
]:
    tex = import_asset(path, 'T_Saboteur_'+name)
    tex.set_editor_property('srgb', srgb)
    tex.set_editor_property('compression_settings', compression)
    tex.set_editor_property('max_texture_size', max_size)
    lib.save_loaded_asset(tex)
    textures[name] = tex

mat = lib.load_asset(dest+'/M_Saboteur_HeatReady') if lib.does_asset_exist(dest+'/M_Saboteur_HeatReady') else assets.create_asset('M_Saboteur_HeatReady', dest, unreal.Material, unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(mat)
def node(kind, **props):
    n = mel.create_material_expression(mat, getattr(unreal, kind))
    for key, value in props.items():
        n.set_editor_property(key, value)
    return n
def link(a, b, pin='', output=''):
    if not mel.connect_material_expressions(a, output, b, pin):
        raise RuntimeError('Material link failed '+pin)
samples = {}
for name, tex in textures.items():
    sampler = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if name=='Base' else unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if name=='Normal' else unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    samples[name] = node('MaterialExpressionTextureSample', texture=tex, sampler_type=sampler)
vertex = node('MaterialExpressionVertexColor')
multiply = node('MaterialExpressionMultiply')
link(samples['Base'], multiply, 'A', 'RGB')
link(vertex, multiply, 'B')
mel.connect_material_property(multiply, '', unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(samples['Roughness'], 'R', unreal.MaterialProperty.MP_ROUGHNESS)
mel.connect_material_property(samples['Metallic'], 'R', unreal.MaterialProperty.MP_METALLIC)
mel.connect_material_property(samples['Normal'], 'RGB', unreal.MaterialProperty.MP_NORMAL)
mel.recompile_material(mat)
lib.save_loaded_asset(mat)
for i in range(max(1, len(mesh.static_materials))):
    mesh.set_material(i, mat)
lib.save_loaded_asset(mesh)
preparation = json.loads((root/'Saved/Validation/saboteur_texture/preparation.json').read_text())
report = {'mesh': mesh.get_path_name(), 'material': mat.get_path_name(),
          'textures': {k: v.get_path_name() for k,v in textures.items()},
          'vertex_colors_imported': True, 'source_has_skeleton': False,
          'runtime_enemy_binding_changed': False, 'material_slots': len(mesh.static_materials),
          'triangles': preparation['prepared_triangles'], 'new_dynamic_lights': 0,
          'extra_translucent_materials': 0}
(root/'Saved/Validation/saboteur_texture/unreal_import.json').write_text(json.dumps(report, indent=2)+'\n')
unreal.log('PIGSTY_SABOTEUR_MATERIAL_READY '+json.dumps(report))
