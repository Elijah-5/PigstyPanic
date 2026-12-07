"""Drive two independent charge channels on the existing joined Lotus mesh.
Only creates a material. Does not reimport, split or modify the mesh/balance asset.
Local position plus the existing texture classify three glass vessels and lotus lids.
Temporal masked transparency retains depth writes and avoids self-sorting fragments
on this single joined mesh; full vessels and the wooden frame remain fully solid.
"""
import unreal
lib=unreal.EditorAssetLibrary;mel=unreal.MaterialEditingLibrary
name='M_LotusChargeStates';path='/Game/Pigsty/Materials/'+name
mat=(lib.load_asset(path) if lib.does_asset_exist(path) else None) or unreal.AssetToolsHelpers.get_asset_tools().create_asset(name,'/Game/Pigsty/Materials',unreal.Material,unreal.MaterialFactoryNew())
mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_MASKED)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('translucency_lighting_mode',unreal.TranslucencyLightingMode.TLM_SURFACE)
mel.delete_all_material_expressions(mat)
def node(cls,**props):
 n=mel.create_material_expression(mat,getattr(unreal,cls))
 for k,v in props.items():n.set_editor_property(k,v)
 return n
def link(a,out,b,pin):assert mel.connect_material_expressions(a,out,b,pin),pin
tex=node('MaterialExpressionTextureSample',texture=lib.load_asset('/Game/Pigsty/Accessories/LotusHealing/Meshy_AI_Lotus_Alchemy_Crown_20261205_texture'))
local=node('MaterialExpressionPreSkinnedPosition')
pos=node('MaterialExpressionVertexInterpolator');link(local,'',pos,'')
heal=node('MaterialExpressionScalarParameter',parameter_name='HealingCharges',default_value=0)
nectar=node('MaterialExpressionScalarParameter',parameter_name='NectarCharges',default_value=0)
time=node('MaterialExpressionTime')
common='''
float d0=dot(P.xy-float2(-46,-45),P.xy-float2(-46,-45));
float d1=dot(P.xy-float2(0,0),P.xy-float2(0,0));
float d2=dot(P.xy-float2(46,-45),P.xy-float2(46,-45));
float slot=(d0<=d1 && d0<=d2)?0:((d1<=d2)?1:2);
float body=step(-32,P.z)*step(P.z,39)*step(Tex.r*1.10,Tex.g)*step(Tex.b*.94,Tex.g)*step(min(d0,min(d1,d2)),3600);
float cap=step(38,P.z)*step(min(d0,min(d1,d2)),1100);
float full=step(slot+.5,Heals);
float blessed=step(slot+.5,Nectar);
float pulse=.78+.22*sin(Clock*3.3+slot*.8);
'''
def custom(code,output):
 n=node('MaterialExpressionCustom',code=common+code,output_type=output)
 inputs=[]
 for x in ['Tex','P','Heals','Nectar','Clock']:
  v=unreal.CustomInput();v.set_editor_property('input_name',x);inputs.append(v)
 n.set_editor_property('inputs',inputs)
 for source,out,pin in [(tex,'RGB','Tex'),(pos,'','P'),(heal,'','Heals'),(nectar,'','Nectar'),(time,'','Clock')]:link(source,out,n,pin)
 return n
surface=custom('''
float luma=dot(Tex,float3(.3,.59,.11));
float3 empty=float3(.38,.43,.42)*(.65+.35*luma);
float3 green=float3(.04,.74,.27)*(.65+.35*luma);
float3 gold=float3(1,.57,.055)*(.8+.2*luma);
float3 withered=float3(.105,.082,.065)*(.75+.25*luma);
float3 c=lerp(Tex,lerp(empty,green,full),body);
c=lerp(c,lerp(withered,gold,blessed),cap);
return float4(c,lerp(1,lerp(.20,1,full),body)*(1-cap)+cap);
''',unreal.CustomMaterialOutputType.CMOT_FLOAT4)
rgb=node('MaterialExpressionComponentMask',r=True,g=True,b=True,a=False);link(surface,'',rgb,'')
alpha=node('MaterialExpressionComponentMask',r=False,g=False,b=False,a=True);link(surface,'',alpha,'')
assert mel.connect_material_property(rgb,'',unreal.MaterialProperty.MP_BASE_COLOR)
dither=node('MaterialExpressionMaterialFunctionCall')
assert dither.set_material_function(unreal.load_asset('/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA'))
link(alpha,'',dither,'Alpha Threshold')
assert mel.connect_material_property(dither,'',unreal.MaterialProperty.MP_OPACITY_MASK)
glow=custom('return body*full*float3(.015,.20,.045)+cap*blessed*pulse*float3(.8,.34,.015);',unreal.CustomMaterialOutputType.CMOT_FLOAT3)
assert mel.connect_material_property(glow,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
rough=node('MaterialExpressionConstant',r=.58);assert mel.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
mel.recompile_material(mat);assert lib.save_loaded_asset(mat,False)
unreal.log('PIGSTY_LOTUS_CHARGE_MATERIAL_READY: original mesh and texture untouched; independent 0..3 glass / lotus charge parameters')
