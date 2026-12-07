"""Bake supplied local bone motion onto the matching full Meshy hierarchy.

No limb angle gains, shortened strides or joint clamps. Only remove horizontal
root travel because the game drives route movement itself.
"""
from pathlib import Path
import bpy,json,math,os,sys
from mathutils import Vector,Matrix,Quaternion
root=Path(__file__).resolve().parents[1]
slots=['02_farmhand','03_runner','04_heavy','05_captain','10_priest','11_slinger']
if os.environ.get('PIGSTY_ACTION_SLOTS'):slots=os.environ['PIGSTY_ACTION_SLOTS'].split(',')
if '--slots' in sys.argv:slots=sys.argv[sys.argv.index('--slots')+1].split(',')
bpy.context.preferences.filepaths.save_version=0
report_path=root/'Saved/Validation/meshy_full_actions.json'
rows=json.loads(report_path.read_text()) if report_path.exists() else {}
actions=[('Walking','Walk'),('Running','Run'),('Attack','Attack'),('Block8','Block'),('Block10','BlockAlt'),('Stand_and_Chat','Idle')]
if '--skills' in sys.argv:actions=[('Crouch_Charge_and_Throw','Throw'),('mage_soell_cast','Cast')]
for label,out in actions:
 for o in list(bpy.data.objects):bpy.data.objects.remove(o,do_unlink=True)
 file=next((root/'SourceArt/AnimationSource'/label).glob('*.fbx'));bpy.ops.import_scene.fbx(filepath=str(file))
 source=next(o for o in bpy.data.objects if o.type=='ARMATURE');mesh=next(o for o in bpy.data.objects if o.type=='MESH');action=source.animation_data.action
 points=[mesh.matrix_world@v.co for v in mesh.data.vertices];low=min(p.z for p in points);height=max(p.z for p in points)-low;factor=2/height
 first,last=map(int,action.frame_range);samples=[]
 hips_rest=source.matrix_world@source.data.bones['mixamorig:Hips'].head_local
 for f in range(first,last+1):
  bpy.context.scene.frame_set(f);bpy.context.view_layer.update()
  pose={b.name.replace('mixamorig:',''):(b.matrix_basis.to_quaternion().copy(),b.location.copy()*factor,b.scale.copy()) for b in source.pose.bones}
  delta=(source.matrix_world@source.pose.bones['mixamorig:Hips'].head-hips_rest)*factor
  samples.append((pose,delta))
 net=samples[-1][1]-samples[0][1]
 report={'source':str(file.relative_to(root)),'frames':len(samples),'fps':30,'limb_motion_gain':1.0,'method':'Supplied full-hierarchy local bone rotations; original amplitude. Horizontal root travel removed only.','clips':{}}
 for slot in slots:
  bpy.ops.wm.open_mainfile(filepath=str(root/'SourceArt/Derived'/slot/'EditableMeshyRig.blend'))
  rig=next(o for o in bpy.data.objects if o.type=='ARMATURE');rig.animation_data_create();rig.animation_data.action=bpy.data.actions.new('Meshy'+out);rig.animation_data.action.use_fake_user=True
  bpy.context.scene.render.fps=30;bpy.context.scene.frame_start=1;bpy.context.scene.frame_end=len(samples);prev={};max_leg_step=0
  for frame,(pose,delta) in enumerate(samples,1):
   bpy.context.scene.frame_set(frame)
   for pb in rig.pose.bones:
    q,loc,scale=pose[pb.name];q=q.copy()
    if pb.name in prev:
     if prev[pb.name].dot(q)<0:q.negate()
     if pb.name in ['LeftUpLeg','RightUpLeg','LeftLeg','RightLeg','LeftFoot','RightFoot']:
      a=math.degrees(q.rotation_difference(prev[pb.name]).angle);max_leg_step=max(max_leg_step,min(a,360-a))
    prev[pb.name]=q.copy();pb.rotation_mode='QUATERNION';pb.rotation_quaternion=q;pb.scale=scale
    pb.location=loc
    if pb.name=='Hips':
     t=(frame-1)/max(1,len(samples)-1)
     # Preserve cyclical hip sway and bob; remove only net locomotion drift.
     pb.location=pb.bone.matrix_local.to_3x3().inverted()@(delta-Vector((net.x*t,net.y*t,0)))
    for path in ['location','rotation_quaternion','scale']:pb.keyframe_insert(path,frame=frame)
  for curve in rig.animation_data.action.fcurves:
   for key in curve.keyframe_points:key.interpolation='LINEAR'
  folder=root/'SourceArt/Derived'/slot/'MeshyActions';folder.mkdir(exist_ok=True);fbx=folder/(out+'.fbx')
  bpy.ops.object.select_all(action='DESELECT');rig.select_set(True);bpy.context.view_layer.objects.active=rig
  bpy.ops.export_scene.fbx(filepath=str(fbx),use_selection=True,object_types={'ARMATURE'},axis_forward='-Z',axis_up='Y',add_leaf_bones=False,bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0)
  bpy.ops.wm.save_as_mainfile(filepath=str(folder/('Editable'+out+'.blend')))
  report['clips'][slot]={'file':str(fbx.relative_to(root)),'bones':len(rig.data.bones),'max_leg_step_degrees':max_leg_step}
 previous=rows.get(label,{}).get('clips',{});previous.update(report['clips']);report['clips']=previous
 rows[label]=report;print('FULL_MESHY_ACTION',label,len(samples))
(root/'Saved/Validation/meshy_full_actions.json').write_text(json.dumps(rows,indent=2))
print('FULL_MESHY_ACTIONS_READY')
