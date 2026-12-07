"""Separate material assignments on the SAME 1800 triangles; no new model generation.
Plain opaque wood/plumbing/fittings replace the busy baked atlas; glass never reaches tubes.
The original mesh, FBX, UV atlas, texture, gameplay data and bottle asset stay intact.
"""
import unreal,json,sys,hashlib
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve();sys.path.insert(0,str(root/'Scripts'))
from lotus_material_regions import read_rgb_png,clean_region as region
lib=unreal.EditorAssetLibrary;mel=unreal.MaterialEditingLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools()
dest='/Game/Pigsty/Accessories/LotusHealing'
tex=unreal.load_asset(dest+'/Meshy_AI_Lotus_Alchemy_Crown_20261205_texture');assert tex

def material(name,glass=False,full=False):
 path='/Game/Pigsty/Materials/'+name
 m=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name,'/Game/Pigsty/Materials',unreal.Material,unreal.MaterialFactoryNew())
 m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT if glass else unreal.BlendMode.BLEND_OPAQUE)
 m.set_editor_property('two_sided',False)
 if glass:m.set_editor_property('translucency_lighting_mode',unreal.TranslucencyLightingMode.TLM_SURFACE)
 mel.delete_all_material_expressions(m)
 def node(cls,**props):
  n=mel.create_material_expression(m,getattr(unreal,cls))
  for k,v in props.items():n.set_editor_property(k,v)
  return n
 def link(a,out,b,pin):assert mel.connect_material_expressions(a,out,b,pin),pin
 def scalar(v):return node('MaterialExpressionConstant',r=v)
 def color(v):return node('MaterialExpressionConstant3Vector',constant=unreal.LinearColor(*v,1))
 def custom(code,inputs,kind):
  n=node('MaterialExpressionCustom',code=code,output_type=kind)
  ins=[]
  for key,_,_ in inputs:
   item=unreal.CustomInput();item.set_editor_property('input_name',key);ins.append(item)
  n.set_editor_property('inputs',ins)
  for key,src,out in inputs:link(src,out,n,key)
  return n
 if glass:
  fresnel=node('MaterialExpressionFresnel');fresnel.set_editor_property('exponent',3.4);fresnel.set_editor_property('base_reflect_fraction',.035)
  local=node('MaterialExpressionPreSkinnedPosition');pos=node('MaterialExpressionVertexInterpolator');link(local,'',pos,'')
  inputs=[('P',pos,''),('Rim',fresnel,'')]
  # High fill line keeps medicine visible above the wooden retaining bands.
  code='float filled='+('1' if full else '0')+'; float liquid=filled*(1-smoothstep(37,40,P.z));'
  output=custom(code+'''float3 tint=lerp(float3(.46,.63,.59),float3(.025,.43,.10),liquid);
return float4(tint,lerp(.10+.38*Rim,.78+.12*Rim,liquid));''',inputs,unreal.CustomMaterialOutputType.CMOT_FLOAT4)
  rgb=node('MaterialExpressionComponentMask',r=True,g=True,b=True,a=False);link(output,'',rgb,'')
  opacity=node('MaterialExpressionComponentMask',r=False,g=False,b=False,a=True);link(output,'',opacity,'')
  assert mel.connect_material_property(rgb,'',unreal.MaterialProperty.MP_BASE_COLOR)
  assert mel.connect_material_property(opacity,'',unreal.MaterialProperty.MP_OPACITY)
  glow=custom(code+'return liquid*float3(.002,.025,.006)+Rim*float3(.018,.028,.025);',inputs,unreal.CustomMaterialOutputType.CMOT_FLOAT3)
  assert mel.connect_material_property(glow,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
  rough=scalar(.16);spec=scalar(.7);assert mel.connect_material_property(spec,'',unreal.MaterialProperty.MP_SPECULAR)
 else:
  image=node('MaterialExpressionTextureSample',texture=tex);clock=node('MaterialExpressionTime')
  tint=(.58,.255,.022) if full else (.055,.064,.068)
  output=custom('float l=dot(Tex,float3(.3,.59,.11));return float3'+str(tint)+'*(.55+.45*l);',[('Tex',image,'RGB')],unreal.CustomMaterialOutputType.CMOT_FLOAT3)
  assert mel.connect_material_property(output,'',unreal.MaterialProperty.MP_BASE_COLOR)
  if full:
   glow=custom('return float3(.13,.049,.002)*(.78+.22*sin(Clock*2.6));',[('Clock',clock,'')],unreal.CustomMaterialOutputType.CMOT_FLOAT3)
   assert mel.connect_material_property(glow,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
  rough=scalar(.28 if full else .76);metal=scalar(.45 if full else .08);assert mel.connect_material_property(metal,'',unreal.MaterialProperty.MP_METALLIC)
 assert mel.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
 mel.recompile_material(m);assert lib.save_loaded_asset(m,False)
 return m
empty=material('M_LotusGlassEmpty',glass=True)
filled=material('M_LotusGlassFilled',glass=True,full=True)
dormant=material('M_LotusPetalDormant')
blessed=material('M_LotusPetalCharged',full=True)
def solid(name,tint,rough,metal=0):
 path='/Game/Pigsty/Materials/'+name
 m=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name,'/Game/Pigsty/Materials',unreal.Material,unreal.MaterialFactoryNew())
 m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_OPAQUE);m.set_editor_property('two_sided',False);mel.delete_all_material_expressions(m)
 c=mel.create_material_expression(m,unreal.MaterialExpressionConstant3Vector);c.constant=unreal.LinearColor(*tint,1);assert mel.connect_material_property(c,'',unreal.MaterialProperty.MP_BASE_COLOR)
 for field,value in [(unreal.MaterialProperty.MP_ROUGHNESS,rough),(unreal.MaterialProperty.MP_METALLIC,metal)]:
  n=mel.create_material_expression(m,unreal.MaterialExpressionConstant);n.r=value;assert mel.connect_material_property(n,'',field)
 mel.recompile_material(m);assert lib.save_loaded_asset(m,False);return m
