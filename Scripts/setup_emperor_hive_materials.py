"""Fifth-tier imagegen fractures projected in object space; fourth tier untouched."""
import unreal
lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary
crack=lib.load_asset('/Game/Pigsty/FX/EmperorWaxCracks');assert crack
for name,texture_path in [('M_EmperorWax','/Game/Pigsty/Models/13_beehive/Textures/Meshy_AI_Golden_Honey_Hive_20261205_texture'),('M_EmperorCrown','/Game/Pigsty/Accessories/BeeCrown/Meshy_AI_Honeywing_Crown_20261205_texture')]:
 texture=lib.load_asset(texture_path);assert texture
 path='/Game/Pigsty/Materials/'+name;mat=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name,'/Game/Pigsty/Materials',unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(mat)
 def node(cls,**props):
  n=mel.create_material_expression(mat,getattr(unreal,cls))
  for k,v in props.items():n.set_editor_property(k,v)
  return n
 def link(a,out,b,pin):assert mel.connect_material_expressions(a,out,b,pin),(a.get_class().get_name(),out,b.get_class().get_name(),pin)
 def scalar(v):return node('MaterialExpressionConstant',r=v)
 def color(v):return node('MaterialExpressionConstant3Vector',constant=unreal.LinearColor(*v,1))
 def op(cls,a,b=None):
  n=node('MaterialExpression'+cls);link(a,'',n,'A' if b is not None else '')
  if b is not None:link(b,'',n,'B')
  return n
 def mul(a,b):return op('Multiply',a,scalar(b) if isinstance(b,(float,int)) else b)
 def add(a,b):return op('Add',a,scalar(b) if isinstance(b,(float,int)) else b)
 def mask(a,r=False,g=False,b=False):
  n=node('MaterialExpressionComponentMask',r=r,g=g,b=b,a=False);link(a,'',n,'');return n
 image=node('MaterialExpressionTextureSample',texture=texture);grey=node('MaterialExpressionDotProduct');link(image,'RGB',grey,'A');link(color((.3,.59,.11)),'',grey,'B')
 base=mul(add(mul(grey,.6),.4),color((.028,.018,.038)));assert mel.connect_material_property(base,'',unreal.MaterialProperty.MP_BASE_COLOR)
 clock=node('MaterialExpressionTime');pulse=mul(add(mul(op('Sine',mul(clock,.6)),.22),.78),add(mul(op('Sine',mul(clock,3.7)),.1),.9))
 if name=='M_EmperorWax':
  # Three projections avoid the old busy seams from the Meshy UV islands.
  position=node('MaterialExpressionWorldPosition');origin=node('MaterialExpressionActorPositionWS');local=add(mul(op('Subtract',position,origin),.0045),color((.5,.5,.15)))
  normal=op('Abs',node('MaterialExpressionPixelNormalWS'));squared=mul(normal,normal);weights=[mask(squared,r=True),mask(squared,g=True),mask(squared,b=True)]
  samples=[]
  for axes in [(False,True,True),(True,False,True),(True,True,False)]:
   sample=node('MaterialExpressionTextureSample',texture=crack);link(mask(local,*axes),'',sample,'UVs');samples.append(sample)
  blended=[]
  for sample,weight in zip(samples,weights):
   term=node('MaterialExpressionMultiply');link(sample,'RGB',term,'A');link(weight,'',term,'B');blended.append(term)
  light=op('Divide',add(add(blended[0],blended[1]),blended[2]),add(add(weights[0],weights[1]),weights[2]))
  light=add(mul(light,1.9),mul(op('Saturate',op('Subtract',scalar(1),mul(grey,7))),color((.5,.012,1.1))))
 else:
  # Preserve the original crown's wing veins and honeycomb cells, simply darken and energize them.
  light=mul(op('Saturate',op('Subtract',scalar(1),mul(grey,4.5))),color((.65,.03,1.4)))
 glow=mul(light,pulse);assert mel.connect_material_property(glow,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
 rough=scalar(.7);assert mel.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS);mel.recompile_material(mat);assert lib.save_loaded_asset(mat,False)
unreal.log('PIGSTY_EMPEROR_IMAGEGEN_WAX_READY: original generated crack map, object-space projection; tier four untouched')
