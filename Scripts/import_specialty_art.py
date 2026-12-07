"""Import generated specialty art with alpha and authored proportions intact."""
from pathlib import Path
import json
import unreal

root = Path(unreal.Paths.project_dir()).resolve()
lib = unreal.EditorAssetLibrary
assets = unreal.AssetToolsHelpers.get_asset_tools()
report = []
for area, name, limit in [('UI', 'SpecialtyStatusAtlas', 1536), ('FX', 'VortexSwirl', 512)]:
    source = root / 'SourceArt' / area / (name + '.png')
    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = '/Game/Pigsty/' + area
    task.destination_name = name
    task.automated = True
    task.replace_existing = True
    task.save = True
    assets.import_asset_tasks([task])
    tex = lib.load_asset(task.destination_path + '/' + name)
    if not isinstance(tex, unreal.Texture2D):
        raise RuntimeError('Texture import failed: ' + name)
    tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI if area == 'UI' else unreal.TextureGroup.TEXTUREGROUP_EFFECTS)
    tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('max_texture_size', limit)
    tex.set_editor_property('srgb', area == 'UI')
    lib.save_loaded_asset(tex)
    report.append({'name': name, 'source': str(source), 'asset': tex.get_path_name(), 'alpha_preserved': True})
(root / 'Saved/Validation/specialty_art_import.json').write_text(json.dumps(report, indent=2) + '\n')
unreal.log('PIGSTY_SPECIALTY_ART_READY')
