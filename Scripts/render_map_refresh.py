#!/usr/bin/env python3
"""Render native-authored map data, not screenshots or artistic mockups."""
import json,shutil,sys,os
os.environ.setdefault("MPLCONFIGDIR","/private/tmp/pigsty-playtest-mpl")
sys.path.insert(0,"/private/tmp/pigsty-audit-plotting")
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle
ROOT=Path(__file__).resolve().parents[1];out=ROOT/'Docs/Validation/map-strength';out.mkdir(parents=True,exist_ok=True)
src=Path('/private/tmp/pigsty-panic-ue52/map-strength-map-stats-basic-profile/Saved/Validation/map-strength-campaign.json');data=json.loads(src.read_text());(out/'campaign.json').write_text(src.read_text())
def footprint(route):
 p=[(c['x'],c['y']) for c in route['corners']];w=route.get('widthCells',1);normal=lambda a,b:(-((b[1]>a[1])-(b[1]<a[1])),(b[0]>a[0])-(b[0]<a[0]));q=[]
 for i,c in enumerate(p):
  if i==0:n=normal(p[0],p[1])
  elif i==len(p)-1:n=normal(p[-2],p[-1])
  else:
   a,b=normal(p[i-1],p[i]),normal(p[i],p[i+1]);n=a if a==b else (a[0]+b[0],a[1]+b[1])
  q.append((c[0]+n[0]*(w-1),c[1]+n[1]*(w-1)))
 cells=set()
 for i in range(1,len(p)):
  points=[p[i-1],p[i],q[i-1],q[i]]
  cells.update((x,y) for x in range(min(z[0] for z in points),max(z[0] for z in points)+1) for y in range(min(z[1] for z in points),max(z[1] for z in points)+1))
 return cells
fig,axs=plt.subplots(2,3,figsize=(14,8),facecolor='#f5f2e4');colors=['#bd8550','#c9a16e','#a891ad']
for level,ax in zip(range(10,16),axs.flat):
 m=data['maps'][data['levels'][level-1]['mapIndex']];lo,hi=m['minimum'],m['maximum'];ax.set_facecolor('#d8e3ba')
 for x in range(lo['x']+1,hi['x']):
  for y in range(4,hi['y']):ax.add_patch(Rectangle((x-.5,y-.5),1,1,edgecolor='#c0cda5',facecolor='none',lw=.35))
 for i,r in enumerate(m['routes']):
  for x,y in footprint(r):ax.add_patch(Rectangle((x-.5,y-.5),1,1,facecolor=colors[i],edgecolor='none'))
  g=r['corners'][0];ax.text(g['x'],g['y'],f'G{i+1}',ha='center',va='center',fontsize=9,weight='bold',color='#243f36')
 ax.add_patch(Rectangle((11,0),2,2,facecolor='#d8754c'));ax.text(12,1,'HOME',ha='center',va='center',fontsize=7,color='white',weight='bold');ax.set_xlim(lo['x']-.5,hi['x']+.5);ax.set_ylim(hi['y']+.5,lo['y']-.5);ax.set_aspect('equal');ax.set_xticks([]);ax.set_yticks([]);ax.set_title(f"{level} | {m['name']}\n{hi['x']-lo['x']+1} x {hi['y']-lo['y']+1} cells | roads "+'/'.join(str(r['widthCells']) for r in m['routes']),fontsize=10)
fig.suptitle('Late-game layouts | Full cells between roads | Each cell = 2 m',fontsize=15);fig.tight_layout(rect=[0,0,1,.95]);fig.savefig(out/'late-maps.png',dpi=150);plt.close(fig)
fig,axs=plt.subplots(2,3,figsize=(14,7),facecolor='#f5f2e4');tiercolors={1:'#819a65',2:'#d4a24d',3:'#dd7d52',4:'#9972b0',5:'#3c3866'}
for level,ax in zip(range(10,16),axs.flat):
 s=data['levels'][level-1];ax.set_facecolor('#fffdf5')
 for i,w in enumerate(s['waves']):
  for e in w['spawns']:
   if e['tier']==5 or e.get('bossEscort'):continue
   ax.scatter(e['atTime'],i+1+.06*e['lane'],s=12,c=tiercolors[e['tier']],alpha=.65)
  if any(e['tier']==5 for e in w['spawns']):ax.text(2,i+1,'BOSS PHASE',fontsize=8,color='#51436b',va='center')
  if w['recovery']:ax.axhspan(i+.7,i+1.3,color='#c4e0ce',alpha=.3,zorder=-1)
 ax.set_title(f'{level} | {s["title"]}',fontsize=11);ax.set_ylim(8.5,.5);ax.set_yticks(range(1,9));ax.set_xlabel('Deployment time / s');ax.set_ylabel('Wave');ax.grid(axis='x',alpha=.15)
fig.suptitle('Reworked deployment rhythms | Green bands: recovery | Boss entry uses phase gates',fontsize=14);fig.tight_layout(rect=[0,0,1,.94]);fig.savefig(out/'late-wave-timing.png',dpi=150);plt.close(fig)
print('Saved native layout and spawn-timing figures.')
