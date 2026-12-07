"""Import only the two minimal HUD symbols; preserve their authored alpha/aspect."""
import json
from pathlib import Path
import unreal

root=Path(unreal.Paths.project_dir()).resolve()
assets=unreal.AssetToolsHelpers.get_asset_tools()
lib=unreal.EditorAssetLibrary
report=[]
for name in ('ShieldMini','StarMini'):
    source=root/'SourceArt/UI'/(name+'.png')
    task=unreal.AssetImportTask()
    task.filename=str(source)
    task.destination_path='/Game/Pigsty/UI'
    task.destination_name=name
    task.automated=True
    task.replace_existing=True
    task.save=True
    assets.import_asset_tasks([task])
    texture=lib.load_asset('/Game/Pigsty/UI/'+name)
    texture.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    texture.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    texture.set_editor_property('max_texture_size',128)
    texture.set_editor_property('srgb',True)
    lib.save_loaded_asset(texture,False)
    report.append({'source':str(source),'asset':texture.get_path_name(),'max_runtime_size':128,'display_size':17})
(root/'Saved/Validation/mini_icons.json').write_text(json.dumps(report,indent=2)+'\n')
unreal.log('PIGSTY_MINI_ICONS_READY')
