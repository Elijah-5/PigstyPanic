"""Import two supplied skill clips baked on each target's existing full skeleton."""
from pathlib import Path
import json
import unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools()
b=lib.load_asset('/Game/Pigsty/Data/DA_Balance');records=list(b.invaders);report=[]
for kind,slot,label in [(unreal.InvaderKind.PRIEST,'10_priest','Cast'),(unreal.InvaderKind.SABOTEUR,'18_saboteur','Throw')]:
 rec=next(r for r in records if r.kind==kind);opt=unreal.FbxImportUI();opt.automated_import_should_detect_type=False;opt.import_mesh=False;opt.import_as_skeletal=True;opt.import_animations=True;opt.import_materials=False;opt.import_textures=False;opt.skeleton=rec.mesh.skeleton;opt.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION
 t=unreal.AssetImportTask();t.filename=str(root/'SourceArt/Derived'/slot/'MeshyActions'/(label+'.fbx'));t.destination_path='/Game/Pigsty/Models/'+slot+'/SkillActions';t.destination_name=label;t.options=opt;t.automated=True;t.replace_existing=True;t.save=True;assets.import_asset_tasks([t]);clip=next(lib.load_asset(p) for p in t.imported_object_paths if isinstance(lib.load_asset(p),unreal.AnimSequence));clip.set_editor_property('enable_root_motion',False);lib.save_loaded_asset(clip,False);rec.skill=clip
 if kind==unreal.InvaderKind.SABOTEUR:rec.fire_windup=2
 report.append({'kind':str(kind),'clip':clip.get_path_name(),'duration':clip.get_editor_property('sequence_length'),'full_amplitude':True,'skeleton':rec.mesh.skeleton.get_path_name()})
b.invaders=records;lib.save_loaded_asset(b,False);(root/'Saved/Validation/skill_actions_import.json').write_text(json.dumps(report,indent=2))
unreal.log('PIGSTY_SKILL_ACTIONS_READY '+json.dumps(report))
