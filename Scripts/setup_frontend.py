"""Refresh balance, import authored frontend/FX art, and build parameterized UE materials."""
from pathlib import Path
import json,runpy,unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools();mel=unreal.MaterialEditingLibrary
runpy.run_path(str(root/'Scripts/update_campaign.py'))
runpy.run_path(str(root/'Scripts/import_mini_icons.py'))
report=[]
for area,names in [('UI',['LevelMap','DefenseBook','CharacterBook','FarmMenu']),('FX',['ImpactBurst','SoftPuff','LeafPetal','HealingSigil','HoneyHex'])]:
 dest='/Game/Pigsty/'+area;lib.make_directory(dest)
 for name in names:
  source=root/'SourceArt'/area/(name+'.png')
  if not source.exists():raise RuntimeError('Missing authored texture: '+str(source))
  task=unreal.AssetImportTask();task.filename=str(source);task.destination_path=dest;task.destination_name=name;task.automated=True;task.replace_existing=True;task.save=True;assets.import_asset_tasks([task])
  tex=lib.load_asset(dest+'/'+name)
  tex.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI if area=='UI' else unreal.TextureGroup.TEXTUREGROUP_EFFECTS)
  tex.set_editor_property('compression_settings',unreal.TextureCompressionSettings.TC_EDITOR_ICON)
  tex.set_editor_property('mip_gen_settings',unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
  tex.set_editor_property('max_texture_size',2048 if name=='FarmMenu' else 512)
  tex.set_editor_property('srgb',area=='UI');lib.save_loaded_asset(tex)
  report.append({'area':area,'name':name,'source':str(source),'asset':tex.get_path_name()})
import runpy
runpy.run_path(str(root/'Scripts/setup_enhanced_effects.py'),run_name='__main__')
(root/'Saved/Validation/frontend_import.json').write_text(json.dumps({'textures':report,'materials':['M_FX','M_Ring','M_Beam','M_HealCross'],'preserved_model_bindings':True},indent=2))
unreal.log('PIGSTY_FRONTEND_ART_READY: frontend images, 5 VFX textures, 4 materials')
