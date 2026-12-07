from pathlib import Path
import unreal,json
lib=unreal.EditorAssetLibrary
b=lib.load_asset('/Game/Pigsty/Data/DA_Balance');r=next(x for x in b.invaders if x.kind==unreal.InvaderKind.PRIEST);m=r.mesh
report={'mesh':m.get_path_name(),'materials':[]}
for s in m.materials:
 mat=s.material_interface;entry={'material':mat.get_path_name(),'textures':[t.get_path_name() for t in unreal.MaterialEditingLibrary.get_used_textures(mat)]};report['materials'].append(entry)
for name,prop in [('base',unreal.MaterialProperty.MP_BASE_COLOR),('normal',unreal.MaterialProperty.MP_NORMAL),('roughness',unreal.MaterialProperty.MP_ROUGHNESS),('metallic',unreal.MaterialProperty.MP_METALLIC)]:
 mat=m.materials[0].material_interface;n=unreal.MaterialEditingLibrary.get_material_property_input_node(mat,prop);report[name]=str(n.get_editor_property('texture')) if n else None
unreal.log('PRIEST_MATERIAL '+json.dumps(report));(Path(unreal.Paths.project_dir())/'Saved/Validation/priest_material.json').write_text(json.dumps(report,indent=2))
