"""Import the single cheap mushroom cloud and a textureless translucent shader."""
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary
options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.import_as_skeletal=False;options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH;options.import_materials=False;options.import_textures=False;options.import_animations=False;options.static_mesh_import_data.combine_meshes=True;options.static_mesh_import_data.auto_generate_collision=False;options.static_mesh_import_data.vertex_color_import_option=unreal.VertexColorImportOption.REPLACE
t=unreal.AssetImportTask();t.filename=str(root/'SourceArt/Derived/17_nuclear_pumpkin/NuclearMushroom_Low.fbx');t.destination_path='/Game/Pigsty/FX';t.automated=True;t.replace_existing=True;t.save=True;t.options=options;assets.import_asset_tasks([t]);mesh=lib.load_asset(t.imported_object_paths[0])
path='/Game/Pigsty/FX/M_NuclearSmoke';mat=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset('M_NuclearSmoke','/Game/Pigsty/FX',unreal.Material,unreal.MaterialFactoryNew())
mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_DEFAULT_LIT);mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT);mat.set_editor_property('two_sided',False);mat.set_editor_property('translucency_lighting_mode',unreal.TranslucencyLightingMode.TLM_SURFACE);mel.delete_all_material_expressions(mat)
color=mel.create_material_expression(mat,unreal.MaterialExpressionVertexColor);mel.connect_material_property(color,'RGB',unreal.MaterialProperty.MP_BASE_COLOR)
ambient=mel.create_material_expression(mat,unreal.MaterialExpressionMultiply);ambient.set_editor_property('const_b',.22);mel.connect_material_expressions(color,'RGB',ambient,'A');mel.connect_material_property(ambient,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
rough=mel.create_material_expression(mat,unreal.MaterialExpressionConstant);rough.set_editor_property('r',1);mel.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
opacity=mel.create_material_expression(mat,unreal.MaterialExpressionScalarParameter);opacity.set_editor_property('parameter_name','Opacity');opacity.set_editor_property('default_value',.78);mel.connect_material_property(opacity,'',unreal.MaterialProperty.MP_OPACITY)
mel.recompile_material(mat);lib.save_loaded_asset(mat)
for i in range(max(1,len(mesh.static_materials))):mesh.set_material(i,mat)
lib.save_loaded_asset(mesh);unreal.log('PIGSTY_NUCLEAR_CLOUD_READY')
