"""Read-only leg pose diagnostics for the reported animation deformation."""
from pathlib import Path
import bpy,json,math,sys
root=Path(__file__).resolve().parents[1]
report={}
for label in ['Idle','Walk','Run','Attack','Block','BlockAlt']:
 bpy.ops.wm.open_mainfile(filepath=str(root/'SourceArt/Derived/02_farmhand'/('Editable'+label+'.blend')))
 rig=next(o for o in bpy.data.objects if o.type=='ARMATURE');bones=rig.pose.bones
 data={'frames':[], 'max_step':{},'max_location':{},'negative_quat_steps':{}}
 previous={}
 for f in range(bpy.context.scene.frame_start,bpy.context.scene.frame_end+1):
  bpy.context.scene.frame_set(f);bpy.context.view_layer.update()
  for name in ['pelvis','thigh.L','shin.L','foot.L','thigh.R','shin.R','foot.R']:
   b=bones[name];q=b.rotation_quaternion.copy()
   if name in previous:
    angle=math.degrees(q.rotation_difference(previous[name]).angle);angle=min(angle,360-angle)
    data['max_step'][name]=max(data['max_step'].get(name,0),angle)
    if q.dot(previous[name])<0:data['negative_quat_steps'][name]=data['negative_quat_steps'].get(name,0)+1
   previous[name]=q
   data['max_location'][name]=max(data['max_location'].get(name,0),b.location.length)
  if f in [1,8,16,24,32]:data['frames'].append({'frame':f,'bones':{n:{'head':list(bones[n].head),'tail':list(bones[n].tail),'local_quat':list(bones[n].rotation_quaternion)} for n in ['thigh.L','shin.L','foot.L','thigh.R','shin.R','foot.R']}})
 report[label]=data
 print('LEG_DIAG',label,'step',data['max_step'],'location',data['max_location'])
output=sys.argv[sys.argv.index('--output')+1] if '--output' in sys.argv else 'leg_before.json'
(root/'Saved/Validation'/output).write_text(json.dumps(report,indent=2))
