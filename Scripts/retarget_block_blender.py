"""Bake supplied Block8 motion onto the six existing 14-bone rigs; keep meshes/UVs unchanged."""
from pathlib import Path
import bpy,json,shutil,hashlib,math
from mathutils import Vector,Matrix,Quaternion
root=Path(__file__).resolve().parents[1]
source=Path('/Users/linjingyang/Downloads/Meshy_AI_Sunlit_Apron_Boy_20261205_animated_mixamo_Block8')
archived=root/'SourceArt/AnimationSource/Block8';archived.mkdir(parents=True,exist_ok=True)
for f in source.iterdir():
 if f.is_file() and f.suffix.lower() in ['.fbx','.png']:shutil.copy2(f,archived/f.name)
for o in list(bpy.data.objects):bpy.data.objects.remove(o,do_unlink=True)
bpy.ops.import_scene.fbx(filepath=str(next(archived.glob('*.fbx'))))
source_rig=next(o for o in bpy.data.objects if o.type=='ARMATURE');action=source_rig.animation_data.action
first,last=map(int,action.frame_range);samples=[]
for f in range(first,last+1):
 bpy.context.scene.frame_set(f);bpy.context.view_layer.update()
 samples.append({b.name:(source_rig.matrix_world@b.matrix).copy() for b in source_rig.pose.bones})
source_height=max((source_rig.matrix_world@b.head_local).z for b in source_rig.data.bones)
source_hips_z=samples[0]['mixamorig:Hips'].translation.z
mapping={'pelvis':'Hips','spine':'Spine2','head':'Head'}
# The original procedural rig uses anatomical left/right names opposite to the source's X convention.
for target,source_side in [('L','Right'),('R','Left')]:
 for dst,src in [('arm','Arm'),('forearm','ForeArm'),('thigh','UpLeg'),('shin','Leg'),('foot','Foot')]:mapping[dst+'.'+target]=source_side+src
report={'source':'SourceArt/AnimationSource/Block8','source_sha256':hashlib.sha256(next(archived.glob('*.fbx')).read_bytes()).hexdigest(),'source_bones':len(source_rig.data.bones),'fps':30,'frames':len(samples),'seconds':(last-first)/30,'root_motion':'Root stays fixed; only scaled vertical pelvis motion is retained.','left_right_mapping':'Source Right -> target .L because their original X conventions differ.','clips':{}}
slots=['02_farmhand','03_runner','04_heavy','05_captain','10_priest','11_slinger']
for slot in slots:
 bpy.ops.wm.open_mainfile(filepath=str(root/'SourceArt/Derived'/slot/'EditableRig.blend'))
 rig=next(o for o in bpy.data.objects if o.type=='ARMATURE');mesh=next(o for o in bpy.data.objects if o.type=='MESH')
 count=(len(mesh.data.vertices),len(mesh.data.polygons));uv=[tuple(x.uv) for x in mesh.data.uv_layers.active.data]
 rig.animation_data_create();rig.animation_data.action=bpy.data.actions.new('BlockMixamo');rig.animation_data.action.use_fake_user=True
 bpy.context.scene.render.fps=30;bpy.context.scene.frame_start=1;bpy.context.scene.frame_end=len(samples)
 target_height=max(v.co.z for v in mesh.data.vertices)-min(v.co.z for v in mesh.data.vertices)
 # Parent-first matrices, with source aiming directions and target limb lengths.
 bones=sorted(rig.pose.bones,key=lambda b:len(b.parent_recursive));max_motion=0
 for frame,pose in enumerate(samples,1):
  bpy.context.scene.frame_set(frame)
  for pb in bones:
   pb.rotation_mode='QUATERNION';pb.location=(0,0,0);pb.rotation_quaternion=Quaternion();pb.scale=(1,1,1)
   if pb.name=='root':continue
   src='mixamorig:'+mapping[pb.name];rest=pb.bone.matrix_local.copy();rotation=rest.to_quaternion()
   if pb.name in ['pelvis','spine','head']:
    delta=pose[src].to_quaternion()@samples[0][src].to_quaternion().inverted();rotation=delta@rotation
   else:
    rest_y=(rest.to_3x3()@Vector((0,1,0))).normalized();aim=(pose[src].to_3x3()@Vector((0,1,0))).normalized()
    rotation=rest_y.rotation_difference(aim)@rotation
   head=pb.bone.head_local.copy()
   if pb.parent:head=(pb.parent.matrix@pb.parent.bone.matrix_local.inverted())@head
   if pb.name=='pelvis':head.z+=(pose[src].translation.z-source_hips_z)*target_height/source_height
   pb.matrix=Matrix.LocRotScale(head,rotation,Vector((1,1,1)));bpy.context.view_layer.update()
  # Leave a tiny ground margin; do not copy source horizontal locomotion.
  bottom=min(rig.pose.bones['foot.'+s].tail.z for s in ['L','R'])
  if bottom<.015:
   rig.pose.bones['pelvis'].location.z+=.015-bottom;bpy.context.view_layer.update()
  for pb in bones:
   if pb.name=='root':pb.location=(0,0,0);pb.rotation_quaternion=Quaternion()
   pb.keyframe_insert('location',frame=frame);pb.keyframe_insert('rotation_quaternion',frame=frame);pb.keyframe_insert('scale',frame=frame)
  max_motion=max(max_motion,rig.pose.bones['forearm.L'].rotation_quaternion.angle)
 assert count==(len(mesh.data.vertices),len(mesh.data.polygons)) and uv==[tuple(x.uv) for x in mesh.data.uv_layers.active.data]
 bpy.ops.object.select_all(action='DESELECT');rig.select_set(True);bpy.context.view_layer.objects.active=rig
 out=root/'SourceArt/Derived'/slot/'Block.fbx'
 bpy.ops.export_scene.fbx(filepath=str(out),use_selection=True,object_types={'ARMATURE'},axis_forward='-Z',axis_up='Y',add_leaf_bones=False,bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0)
 bpy.ops.wm.save_as_mainfile(filepath=str(out.with_name('EditableBlock.blend')))
 report['clips'][slot]={'file':str(out.relative_to(root)),'bones':len(rig.data.bones),'frames':len(samples),'unchanged_vertices':count[0],'unchanged_polygons':count[1],'uv_preserved':True,'root_fixed':True,'forearm_max_angle':max_motion}
(root/'Saved/Validation/block_retarget.json').write_text(json.dumps(report,indent=2));print('RETARGET_BLOCK_COMPLETE',len(report['clips']))
