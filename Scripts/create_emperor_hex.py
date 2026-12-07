"""Write an original 40-triangle honeycomb socket as an editable plain OBJ."""
from pathlib import Path
import math,json
root=Path(__file__).resolve().parents[1];out=root/'SourceArt/Derived/EmperorHive';out.mkdir(parents=True,exist_ok=True)
verts=[];faces=[]
# UE imports OBJ coordinates directly: the open face points along local +Z.
for radius,z in [(13,-16),(13,0),(9,0),(8,-6)]:
 for i in range(6):
  a=math.tau*i/6+math.pi/6;verts.append((math.cos(a)*radius,math.sin(a)*radius,z))
for ring in range(3):
 for i in range(6):faces.append(('EmperorEnergy' if ring==2 else 'EmperorShell',(ring*6+i,ring*6+(i+1)%6,(ring+1)*6+(i+1)%6,(ring+1)*6+i)))
faces.append(('EmperorEnergy',tuple(range(18,24))))
lines=['mtllib EmperorHexSocket.mtl','o EmperorHexSocket']+['v %g %g %g'%p for p in verts]
for material,face in faces:
 lines+=['usemtl '+material,'f '+' '.join(str(i+1) for i in face)]
(out/'EmperorHexSocket.obj').write_text('\n'.join(lines)+'\n');(out/'EmperorHexSocket.mtl').write_text('newmtl EmperorShell\nKd 0.02 0.01 0.03\nnewmtl EmperorEnergy\nKd 0.4 0.02 0.8\n')
tri=sum(len(face)-2 for _,face in faces)
(root/'Saved/Validation/emperor_hex_geometry.json').write_text(json.dumps({'triangles':tri,'vertices':len(verts),'original_procedural_mesh':True,'new_meshy_models':0},indent=2));print(tri)
