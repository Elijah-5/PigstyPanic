#!/usr/bin/env python3
"""Compare measured queue and compact layouts without pretending their protocols match."""
import argparse,json,statistics,sys,os
from pathlib import Path
from strength_framework import write_json,csv_file,dashboard

def read(folder):
    data={s:json.loads((folder/(s+'.audit.json')).read_text()) for s in ['core','random','moving']}
    for suite,d in data.items():
        assert d['complete'] and d['build_errors']==0
        assert json.loads((folder/(suite+'.json')).read_text())['passed']
    assert all(d['inventory']==data['core']['inventory'] for d in data.values())
    return data

def main():
    p=argparse.ArgumentParser();p.add_argument('--queue',type=Path,required=True);p.add_argument('--compact',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
    q,c=read(a.queue),read(a.compact);assert q['core']['inventory']==c['core']['inventory'];rows=[]
    for layout,data in [('queue',q),('compact',c)]:
        for s in data['core']['inventory']:
            if s['kind'] not in [1,3,5]:continue
            for n in [1,3,4,6,8,12]:
                cases=[r for r in data['random']['cases'] if r['targets']==n and not r['rage_disabled_experiment'] and r['loadout'][0]['key']==s['key']]
                if not cases:cases=[r for r in data['core']['cases'] if r['targets']==n and r['loadout'][0]['key']==s['key']]
                moving=next(r for r in data['moving']['cases'] if r['targets']==n and r['loadout'][0]['key']==s['key'])
                rows.append({'key':s['key'],'layout':layout,'targets':n,'cost':s['total_cost'],'dps10':statistics.mean(r['dps10'] for r in cases),'dps60':statistics.mean(r['dps60'] for r in cases),'sd':statistics.stdev(r['dps60'] for r in cases) if len(cases)>1 else 0,'seeds':len(cases),'moving_damage':moving['life_damage'],'in_range_seconds':moving['target_in_range_seconds']})
    a.output.mkdir(parents=True,exist_ok=True);write_json(a.output/'density.json',{'queue_protocol':q['core']['protocol'],'compact_protocol':c['core']['protocol'],'rows':rows});csv_file(a.output/'density.csv',rows)
    dashboard(a.output,'Pigsty：人数与编队对照',{'实测密度':rows},'各场景使用原生攻击逻辑。紧凑编队为三列间距0.6m、纵距0.75m；队列纵距0.75m。编队差异是有意实验变量，不用于伪装同协议的版本强弱比较。')
    try:
        os.environ.setdefault('MPLCONFIGDIR','/private/tmp/pigsty-audit-matplotlib')
        try:import matplotlib
        except ImportError:
            sys.path.insert(0,'/private/tmp/pigsty-audit-plotting');import matplotlib
        matplotlib.use('Agg');import matplotlib.pyplot as plt
        fig,axes=plt.subplots(2,3,figsize=(13,7),layout='constrained')
        for ax,(key,label) in zip(axes.flat,[('1-5-1','Sunbeam V'),('1-5-2','Rapid V'),('3-3-1','Heavy III'),('3-5-1','Nuclear V'),('3-5-2','Cluster V'),('5-5-2','Queen V')]):
            for layout,color in [('queue','#cc8d2d'),('compact','#238c84')]:
                rr=sorted((r for r in rows if r['key']==key and r['layout']==layout),key=lambda r:r['targets']);ax.errorbar([r['targets'] for r in rr],[r['dps60'] for r in rr],yerr=[r['sd'] for r in rr],marker='o',label=layout,color=color,capsize=2)
            ax.set(title=label,xlabel='Targets',ylabel='Measured damage / second',xticks=[1,3,4,6,8,12],ylim=(0,None));ax.grid(alpha=.18);ax.legend()
        fig.suptitle('Native 60-second DPS by formation (error bars: seed SD)');fig.savefig(a.output/'density-curves.png',dpi=150);plt.close(fig)
    except ImportError:pass
    print(json.dumps({'rows':len(rows),'output':str(a.output)}))
if __name__=='__main__':main()
