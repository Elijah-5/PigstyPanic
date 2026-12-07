"""Create editable derivatives of user-owned Meshy assets. Originals and UVs are preserved."""
from pathlib import Path
import json, math, sys
import bpy, bmesh
import numpy as np
from mathutils import Vector, Quaternion
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'SourceArt/Derived';OUT.mkdir(parents=True,exist_ok=True)
bpy.context.preferences.filepaths.save_version=0
selected=set(sys.argv[sys.argv.index('--rig-slots')+1].split(',')) if '--rig-slots' in sys.argv else set()
report={'parts':{},'rigs':{},'segmentation_reference':'SourceArt/Reference/BlacksmithHigh/source.json','reference_use':'Normalized part boundaries guide shoulder, elbow, wrist and neck proportions. Runtime meshes remain the original low-poly topology.'}
if selected and (ROOT/'Saved/Validation/derived_models.json').exists():report=json.loads((ROOT/'Saved/Validation/derived_models.json').read_text())
def reset():
 for old in list(bpy.data.objects):bpy.data.objects.remove(old,do_unlink=True)
def load(slot):
 reset();file=next((ROOT/'SourceArt/Incoming'/slot).glob('*.fbx'))
 before=set(bpy.data.objects)
 bpy.ops.import_scene.fbx(filepath=str(file))
 fresh=[o for o in bpy.data.objects if o not in before and o.type=='MESH']
 if len(fresh)!=1:raise RuntimeError(f'{slot}: expected one freshly imported mesh, got {len(fresh)}')
 obj=fresh[0]
 bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 return obj,file

def export(objects,path,animation=False):
 bpy.ops.object.select_all(action='DESELECT')
 for obj in objects:obj.select_set(True)
 bpy.context.view_layer.objects.active=objects[0]
 bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={'MESH','ARMATURE'},
  axis_forward='-Z',axis_up='Y',add_leaf_bones=False,path_mode='AUTO',use_mesh_modifiers=True,
  bake_anim=animation,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,
  bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0)

def split_faces(obj,selected,name):
 clone=obj.copy();clone.data=obj.data.copy();bpy.context.collection.objects.link(clone);clone.name=name
 bm=bmesh.new();bm.from_mesh(clone.data);bm.faces.ensure_lookup_table()
 remove=[f for f in bm.faces if f.index not in selected]
 bmesh.ops.delete(bm,geom=remove,context='FACES')
 loose=[v for v in bm.verts if not v.link_faces]
 if loose:bmesh.ops.delete(bm,geom=loose,context='VERTS')
 # Close only small boundary openings; retain the authored UVs on all original faces.
 boundary=[e for e in bm.edges if e.is_boundary]
 if boundary:
  try:
   filled=bmesh.ops.holes_fill(bm,edges=boundary,sides=0)
   marker=bm.faces.layers.int.get('source_face')
   if marker:
    for face in filled.get('faces',[]):face[marker]=0
  except RuntimeError:pass
 bm.to_mesh(clone.data);bm.free();clone.data.update()
 return clone

def bounds(obj):
 coords=[v.co for v in obj.data.vertices]
 return Vector([min(v[i] for v in coords) for i in range(3)]),Vector([max(v[i] for v in coords) for i in range(3)])

