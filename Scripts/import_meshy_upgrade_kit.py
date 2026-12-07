"""User-provided upgrade meshes: keep originals, derive reduced runtime copies."""
from pathlib import Path
import unreal,json
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary;editor=unreal.get_default_object(unreal.StaticMeshEditorSubsystem);dest='/Game/Pigsty/Accessories/MeshyKit';reports=[]
for name,folder,budget in [('LeafFocus','corn-focus-lowpoly',900),('RepeatBarrel','corn-barrel',700),('BriarRail','briar-rail',800)]:
 src=root/'SourceArt/Incoming/UpgradeKit'/folder
 task=unreal.AssetImportTask();task.factory=unreal.FbxFactory();task.filename=str(next(src.glob('*.fbx')));task.destination_path=dest;task.destination_name=name+'_Source';task.automated=True;task.replace_existing=True;task.save=True
 ui=unreal.FbxImportUI();ui.automated_import_should_detect_type=False;ui.import_as_skeletal=False;ui.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH;ui.import_materials=False;ui.import_textures=False;ui.static_mesh_import_data.combine_meshes=True;ui.static_mesh_import_data.auto_generate_collision=False;task.options=ui;assets.import_asset_tasks([task]);original=lib.load_asset(dest+'/'+name+'_Source');assert original,name
 count=original.get_static_mesh_description(0).get_triangle_count()
 texture_task=unreal.AssetImportTask();texture_task.factory=unreal.TextureFactory();texture_task.filename=str(next(src.glob('*_texture.png')));texture_task.destination_path=dest;texture_task.destination_name='T_'+name;texture_task.automated=True;texture_task.replace_existing=True;texture_task.save=False;assets.import_asset_tasks([texture_task]);texture=lib.load_asset(dest+'/T_'+name);assert texture
 texture.set_editor_property('max_texture_size',512);texture.set_editor_property('srgb',True);lib.save_loaded_asset(texture,False)
 path=dest+'/M_'+name;m=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset('M_'+name,dest,unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(m)
 sample=mel.create_material_expression(m,unreal.MaterialExpressionTextureSample);sample.texture=texture;assert mel.connect_material_property(sample,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
 rough=mel.create_material_expression(m,unreal.MaterialExpressionConstant);rough.r=.65;assert mel.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS);mel.recompile_material(m);lib.save_loaded_asset(m,False)
 runtime=lib.load_asset(dest+'/'+name) if lib.does_asset_exist(dest+'/'+name) else lib.duplicate_asset(original.get_path_name(),dest+'/'+name);assert runtime
 for i in range(len(runtime.static_materials)):runtime.set_material(i,m)
 reduction=editor.get_lod_reduction_settings(runtime,0);reduction.set_editor_property('percent_triangles',min(1.,budget/count));editor.set_lod_reduction_settings(runtime,0,reduction);lib.save_loaded_asset(runtime,False)
 b=runtime.get_bounds();reports.append({'name':name,'source_triangles':count,'runtime_triangle_target':budget,'reduction_fraction':min(1.,budget/count),'asset':runtime.get_path_name(),'preferred_source':folder,'texture_max_size':512,'bounds_cm':[[b.origin.x-b.box_extent.x,b.origin.y-b.box_extent.y,b.origin.z-b.box_extent.z],[b.origin.x+b.box_extent.x,b.origin.y+b.box_extent.y,b.origin.z+b.box_extent.z]]})
out=root/'Saved/Validation/handcrafted-kit';out.mkdir(parents=True,exist_ok=True);(out/'meshy-import.json').write_text(json.dumps(reports,indent=2)+'\n');unreal.log('PIGSTY_MESHY_KIT_READY '+json.dumps(reports))
