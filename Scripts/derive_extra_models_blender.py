"""Split the three supplied support assets, keeping UVs and shared origins."""
from pathlib import Path
import json
import bpy,bmesh,numpy as np
from mathutils import Vector
root=Path(__file__).resolve().parents[1];out=root/'SourceArt/Derived';report=json.loads((root/'Saved/Validation/derived_models.json').read_text())
bpy.context.preferences.filepaths.save_version=0
# Reuse the mesh/export helpers without executing the character-generation passes.
helpers=(root/'Scripts/derive_models_blender.py').read_text().split('# Static parts keep')[0]
exec(compile(helpers,str(root/'Scripts/derive_models_blender.py'),'exec'))
# The helper header initializes its own report; reload the delivered derivatives.
report=json.loads((root/'Saved/Validation/derived_models.json').read_text())
for slot in ['12_mud_sprinkler','13_beehive','14_bee']:
 obj,file=load(slot);lo,hi=bounds(obj);folder=out/slot;folder.mkdir(exist_ok=True);sets={}
 source_faces=len(obj.data.polygons);source_uv=obj.data.uv_layers.active.data
 marker=obj.data.attributes.new(name='source_face',type='INT',domain='FACE')
 for f in obj.data.polygons:marker.data[f.index].value=f.index+1
 if slot!='14_bee':
  fraction=.79 if slot=='12_mud_sprinkler' else .27
  moving={f.index for f in obj.data.polygons if sum(obj.data.vertices[i].co.z for i in f.vertices)/len(f.vertices)>lo.z+(hi.z-lo.z)*fraction}
  sets={'Base':set(range(len(obj.data.polygons)))-moving,'Head' if slot=='12_mud_sprinkler' else 'Hive':moving}
 else:
  tex=bpy.data.images.load(str(file.with_suffix('.png')),check_existing=True);pixels=np.array(tex.pixels[:]).reshape(tex.size[1],tex.size[0],4);uv=obj.data.uv_layers.active.data;wing=set()
  for f in obj.data.polygons:
   t=sum((uv[i].uv for i in f.loop_indices),Vector((0,0)))/len(f.loop_indices);r,g,b=pixels[int(t.y*(tex.size[1]-1))%tex.size[1],int(t.x*(tex.size[0]-1))%tex.size[0],:3]
   if b>r*1.12 and g>r*1.05 and b>.35:wing.add(f.index)
  adjacency={i:set() for i in wing};edgefaces={}
  for f in obj.data.polygons:
   if f.index in wing:
    for key in f.edge_keys:edgefaces.setdefault(key,[]).append(f.index)
  for group in edgefaces.values():
   for i in group:adjacency[i].update(group)
  groups=[];seen=set()
  for start in wing:
   if start in seen:continue
   todo=[start];found=set();seen.add(start)
   while todo:
    n=todo.pop();found.add(n)
    for v in adjacency[n]:
     if v not in seen:seen.add(v);todo.append(v)
   groups.append(found)
  groups.sort(key=len,reverse=True)
  if len(groups)<2 or len(groups[1])<12:raise RuntimeError('Cannot identify two separate wings')
  # Include small disconnected color islands by their nearest large wing centroid.
  def center(group):return sum((sum((obj.data.vertices[v].co for v in obj.data.polygons[i].vertices),Vector())/len(obj.data.polygons[i].vertices) for i in group),Vector())/len(group)
  centers=[center(g) for g in groups[:2]];wings=[set(groups[0]),set(groups[1])]
  for g in groups[2:]:wings[min(range(2),key=lambda i:(center(g)-centers[i]).length_squared)].update(g)
  sets={'Body':set(range(len(obj.data.polygons)))-wing,'WingLeft':wings[0],'WingRight':wings[1]}
 if sum(map(len,sets.values()))!=source_faces or set().union(*sets.values())!=set(range(source_faces)):raise RuntimeError('Face partition does not match source')
 saved={}
 for name,faces in sets.items():
  part=split_faces(obj,faces,name)
  def uv_values(mesh,face):return sorted(tuple(round(float(x),5) for x in mesh.uv_layers.active.data[i].uv) for i in face.loop_indices)
  checked=0
  for face in part.data.polygons:
   old=part.data.attributes['source_face'].data[face.index].value-1
   if old>=0:
    if uv_values(obj.data,obj.data.polygons[old])!=uv_values(part.data,face):raise RuntimeError(f'{slot}/{name}: original UV changed')
    checked+=1
  if checked!=len(faces):raise RuntimeError('Source-face provenance lost')
  path=folder/(name+'.fbx');export([part],path);a,b=bounds(part)
  saved[name]={'file':str(path.relative_to(root)),'vertices':len(part.data.vertices),'polygons':len(part.data.polygons),'bounds':[list(a),list(b)],'source_file':file.name,'source_polygons':source_faces,'original_faces':len(faces),'uv_preserved':True}
 obj.hide_set(True);obj.hide_render=True
 bpy.ops.wm.save_as_mainfile(filepath=str(folder/'EditableParts.blend'));report['parts'][slot]=saved
(root/'Saved/Validation/derived_models.json').write_text(json.dumps(report,indent=2));print('PIGSTY_SUPPORT_PARTS_READY')
