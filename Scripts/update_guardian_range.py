"""Update only guardian cover/cooldowns and its illustrated UI asset."""
from pathlib import Path
import json,unreal
root=Path(unreal.Paths.project_dir()).resolve()
lib=unreal.EditorAssetLibrary
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance')
fresh=unreal.get_default_object(unreal.PigstyBalance)
defaults=next(d for d in fresh.defenses if d.kind==unreal.DefenseKind.SCARECROW)
records=list(balance.defenses)
rows=[]
for d in records:
 if d.kind!=unreal.DefenseKind.SCARECROW:continue
 for prop in ['tier_two','branch_a','branch_b','tier_four_a','tier_four']:
  stats=getattr(d,prop);template=getattr(defaults,prop)
  stats.protection_range=template.protection_range;stats.guard_interval=template.guard_interval
  setattr(d,prop,stats)
  rows.append({'tier':prop,'cover_cm':stats.protection_range,'cooldown':stats.guard_interval})
balance.defenses=records;lib.save_loaded_asset(balance,False)
unreal.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.PNG 0')
lib.load_asset('/Game/Pigsty/UI/Scarecrow')
t=unreal.AssetImportTask();t.filename=str(root/'SourceArt/UI/Scarecrow.png');t.destination_path='/Game/Pigsty/UI';t.destination_name='Scarecrow';t.automated=True;t.replace_existing=True;t.save=False;t.factory=unreal.TextureFactory()
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
icon=lib.load_asset('/Game/Pigsty/UI/Scarecrow')
icon.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
icon.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
icon.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
icon.set_editor_property('max_texture_size',512);assert lib.save_loaded_asset(icon,False),'Icon package did not save'
source_file=icon.get_editor_property('asset_import_data').get_first_filename()
assert Path(source_file).resolve()==(root/'SourceArt/UI/Scarecrow.png').resolve(),source_file
(root/'Saved/Validation/guardian_range_import.json').write_text(json.dumps({'levels':rows,'icon':icon.get_path_name(),'icon_source':source_file,'icon_saved':True,'only_guardian_cover_and_cooldown_updated':True},indent=2))
unreal.log('PIGSTY_GUARDIAN_RANGE_READY')
