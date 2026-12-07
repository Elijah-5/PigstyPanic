"""Import only the reduced accessory and bind it to the queen and royal hive."""
from pathlib import Path
import json
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
lib = unreal.EditorAssetLibrary
assets = unreal.AssetToolsHelpers.get_asset_tools()
dest = '/Game/Pigsty/Accessories/LotusHealing'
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
task.filename = str(root / 'SourceArt/Derived/16_mud_healing/LotusHealing_Low.fbx')
task.destination_path = dest
task.destination_name = 'LotusHealing_Low'
task.automated = True
task.replace_existing = True
task.save = True
task.options = options
assets.import_asset_tasks([task])
mesh = next((lib.load_asset(p) for p in task.imported_object_paths if isinstance(lib.load_asset(p), unreal.StaticMesh)), None)
if not mesh: raise RuntimeError('Reduced crown import failed')
base = next((root / 'SourceArt/Incoming/16_mud_healing').glob('*texture.png'))
task = unreal.AssetImportTask()
task.filename = str(base)
task.destination_path = dest
task.destination_name = 'T_LotusHealing_Base'
task.automated = True
task.replace_existing = True
task.save = True
assets.import_asset_tasks([task])
texture = next((lib.load_asset(p) for p in task.imported_object_paths if isinstance(lib.load_asset(p), unreal.Texture2D)), None)
texture.set_editor_property('max_texture_size', 512)
texture.set_editor_property('srgb', True)
lib.save_loaded_asset(texture)
path = dest + '/M_LotusHealing'
mat = lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset('M_LotusHealing', dest, unreal.Material, unreal.MaterialFactoryNew())
mel = unreal.MaterialEditingLibrary
mel.delete_all_material_expressions(mat)
sample = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample)
sample.texture = texture
mel.connect_material_property(sample, 'RGB', unreal.MaterialProperty.MP_BASE_COLOR)
roughness = mel.create_material_expression(mat, unreal.MaterialExpressionConstant)
roughness.r = .65
mel.connect_material_property(roughness, '', unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(mat)
lib.save_loaded_asset(mat)
for i in range(max(1, mesh.get_num_sections(0))): mesh.set_material(i, mat)
lib.save_loaded_asset(mesh)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector())
actor.static_mesh_component.set_static_mesh(mesh)
origin, extent = actor.get_actor_bounds(False)
actors.destroy_actor(actor)
if extent.z <= 0: raise RuntimeError('Crown has zero height')
balance = lib.load_asset('/Game/Pigsty/Data/DA_Balance')
records = list(balance.defenses)
hive = next(x for x in records if x.kind == unreal.DefenseKind.BEEHIVE)
tower_scale = 70/(extent.z*2)
hive.tier_four_a_accessory = mesh
hive.evolution_a_scale = unreal.Vector(tower_scale, tower_scale, tower_scale)
hive.evolution_a_offset = unreal.Vector(95-origin.x*tower_scale, -origin.y*tower_scale, 5-(origin.z-extent.z)*tower_scale)
hive.evolution_a_rotation = unreal.Rotator(pitch=0, yaw=90, roll=0)
next(x for x in records if x.kind == unreal.DefenseKind.MUD_SPRINKLER).tier_four_accessory = None
balance.defenses = records
lib.save_loaded_asset(balance, False)
report = json.loads((root / 'Saved/Validation/healing_accessory_reduction.json').read_text())
report.update({'asset': mesh.get_path_name(), 'texture_max_size': 512, 'material_slots': len(mesh.static_materials), 'accessory_height_cm': 70, 'bound_to_healing_beehive_base': True})
(root / 'Saved/Validation/healing_accessory_import.json').write_text(json.dumps(report, indent=2) + '\n')
unreal.log('PIGSTY_LOTUS_HEALING_READY: reduced accessory, 512 texture, tier-four healing beehive base')
