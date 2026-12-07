#!/usr/bin/env python3
from pathlib import Path
import json,sys,os,argparse
sys.path.insert(0,'/private/tmp/pigsty-audit-plotting');os.environ.setdefault('MPLCONFIGDIR','/private/tmp/pigsty-playtest-mpl')
import matplotlib;matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle,Circle
from author_strategy_maps import geometry
ROOT=Path(__file__).resolve().parents[1];parser=argparse.ArgumentParser();parser.add_argument('--input',type=Path,default=ROOT/'Config/Maps/strategy-layouts.json');parser.add_argument('--output',type=Path,default=ROOT/'Docs/Validation/core-defense/maps');args=parser.parse_args();data=json.loads(args.input.read_text());maps=data['maps'];version=data.get('version','unknown');out=args.output;out.mkdir(parents=True,exist_ok=True)
def draw(ax,m,i):
 ax.set_facecolor('#d9e2b7');mn,mx=m['minimum'],m['maximum'];ax.set_xlim(mn['x']-.5,mx['x']+.5);ax.set_ylim(mx['y']+.5,mn['y']-.5);ax.set_aspect('equal')
 # Coordinates identify cell centres. Grid lines belong on the cell edges,
 # matching CellToWorld / WorldToCell and the in-game construction grid.
 ax.set_xticks([x-.5 for x in range(mn['x'],mx['x']+2)]);ax.set_yticks([y-.5 for y in range(mn['y'],mx['y']+2)]);ax.tick_params(labelbottom=False,labelleft=False,length=0);ax.set_axisbelow(False);ax.grid(color='#8e9c78',alpha=.45,lw=.5)
 for j,r in enumerate(m['routes']):
  road,_,_=geometry(r)
  for x,y in road:ax.add_patch(Rectangle((x-.5,y-.5),1,1,color=['#b6874f','#ccad79','#a794ac'][j],zorder=2))
  p=r['corners'][0];ax.text(p['x'],p['y'],f'G{j+1}',fontsize=8,ha='center',color='#163a2d',fontweight='bold',zorder=6)
 for j,z in enumerate(m['strategyZones']):
  x,y=z['cell']['x'],z['cell']['y'];color=['#dbb12c','#208f8b','#4f6ea5'][j];ax.add_patch(Circle((x,y),1.5,facecolor=color,edgecolor=color,alpha=.22,zorder=3));ax.text(x,y,['F','M','R'][j],ha='center',va='center',fontsize=9,fontweight='bold',color='#15372e',zorder=6)
  for p in z['sites']:ax.plot(p['x'],p['y'],'.',ms=2,color=color,zorder=4)
 if i>=3:
  for p in m['fieldSites']:ax.plot(p['x'],p['y'],'*',ms=8,color='#ffe145',mec='#624918',mew=.5,zorder=7)
 for c in m.get('reservedCells',[]):ax.add_patch(Rectangle((c['x']-.5,c['y']-.5),1,1,color='#d66d47',zorder=3))
 ax.text(12,1,'HOME',color='white',ha='center',va='center',fontsize=6,zorder=7)
 ax.set_title(f'{i+1}. {m["name"]}',fontsize=10,pad=6)
fig,axs=plt.subplots((len(maps)+3)//4,4,figsize=(20,5*((len(maps)+3)//4)));fig.patch.set_facecolor('#f5f2e4')
for i,(ax,m) in enumerate(zip(axs.flat,maps)):draw(ax,m,i)
fig.suptitle(version+' | Shared fire positions at three stages | F: front, M: middle, R: rear\nDots: legal shared sites for 7m range | Stars: optional task sites | One cell = 2m',fontsize=13,y=.995);fig.tight_layout(rect=(0,0,1,.965));fig.savefig(out/('all-maps-'+version+'.png'),dpi=160);plt.close(fig)
for i,m in enumerate(maps):
 fig,ax=plt.subplots(figsize=(7,6));draw(ax,m,i);fig.tight_layout();fig.savefig(out/f'map-{i+1:02d}-{version}.png',dpi=150);plt.close(fig)
print(out/('all-maps-'+version+'.png'))
