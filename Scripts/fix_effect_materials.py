from pathlib import Path
import unreal
lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary
for n in ['M_FX','M_Ring']:
 m=lib.load_asset('/Game/Pigsty/FX/'+n);unreal.log(n+' original blend='+str(m.get_editor_property('blend_mode')))
def node(mat,kind,x,y,**props):
 n=mel.create_material_expression(mat,getattr(unreal,kind),x,y)
 for k,v in props.items():n.set_editor_property(k,v)
 return n
def conn(a,b,pin,output=''):
 if not mel.connect_material_expressions(a,output,b,pin):raise RuntimeError('Failed material connection: '+str(a)+' -> '+pin)
for ring in [False,True]:
 name='M_Ring' if ring else 'M_FX';path='/Game/Pigsty/FX/'+name
 mat=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name,'/Game/Pigsty/FX',unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(mat)
 mat.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT);mat.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT);mat.set_editor_property('two_sided',True)
 tint=node(mat,'MaterialExpressionVectorParameter',-500,-200,parameter_name='Tint',default_value=unreal.LinearColor(1,.8,.2,1))
 opacity=node(mat,'MaterialExpressionScalarParameter',-500,180,parameter_name='Opacity',default_value=.6)
 mel.connect_material_property(tint,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
 if ring:
  uv=node(mat,'MaterialExpressionTextureCoordinate',-1000,0)
  center=node(mat,'MaterialExpressionConstant2Vector',-1000,130,r=.5,g=.5)
  distance=node(mat,'MaterialExpressionDistance',-800,0);conn(uv,distance,'A');conn(center,distance,'B')
  subtract=node(mat,'MaterialExpressionSubtract',-620,0,const_b=.4);conn(distance,subtract,'A')
  absolute=node(mat,'MaterialExpressionAbs',-460,0);conn(subtract,absolute,'')
  divide=node(mat,'MaterialExpressionDivide',-300,0,const_b=.035);conn(absolute,divide,'A')
  inverse=node(mat,'MaterialExpressionOneMinus',-160,0);conn(divide,inverse,'')
  shape=node(mat,'MaterialExpressionSaturate',0,0);conn(inverse,shape,'');channel=''
 else:
  shape=node(mat,'MaterialExpressionTextureSampleParameter2D',-500,0,parameter_name='Mask',texture=lib.load_asset('/Game/Pigsty/FX/ImpactBurst'))
  shape.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR);channel='A'
  colored=node(mat,'MaterialExpressionMultiply',-100,-200);conn(tint,colored,'A');conn(shape,colored,'B','RGB');mel.connect_material_property(colored,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
 mult=node(mat,'MaterialExpressionMultiply',180,0);conn(shape,mult,'A',channel);conn(opacity,mult,'B')
 fade=node(mat,'MaterialExpressionDepthFade',350,0,fade_distance_default=5 if ring else 35);conn(mult,fade,'Opacity');mel.connect_material_property(fade,'',unreal.MaterialProperty.MP_OPACITY)
 mel.recompile_material(mat);lib.save_loaded_asset(mat,False);unreal.log(name+' saved blend='+str(mat.get_editor_property('blend_mode'))+' shading='+str(mat.get_editor_property('shading_model')))

unreal.log('PIGSTY_EFFECT_MATERIALS_SAVED')
