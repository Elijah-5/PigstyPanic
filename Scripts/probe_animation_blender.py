"""Read supplied rig/clip metadata and sample bone motion without changing source files."""
from pathlib import Path
import json,sys,hashlib
import bpy
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
source=Path('/Users/linjingyang/Downloads/Meshy_AI_Sunlit_Apron_Boy_20261205_animated_mixamo_Block8')
fbx=next(source.glob('*.fbx'))
for o in list(bpy.data.objects):bpy.data.objects.remove(o,do_unlink=True)
bpy.ops.import_scene.fbx(filepath=str(fbx))
rig=next(o for o in bpy.data.objects if o.type=='ARMATURE');mesh=next(o for o in bpy.data.objects if o.type=='MESH')
report={'source':str(fbx),'sha256':hashlib.sha256(fbx.read_bytes()).hexdigest(),'bones':len(rig.data.bones),'bone_names':[b.name for b in rig.data.bones],'rig_matrix':[list(row) for row in rig.matrix_world],'vertices':len(mesh.data.vertices),'groups':[g.name for g in mesh.vertex_groups],'actions':[],'fps':bpy.context.scene.render.fps}
for action in bpy.data.actions:
 rig.animation_data.action=action
 first,last=map(float,action.frame_range)
 samples={}
 for frame in [first,first+(last-first)*.25,first+(last-first)*.5,last]:
  bpy.context.scene.frame_set(int(frame));bpy.context.view_layer.update()
  samples[str(frame)]={b.name:{'head':list(rig.matrix_world@b.head),'tail':list(rig.matrix_world@b.tail),'quaternion':list(b.rotation_quaternion)} for b in rig.pose.bones if any(x in b.name for x in ['Hips','Arm','ForeArm','UpLeg','Head','Spine2'])}
 report['actions'].append({'name':action.name,'range':[first,last],'samples':samples})
(root/'Saved/Validation/animation_probe.json').write_text(json.dumps(report,indent=2));print('ANIMATION_PROBE',len(rig.data.bones),[(a['name'],a['range']) for a in report['actions']],report['fps'])