# Static parts keep a common origin, so UE can rotate the barrel around an authored pivot.
for slot in ([] if selected else ['09_corn_patch','07_corn_launcher','08_pumpkin_mortar']):
 obj,file=load(slot);lo,hi=bounds(obj);height=hi.z-lo.z
 fractions=[((sum(obj.data.vertices[v].co.z for v in f.vertices)/len(f.vertices))-lo.z)/height for f in obj.data.polygons]
 cut=.18 if slot=='09_corn_patch' else .46 if slot=='07_corn_launcher' else .35
 moving={f.index for f,z in zip(obj.data.polygons,fractions) if z>cut}
 names=('Soil','Crops') if slot=='09_corn_patch' else ('Base','Barrel')
 folder=OUT/slot;folder.mkdir(exist_ok=True)
 parts={}
 for name,faces in [(names[0],set(range(len(obj.data.polygons)))-moving),(names[1],moving)]:
  part=split_faces(obj,faces,name);path=folder/(name+'.fbx');export([part],path)
  pmin,pmax=bounds(part);parts[name]={'file':str(path.relative_to(ROOT)),'vertices':len(part.data.vertices),'polygons':len(part.data.polygons),'bounds':[list(pmin),list(pmax)]}
  bpy.data.objects.remove(part,do_unlink=True)
 if slot=='09_corn_patch':
  image=bpy.data.images.load(str(file.with_suffix('.png')),check_existing=True)
  pixels=np.array(image.pixels[:],dtype=np.float32).reshape(image.size[1],image.size[0],4)
  uv=obj.data.uv_layers.active.data;yellow=set()
  for f,z in zip(obj.data.polygons,fractions):
   if z<.23:continue
   t=sum((uv[i].uv for i in f.loop_indices),Vector((0,0)))/len(f.loop_indices)
   rgb=pixels[int(t.y*(image.size[1]-1))%image.size[1],int(t.x*(image.size[0]-1))%image.size[0],:3]
   r,g,b=rgb
   if r>.20 and r>g*.9 and g>b*1.45 and g>.12:yellow.add(f.index)
  edge_faces={}
  for f in obj.data.polygons:
   for key in f.edge_keys:edge_faces.setdefault(key,[]).append(f.index)
  adjacent={i:set() for i in yellow}
  for group in edge_faces.values():
   ids=[i for i in group if i in yellow]
   for i in ids:adjacent[i].update(ids)
  seen=set();groups=[]
  for start in yellow:
   if start in seen:continue
   todo=[start];group=set();seen.add(start)
   while todo:
    n=todo.pop();group.add(n)
    for j in adjacent[n]:
     if j not in seen:seen.add(j);todo.append(j)
   groups.append(group)
  groups.sort(key=len,reverse=True)
  if not groups or len(groups[0])<15:raise RuntimeError('No usable corn-cob region identified')
  fruit=split_faces(obj,groups[0],'CornCob')
  pmin,pmax=bounds(fruit);center=(pmin+pmax)*.5
  for v in fruit.data.vertices:v.co-=center
  path=folder/'CornCob.fbx';export([fruit],path)
  parts['CornCob']={'file':str(path.relative_to(ROOT)),'vertices':len(fruit.data.vertices),'polygons':len(fruit.data.polygons),'color_region_polygons':len(groups[0]),'regions':[len(g) for g in groups[:8]]}
 report['parts'][slot]=parts
 bpy.ops.wm.save_as_mainfile(filepath=str(folder/'EditableParts.blend'))

# Shared low-bone-count humanoid rig with spatial weights; no original vertices or UVs are discarded.
def smooth(a,b,x):
 t=max(0,min(1,(x-a)/(b-a)));return t*t*(3-2*t)
def axis_rotation(pose,axis,angle):
 local=pose.bone.matrix_local.to_3x3().inverted()@Vector(axis)
 pose.rotation_mode='QUATERNION';pose.rotation_quaternion=Quaternion(local,angle)
