#!/usr/bin/env python3
"""Render any real run with its own map and timestamps; never borrow current geometry."""
import argparse,contextlib,io,json,os,sys
from pathlib import Path
os.environ.setdefault('MPLCONFIGDIR','/private/tmp/pigsty-playtest-mpl')
sys.path.insert(0,'/private/tmp/pigsty-audit-plotting')
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle
from matplotlib import font_manager
from analyze_latest_playtest import review
from author_strategy_maps import geometry
ROOT=Path(__file__).resolve().parents[1]

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--run',type=Path);p.add_argument('--output',type=Path,default=ROOT/'Docs/Validation/playtest-latest');a=p.parse_args()
 if not a.run:
  paths=[x for x in (Path.home()/'Library/Application Support/Epic/PigstyPanic/Saved/Playtests').glob('*/run.json') if not json.loads(x.read_text()).get('diagnostic',True)]
  if not paths:raise SystemExit('No real local playtest found')
  a.run=max(paths,key=lambda x:x.stat().st_mtime)
 with contextlib.redirect_stdout(io.StringIO()):r,d=review(a.run,a.output)
 for f in ['/System/Library/Fonts/PingFang.ttc','/System/Library/Fonts/Supplemental/Arial Unicode.ttf']:
  if Path(f).exists():font_manager.fontManager.addfont(f);plt.rcParams['font.family']=font_manager.FontProperties(fname=f).get_name();break
 plt.rcParams['axes.unicode_minus']=False
 context=r['map_context'];version=d['balance_version'];result={'won':'胜利','lost':'失败','quit':'退出','unfinished':'未完成','in_progress':'进行中'}[r['summary']['end_reason']]
 title=f"第{d['level']}关 · {version} · {result}"
 active=[x for x in d['timeline'] if x['phase']=='EPigstyPhase::WaveActive'];fig,axs=plt.subplots(3,1,figsize=(12,8),layout='constrained')
 for ax,key,label,color in zip(axs,['sty_health','pressure','corn'],['猪圈生命','瞬时压力代理','可用玉米'],['#329781','#d69035','#819b42']):
  ax.plot([x['battle_time'] for x in active],[x[key] for x in active],color=color);ax.set_ylabel(label);ax.grid(alpha=.2)
  for w in r['waves']:ax.axvline(w['battle_start'],color='#b3c5ba',lw=.7)
 axs[-1].set_xlabel('累计战斗秒数；不含准备与暂停');fig.suptitle(title);fig.savefig(a.output/'combat-timeline.png',dpi=150);plt.close(fig)
 towers=sorted(r['towers'],key=lambda x:x['contribution_points']);fig,ax=plt.subplots(figsize=(11,max(4,len(towers)*.28)),layout='constrained');ys=list(range(len(towers)))
 ax.barh(ys,[t['output_points'] for t in towers],color='#d8a134',label='输出');ax.barh(ys,[t['support_points'] for t in towers],left=[t['output_points'] for t in towers],color='#329781',label='辅助');ax.set_yticks(ys,[f"#{t['source']} {t['name']}"for t in towers],fontsize=9);ax.set_xlabel('本局贡献点；不是性价比评分');ax.legend();ax.set_title(title);fig.savefig(a.output/'tower-contributions.png',dpi=150);plt.close(fig)
 snapshot=context.get('map_snapshot');map_image=None
 if snapshot:
  m=snapshot;fig,axs=plt.subplots(1,3,figsize=(15,5),layout='constrained');mn,mx=m['minimum'],m['maximum']
  for ax,through in zip(axs,[1,2,3]):
   ax.set_facecolor('#d9e2b7');ax.set_aspect('equal');ax.set_xlim(mn['x']-.5,mx['x']+.5);ax.set_ylim(mx['y']+.5,mn['y']-.5);ax.set_xticks([x-.5 for x in range(mn['x'],mx['x']+2)]);ax.set_yticks([y-.5 for y in range(mn['y'],mx['y']+2)]);ax.tick_params(labelbottom=False,labelleft=False,length=0);ax.set_axisbelow(False);ax.grid(alpha=.3,lw=.5)
   for lane,route in enumerate(m['routes']):
    for x,y in geometry(route)[0]:ax.add_patch(Rectangle((x-.5,y-.5),1,1,facecolor=['#b8894c','#c3a372','#aa95b2'][lane],zorder=2))
   for c in m.get('reservedCells',[]):ax.add_patch(Rectangle((c['x']-.5,c['y']-.5),1,1,facecolor='#b96b54',alpha=.7,zorder=3))
   if 'minimumBuildY' in m:ax.axhspan(-.5,m['minimumBuildY']-.5,color='#b96b54',alpha=.15)
   chosen={}
   for e in d['stages']:
    if e.get('opening_wave',e['wave'])<=through:chosen[e['source']]=e
   for sid,e in chosen.items():
    if e['action']=='sell':continue
    color='#78a94e' if e['kind']==0 else '#d9644f' if e['kind']==2 else '#267da3';ax.scatter(e['x'],e['y'],s=40,color=color,zorder=5);ax.text(e['x']+.15,e['y']-.15,str(sid),fontsize=7,zorder=6)
   ax.text(12,1,'猪圈',ha='center',fontsize=8,zorder=7);ax.set_title(f"截至第{through}波的建造／升级位置")
  fig.suptitle(f"本局地图：{context['map_revision']} · {context['map_source']}\n{a.run.parent.name}；保留历史几何，不套用新版地图",fontsize=10)
  map_image='opening-map-'+context['map_hash'][:24]+'.png';fig.savefig(a.output/map_image,dpi=150);plt.close(fig)
 lines=[title,'数据来源：'+str(a.run),'地图：'+context['map_revision']+' / '+context['map_source'],'地图指纹：'+str(context['map_hash']),'','前三张开局图展示对应波次之前的建造和升级位置，不将最终等级当作全程等级；已摧毁建筑是否仍存在请结合事件表。','未完成记录不计为失败。实际输出包含等待和移动时间，不能单凭一局排行判断塔的固有强度。','地图未能匹配时不绘制空间分析，避免用当前地图解释旧记录。','','每波：时长 / 猪圈损血 / 期末玉米']
 for w in r['waves']:lines.append(f"{w['wave']}: {w['duration']:.1f}s / {w['sty_loss']:.1f} HP / {w['corn_end']} corn")
 (a.output/'README.txt').write_text('\n'.join(lines)+'\n')
 html=(a.output/'index.html').read_text();images=['combat-timeline.png','tower-contributions.png']+([map_image]if map_image else []);html=html.replace('<select id="table">','<p>'+title+'</p>'+''.join('<img src="'+im+'" style="width:100%;height:auto">'for im in images)+'<select id="table">');(a.output/'index.html').write_text(html)
 print(json.dumps({'run':str(a.run),'version':version,'result':result,'map_revision':context['map_revision'],'map_source':context['map_source'],'output':str(a.output)},ensure_ascii=False))
if __name__=='__main__':main()
