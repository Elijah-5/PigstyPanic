"""Import the three authored accessories, with shared, separated farm materials.
No gameplay balance or existing user meshes are written.
"""
from pathlib import Path
import unreal,json
root=Path(unreal.Paths.project_dir()).resolve();folder=root/'SourceArt/Handcrafted/UpgradeKit';manifest=json.loads((folder/'manifest.json').read_text());lib=unreal.EditorAssetLibrary;mel=unreal.MaterialEditingLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();dest='/Game/Pigsty/Accessories/Handcrafted'

def make_material(name,col,energy=False,ghost=False):
 path=dest+'/M_Kit'+name;m=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset('M_Kit'+name,dest,unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(m)
 def node(cls,**props):
  n=mel.create_material_expression(m,getattr(unreal,cls))
  for k,v in props.items():n.set_editor_property(k,v)
  return n
 def link(a,out,b,pin):assert mel.connect_material_expressions(a,out,b,pin),pin
 def scalar(v):return node('MaterialExpressionConstant',r=v)
 def color(c):return node('MaterialExpressionConstant3Vector',constant=unreal.LinearColor(*c,1))
 if ghost:
  m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT);m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('two_sided',True)
  tint=node('MaterialExpressionVectorParameter',parameter_name='Tint',default_value=unreal.LinearColor(.2,.8,1,1));opacity=node('MaterialExpressionScalarParameter',parameter_name='Opacity',default_value=.65);glow=node('MaterialExpressionScalarParameter',parameter_name='Glow',default_value=1.5)
  local=node('MaterialExpressionPreSkinnedPosition');pos=node('MaterialExpressionVertexInterpolator');link(local,'',pos,'');rim=node('MaterialExpressionFresnel')
  strength=node('MaterialExpressionCustom',code='return saturate(.28+.65*Rim+.5*step(8.5,P.z));',output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1)
  ins=[]
  for name0 in ['P','Rim']:
   i=unreal.CustomInput();i.set_editor_property('input_name',name0);ins.append(i)
  strength.set_editor_property('inputs',ins);link(pos,'',strength,'P');link(rim,'',strength,'Rim')
  e=node('MaterialExpressionMultiply');link(tint,'',e,'A');link(glow,'',e,'B');light=node('MaterialExpressionMultiply');link(e,'',light,'A');link(strength,'',light,'B');assert mel.connect_material_property(light,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
  a=node('MaterialExpressionMultiply');link(opacity,'',a,'A');link(strength,'',a,'B');assert mel.connect_material_property(a,'',unreal.MaterialProperty.MP_OPACITY)
 else:
  base=color(col);assert mel.connect_material_property(base,'',unreal.MaterialProperty.MP_BASE_COLOR)
  rough=scalar(.38 if name in ['ShieldGold','SolarSeed'] else .62);assert mel.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
  metal=scalar(.25 if name=='ShieldGold' else .05);assert mel.connect_material_property(metal,'',unreal.MaterialProperty.MP_METALLIC)
  if energy:
   tint=color((.25,.65,.008) if name=='ReactorEnergy' else (.85,.63,.17));clock=node('MaterialExpressionTime');pulse=node('MaterialExpressionSine');link(clock,'',pulse,'');scale=node('MaterialExpressionMultiply',const_b=.2);link(pulse,'',scale,'A');bias=node('MaterialExpressionAdd',const_b=.8);link(scale,'',bias,'A');g=node('MaterialExpressionMultiply');link(tint,'',g,'A');link(bias,'',g,'B');assert mel.connect_material_property(g,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
 mel.recompile_material(m);assert lib.save_loaded_asset(m,False);return m
materials={name:make_material(name,color,energy=name=='ReactorEnergy') for name,color in manifest['palette_linear_rgb'].items()}
materials['SolarSeed']=make_material('SolarSeed',(.72,.48,.07));materials['SolarEnergy']=make_material('SolarEnergy',(.9,.72,.24),True)
materials['GhostShield']=make_material('GhostShield',(.2,.8,1),ghost=True)
unreal.SystemLibrary.execute_console_command(unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world(),'Interchange.FeatureFlags.Import.OBJ 0')
reports=[]
for name in ['FarmShield','PumpkinPod','PumpkinFruit','PumpkinReactor','FarmShieldGhost']:
 t=unreal.AssetImportTask();t.factory=unreal.FbxFactory();t.filename=str(folder/(name+'.obj'));t.destination_path=dest;t.destination_name=name;t.automated=True;t.replace_existing=True;t.save=False
 options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.import_as_skeletal=False;options.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH;options.import_materials=False;options.import_textures=False;options.static_mesh_import_data.combine_meshes=True;options.static_mesh_import_data.convert_scene=False;options.static_mesh_import_data.convert_scene_unit=False;options.static_mesh_import_data.auto_generate_collision=False;options.static_mesh_import_data.normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS;t.options=options
 assets.import_asset_tasks([t]);mesh=lib.load_asset(dest+'/'+name);assert mesh,name
 slots=[]
 for i,s in enumerate(mesh.static_materials):
  slot=str(s.material_slot_name);key=next((n for n in materials if n==slot or slot.endswith(n)),None);assert key,(name,slot)
  mesh.set_material(i,materials['GhostShield'] if name=='FarmShieldGhost' else materials[key]);slots.append(slot)
 assert lib.save_loaded_asset(mesh,False)
 d=mesh.get_static_mesh_description(0);b=mesh.get_bounds();reports.append({'name':name,'triangles':d.get_triangle_count(),'slots':slots,'asset':mesh.get_path_name(),'bounds_cm':[[b.origin.x-b.box_extent.x,b.origin.y-b.box_extent.y,b.origin.z-b.box_extent.z],[b.origin.x+b.box_extent.x,b.origin.y+b.box_extent.y,b.origin.z+b.box_extent.z]]})
 assert d.get_triangle_count()<400,(name,d.get_triangle_count())
out=root/'Saved/Validation/handcrafted-kit';out.mkdir(parents=True,exist_ok=True);(out/'asset-import.json').write_text(json.dumps({'meshes':reports,'new_meshy_models':0,'source_parts_exported':True,'material_slots_separate':True},indent=2)+'\n');unreal.log('PIGSTY_HANDCRAFTED_KIT_READY '+json.dumps(reports))