for slot in (sorted(selected) if selected else ['02_farmhand','03_runner','04_heavy','05_captain','10_priest','11_slinger']):
 obj,file=load(slot);lo,hi=bounds(obj);factor=2/(hi.z-lo.z);center=(lo+hi)*.5
 for v in obj.data.vertices:v.co=Vector(((v.co.x-center.x)*factor,(v.co.y-center.y)*factor,(v.co.z-lo.z)*factor))
 H=2.;lo,hi=bounds(obj);W=hi.x-lo.x
 arm=bpy.data.armatures.new('PigstyHumanoid');rig=bpy.data.objects.new('PigstyRig',arm);bpy.context.collection.objects.link(rig)
 bpy.context.view_layer.objects.active=rig;rig.select_set(True);obj.select_set(False);bpy.ops.object.mode_set(mode='EDIT')
 def bone(name,head,tail,parent=None):
  b=arm.edit_bones.new(name);b.head=head;b.tail=tail
  if parent:b.parent=arm.edit_bones[parent]
 bone('root',(0,0,0),(0,0,.12*H));bone('pelvis',(0,0,.44*H),(0,0,.55*H),'root')
 bone('spine',(0,0,.55*H),(0,0,.66*H),'pelvis');bone('head',(0,0,.66*H),(0,0,.97*H),'spine')
 for sign,side in [(-1,'L'),(1,'R')]:
  hip=(sign*.105*H,0,.46*H);knee=(sign*.115*H,0,.23*H);ankle=(sign*.115*H,0,.055*H)
  bone('thigh.'+side,hip,knee,'pelvis');bone('shin.'+side,knee,ankle,'thigh.'+side)
  bone('foot.'+side,ankle,(sign*.115*H,-.10*H,.035*H),'shin.'+side)
  shoulder=(sign*.23*W,0,.64*H);elbow=(sign*.40*W,0,.45*H);hand=(sign*.45*W,0,.30*H)
  bone('arm.'+side,shoulder,elbow,'spine');bone('forearm.'+side,elbow,hand,'arm.'+side)
 bpy.ops.object.mode_set(mode='OBJECT')
 for b in arm.bones:obj.vertex_groups.new(name=b.name)
 for v in obj.data.vertices:
  x,y,z=v.co;side='L' if x<0 else 'R';ax=abs(x)
  weights={}
  leg=(1-smooth(.43*H,.53*H,z))*smooth(.025*H,.085*H,ax)
  arm_weight=smooth(.22*W+max(0,.60-z/H)*.18*H,.32*W+max(0,.60-z/H)*.18*H,ax)*(1-smooth(.60*H,.68*H,z))
  arm_weight*=smooth(.24*H,.30*H,z)
  leg*=1-arm_weight
  if leg:
   upper=smooth(.17*H,.30*H,z);foot=1-smooth(.04*H,.10*H,z)
   weights['thigh.'+side]=leg*upper;weights['shin.'+side]=leg*(1-upper)*(1-foot);weights['foot.'+side]=leg*(1-upper)*foot
  if arm_weight:
   upper=smooth(.40*H,.52*H,z);weights['arm.'+side]=arm_weight*upper;weights['forearm.'+side]=arm_weight*(1-upper)
  body=max(0,1-leg-arm_weight);head=smooth(.63*H,.71*H,z);spine=smooth(.47*H,.61*H,z)
  weights['head']=body*head;weights['spine']=body*(1-head)*spine;weights['pelvis']=body*(1-head)*(1-spine)
  total=sum(weights.values()) or 1
  for name,weight in weights.items():
   if weight>1e-5:obj.vertex_groups[name].add([v.index],weight/total,'REPLACE')
 modifier=obj.modifiers.new('PigstySkin','ARMATURE');modifier.object=rig;obj.parent=rig
 folder=OUT/slot;folder.mkdir(exist_ok=True)
 rig.animation_data_create();bpy.context.scene.render.fps=30
 export([rig,obj],folder/'Humanoid.fbx')
 clips={}
 for action_name,length in [('Idle',48),('Walk',32),('Attack',30)]:
  action=bpy.data.actions.new(action_name);action.use_fake_user=True;rig.animation_data.action=action
  bpy.context.scene.frame_start=1;bpy.context.scene.frame_end=length+1
  for frame in range(1,length+2):
   phase=2*math.pi*(frame-1)/length
   for pose in rig.pose.bones:pose.rotation_mode='QUATERNION';pose.rotation_quaternion=Quaternion();pose.location=(0,0,0)
   if action_name=='Walk':
    for sign,side in [(-1,'L'),(1,'R')]:
     wave=math.sin(phase+(math.pi if sign<0 else 0))
     axis_rotation(rig.pose.bones['thigh.'+side],(1,0,0),math.radians(22)*wave)
     axis_rotation(rig.pose.bones['shin.'+side],(1,0,0),-math.radians(24)*max(0,-wave))
     axis_rotation(rig.pose.bones['foot.'+side],(1,0,0),math.radians(8)*wave)
     axis_rotation(rig.pose.bones['arm.'+side],(1,0,0),-math.radians(17)*wave)
     axis_rotation(rig.pose.bones['forearm.'+side],(1,0,0),-math.radians(7)*(1+wave)*.5)
    axis_rotation(rig.pose.bones['spine'],(0,0,1),math.radians(3)*math.sin(phase))
    rig.pose.bones['root'].location=rig.pose.bones['root'].bone.matrix_local.to_3x3().inverted()@Vector((0,0,.009*H*(1-math.cos(phase*2))))
   elif action_name=='Attack':
    reach=(1-math.cos(phase))*.5
    for side in ['L','R']:
     axis_rotation(rig.pose.bones['arm.'+side],(1,0,0),math.radians(42)*reach)
     axis_rotation(rig.pose.bones['forearm.'+side],(1,0,0),math.radians(-18)*reach)
    axis_rotation(rig.pose.bones['spine'],(1,0,0),math.radians(5)*reach)
   else:
    axis_rotation(rig.pose.bones['spine'],(1,0,0),math.radians(.7)*math.sin(phase));rig.pose.bones['root'].location=rig.pose.bones['root'].bone.matrix_local.to_3x3().inverted()@Vector((0,0,.002*H*(1-math.cos(phase))))
   for pose in rig.pose.bones:
    pose.keyframe_insert(data_path='rotation_quaternion',frame=frame);pose.keyframe_insert(data_path='location',frame=frame)
  path=folder/(action_name+'.fbx');export([rig,obj],path,True);clips[action_name.lower()]=str(path.relative_to(ROOT))
 rig.animation_data.action=None;bpy.context.scene.frame_set(1)
 for pose in rig.pose.bones:pose.rotation_quaternion=Quaternion();pose.location=(0,0,0)
 bpy.ops.wm.save_as_mainfile(filepath=str(folder/'EditableRig.blend'))
 report['rigs'][slot]={'mesh':str((folder/'Humanoid.fbx').relative_to(ROOT)),'clips':clips,'bones':len(arm.bones),'vertices':len(obj.data.vertices),'note':'Shared procedural gait and spatial skin weights; inspect animated clothing and foot contact.'}
(ROOT/'Saved/Validation/derived_models.json').write_text(json.dumps(report,indent=2))
print('PIGSTY_DERIVATIVES_READY',json.dumps(report))
