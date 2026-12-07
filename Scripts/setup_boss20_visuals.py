"""One inexpensive continuous translucent dome material; existing art stays intact."""
import unreal
lib=unreal.EditorAssetLibrary;mel=unreal.MaterialEditingLibrary
path='/Game/Pigsty/FX/M_BossDome'
m=lib.load_asset(path) if lib.does_asset_exist(path) else None
if not m:m=unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_BossDome','/Game/Pigsty/FX',unreal.Material,unreal.MaterialFactoryNew())
mel.delete_all_material_expressions(m)
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided',False)
def node(name,**props):
 n=mel.create_material_expression(m,getattr(unreal,name),0,0)
 for k,v in props.items():n.set_editor_property(k,v)
 return n
def link(a,out,b,pin):assert mel.connect_material_expressions(a,out,b,pin)
world=node('MaterialExpressionWorldPosition');fresnel=node('MaterialExpressionFresnel')
shield=node('MaterialExpressionScalarParameter',parameter_name='Shield',default_value=1)
hit=node('MaterialExpressionScalarParameter',parameter_name='Hit',default_value=0)
def custom(code,output):
 n=node('MaterialExpressionCustom',code=code,output_type=output);inputs=[]
 for name,source in [('P',world),('F',fresnel),('S',shield),('H',hit)]:
  x=unreal.CustomInput();x.set_editor_property('input_name',name);inputs.append(x)
 n.set_editor_property('inputs',inputs)
 for name,source in [('P',world),('F',fresnel),('S',shield),('H',hit)]:link(source,'',n,name)
 return n
mask='float crack=(1-smoothstep(.025,.065,abs(sin(P.x*.018+sin(P.y*.014))*sin(P.z*.022+sin(P.y*.019)))))*(1-saturate(S));'
color=custom(mask+'return lerp(float3(.08,.45,.85),float3(1,.75,.24),crack)*(.6+F*1.4+H*.5);',unreal.CustomMaterialOutputType.CMOT_FLOAT3)
opacity=custom(mask+'return saturate(.012+pow(F,2)*.17+crack*.12+H*.035);',unreal.CustomMaterialOutputType.CMOT_FLOAT1)
mel.connect_material_property(color,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.connect_material_property(opacity,'',unreal.MaterialProperty.MP_OPACITY)
mel.recompile_material(m);lib.save_loaded_asset(m,False)
unreal.log('PIGSTY_BOSS20_DOME_MATERIAL_READY')
