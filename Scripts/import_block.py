"""Import retargeted Block8 clips using each existing runtime skeleton; do not reimport meshes."""
from pathlib import Path
import json,unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;tools=unreal.AssetToolsHelpers.get_asset_tools()
report=json.loads((root/'Saved/Validation/block_retarget.json').read_text());balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance');records=list(balance.invaders);rows=[]
slots=['02_farmhand','03_runner','04_heavy','05_captain','10_priest','11_slinger']
for i,slot in enumerate(slots):
 kinds=[unreal.InvaderKind.FARMHAND,unreal.InvaderKind.RUNNER,unreal.InvaderKind.HEAVY,unreal.InvaderKind.CAPTAIN,unreal.InvaderKind.PRIEST,unreal.InvaderKind.SLINGER]
 rec=next(r for r in records if r.kind==kinds[i]);mesh=rec.mesh
 if not mesh or not mesh.skeleton:raise RuntimeError('No existing skeleton: '+slot)
 options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.import_mesh=False;options.import_as_skeletal=True;options.import_animations=True;options.import_materials=False;options.import_textures=False;options.skeleton=mesh.skeleton;options.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION
 task=unreal.AssetImportTask();task.filename=str(root/report['clips'][slot]['file']);task.destination_path='/Game/Pigsty/Models/'+slot;task.destination_name='Block';task.options=options;task.automated=True;task.replace_existing=True;task.save=True;tools.import_asset_tasks([task])
 clips=[lib.load_asset(p) for p in task.imported_object_paths if isinstance(lib.load_asset(p),unreal.AnimSequence)]
 if len(clips)!=1:raise RuntimeError('Expected exactly one block clip: '+slot)
 clip=clips[0];clip.set_editor_property('enable_root_motion',False);rec.set_editor_property('block',clip);lib.save_loaded_asset(clip);lib.save_loaded_asset(mesh.skeleton)
 rows.append({'slot':slot,'clip':clip.get_path_name(),'skeleton':mesh.skeleton.get_path_name(),'seconds':clip.get_editor_property('sequence_length')})
 records[i]=rec
balance.set_editor_property('invaders',records);lib.save_loaded_asset(balance,False)
(root/'Saved/Validation/block_import.json').write_text(json.dumps(rows,indent=2));unreal.log('PIGSTY_BLOCK_READY: six clips on existing skeletons, no replaced meshes')