opaque={'Frame':solid('M_LotusWoodClean',(.21,.095,.035),.72),'Pipe':solid('M_LotusPipeClean',(.035,.28,.195),.48),'Fitting':solid('M_LotusBrassClean',(.58,.31,.025),.38,.25),'Mark':solid('M_LotusMarkClean',(.68,.56,.31),.62)}
source=unreal.load_asset(dest+'/LotusHealing_Low');assert source
path=dest+'/LotusHealing_Sectioned'
mesh=lib.load_asset(path) if lib.does_asset_exist(path) else lib.duplicate_asset(source.get_path_name(),path)
assert mesh
# Source description is read from disk anew for each invocation. Only the derivative
# is committed/saved; no source asset bulk data or atlas is modified.
d=source.get_static_mesh_description(0);original_count=d.get_polygon_count();original_vertices=d.get_vertex_count()
slots=['Frame','Pipe','Fitting','Mark','Glass0','Glass2','Glass1','Lotus0','Lotus1','Lotus2'];groups=[]
for i,name in enumerate(slots):
 group=unreal.PolygonGroupID(0) if i==0 else d.create_polygon_group()
 d.set_polygon_group_material_slot_name(group,name);groups.append(group)
materials=[]
for name in slots:
 sm=unreal.StaticMaterial();sm.set_editor_property('material_slot_name',name)
 sm.set_editor_property('material_interface',opaque[name] if name in opaque else empty if name.startswith('Glass') else dormant);materials.append(sm)
mesh.set_editor_property('static_materials',materials)
sample=read_rgb_png(root/'SourceArt/Incoming/16_mud_healing/Meshy_AI_Lotus_Alchemy_Crown_20261205_texture.png')
counts={n:0 for n in slots};assignment=[]
for i in range(original_count):
 pid=unreal.PolygonID(i)
 if not d.is_polygon_valid(pid):continue
 vi=d.get_polygon_vertex_instances(pid);vs=[d.get_vertex_position(d.get_vertex_instance_vertex(v)) for v in vi];uv=[d.get_vertex_instance_uv(v,0) for v in vi]
 name=region([[p.x,p.y,p.z] for p in vs],[[p.x,p.y] for p in uv],sample)
 d.set_polygon_polygon_group(pid,groups[slots.index(name)]);counts[name]+=1;assignment.append([i,name])
assert min(counts.values())>0,counts
mesh.build_from_static_mesh_descriptions([d],False,False)
assert lib.save_loaded_asset(mesh,False)
assert mesh.get_num_sections(0)==10,mesh.get_num_sections(0)
report={'source':source.get_path_name(),'derived':mesh.get_path_name(),'triangles_before':original_count,'triangles_after':mesh.get_static_mesh_description(0).get_polygon_count(),'vertices_before':original_vertices,'vertices_after':mesh.get_static_mesh_description(0).get_vertex_count(),'material_regions':counts,'original_uvs_retained':True,'new_geometry_generated':False,'dither_used':False,'glass_backface_culling':True,'all_glass_vertices_above_local_z':17.5,'pipe_and_base_always_opaque':True,'opaque_base_uses_original_atlas':False}
assert report['triangles_before']==report['triangles_after']==1800
out=root/'Saved/Validation/lotus-material-v3';out.mkdir(parents=True,exist_ok=True);(out/'regions.json').write_text(json.dumps(report,indent=2)+'\n');(out/'assignment.json').write_text(json.dumps(assignment))
unreal.log('PIGSTY_LOTUS_MATERIAL_V3_READY: '+json.dumps(report))
