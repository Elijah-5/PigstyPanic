"""Import the eleven transparent imagegen assets as UI textures, without modifying originals."""
from pathlib import Path
import json
import unreal
root = Path(unreal.Paths.project_dir()).resolve()
lib = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
names = ['Corn','Patch','Launcher','Hay','Mortar','Harvest','Sty','Farmhand','Runner','Heavy','Captain','Priest','Slinger','Mud','Hive']
report = []
for name in names:
    source = root / 'SourceArt/UI' / (name + '.png')
    if not source.is_file(): raise RuntimeError(f'Missing UI icon: {source}')
    task = unreal.AssetImportTask()
    task.filename = str(source); task.destination_path = '/Game/Pigsty/UI'
    task.destination_name = name; task.automated = True; task.replace_existing = True; task.save = True
    tools.import_asset_tasks([task])
    icon = next((lib.load_asset(p) for p in task.imported_object_paths if isinstance(lib.load_asset(p),unreal.Texture2D)),None)
    if not icon: raise RuntimeError('No texture imported: ' + name)
    icon.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
    icon.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    icon.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    icon.set_editor_property('max_texture_size',512)
    icon.set_editor_property('srgb',True)
    lib.save_loaded_asset(icon)
    report.append({'name':name,'asset':icon.get_path_name(),'source':str(source),'max_size':512})
(root/'Saved/Validation/ui_import.json').write_text(json.dumps(report,indent=2))
unreal.log('PIGSTY_UI_READY: ' + str(len(report)) + ' UI textures')
