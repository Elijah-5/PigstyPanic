from pathlib import Path
import json
import bpy
from mathutils import Vector
ROOT=Path(__file__).resolve().parents[1]
report={}
for slot in ['09_corn_patch','07_corn_launcher','08_pumpkin_mortar','02_farmhand']:
 bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
 file=next((ROOT/'SourceArt/Incoming'/slot).glob('*.fbx'))
 bpy.ops.import_scene.fbx(filepath=str(file))
 obj=next(o for o in bpy.context.scene.objects if o.type=='MESH')
 bpy.context.view_layer.objects.active=obj;obj.select_set(True)
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 vertices=[v.co for v in obj.data.vertices]
 lo=[min(v[i] for v in vertices) for i in range(3)];hi=[max(v[i] for v in vertices) for i in range(3)]
 adjacent=[[] for v in vertices]
 for e in obj.data.edges:
  a,b=e.vertices;adjacent[a].append(b);adjacent[b].append(a)
 seen=set();components=[]
 for i in range(len(vertices)):
  if i in seen:continue
  todo=[i];seen.add(i);group=[]
  while todo:
   v=todo.pop();group.append(v)
   for n in adjacent[v]:
    if n not in seen:seen.add(n);todo.append(n)
  c=[vertices[v] for v in group]
  components.append({'count':len(group),'min':[min(v[k] for v in c) for k in range(3)],'max':[max(v[k] for v in c) for k in range(3)]})
 report[slot]={'bounds':[lo,hi],'vertices':len(vertices),'polygons':len(obj.data.polygons),'components':sorted(components,key=lambda x:-x['count'])[:20]}
(ROOT/'Saved/Validation/mesh_probe.json').write_text(json.dumps(report,indent=2))
print('PIGSTY_MESH_PROBE',json.dumps(report))
