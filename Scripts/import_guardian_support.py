"""Import the supplied guardian; append the new defense without changing old model bindings."""
from pathlib import Path
import json,unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary
dest='/Game/Pigsty/Models/19_tin_scarecrow';source=root/'SourceArt/Incoming/19_tin_scarecrow';derived=root/'SourceArt/Derived/19_tin_scarecrow'
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance');fresh=unreal.get_default_object(unreal.PigstyBalance)
def art(records):
 return [(str(x.kind),x.mesh.get_path_name() if x.mesh else None,x.base_mesh.get_path_name() if x.base_mesh else None,tuple(getattr(x.mesh_scale,k) for k in ['x','y','z']),tuple(getattr(x.mesh_offset,k) for k in ['x','y','z']),tuple(getattr(x.mesh_rotation,k) for k in ['pitch','yaw','roll'])) for x in records]
before=art(list(balance.defenses)[:6])
def imp(path,name,where=dest,options=None):
 t=unreal.AssetImportTask();t.filename=str(path);t.destination_path=where;t.destination_name=name;t.automated=True;t.replace_existing=True;t.save=True
 if options:t.options=options
 assets.import_asset_tasks([t]);assert t.imported_object_paths,str(path);return lib.load_asset(t.imported_object_paths[0])
o=unreal.FbxImportUI();o.automated_import_should_detect_type=False;o.import_as_skeletal=False;o.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH;o.import_materials=False;o.import_textures=False;o.import_animations=False;o.static_mesh_import_data.combine_meshes=True;o.static_mesh_import_data.auto_generate_collision=False
mesh=imp(derived/'TinScarecrow_Low.fbx','TinScarecrow_Low',options=o)
mat=lib.load_asset(dest+'/M_Guardian') if lib.does_asset_exist(dest+'/M_Guardian') else assets.create_asset('M_Guardian',dest,unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(mat)
for name,path,srgb,compression,pin in [
 ('Base',next(source.glob('*_texture.png')),True,unreal.TextureCompressionSettings.TC_DEFAULT,unreal.MaterialProperty.MP_BASE_COLOR),
 ('Normal',next(source.glob('*_normal.png')),False,unreal.TextureCompressionSettings.TC_NORMALMAP,unreal.MaterialProperty.MP_NORMAL),
 ('Roughness',next(source.glob('*_roughness.png')),False,unreal.TextureCompressionSettings.TC_MASKS,unreal.MaterialProperty.MP_ROUGHNESS),
 ('Metallic',next(source.glob('*_metallic.png')),False,unreal.TextureCompressionSettings.TC_MASKS,unreal.MaterialProperty.MP_METALLIC)]:
 t=imp(path,'T_Guardian_'+name);t.set_editor_property('srgb',srgb);t.set_editor_property('compression_settings',compression);t.set_editor_property('max_texture_size',1024);lib.save_loaded_asset(t)
 n=mel.create_material_expression(mat,unreal.MaterialExpressionTextureSample);n.set_editor_property('texture',t);n.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if name=='Normal' else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if name=='Base' else unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
 mel.connect_material_property(n,'RGB' if name in ['Base','Normal'] else 'R',pin)
mel.recompile_material(mat);lib.save_loaded_asset(mat)
for i in range(max(1,len(mesh.static_materials))):mesh.set_material(i,mat)
lib.save_loaded_asset(mesh)
icon=imp(root/'SourceArt/UI/Scarecrow.png','Scarecrow','/Game/Pigsty/UI');icon.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON);icon.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI);icon.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS);lib.save_loaded_asset(icon)
records=list(balance.defenses);kind=unreal.DefenseKind.SCARECROW;new=next(x for x in fresh.defenses if x.kind==kind)
b=mesh.get_bounds();scale=190/(2*max(b.box_extent.x,b.box_extent.y,b.box_extent.z));new.mesh=mesh;new.mesh_scale=unreal.Vector(scale,scale,scale);new.mesh_offset=unreal.Vector(-b.origin.x*scale,-b.origin.y*scale,-(b.origin.z-b.box_extent.z)*scale+8)
records=[x for x in records if x.kind!=kind]+[new];assert len(records)==7;balance.defenses=records
assert art(records[:6])==before,'Existing tower bindings changed'
stages=list(balance.levels)
for i,stage in enumerate(stages):stage.unlock_message=fresh.levels[i].unlock_message
balance.levels=stages;lib.save_loaded_asset(balance,False)
report=json.loads((root/'Saved/Validation/guardian_geometry.json').read_text());report.update({'mesh':mesh.get_path_name(),'material':mat.get_path_name(),'icon':icon.get_path_name(),'roster_count':7,'old_six_model_bindings_preserved':True,'unlock_level':new.unlock_level,'specialty_unlock_level':new.specialty_unlock_level})
(root/'Saved/Validation/guardian_import.json').write_text(json.dumps(report,indent=2))
unreal.log('PIGSTY_GUARDIAN_READY')
