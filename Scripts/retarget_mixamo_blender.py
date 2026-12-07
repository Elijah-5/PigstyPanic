"""Retarget six supplied clips with stable leg roll and continuous quaternion keys."""
from pathlib import Path
import bpy,json,shutil,hashlib,math,sys
from mathutils import Vector,Matrix,Quaternion
root=Path(__file__).resolve().parents[1]
slots=['02_farmhand','03_runner','04_heavy','05_captain','10_priest','11_slinger']
mapping={'pelvis':'Hips','spine':'Spine2','head':'Head'}
for target,source_side in [('L','Right'),('R','Left')]:
 for dst,src in [('arm','Arm'),('forearm','ForeArm'),('thigh','UpLeg'),('shin','Leg'),('foot','Foot')]:mapping[dst+'.'+target]=source_side+src
all_reports=json.loads((root/'Saved/Validation/mixamo_retarget.json').read_text()) if (root/'Saved/Validation/mixamo_retarget.json').exists() else {}
only=sys.argv[sys.argv.index('--only')+1].split(',') if '--only' in sys.argv else []
selected=sys.argv[sys.argv.index('--slots')+1].split(',') if '--slots' in sys.argv else slots
for label,output_name in [('Walking','Walk'),('Running','Run'),('Attack','Attack'),('Block8','Block'),('Block10','BlockAlt'),('Stand_and_Chat','Idle')]:
 if only and label not in only:continue
 source=Path('/Users/linjingyang/Downloads')/('Meshy_AI_Sunlit_Apron_Boy_20261205_animated_mixamo_'+label)
 archived=root/'SourceArt/AnimationSource'/label;archived.mkdir(parents=True,exist_ok=True)
 if not any(archived.glob('*.fbx')):
  for f in source.iterdir():
   if f.is_file() and f.suffix.lower() in ['.fbx','.png']:shutil.copy2(f,archived/f.name)
 for o in list(bpy.data.objects):bpy.data.objects.remove(o,do_unlink=True)
 source_fbx=next(archived.glob('*.fbx'));bpy.ops.import_scene.fbx(filepath=str(source_fbx))
 source_rig=next(o for o in bpy.data.objects if o.type=='ARMATURE');action=source_rig.animation_data.action
 first,last=map(int,action.frame_range);samples=[]
 for f in range(first,last+1):
  bpy.context.scene.frame_set(f);bpy.context.view_layer.update()
  samples.append({b.name:(source_rig.matrix_world@b.matrix).copy() for b in source_rig.pose.bones})
 source_height=max((source_rig.matrix_world@b.head_local).z for b in source_rig.data.bones)
 source_hips_z=samples[0]['mixamorig:Hips'].translation.z
 if label in ['Walking','Running']:samples[-1]={n:m.copy() for n,m in samples[0].items()}
 gain=1.0
 report={'source':str(archived.relative_to(root)),'source_sha256':hashlib.sha256(source_fbx.read_bytes()).hexdigest(),'source_action':action.name,'source_bones':len(source_rig.data.bones),'fps':30,'frames':len(samples),'seconds':(last-first)/30,'root_motion':'Horizontal root motion removed; target proportions and scaled vertical pelvis motion retained.','leg_roll':'Rest lateral axis projected onto aim plane; no ambiguous shortest-arc foot flip. Quaternion signs continuous, linear keys.','limb_motion_gain':gain,'clips':dict(all_reports.get(label,{}).get('clips',{}))}
 for slot in selected:
  bpy.ops.wm.open_mainfile(filepath=str(root/'SourceArt/Derived'/slot/'EditableRig.blend'))
  rig=next(o for o in bpy.data.objects if o.type=='ARMATURE');mesh=next(o for o in bpy.data.objects if o.type=='MESH')
  count=(len(mesh.data.vertices),len(mesh.data.polygons));uv=[tuple(x.uv) for x in mesh.data.uv_layers.active.data]
  rig.animation_data_create();rig.animation_data.action=bpy.data.actions.new(output_name+'Mixamo');rig.animation_data.action.use_fake_user=True
  bpy.context.scene.render.fps=30;bpy.context.scene.frame_start=1;bpy.context.scene.frame_end=len(samples)
  target_height=max(v.co.z for v in mesh.data.vertices)-min(v.co.z for v in mesh.data.vertices)
  # Parent-first matrices, with source aiming directions and target limb lengths.
  bones=sorted(rig.pose.bones,key=lambda b:len(b.parent_recursive));max_motion=0;previous={};max_leg_step=0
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
     if pb.name.startswith(('thigh.','shin.','foot.')):
      # A single-vector shortest arc has undefined roll near a 180-degree turn.
      # The running foot crosses that direction. A lateral pole fixes its roll.
      pole=rest.to_3x3().col[0].normalized();x=pole-aim*pole.dot(aim)
      if x.length<.01:x=Vector((0,1,0))-aim*aim.y
      x.normalize();z=x.cross(aim).normalized()
      rotation=Matrix((x,aim,z)).transposed().to_quaternion()
     else:rotation=rest_y.rotation_difference(aim)@rotation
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
    q=pb.rotation_quaternion.copy()
    if pb.name in previous:
     if q.dot(previous[pb.name])<0:q.negate();pb.rotation_quaternion=q
     if pb.name.startswith(('thigh.','shin.','foot.')):
      a=math.degrees(q.rotation_difference(previous[pb.name]).angle);max_leg_step=max(max_leg_step,min(a,360-a))
    previous[pb.name]=q
    pb.keyframe_insert('location',frame=frame);pb.keyframe_insert('rotation_quaternion',frame=frame);pb.keyframe_insert('scale',frame=frame)
   max_motion=max(max_motion,rig.pose.bones['forearm.L'].rotation_quaternion.angle)
  assert count==(len(mesh.data.vertices),len(mesh.data.polygons)) and uv==[tuple(x.uv) for x in mesh.data.uv_layers.active.data]
  for curve in rig.animation_data.action.fcurves:
   for key in curve.keyframe_points:key.interpolation='LINEAR'
  bpy.ops.object.select_all(action='DESELECT');rig.select_set(True);bpy.context.view_layer.objects.active=rig
  out=root/'SourceArt/Derived'/slot/(output_name+'.fbx')
  if output_name in ['Idle','Walk','Attack'] and out.exists():
   backup=out.with_name('Procedural'+out.name)
   if not backup.exists():shutil.copy2(out,backup)
  bpy.ops.export_scene.fbx(filepath=str(out),use_selection=True,object_types={'ARMATURE'},axis_forward='-Z',axis_up='Y',add_leaf_bones=False,bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0)
  bpy.ops.wm.save_as_mainfile(filepath=str(out.with_name('Editable'+output_name+'.blend')))
  report['clips'][slot]={'file':str(out.relative_to(root)),'bones':len(rig.data.bones),'frames':len(samples),'unchanged_vertices':count[0],'unchanged_polygons':count[1],'uv_preserved':True,'root_fixed':True,'forearm_max_angle':max_motion,'max_leg_step_degrees':max_leg_step}
 all_reports[label]=report
 print('RETARGETED',label,report['frames'],len(report['clips']))
(root/'Saved/Validation/mixamo_retarget.json').write_text(json.dumps(all_reports,indent=2))
print('MIXAMO_RETARGET_COMPLETE',len(all_reports),'source clips,',sum(len(r['clips']) for r in all_reports.values()),'target clips')
