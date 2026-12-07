"""Import derived low-poly parts, preserve original PBR materials, and bind shared transforms."""
from pathlib import Path
import json,unreal
root=Path(unreal.Paths.project_dir()).resolve()
lib=unreal.EditorAssetLibrary;tools=unreal.AssetToolsHelpers.get_asset_tools()
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
balance=lib.load_asset('/Game/Pigsty/Data/DA_Balance')
data=json.loads((root/'Saved/Validation/derived_models.json').read_text())
report=[]
def load_part(slot,name,file):
 options=unreal.FbxImportUI();options.set_editor_property('automated_import_should_detect_type',False)
 options.set_editor_property('import_as_skeletal',False);options.set_editor_property('import_mesh',True)
 options.set_editor_property('import_animations',False);options.set_editor_property('import_materials',False);options.set_editor_property('import_textures',False)
 options.set_editor_property('mesh_type_to_import',unreal.FBXImportType.FBXIT_STATIC_MESH)
 options.static_mesh_import_data.set_editor_property('combine_meshes',True)
 task=unreal.AssetImportTask();task.filename=str(root/file);task.destination_path='/Game/Pigsty/Models/'+slot+'/Parts'
 task.destination_name=name;task.options=options;task.automated=True;task.replace_existing=True;task.save=True
 tools.import_asset_tasks([task]);mesh=next((lib.load_asset(p) for p in task.imported_object_paths if isinstance(lib.load_asset(p),unreal.StaticMesh)),None)
 if not mesh:raise RuntimeError('Part failed: '+file)
 mat=lib.load_asset('/Game/Pigsty/Models/'+slot+'/M_'+slot)
 if not mat:raise RuntimeError('Missing original material: '+slot)
 for i in range(mesh.get_num_sections(0)):mesh.set_material(i,mat)
 lib.save_loaded_asset(mesh)
 return mesh

def bounds(mesh,rotation=None,scale=None,offset=None):
 actor=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,0,0));comp=actor.static_mesh_component;comp.set_static_mesh(mesh)
 if rotation:comp.set_relative_rotation(rotation,False,True)
 if scale:comp.set_relative_scale3d(scale)
 if offset:comp.set_relative_location(offset,False,True)
 origin,extent=actor.get_actor_bounds(False);actors.destroy_actor(actor)
 return origin,extent

records=list(balance.defenses)
for slot,parts in data['parts'].items():
 imported={name:load_part(slot,name,value['file']) for name,value in parts.items()}
 if slot=='14_bee':
  rotation=balance.bee_rotation
  boxes=[bounds(m,rotation) for m in imported.values()]
  low=min(o.z-e.z for o,e in boxes);high=max(o.z+e.z for o,e in boxes);factor=32/(high-low)
  scale=unreal.Vector(factor,factor,factor);offset=unreal.Vector(0,0,-low*factor)
  balance.bee_mesh=imported['Body'];balance.bee_wing_left=imported['WingLeft'];balance.bee_wing_right=imported['WingRight'];balance.bee_scale=scale;balance.bee_offset=offset
  body,_=bounds(imported['Body'],rotation,scale,offset)
  for name,field in [('WingLeft','bee_left_pivot'),('WingRight','bee_right_pivot')]:
   center,_=bounds(imported[name],rotation,scale,offset);balance.set_editor_property(field,unreal.Vector(body.x+(center.x-body.x)*.25,body.y+(center.y-body.y)*.25,center.z))
  report.append({'slot':slot,'parts':list(imported),'height_cm':32,'scale':factor});continue
 kind={'09_corn_patch':unreal.DefenseKind.CORN_PATCH,'07_corn_launcher':unreal.DefenseKind.CORN_LAUNCHER,'08_pumpkin_mortar':unreal.DefenseKind.PUMPKIN_MORTAR,'12_mud_sprinkler':unreal.DefenseKind.MUD_SPRINKLER,'13_beehive':unreal.DefenseKind.BEEHIVE}[slot]
 record=next(r for r in records if r.kind==kind)
 moving=imported['Crops' if slot=='09_corn_patch' else 'Head' if slot=='12_mud_sprinkler' else 'Hive' if slot=='13_beehive' else 'Barrel'];base=imported['Soil' if slot=='09_corn_patch' else 'Base']
 rotation=record.mesh_rotation
 boxes=[bounds(m,rotation) for m in [moving,base]]
 low=min(o.z-e.z for o,e in boxes);high=max(o.z+e.z for o,e in boxes)
 height=140 if slot=='09_corn_patch' else 150
 factor=height/(high-low);scale=unreal.Vector(factor,factor,factor);offset=unreal.Vector(0,0,-low*factor)
 origin,extent=bounds(moving,rotation,scale,offset)
 pivot=unreal.Vector(0,0,0) if slot=='09_corn_patch' else unreal.Vector(origin.x,origin.y,height*(.79 if slot=='12_mud_sprinkler' else .27 if slot=='13_beehive' else .46))
 record.mesh=moving;record.base_mesh=base;record.mesh_scale=scale;record.mesh_offset=offset;record.turret_pivot=pivot
 report.append({'slot':slot,'moving':moving.get_path_name(),'base':base.get_path_name(),'height_cm':height,'scale':factor,'pivot':str(pivot),'origin_z':low*factor+offset.z})
 if slot=='09_corn_patch':
  corn=imported['CornCob'];origin,extent=bounds(corn)
  factor=32/(extent.z*2)
  balance.set_editor_property('corn_pickup_mesh',corn);balance.set_editor_property('corn_pickup_scale',unreal.Vector(factor,factor,factor))
  balance.set_editor_property('corn_pickup_offset',unreal.Vector(-origin.x*factor,-origin.y*factor,-(origin.z-extent.z)*factor))
  balance.set_editor_property('corn_pickup_rotation',unreal.Rotator(pitch=0,yaw=0,roll=0))
balance.set_editor_property('defenses',records);lib.save_loaded_asset(balance)
(root/'Saved/Validation/part_import.json').write_text(json.dumps(report,indent=2))
unreal.log('PIGSTY_PARTS_READY: soil/crops, reusable corn cob, and two base/barrel pairs')
