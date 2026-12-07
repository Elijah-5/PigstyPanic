"""Import two tiny 3x3 status atlases. Original generated PNGs remain unmodified."""
from pathlib import Path
import unreal,json
r=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();report=[]
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.PNG 0')
for name in ['StatusCoreAtlas','StatusSupportAtlas']:
 path='/Game/Pigsty/UI/'+name
 if lib.does_asset_exist(path):lib.load_asset(path)
 t=unreal.AssetImportTask();t.filename=str(r/'SourceArt/UI'/(name+'.png'));t.destination_path='/Game/Pigsty/UI';t.destination_name=name;t.factory=unreal.TextureFactory();t.automated=True;t.replace_existing=True;t.save=False;assets.import_asset_tasks([t]);tex=lib.load_asset(path);assert tex
 for k,v in {'srgb':True,'max_texture_size':128,'mip_gen_settings':unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS,'compression_settings':unreal.TextureCompressionSettings.TC_EDITOR_ICON,'lod_group':unreal.TextureGroup.TEXTUREGROUP_UI,'address_x':unreal.TextureAddress.TA_CLAMP,'address_y':unreal.TextureAddress.TA_CLAMP}.items():tex.set_editor_property(k,v)
 assert lib.save_loaded_asset(tex,False);report.append({'asset':path,'max_texture_size':128,'icons':9,'cell_aspect':1,'source_file':t.filename})
(r/'Saved/Validation/status_icons_import.json').write_text(json.dumps(report,indent=2));unreal.log('PIGSTY_STATUS_ICONS_READY')
