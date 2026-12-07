"""Import untouched imagegen outputs; preserve their source aspect ratios and alpha."""
from pathlib import Path
import unreal
r=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.PNG 0')
for name in ['EmperorWaxCracks','QueenGroundFracture']:
 path='/Game/Pigsty/FX/'+name
 if lib.does_asset_exist(path):lib.load_asset(path)
 t=unreal.AssetImportTask();t.filename=str(r/'SourceArt/FX'/(name+'.png'));t.destination_path='/Game/Pigsty/FX';t.destination_name=name;t.factory=unreal.TextureFactory();t.automated=True;t.replace_existing=True;t.save=False;assets.import_asset_tasks([t]);tex=lib.load_asset(path);assert tex
 tex.set_editor_property('srgb',True);tex.set_editor_property('max_texture_size',1024);tex.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
 addr=unreal.TextureAddress.TA_WRAP if name=='EmperorWaxCracks' else unreal.TextureAddress.TA_CLAMP
 tex.set_editor_property('address_x',addr);tex.set_editor_property('address_y',addr);assert lib.save_loaded_asset(tex,False)
# Single translucent two-triangle ground sprite replaces eighteen segment meshes.
path='/Game/Pigsty/FX/M_QueenGroundFracture';m=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset('M_QueenGroundFracture','/Game/Pigsty/FX',unreal.Material,unreal.MaterialFactoryNew());mel.delete_all_material_expressions(m)
m.set_editor_property('blend_mode',unreal.BlendMode.BLEND_TRANSLUCENT);m.set_editor_property('shading_model',unreal.MaterialShadingModel.MSM_UNLIT);m.set_editor_property('two_sided',True)
def node(cls,**props):
 n=mel.create_material_expression(m,getattr(unreal,cls))
 for k,v in props.items():n.set_editor_property(k,v)
 return n
def link(a,out,b,pin):assert mel.connect_material_expressions(a,out,b,pin)
sample=node('MaterialExpressionTextureSample',texture=lib.load_asset('/Game/Pigsty/FX/QueenGroundFracture'));opacity=node('MaterialExpressionScalarParameter',parameter_name='Opacity',default_value=.92);glow=node('MaterialExpressionScalarParameter',parameter_name='Glow',default_value=1)
col=node('MaterialExpressionMultiply');link(sample,'RGB',col,'A');link(glow,'',col,'B');alpha=node('MaterialExpressionMultiply');link(sample,'A',alpha,'A');link(opacity,'',alpha,'B')
assert mel.connect_material_property(col,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR);assert mel.connect_material_property(alpha,'',unreal.MaterialProperty.MP_OPACITY);mel.recompile_material(m);assert lib.save_loaded_asset(m,False)
unreal.log('PIGSTY_EMPEROR_TEXTURES_READY')
