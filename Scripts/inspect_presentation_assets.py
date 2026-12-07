from pathlib import Path
import json,unreal
lib=unreal.EditorAssetLibrary
for name in ['M_FX','M_Ring']:
 m=lib.load_asset('/Game/Pigsty/FX/'+name)
 unreal.log(name+' blend='+str(m.blend_mode)+' shading='+str(m.get_editor_property('shading_model'))+' opacity='+str(unreal.MaterialEditingLibrary.get_material_property_input_node(m,unreal.MaterialProperty.MP_OPACITY)))
for name in ['FarmMenu','LevelMap']:
 t=lib.load_asset('/Game/Pigsty/UI/'+name);unreal.log(name+' max='+str(t.max_texture_size)+' blueprints='+str([x for x in dir(t) if 'size' in x]))
