"""Use geometry bounds, not generated physics bodies, and compile skeletal material permutations."""
from pathlib import Path
import json,unreal
root=Path(unreal.Paths.project_dir()).resolve();lib=unreal.EditorAssetLibrary
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance');records=list(balance.invaders)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
slots={'02_farmhand':unreal.InvaderKind.FARMHAND,'03_runner':unreal.InvaderKind.RUNNER,'04_heavy':unreal.InvaderKind.HEAVY,'05_captain':unreal.InvaderKind.CAPTAIN}
heights={'02_farmhand':160,'03_runner':155,'04_heavy':175,'05_captain':165};report=[]
for slot,kind in slots.items():
 r=next(r for r in records if r.kind==kind)
 mesh=lib.load_asset('/Game/Pigsty/Models/'+slot+'/Humanoid');mat=lib.load_asset('/Game/Pigsty/Models/'+slot+'/M_'+slot)
 unreal.MaterialEditingLibrary.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
 unreal.MaterialEditingLibrary.recompile_material(mat);lib.save_loaded_asset(mat)
 materials=list(mesh.get_editor_property('materials'))
 for part in materials:part.set_editor_property('material_interface',mat)
 mesh.set_editor_property('materials',materials);lib.save_loaded_asset(mesh)
 actor=actors.spawn_actor_from_class(unreal.SkeletalMeshActor,unreal.Vector(0,0,0));c=actor.skeletal_mesh_component;c.set_skeletal_mesh(mesh)
 c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION);c.set_editor_property('component_use_fixed_skel_bounds',True)
 c.set_relative_rotation(r.mesh_rotation,False,True)
 origin,extent=actor.get_actor_bounds(False);factor=heights[slot]/(2*extent.z)
 r.mesh_scale=unreal.Vector(factor,factor,factor);r.mesh_offset=unreal.Vector(0,0,-(origin.z-extent.z)*factor)
 c.set_relative_scale3d(r.mesh_scale);c.set_relative_location(r.mesh_offset,False,True)
 final_origin,final_extent=actor.get_actor_bounds(False)
 actors.destroy_actor(actor)
 report.append({'slot':slot,'height_cm':final_extent.z*2,'floor_z':final_origin.z-final_extent.z,'scale':factor,'offset':str(r.mesh_offset),'skeletal_usage':True})
 unreal.log('PIGSTY_RIG_FIXED '+str(report[-1]))
balance.set_editor_property('invaders',records);lib.save_loaded_asset(balance)
(root/'Saved/Validation/rig_import.json').write_text(json.dumps(report,indent=2))
