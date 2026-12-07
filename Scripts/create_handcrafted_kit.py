"""Authored low-poly topology for three upgrade accessories, in centimetres.
Editable OBJ material sections and independent part exports; no generated/remeshed source.
"""
from pathlib import Path
import math,json
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'SourceArt/Handcrafted/UpgradeKit';OUT.mkdir(parents=True,exist_ok=True)
PALETTE={
 'ShieldGold':(.68,.40,.045),'ShieldFace':(.105,.14,.145),'ShieldLeaf':(.16,.34,.045),'ShieldMount':(.12,.075,.04),
 'PumpkinOrange':(.90,.23,.015),'PumpkinShade':(.72,.155,.009),'LeafGreen':(.10,.29,.025),'LeafEdge':(.20,.43,.05),
 'ReactorSeed':(.12,.31,.012),'ReactorEnergy':(.38,.63,.018),'ReactorShell':(.075,.052,.035),'ReactorRim':(.16,.115,.065)}
class Mesh:
 def __init__(self,name):self.name=name;self.v=[];self.f=[]
 def vertex(self,p):self.v.append(tuple(p));return len(self.v)-1
 def face(self,ids,mat,group):self.f.append((list(ids),mat,group))
 def ring(self,points):return [self.vertex(p) for p in points]
 def connect(self,a,b,mat,group):
  for i in range(len(a)):self.face([a[i],a[(i+1)%len(a)],b[(i+1)%len(b)],b[i]],mat(i) if callable(mat) else mat,group)
 def lathe(self,profile,n,mat,group,cap=True,close=False,lobes=0):
  rows=[]
  for radius,z in profile:
   rows.append(self.ring([(radius*(1+(.07*math.cos(lobes*t) if lobes else 0)) * math.cos(t),radius*(1+(.07*math.cos(lobes*t) if lobes else 0))*math.sin(t),z) for t in [2*math.pi*i/n for i in range(n)]]))
  for a,b in zip(rows,rows[1:]):self.connect(a,b,mat,group)
  if close:self.connect(rows[-1],rows[0],mat,group)
  elif cap:
   self.face(list(reversed(rows[0])),mat(0) if callable(mat) else mat,group);self.face(rows[-1],mat(0) if callable(mat) else mat,group)
  return rows
 def box(self,lo,hi,mat,group):
  ids=self.ring([(x,y,z) for x in [lo[0],hi[0]] for y in [lo[1],hi[1]] for z in [lo[2],hi[2]]])
  for q in [(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]:self.face([ids[i] for i in q],mat,group)
 def export(self,name=None,groups=None):
  name=name or self.name;faces=[f for f in self.f if groups is None or f[2] in groups];used=sorted(set(i for f,_,_ in faces for i in f));remap={v:i+1 for i,v in enumerate(used)}
  lines=['# Authored centimetres; +Z up. Independent parts are exported alongside the combined mesh.','mtllib '+name+'.mtl','o '+name]
  lines+=['v %.7g %.7g %.7g'%self.v[i] for i in used]
  # Explicit face normals keep each broad designed quad smooth across its diagonal.
  for ids,_,_ in faces:
   pts=[self.v[i] for i in ids];n=[0.,0.,0.]
   for a,b in zip(pts,pts[1:]+pts[:1]):
    n[0]+=(a[1]-b[1])*(a[2]+b[2]);n[1]+=(a[2]-b[2])*(a[0]+b[0]);n[2]+=(a[0]-b[0])*(a[1]+b[1])
   l=math.sqrt(sum(x*x for x in n));assert l>1.e-6,(name,ids)
   lines.append('vn %.7g %.7g %.7g'%tuple(x/l for x in n))
  previous=None
  for k,(ids,mat,group) in enumerate(faces):
   if previous!=(mat,group):lines+=['# part '+group,'usemtl '+mat,'s off'];previous=(mat,group)
   lines.append('f '+' '.join('%d//%d'%(remap[i],k+1) for i in ids))
  (OUT/(name+'.obj')).write_text('\n'.join(lines)+'\n')
  mats=sorted(set(m for _,m,_ in faces));(OUT/(name+'.mtl')).write_text('\n'.join('newmtl '+m+'\nKd '+' '.join(map(str,PALETTE[m]))+'\nillum 2\nNs 30\n' for m in mats))
  tri=sum(len(f)-2 for f,_,_ in faces);points=[self.v[i] for i in used]
  return {'file':name+'.obj','triangles':tri,'vertices':len(used),'parts':sorted(set(g for _,_,g in faces)),'material_slots':mats,'bounds_cm':[[min(p[j] for p in points) for j in range(3)],[max(p[j] for p in points) for j in range(3)]]}

# A broad bevelled kite, not a cube with a decal. Local +X is the front.
s=Mesh('FarmShield');outline=[(-29,32),(0,48),(29,32),(34,24),(34,-15),(0,-50),(-34,-15),(-34,24)]
# Viewed from +X, reverse the clockwise outline to get outward front normals.
outline=list(reversed(outline))
rows=[]
for x,k in [(2,.93),(4,1),(10,1),(13,.93),(13,.80),(10,.75),(2,.75)]:rows.append(s.ring([(x,y*k,z*k) for y,z in outline]))
for a,b in zip(rows,rows[1:]+rows[:1]):s.connect(a,b,'ShieldGold','Frame')
# Solid inset behind the raised leaf-V; broad faces remain perfectly planar.
back=s.ring([(2,y*.755,z*.755) for y,z in outline]);front=s.ring([(10,y*.755,z*.755) for y,z in outline]);s.connect(back,front,'ShieldFace','Inset');s.face(list(reversed(back)),'ShieldFace','Inset');s.face(front,'ShieldFace','Inset')
# Two wide wedge prisms form a raised V ridge, with genuine thickness.
for side in [-1,1]:
 q=[(side*25,18),(side*18,18),(0,-6),(0,-20)]
 if sum(q[i][0]*q[(i+1)%len(q)][1]-q[(i+1)%len(q)][0]*q[i][1] for i in range(len(q)))<0:q=list(reversed(q))
 a=s.ring([(10.3,y,z) for y,z in q]);b=s.ring([(14.5 if abs(y)<1 else 13,y,z) for y,z in q]);s.connect(a,b,'ShieldLeaf','LeafRidge');s.face(list(reversed(a)),'ShieldLeaf','LeafRidge');s.face(b,'ShieldLeaf','LeafRidge')
s.box((-11,-10,-15),(2,10,15),'ShieldMount','RearSocket')

# Squat six-lobed pumpkin with a bent stalk, seated in a bevelled leaf tray.
p=Mesh('PumpkinPod');p.lathe([(12,8),(25,13),(30,26),(28,40),(20,49),(7,53)],12,lambda i:'PumpkinShade' if i%4==2 else 'PumpkinOrange','Fruit',lobes=6)
centres=[(0,0,52,6.5),(0,0,60,6),(5,0,68,5.5),(12,0,70,4.8)];rings=[]
for x,y,z,r in centres:rings.append(p.ring([(x+r*math.cos(math.tau*i/6),y+r*math.sin(math.tau*i/6),z) for i in range(6)]))
for a,b in zip(rings,rings[1:]):p.connect(a,b,'LeafGreen','Stalk')
p.face(list(reversed(rings[0])),'LeafGreen','Stalk');p.face(rings[-1],'LeafGreen','Stalk')
tray=[(-32,-26),(-22,-30),(23,-30),(33,-22),(33,23),(23,30),(-23,30),(-33,22)];tr=[]
for z,k in [(0,.86),(4,1),(12,.94),(15,.78),(3,.65)]:tr.append(p.ring([(x*k,y*k,z) for x,y in tray]))
for i,(a,b) in enumerate(zip(tr,tr[1:]+tr[:1])):p.connect(a,b,'LeafEdge' if i==2 else 'LeafGreen','LeafCradle')

# Botanical reactor: one faceted seed, one open cup and one mounting socket.
r=Mesh('PumpkinReactor');r.lathe([(13,29),(22,36),(28,47),(27,64),(19,81),(7,92)],12,lambda i:'ReactorEnergy' if i in [0,11] else 'ReactorSeed','Seed')
r.lathe([(22,10),(32,16),(34,34),(30,40),(25,35),(23,18)],10,'ReactorShell','Cup',cap=False,close=True)
# A different material on the broad cup lip, no tiny screws or separate strips.
for i,(face,mat,g) in enumerate(r.f):
 if g=='Cup' and all(r.v[v][2]>=34 for v in face):r.f[i]=(face,'ReactorRim',g)
r.lathe([(12,0),(17,5),(17,10),(11,13)],8,'ReactorShell','Socket')

ghost=Mesh('FarmShieldGhost');ghost.v=[(y,z,x-5) for x,y,z in s.v];ghost.f=[(ids,'ShieldGold',group) for ids,_,group in s.f]
reports=[s.export(),p.export(),r.export()]
ghost_report=ghost.export()
extras=[s.export('ShieldPanelOnly',{'Frame','Inset','LeafRidge'}),s.export('ShieldSocket',{'RearSocket'}),p.export('PumpkinFruit',{'Fruit','Stalk'}),p.export('PumpkinLeafTray',{'LeafCradle'}),r.export('ReactorSeed',{'Seed'}),r.export('ReactorCup',{'Cup','Socket'})]
assert reports[0]['triangles']<=210 and reports[1]['triangles']<=400 and reports[2]['triangles']<=350,reports
manifest={'version':'handcrafted-kit-1','unit':'cm','new_meshy_models':0,'provenance':'Original manually authored topology generated from the editable Python source; imagegen concept references in SourceArt/Concepts/UpgradeKit-v1.','meshes':reports,'independent_parts':extras,'ghost_reuse':ghost_report,'pivots':{'FarmShield':'rear centre, front +X, up +Z','PumpkinPod':'centre of cradle bottom, up +Z','PumpkinReactor':'centre of mounting foot, energy stripe toward +X'},'palette_linear_rgb':PALETTE}
(OUT/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');print(json.dumps(reports,indent=2))
