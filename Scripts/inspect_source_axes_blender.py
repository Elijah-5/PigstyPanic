from pathlib import Path
import bpy
from mathutils import Vector
r=Path(__file__).resolve().parents[1]
for o in list(bpy.data.objects):bpy.data.objects.remove(o,do_unlink=True)
bpy.ops.import_scene.fbx(filepath=str(next((r/'SourceArt/AnimationSource/Running').glob('*.fbx'))))
rig=next(o for o in bpy.data.objects if o.type=='ARMATURE')
for n in ['Hips','LeftUpLeg','RightUpLeg','LeftLeg','RightLeg','LeftFoot','RightFoot','LeftToeBase']:
 b=rig.data.bones['mixamorig:'+n];m=rig.matrix_world@b.matrix_local
 print('AXIS',n,'head',list(rig.matrix_world@b.head_local),'tail',list(rig.matrix_world@b.tail_local),'x',list(m.to_3x3().col[0].normalized()),'y',list(m.to_3x3().col[1].normalized()))
for f in range(1,21):
 bpy.context.scene.frame_set(f);bpy.context.view_layer.update()
 for s in ['Left','Right']:
  b=rig.pose.bones['mixamorig:'+s+'Foot'];m=rig.matrix_world@b.matrix
  print('FOOT',f,s,list(m.to_3x3().col[1].normalized()))
