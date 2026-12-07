"""Keep original base color maps, with enough resolution for the dedicated close-up viewer."""
from pathlib import Path
import unreal,json
lib=unreal.EditorAssetLibrary;b=lib.load_asset('/Game/Pigsty/Data/DA_Balance');report=[]
for r in b.invaders:
 for slot in r.mesh.materials:
  mat=slot.material_interface;node=unreal.MaterialEditingLibrary.get_material_property_input_node(mat,unreal.MaterialProperty.MP_BASE_COLOR)
  if node:
   tex=node.get_editor_property('texture');tex.set_editor_property('max_texture_size',2048);tex.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_CHARACTER);lib.save_loaded_asset(tex,False);report.append({'kind':str(r.kind),'base_color':tex.get_path_name(),'max_size':2048})
(Path(unreal.Paths.project_dir())/'Saved/Validation/portrait_textures.json').write_text(json.dumps(report,indent=2));unreal.log('PIGSTY_PORTRAIT_TEXTURES: original six base-color maps, max 2K; normal/roughness/metallic unchanged')
