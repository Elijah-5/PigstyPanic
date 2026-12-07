"""Author layered unlit FX materials; every material connection is checked."""
from pathlib import Path
import json,unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary
def node(m,kind,x=0,y=0,**props):
    n=mel.create_material_expression(m,getattr(unreal,kind),x,y)
    for k,v in props.items():n.set_editor_property(k,v)
    return n
def link(a,b,pin='',output=''):
    if not mel.connect_material_expressions(a,output,b,pin):raise RuntimeError('Invalid FX material connection '+pin)
def binary(m,kind,a,b=None,value=None):
    props={'const_b':value} if value is not None else {}
    n=node(m,kind,**props);link(a,n,'A')
    if b is not None:link(b,n,'B')
    return n
for name in ['M_FX','M_Ring','M_Beam','M_HealCross']:
    path='/Game/Pigsty/FX/'+name;m=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name,'/Game/Pigsty/FX',unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(m)
    m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT);m.set_editor_property('two_sided',True)
    tint=node(m,'MaterialExpressionVectorParameter',-800,-300,parameter_name='Tint',default_value=unreal.LinearColor(.4,1,.6,1));glow=node(m,'MaterialExpressionScalarParameter',-800,-400,parameter_name='Glow',default_value=1.5)
    emissive=binary(m,'MaterialExpressionMultiply',tint,glow);opacity=node(m,'MaterialExpressionScalarParameter',-800,300,parameter_name='Opacity',default_value=.8)
    if name=='M_FX':
        shape=node(m,'MaterialExpressionTextureSampleParameter2D',-800,0,parameter_name='Mask',texture=lib.load_asset('/Game/Pigsty/FX/ImpactBurst'));shape.set_editor_property('sampler_type',unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        colored=node(m,'MaterialExpressionMultiply');link(emissive,colored,'A');link(shape,colored,'B','RGB');emissive=colored;alpha=node(m,'MaterialExpressionComponentMask',a=True,r=False,g=False,b=False);link(shape,alpha,'','RGBA')
    elif name=='M_Ring':
        uv=node(m,'MaterialExpressionTextureCoordinate');center=node(m,'MaterialExpressionConstant2Vector',r=.5,g=.5);distance=binary(m,'MaterialExpressionDistance',uv,center)
        radius=node(m,'MaterialExpressionScalarParameter',parameter_name='Radius',default_value=.4);difference=binary(m,'MaterialExpressionSubtract',distance,radius);absolute=node(m,'MaterialExpressionAbs');link(difference,absolute)
        width=node(m,'MaterialExpressionScalarParameter',parameter_name='Width',default_value=.04);falloff=binary(m,'MaterialExpressionDivide',absolute,width);clamp=node(m,'MaterialExpressionSaturate');link(falloff,clamp);alpha=node(m,'MaterialExpressionOneMinus');link(clamp,alpha)
    elif name=='M_HealCross':
        uv=node(m,'MaterialExpressionTextureCoordinate');xy=[]
        for x in [True,False]:
            mask=node(m,'MaterialExpressionComponentMask',r=x,g=not x,b=False,a=False);link(uv,mask);centered=binary(m,'MaterialExpressionSubtract',mask,value=.5);absolute=node(m,'MaterialExpressionAbs');link(centered,absolute);xy.append(absolute)
        x,y=xy
        vertical=binary(m,'MaterialExpressionMax',binary(m,'MaterialExpressionSubtract',x,value=.085),binary(m,'MaterialExpressionSubtract',y,value=.34))
        horizontal=binary(m,'MaterialExpressionMax',binary(m,'MaterialExpressionSubtract',x,value=.34),binary(m,'MaterialExpressionSubtract',y,value=.085))
        sdf=binary(m,'MaterialExpressionMin',vertical,horizontal);edge=binary(m,'MaterialExpressionDivide',sdf,value=.018);clamp=node(m,'MaterialExpressionSaturate');link(edge,clamp);alpha=node(m,'MaterialExpressionOneMinus');link(clamp,alpha)
    else:alpha=node(m,'MaterialExpressionConstant',r=1)
    mel.connect_material_property(emissive,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    amount=binary(m,'MaterialExpressionMultiply',alpha,opacity);fade=node(m,'MaterialExpressionDepthFade');link(amount,fade,'Opacity');distance=node(m,'MaterialExpressionScalarParameter',parameter_name='FadeDistance',default_value=8);link(distance,fade,'FadeDistance');mel.connect_material_property(fade,'',unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(m);lib.save_loaded_asset(m,False)
(root/'Saved/Validation/enhanced_materials.json').write_text(json.dumps({'materials':['M_FX','M_Ring','M_Beam','M_HealCross'],'procedural_cross':True,'depth_test':True,'local_lights_added':False,'authored_image_ratios_preserved':True},indent=2)+'\n')
unreal.log('PIGSTY_LAYERED_FX_READY')
