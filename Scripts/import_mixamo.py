"""Bind five retargeted action clips on six existing skeletons, preserving all meshes/materials."""
from pathlib import Path
import json,unreal,os
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;tools=unreal.AssetToolsHelpers.get_asset_tools();full=(root/'Saved/Validation/meshy_full_import.json').exists();report=json.loads((root/'Saved/Validation'/('meshy_full_actions.json' if full else 'mixamo_retarget.json')).read_text());balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance');records=list(balance.invaders);rows=json.loads((root/'Saved/Validation/mixamo_import.json').read_text()) if (root/'Saved/Validation/mixamo_import.json').exists() else [];only=os.environ.get('PIGSTY_ANIM_CLIPS','').split(',')
slots=['02_farmhand','03_runner','04_heavy','05_captain','10_priest','11_slinger'];kinds=[unreal.InvaderKind.FARMHAND,unreal.InvaderKind.RUNNER,unreal.InvaderKind.HEAVY,unreal.InvaderKind.CAPTAIN,unreal.InvaderKind.PRIEST,unreal.InvaderKind.SLINGER]
for i,slot in enumerate(slots):
 rec=next(r for r in records if r.kind==kinds[i]);mesh=rec.mesh
 for label,field,name in [('Walking','walk','MixamoWalk'),('Running','run','MixamoRun'),('Attack','attack','MixamoAttack'),('Block8','block','Block'),('Block10','block_alt','BlockAlt'),('Stand_and_Chat','idle','MixamoIdle')]:
  if only!=[''] and label not in only:continue
  if full:name={'walk':'Walk','run':'Run','attack':'Attack','block':'Block','block_alt':'BlockAlt','idle':'Idle'}[field]
  options=unreal.FbxImportUI();options.automated_import_should_detect_type=False;options.import_mesh=False;options.import_as_skeletal=True;options.import_animations=True;options.import_materials=False;options.import_textures=False;options.skeleton=mesh.skeleton;options.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION
  task=unreal.AssetImportTask();task.filename=str(root/report[label]['clips'][slot]['file']);task.destination_path=mesh.get_path_name().split('.')[0].rsplit('/',1)[0]+'/Actions' if full else '/Game/Pigsty/Models/'+slot;task.destination_name=name;task.options=options;task.automated=True;task.replace_existing=True;task.save=True;tools.import_asset_tasks([task])
  clips=[lib.load_asset(p) for p in task.imported_object_paths if isinstance(lib.load_asset(p),unreal.AnimSequence)]
  if len(clips)!=1:raise RuntimeError('Expected one clip '+slot+'/'+label)
  clip=clips[0];clip.set_editor_property('enable_root_motion',False);rec.set_editor_property(field,clip);lib.save_loaded_asset(clip);lib.save_loaded_asset(mesh.skeleton)
  rows=[row for row in rows if (row['slot'],row['property'])!=(slot,field)]
  rows.append({'slot':slot,'source_action':label,'property':field,'clip':clip.get_path_name(),'skeleton':mesh.skeleton.get_path_name(),'seconds':clip.get_editor_property('sequence_length')})
 records[i]=rec
balance.set_editor_property('invaders',records);lib.save_loaded_asset(balance,False);(root/'Saved/Validation/mixamo_import.json').write_text(json.dumps(rows,indent=2));unreal.log('PIGSTY_MIXAMO_READY: '+str(len(rows))+' authored action clips, six preserved runtime meshes')
