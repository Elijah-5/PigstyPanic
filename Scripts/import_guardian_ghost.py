from pathlib import Path
import unreal,json
r=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary;dest='/Game/Pigsty/FX'
t=unreal.AssetImportTask();t.filename=str(r/'SourceArt/Derived/19_tin_scarecrow/GhostPanLid.fbx');t.destination_path=dest;t.destination_name='GhostPanLid';t.automated=True;t.replace_existing=True;t.save=True
o=unreal.FbxImportUI();o.automated_import_should_detect_type=False;o.import_as_skeletal=False;o.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH;o.import_materials=False;o.import_textures=False;o.static_mesh_import_data.auto_generate_collision=False;o.static_mesh_import_data.vertex_color_import_option=unreal.VertexColorImportOption.REPLACE;t.options=o
assets.import_asset_tasks([t]);mesh=lib.load_asset(dest+'/GhostPanLid');assert mesh
mat=assets.create_asset('M_GhostPanLid',dest,unreal.Material,unreal.MaterialFactoryNew()) if not lib.does_asset_exist(dest+'/M_GhostPanLid') else lib.load_asset(dest+'/M_GhostPanLid')
mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT);mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT);mat.set_editor_property('two_sided',True);mel.delete_all_material_expressions(mat)
def node(c):return mel.create_material_expression(mat,c)
color=node(unreal.MaterialExpressionVectorParameter);color.set_editor_property('parameter_name','Tint');color.set_editor_property('default_value',unreal.LinearColor(.2,.8,1,1))
glow=node(unreal.MaterialExpressionScalarParameter);glow.set_editor_property('parameter_name','Glow');glow.set_editor_property('default_value',1.5)
opacity=node(unreal.MaterialExpressionScalarParameter);opacity.set_editor_property('parameter_name','Opacity');opacity.set_editor_property('default_value',.65)
v=node(unreal.MaterialExpressionVertexColor)
mul=node(unreal.MaterialExpressionMultiply);mel.connect_material_expressions(color,'',mul,'A');mel.connect_material_expressions(glow,'',mul,'B');edge=node(unreal.MaterialExpressionMultiply);edge.set_editor_property('const_b',.45);mel.connect_material_expressions(v,'R',edge,'A');shaded=node(unreal.MaterialExpressionMultiply);mel.connect_material_expressions(mul,'',shaded,'A');mel.connect_material_expressions(edge,'',shaded,'B');mel.connect_material_property(shaded,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
alpha=node(unreal.MaterialExpressionMultiply);mel.connect_material_expressions(opacity,'',alpha,'A');mel.connect_material_expressions(v,'R',alpha,'B');mel.connect_material_property(alpha,'',unreal.MaterialProperty.MP_OPACITY)
mel.recompile_material(mat);mesh.set_material(0,mat);assert lib.save_loaded_asset(mat,False);assert lib.save_loaded_asset(mesh,False)
b=mesh.get_bounds();report=json.loads((r/'Saved/Validation/guardian_ghost_geometry.json').read_text());report.update({'mesh':mesh.get_path_name(),'material':mat.get_path_name(),'width_cm':2*max(b.box_extent.x,b.box_extent.y,b.box_extent.z),'textures_added':0,'lights_added':0});(r/'Saved/Validation/guardian_ghost_import.json').write_text(json.dumps(report,indent=2));unreal.log('PIGSTY_GHOST_SHIELD_READY')
