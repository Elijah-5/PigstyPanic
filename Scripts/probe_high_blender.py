from pathlib import Path
import json,bpy
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.fbx(filepath=str(next((root/'SourceArt/Reference/BlacksmithHigh').glob('*.fbx'))))
parts=[]
for o in bpy.context.scene.objects:
 if o.type!='MESH':continue
 c=[o.matrix_world@v.co for v in o.data.vertices]
 parts.append({'name':o.name,'vertices':len(c),'polygons':len(o.data.polygons),'min':[min(v[k] for v in c) for k in range(3)],'max':[max(v[k] for v in c) for k in range(3)]})
(root/'Saved/Validation/high_reference.json').write_text(json.dumps(parts,indent=2))
print('PIGSTY_HIGH_REFERENCE',json.dumps(parts))
