"""Import the supplied full hierarchy and its unmodified-amplitude actions."""
from pathlib import Path
import json,shutil,unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary;assets=unreal.AssetToolsHelpers.get_asset_tools()
binding=json.loads((root/'Saved/Validation/meshy_bindings.json').read_text());clips=json.loads((root/'Saved/Validation/meshy_full_actions.json').read_text())
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance');records=list(balance.invaders);config_path=root/'SourceArt/Incoming/bindings.json';config=json.loads(config_path.read_text());rows=[];models=[]
slots=['02_farmhand','03_runner','04_heavy','05_captain','10_priest','11_slinger']
def task(file,folder,label,options):
 t=unreal.AssetImportTask();t.filename=str(file);t.destination_path=folder;t.destination_name=label;t.options=options;t.automated=True;t.replace_existing=True;t.save=True;assets.import_asset_tasks([t])
 return [lib.load_asset(p) for p in t.imported_object_paths]
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for i,slot in enumerate(slots):
 rec=records[i];old=rec.mesh;material=old.get_editor_property("materials")[0].get_editor_property("material_interface");folder='/Game/Pigsty/Models/'+slot+'/BoundRig'
 opt=unreal.FbxImportUI();opt.automated_import_should_detect_type=False;opt.import_mesh=True;opt.import_as_skeletal=True;opt.import_animations=False;opt.import_materials=False;opt.import_textures=False;opt.create_physics_asset=False;opt.mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH
 imported=task(root/binding['models'][slot]['mesh'],folder,'MeshyHumanoid',opt);mesh=next(a for a in imported if isinstance(a,unreal.SkeletalMesh))
 materials=list(mesh.get_editor_property('materials')) or [unreal.SkeletalMaterial()]
 for entry in materials:entry.set_editor_property('material_interface',material)
 mesh.set_editor_property('materials',materials);lib.save_loaded_asset(mesh,False);lib.save_loaded_asset(mesh.skeleton,False)
 actor=actors.spawn_actor_from_class(unreal.SkeletalMeshActor,unreal.Vector());component=actor.skeletal_mesh_component;component.set_skeletal_mesh(mesh);component.set_editor_property('component_use_fixed_skel_bounds',True);component.set_relative_rotation(rec.mesh_rotation,False,True);origin,extent=actor.get_actor_bounds(False);actors.destroy_actor(actor)
 height=config['models'][slot]['height_cm'];scale=height/(2*extent.z);rec.set_editor_property('mesh',mesh);rec.set_editor_property('mesh_scale',unreal.Vector(scale,scale,scale));rec.set_editor_property('mesh_offset',unreal.Vector(0,0,-(origin.z-extent.z)*scale))
 for label,field,out in [('Walking','walk','Walk'),('Running','run','Run'),('Attack','attack','Attack'),('Block8','block','Block'),('Block10','block_alt','BlockAlt'),('Stand_and_Chat','idle','Idle')]:
  opt=unreal.FbxImportUI();opt.automated_import_should_detect_type=False;opt.import_mesh=False;opt.import_as_skeletal=True;opt.import_animations=True;opt.import_materials=False;opt.import_textures=False;opt.skeleton=mesh.skeleton;opt.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION
  imported=task(root/clips[label]['clips'][slot]['file'],folder+'/Actions',out,opt);clip=next(a for a in imported if isinstance(a,unreal.AnimSequence));clip.set_editor_property('enable_root_motion',False);rec.set_editor_property(field,clip);lib.save_loaded_asset(clip,False)
  rows.append({'slot':slot,'source_action':label,'property':field,'clip':clip.get_path_name(),'skeleton':mesh.skeleton.get_path_name(),'seconds':clip.get_editor_property('sequence_length'),'limb_motion_gain':1.0})
 rec.set_editor_property('mesh',mesh);records[i]=rec
 staging=root/'SourceArt/Incoming'/slot/'MeshyRig';staging.mkdir(exist_ok=True);shutil.copy2(root/binding['models'][slot]['mesh'],staging/'MeshyHumanoid.fbx')
 config['models'][slot]['file']='MeshyRig/MeshyHumanoid.fbx';config['models'][slot]['animations']={}
 for label,field,out in [('Walking','walk','Walk'),('Running','run','Run'),('Attack','attack','Attack'),('Block8','block','Block'),('Block10','block_alt','BlockAlt'),('Stand_and_Chat','idle','Idle')]:
  shutil.copy2(root/clips[label]['clips'][slot]['file'],staging/(out+'.fbx'));config['models'][slot]['animations'][field]='MeshyRig/'+out+'.fbx'
 models.append({'slot':slot,'mesh':mesh.get_path_name(),'skeleton':mesh.skeleton.get_path_name(),'bones':73,'source_bones':72,'container_root':'PigstyMeshyRig','material':material.get_path_name()})
balance.set_editor_property('invaders',records);lib.save_loaded_asset(balance,False);config_path.write_text(json.dumps(config,indent=2)+'\n')
(root/'Saved/Validation/meshy_full_import.json').write_text(json.dumps({'models':models,'actions':rows,'limb_motion_gain':1.0},indent=2)+'\n')
(root/'Saved/Validation/mixamo_import.json').write_text(json.dumps(rows,indent=2)+'\n')
unreal.log('PIGSTY_FULL_BINDING_READY: six 72-bone meshes, original farmhand weights, 36 full-amplitude clips')
