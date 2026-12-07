"""Broad hand-authored silhouette pieces, centimetres; no new Meshy model."""
from pathlib import Path
import math,json
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'SourceArt/Handcrafted/Tier5Evolution';OUT.mkdir(parents=True,exist_ok=True)
class Mesh:
 def __init__(self,name):self.name=name;self.v=[];self.f=[]
 def ring(self,p):start=len(self.v);self.v.extend(p);return list(range(start,len(self.v)))
 def face(self,ids,mat):self.f.append((list(ids),mat))
 def bridge(self,a,b,mat):
  for i in range(len(a)):self.face([a[i],a[(i+1)%len(a)],b[(i+1)%len(b)],b[i]],mat)
 def export(self):
  s=['# Hand-authored cm; base pivot at Z0, +Z grows upward.','mtllib '+self.name+'.mtl','o '+self.name]+['v %.5f %.5f %.5f'%tuple(p) for p in self.v]
  for ids,mat in self.f:
   pts=[self.v[j] for j in ids];n=[0.,0.,0.]
   for a,b in zip(pts,pts[1:]+pts[:1]):n[0]+=(a[1]-b[1])*(a[2]+b[2]);n[1]+=(a[2]-b[2])*(a[0]+b[0]);n[2]+=(a[0]-b[0])*(a[1]+b[1])
   l=math.sqrt(sum(t*t for t in n));assert l>1e-6,(self.name,ids);s.append('vn %.5f %.5f %.5f'%tuple(t/l for t in n))
  for i,(ids,mat) in enumerate(self.f):s+=['usemtl '+mat,'s off','f '+' '.join('%d//%d'%(j+1,i+1) for j in ids)]
  (OUT/(self.name+'.obj')).write_text('\n'.join(s)+'\n');mats=sorted({m for _,m in self.f});(OUT/(self.name+'.mtl')).write_text('\n'.join('newmtl '+m+'\nKd .2 .4 .1\nillum 2\n' for m in mats))
  return dict(name=self.name,triangles=sum(len(f)-2 for f,_ in self.f),material_slots=mats)
leaf=Mesh('EvolutionLeaf');front=leaf.ring([(0,0,0),(-12,0,18),(-17,0,40),(0,0,70),(17,0,40),(12,0,18)]);ridge=leaf.ring([(0,-7,30)])[0];back=leaf.ring([(x,3,z) for x,_,z in leaf.v[:6]])
for i in range(6):leaf.face([front[(i+1)%6],front[i],ridge],'Leaf')
leaf.face(back,'Leaf')
leaf.bridge(front,back,'Edge')
# Curled calyx with a broad central ridge; large geometry, no tiny veins.
c=Mesh('CalyxLeaf');rows=[]
for y,z,w in [(0,0,5),(2,18,14),(-3,42,20),(-18,66,16),(-38,76,10),(-48,65,3)]:rows.append(c.ring([(-w,y,z),(0,y-6,z+3),(w,y,z),(w,y+3,z),(0,y+3,z),(-w,y+3,z)]))
for a,b in zip(rows,rows[1:]):c.bridge(a,b,'Leaf')
c.face(list(reversed(rows[0])),'Edge');c.face(rows[-1],'Edge')
rock=Mesh('RootStone');rings=[]
for z,s in [(0,1),(15,1.05),(37,.64),(44,.28)]:rings.append(rock.ring([(32*s*math.cos(math.tau*i/7),23*s*math.sin(math.tau*i/7),z+(2 if i%2 else 0)) for i in range(7)]))
for a,b in zip(rings,rings[1:]):rock.bridge(a,b,'Stone')
rock.face(list(reversed(rings[0])),'Stone');rock.face(rings[-1],'Stone')
# One combined segmented ring (rather than ten draw-call objects), normal +X.
halo=Mesh('SolarHalo')
for i in range(6):
 a=(i/6+.025)*math.tau;b=((i+1)/6-.025)*math.tau
 p=[]
 for x in [0,2]:
  for rad,angle in [(40,a),(47,a),(47,b),(40,b)]:p.append((x,rad*math.cos(angle),rad*math.sin(angle)))
 ids=halo.ring(p)
 for q in [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]:halo.face([ids[j] for j in q],'Energy')
# One solid 28-triangle honey ribbon follows the stepped hive surface.
honey=Mesh('HoneyRiver');hr=[]
fitted=json.loads((OUT/'fitted-honey.json').read_text())
for row in fitted['ribbon']:
 p,n,t=row['position'],row['normal'],row['tangent'];points=[]
 for side,depth in [(-1,-.5),(-1,.5),(1,.5),(1,-.5)]:points.append([p[j]+side*t[j]+depth*n[j] for j in range(3)])
 hr.append(honey.ring(points))
for a,b in zip(hr,hr[1:]):honey.bridge(a,b,'Honey')
honey.face(list(reversed(hr[0])),'Honey');honey.face(hr[-1],'Honey')
rows=[m.export() for m in [leaf,c,rock,halo,honey]]
assert all(r['triangles']<200 for r in rows)
(OUT/'manifest.json').write_text(json.dumps({'new_meshy_models':0,'unit':'cm','meshes':rows},indent=2)+'\n');print(json.dumps(rows,indent=2))
