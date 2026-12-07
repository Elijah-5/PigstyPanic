"""Import the lotus-cap bottle derived from the supplied healing accessory."""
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
task.filename = str(root / 'SourceArt/Derived/16_mud_healing/HealingBottle.fbx')
task.destination_path = dest
task.automated = True
task.replace_existing = True
task.save = True
task.options = options
assets.import_asset_tasks([task])
mesh = next((lib.load_asset(p) for p in task.imported_object_paths if isinstance(lib.load_asset(p), unreal.StaticMesh)), None)
if not mesh: raise RuntimeError('Healing bottle import failed')
cap_material = lib.load_asset(dest + '/M_LotusHealing')
if not cap_material: raise RuntimeError('Import the original attachment material first')
path = dest + '/M_BottleMint'
mat = lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset('M_BottleMint', dest, unreal.Material, unreal.MaterialFactoryNew())
mel = unreal.MaterialEditingLibrary
mel.delete_all_material_expressions(mat)
color = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector)
color.constant = unreal.LinearColor(.23, .78, .56, 1)
mel.connect_material_property(color, '', unreal.MaterialProperty.MP_BASE_COLOR)
rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant)
rough.r = .6
mel.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(mat)
lib.save_loaded_asset(mat)
for i, slot in enumerate(mesh.static_materials):
    mesh.set_material(i, mat if 'bottle' in str(slot.material_slot_name).lower() else cap_material)
lib.save_loaded_asset(mesh)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector())
actor.static_mesh_component.set_static_mesh(mesh)
origin, extent = actor.get_actor_bounds(False)
actors.destroy_actor(actor)
scale = 36 / (extent.z*2)
balance = lib.load_asset('/Game/Pigsty/Data/DA_Balance')
balance.healing_bottle_mesh = mesh
balance.healing_bottle_scale = unreal.Vector(scale, scale, scale)
balance.healing_bottle_offset = unreal.Vector(-origin.x*scale, -origin.y*scale, -origin.z*scale)
lib.save_loaded_asset(balance, False)
report = json.loads((root / 'Saved/Validation/healing_bottle_derived.json').read_text())
report.update({'asset': mesh.get_path_name(), 'height_cm': 36, 'material_slots': [str(s.material_slot_name) for s in mesh.static_materials]})
(root / 'Saved/Validation/healing_bottle_import.json').write_text(json.dumps(report, indent=2) + '\n')
unreal.log('PIGSTY_HEALING_BOTTLE_READY')
