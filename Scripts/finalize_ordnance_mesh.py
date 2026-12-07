"""Bind the instancing surface in a fresh editor process after Interchange import."""
from pathlib import Path
import json
import unreal

lib = unreal.EditorAssetLibrary
mesh = lib.load_asset('/Game/Pigsty/FX/MiniPumpkin')
surface = lib.load_asset('/Game/Pigsty/FX/M_MiniPumpkinSurface')
assert mesh and surface
assert surface.get_editor_property('used_with_instanced_static_meshes')
count = max(1, len(mesh.static_materials))
for index in range(count):
    mesh.set_material(index, surface)
assert lib.save_loaded_asset(mesh, False), 'MiniPumpkin material assignment failed to save'
assert all(mesh.get_material(index) == surface for index in range(count))
root = Path(unreal.Paths.project_dir()).resolve()
receipt = {'mesh': mesh.get_path_name(), 'material': surface.get_path_name(),
           'slots': count, 'instanced_static_mesh_usage': True, 'saved': True}
(root / 'Saved/Validation/ordnance_mesh_binding.json').write_text(json.dumps(receipt, indent=2) + '\n')
unreal.log('PIGSTY_ORDNANCE_MESH_BOUND ' + json.dumps(receipt))
