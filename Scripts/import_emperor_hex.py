from pathlib import Path
import unreal,json
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary;dest='/Game/Pigsty/Accessories/EmperorHive'
for old in lib.list_assets(dest,recursive=True,include_folder=False):lib.load_asset(old)
t=unreal.AssetImportTask();t.filename=str(root/'SourceArt/Derived/EmperorHive/EmperorHexSocket.obj');t.destination_path=dest;t.destination_name='EmperorHexSocket';t.automated=True;t.replace_existing=True;t.save=False
ui=unreal.FbxImportUI();ui.automated_import_should_detect_type=False;ui.import_as_skeletal=False;ui.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH;ui.import_materials=False;ui.import_textures=False;ui.static_mesh_import_data.combine_meshes=True;ui.static_mesh_import_data.auto_generate_collision=False;t.options=ui;assets.import_asset_tasks([t]);mesh=lib.load_asset(dest+'/EmperorHexSocket');assert mesh
for name,energy in [('M_EmperorShell',False),('M_EmperorEnergy',True)]:
 path=dest+'/'+name;m=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name,dest,unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(m);m.set_editor_property('two_sided',True)
 def node(c,**props):
  x=mel.create_material_expression(m,getattr(unreal,c))
  for k,v in props.items():x.set_editor_property(k,v)
  return x
 col=node('MaterialExpressionConstant3Vector',constant=unreal.LinearColor(.014,.009,.022,1));assert mel.connect_material_property(col,'',unreal.MaterialProperty.MP_BASE_COLOR)
 if energy:
  col2=node('MaterialExpressionConstant3Vector',constant=unreal.LinearColor(.5,.015,1.05,1));normal=node('MaterialExpressionPixelNormalWS');view=node('MaterialExpressionCameraVectorWS');dot=node('MaterialExpressionDotProduct');assert mel.connect_material_expressions(normal,'',dot,'A');assert mel.connect_material_expressions(view,'',dot,'B');ab=node('MaterialExpressionAbs');assert mel.connect_material_expressions(dot,'',ab,'');edge=node('MaterialExpressionOneMinus');assert mel.connect_material_expressions(ab,'',edge,'');sharp=node('MaterialExpressionMultiply');assert mel.connect_material_expressions(edge,'',sharp,'A');assert mel.connect_material_expressions(edge,'',sharp,'B');glow=node('MaterialExpressionMultiply');assert mel.connect_material_expressions(sharp,'',glow,'A');assert mel.connect_material_expressions(col2,'',glow,'B');assert mel.connect_material_property(glow,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
 rough=node('MaterialExpressionConstant',r=.7);assert mel.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS);mel.recompile_material(m);assert lib.save_loaded_asset(m,False)
slots=[]
for i,slot in enumerate(mesh.static_materials):
 n=str(slot.material_slot_name);mat=lib.load_asset(dest+('/M_EmperorEnergy' if 'Energy' in n else '/M_EmperorShell'));mesh.set_material(i,mat);slots.append(n)
assert len(slots)>=1,slots
assert lib.save_loaded_asset(mesh,False)
report=json.loads((root/'Saved/Validation/emperor_hex_geometry.json').read_text());report.update({'slots':slots,'angle_based_cavity_glow':True,'asset':mesh.get_path_name(),'size_cm':[mesh.get_bounds().box_extent.x*2,mesh.get_bounds().box_extent.y*2,mesh.get_bounds().box_extent.z*2]});(root/'Saved/Validation/emperor_hex_import.json').write_text(json.dumps(report,indent=2));unreal.log('PIGSTY_EMPEROR_HEX_READY')
