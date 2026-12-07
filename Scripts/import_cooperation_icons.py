"""Import the generated growth atlas, keeping the original bitmap and aspect ratio."""
from pathlib import Path
import unreal,json
r=Path(unreal.Paths.project_dir()).resolve();assets=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.EditorAssetLibrary
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.PNG 0')
t=unreal.AssetImportTask();t.filename=str(r/'SourceArt/UI/CooperationAtlas-v1.png');t.destination_path='/Game/Pigsty/UI';t.destination_name='CooperationAtlasV1';t.factory=unreal.TextureFactory();t.automated=True;t.replace_existing=True;t.save=False;assets.import_asset_tasks([t])
tex=lib.load_asset('/Game/Pigsty/UI/CooperationAtlasV1');assert tex
for k,v in {'srgb':True,'max_texture_size':512,'mip_gen_settings':unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,'compression_settings':unreal.TextureCompressionSettings.TC_EDITOR_ICON,'lod_group':unreal.TextureGroup.TEXTUREGROUP_UI,'address_x':unreal.TextureAddress.TA_CLAMP,'address_y':unreal.TextureAddress.TA_CLAMP}.items():tex.set_editor_property(k,v)
assert lib.save_loaded_asset(tex,False)
(r/'Saved/Validation/cooperation_icons_import.json').write_text(json.dumps({'asset':tex.get_path_name(),'source':t.filename,'max_texture_size':512,'grid':[2,2],'aspect':1},indent=2))
unreal.log('PIGSTY_COOPERATION_ICONS_READY')
