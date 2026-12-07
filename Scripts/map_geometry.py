"""Shared whole-grid geometry and dual-route coverage audit."""
import math,itertools
def normal(a,b):
 def sg(x):return (x>0)-(x<0)
 return (-sg(b[1]-a[1]),sg(b[0]-a[0]))

def geometry(r):
 p=[(a['x'],a['y']) for a in r['corners']];w=r['widthCells'];q=[]
 for i,a in enumerate(p):
  n=normal(p[0],p[1]) if i==0 else normal(p[-2],p[-1]) if i==len(p)-1 else None
  if n is None:
   u=normal(p[i-1],a);v=normal(a,p[i+1]);n=u if u==v else (u[0]+v[0],u[1]+v[1])
  q.append((a[0]+n[0]*(w-1),a[1]+n[1]*(w-1)))
 road=set();samples=[];length=0
 for i in range(1,len(p)):
  a,b=p[i-1],p[i];c,d=q[i-1],q[i]
  for x in range(min(a[0],b[0],c[0],d[0]),max(a[0],b[0],c[0],d[0])+1):
   for y in range(min(a[1],b[1],c[1],d[1]),max(a[1],b[1],c[1],d[1])+1):road.add((x,y))
  u=((a[0]+c[0]),(a[1]+c[1]));v=((b[0]+d[0]),(b[1]+d[1]));l=math.dist(u,v);length+=l;n=max(1,math.ceil(l/.35));dx,dy=v[0]-u[0],v[1]-u[1];nx,ny=-dy/max(l,1e-9),dx/max(l,1e-9)
  for k in range(n):
   t=(k+.5)/n;cols=[]
   for band in range(w):
    start,end=(a,b) if band==0 else (c,d)
    for offset in (-.34,0,.34):cols.append((2*(start[0]+(end[0]-start[0])*t)+nx*offset,2*(start[1]+(end[1]-start[1])*t)+ny*offset))
   samples.append((cols,l/n))
 return road,samples,length

def audit(m):
 rs=[geometry(r) for r in m['routes']];occ=set().union(*(r[0] for r in rs));overlap=sum(len(a[0]&b[0]) for a,b in itertools.combinations(rs,2));legal={(x,y) for x in range(m['minimum']['x']+1,m['maximum']['x']) for y in range(4,min(20,m['maximum']['y'])) if (x,y) not in occ};zones=[]
 for zi,(lo,hi) in enumerate(m.get("audit_windows",[(13,17),(9,12),(4,8)])):
  sites=[]
  for cell in legal:
   if not lo<=cell[1]<=hi:continue
   cov=[]
   for road,samples,l in rs:
    cov.append(sum(weight*sum(math.dist((cell[0]*2,cell[1]*2),p)<=7 for p in cols)/len(cols) for cols,weight in samples if lo*2-.5<=sum(p[1] for p in cols)/len(cols)<=hi*2+.5))
   for a,b in itertools.combinations(range(len(rs)),2):
    score=min(cov[a],cov[b]);patch=any(all((x+xx,y+yy) in legal for xx in (0,1) for yy in (0,1)) for x in (cell[0]-1,cell[0]) for y in (cell[1]-1,cell[1]))
    if score>=6 and patch:sites.append(dict(cell=cell,lanes=[a,b],coverage_m=[round(cov[a],2),round(cov[b],2)],minimum=score))
  sites.sort(key=lambda s:(-s['minimum'],abs(s['cell'][1]-(lo+hi)/2),abs(s['cell'][0]-12)))
  chosen=sites[0] if sites else None
  zones.append(dict(stage=['front','middle','rear'][zi],sites=sites,chosen=chosen))
 return dict(overlap_cells=overlap,lengths_m=[round(r[2],2) for r in rs],zones=zones,road_cells=len(occ),legal_sites=len(legal))
