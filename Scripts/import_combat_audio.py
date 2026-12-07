"""Import three new sounds with small shared concurrency limits."""
from pathlib import Path
import unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools()
for name,limit in [('nuclear_blast',3),('queen_dash',4),('queen_sting',6)]:
    task=unreal.AssetImportTask();task.filename=str(root/'SourceArt/Audio'/(name+'.wav'));task.destination_path='/Game/Pigsty/Audio';task.automated=True;task.replace_existing=True;task.save=True;assets.import_asset_tasks([task]);sound=lib.load_asset(task.imported_object_paths[0])
    path='/Game/Pigsty/Audio/SC_'+name
    concurrency=lib.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset('SC_'+name,'/Game/Pigsty/Audio',unreal.SoundConcurrency,unreal.SoundConcurrencyFactory())
    settings=concurrency.get_editor_property('concurrency');settings.set_editor_property('max_count',limit);settings.set_editor_property('resolution_rule',unreal.MaxConcurrentResolutionRule.STOP_QUIETEST);settings.set_editor_property('volume_scale',.86);settings.set_editor_property('voice_steal_release_time',.025);concurrency.set_editor_property('concurrency',settings);lib.save_loaded_asset(concurrency)
    sound.set_editor_property('looping',False);sound.set_editor_property('compression_quality',85);sound.set_editor_property('concurrency_set',[concurrency]);lib.save_loaded_asset(sound)
unreal.log('PIGSTY_COMBAT_AUDIO_READY')
