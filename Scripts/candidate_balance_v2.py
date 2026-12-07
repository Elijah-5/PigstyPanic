#!/usr/bin/env python3
"""All-stage candidate comparison: physical projections and native evidence stay separate."""
import argparse,copy,json,math,statistics
from pathlib import Path
from strength_framework import dashboard,csv_file
from analyze_balance_audit import label
ROOT=Path(__file__).resolve().parents[1]
WEIGHTS={1:.25,3:.15,4:.20,6:.15,8:.15,12:.10}

def distances(n,layout):
    # Mortar aims at the route centerline, not the first target's lateral offset.
    return [i*.75 if layout=='queue' else math.hypot(i//3*.75,(i%3-1)*.6) for i in range(n)]
def falloff(d,core,radius,atomic=False):
    if d>radius:return 0
    if d<=core:return 1
    if not atomic:return .35+.65*(1-(d-core)/(radius-core))**2
    if d<=2:return .35+.65*(1-(d-core)/(2-core))**2
    return .15+.20*(1-(d-2)/(radius-2))**2

def shots(t,interval,first):return max(0,math.floor((t-first+1e-6)/interval)+1)
def stages(report,config):
    old={s['key']:s for s in report['inventory']};result=[];prices={(s['kind'],s['tier'],s['branch']):s['price'] for s in config['stages']}
    for row in config['stages']:
        k,t,b=row['kind'],row['tier'],row['branch'];key=f'{k}-{t}-{b}';base=old.get(key,old.get(f'{k}-{t-1}-{b}'));assert base,key
        values={a.lower():v for a,v in base['stats'].items()};values.update({a.lower():v for a,v in row['stats'].items()})
        cost=sum(prices[k,i,0 if i<3 else b] for i in range(1,t+1))
        result.append(dict(key=key,kind=k,tier=t,branch=b,name='治疗蜂群 V' if key=='5-5-1' else label(key),cost=cost,upgrade_cost=row['price'],stats=values))
    assert len(result)==46 and len({s['key'] for s in result})==46
    return result

def mortar(v,n,layout,t):
    ds=distances(n,layout);heavy=v.get('smoothfalloff',False);radius=v['radius']/100;dmg=v['damage'];interval=v['interval'];p=v['nuclearchance'];q=v['superchance']
    normal=dmg*sum(falloff(d,.35,radius) if heavy else float(d<=radius) for d in ds)
    total=shots(t,interval,1.8)*(1-p-q)*normal
    if p:total+=shots(t,interval,1.8+v['nucleardelay'])*p*v['nucleardamage']*sum(falloff(d,.65,v['nuclearradius']/100,True) for d in ds)
    if q:total+=shots(t,interval,1.8+v['superdelay'])*q*v['superdamage']*sum(falloff(d,.9,v['superradius']/100,True) for d in ds)
    total+=shots(t,interval,2.15)*min(v['clustercount'],max(0,sum(d<=radius for d in ds)-1))*v['clusterdamage']
    return total/t

def generate(base,config,density,out,native_paths=()):
    report=json.loads(base.read_text());cfg=json.loads(config.read_text());inv=stages(report,cfg)
    old={(r['key'],r['layout'],r['targets']):r for r in json.loads(density.read_text())['rows']};curves=[];rows=[];observed={}
    for path in native_paths:
        data=json.loads(path.read_text());assert data['complete'] and data['balance_version']==cfg['version']
        actual={s['key']:s for s in data['inventory']}
        for wanted in cfg['stages']:
            key=f"{wanted['kind']}-{wanted['tier']}-{wanted['branch']}";assert key in actual and actual[key]['upgrade_cost']==wanted['price'], 'Native stage price/version mismatch'
            got={a.lower():v for a,v in actual[key]['stats'].items()}
            for name,value in wanted['stats'].items():
                measured=got[name.lower()]
                assert math.isclose(measured,value,rel_tol=1e-5,abs_tol=1e-4) if isinstance(value,(float,int)) else measured==value, 'Native configured stat mismatch: '+key+'/'+name
        for r in data['cases']:
            if len(r['loadout'])==1 and r['mode']=='static' and r['profile']=='plain' and r['suite'] in ('core','random') and not r.get('rage_disabled_experiment',False):observed.setdefault((r['loadout'][0]['key'],data['layout'],r['targets']),{})[r['seed']]=r
    observed={key:list(seeds.values()) for key,seeds in observed.items()}
    def own(s,n,l,t):
        k=s['key'];v=s['stats']
        if s['kind']==3:return mortar(v,n,l,t)
        if s['kind']==1:return old[k,l,n]['dps'+str(t)]*({'1-3-1':65/52,'1-5-2':36/30}.get(k,1))
        if s['kind']==5:
            if s['tier']<3:return old[k,l,n]['dps'+str(t)]
            if s['branch']==1:
                m=min(n,4);count=min(n,v['targets']);return old['5-3-1',l,m]['dps'+str(t)]/m*count*(1+v['vulnerability'])/1.15
        return None
    norm=sum(w*.5*(.3*old['1-1-0',l,n]['dps10']+.7*old['1-1-0',l,n]['dps60']) for n,w in WEIGHTS.items() for l in ['queue','compact'])/60
    for s in inv:
        v=s['stats'];k=s['key'];weighted=0;valid=True
        for n,w in WEIGHTS.items():
            for l in ['queue','compact']:
                d10,d60=own(s,n,l,10),own(s,n,l,60);o=observed.get((k,l,n),[])
                if d10 is None:valid=False
                else:weighted+=w*.5*(.3*d10+.7*d60)
                if s['kind'] in (1,3,5):curves.append(dict(key=k,targets=n,layout=l,predicted10=d10,predicted60=d60,native10=statistics.mean(x['dps10'] for x in o) if o else None,native60=statistics.mean(x['dps60'] for x in o) if o else None,native_seeds=len(o),prediction_basis='cold 10/60 seconds; nuclear expectation, full cores, centerline geometry; no overkill or moving losses'))
        native_complete=all(observed.get((k,l,n)) for n in WEIGHTS for l in ("queue","compact"))
        native_index=sum(w*.5*(.3*statistics.mean(x["dps10"] for x in observed[k,l,n])+.7*statistics.mean(x["dps60"] for x in observed[k,l,n])) for n,w in WEIGHTS.items() for l in ("queue","compact"))/s["cost"]/norm*100 if native_complete else None
        r={a:s[a] for a in ['key','name','kind','tier','branch','cost','upgrade_cost']};r.update(output_index=weighted/s['cost']/norm*100 if valid and s['kind'] in (1,3,5) else None,weighted_output=weighted if valid and s['kind'] in (1,3,5) else None,native_output_index=native_index,native_note="native controlled fixtures; seed count is reported separately for each density/layout",overall_score=None,overall_status='awaiting adequate V2 paired coverage; not zero',range_m=v['range']/100,health=v['health'])
        if s['kind']==0:r.update(corn_per_second=v['production']/v['productioninterval'],production_payback=s['cost']/(v['production']/v['productioninterval']),heal_max_hp_per_second=v['healfraction']/v['interval'],collection_m=v['collectionrange']/100)
        if s['kind']==2:r.update(self_repair=v['selfrepair'],reflect=v['thorns'],vulnerability=v['briarvulnerability'],fatigue_cap=v['fatiguemaxstacks'])
        if s['kind']==4:r.update(slow=1-v['slow'],ideal_zone_dwell=1/v['slow'],root_interval=v['vortexinterval'],root_duration=v['vortexduration'])
        if s['kind']==5:
            r.update(antiheal=v['healcut'],vulnerability=v['vulnerability'],targets=v['targets'])
            if s['branch']==1 and s['tier']>=3:r.update(direct_heal_max_hp_per_second=v['healfraction']/v['healingperiod']+(v['nectarfraction']/v['nectarperiod'] if v['nectarperiod'] else 0),nectar_bank=v['nectarcapacity']*v['nectarfraction'],ally_rate_budget=v['supporttargets']*v['supportratebonus']*min(1,v['supportduration']/v['supportinterval']))
            if s['branch']==2 and s['tier']>=3:r.update(target_single_dps=v['queentargetdps'],calibrated_impact=v['queenimpactdamage'])
        if s['kind']==6:r.update(block=v['blockchance'],cooldown=v['guardinterval'],reflect=v['reflectchance'],cover_m=v['protectionrange']/100)
        rows.append(r)
    tab={r['key']:r for r in rows}
    for r in rows:
        if r['weighted_output'] is None:continue
        prev=tab.get(f"{r['kind']}-{r['tier']-1}-{r['branch'] if r['tier']>3 else 0}")
        if prev and prev['weighted_output'] is not None:r['marginal_output_ratio']=(r['weighted_output']-prev['weighted_output'])/r['upgrade_cost']/norm
    out.mkdir(parents=True,exist_ok=True);data=dict(schema='pigsty.candidate-review.v2',version=cfg['version'],production_changed=False,density_weights=WEIGHTS,scope='Physical projections plus explicitly separate native basic fixtures. No claim of completed all-stage composite scoring.',stages=rows,curves=curves)
    (out/'comparison.json').write_text(json.dumps(data,indent=2)+'\n');csv_file(out/'all-stages.csv',rows);csv_file(out/'output-curves.csv',curves)
    dashboard(out,'Pigsty：46档候选横向对比',{'全部建筑':rows,'人数与队形':curves},data['scope']+' 综合分未验证时留空；辅助不按零伤害判弱。')
    import html
    groups=[('玉米田',0,0),('玉米炮 · 聚能',1,1),('玉米炮 · 连射',1,2),('干草墙 · 加固',2,1),('干草墙 · 荆棘',2,2),('迫击炮 · 重弹',3,1),('迫击炮 · 集束',3,2),('泥浆 · 深泥',4,1),('泥浆 · 广域',4,2),('蜂巢 · 治疗蜂群',5,1),('蜂巢 · 蜂后',5,2),('稻草人 · 庇护',6,1),('稻草人 · 反弹',6,2)]
    matrix=['<section style="margin:20px 0"><h2>纯输出投资分 · 一级玉米炮=100</h2><p>金色为固定场景的计算预测，青色为基本原生实测（随机机制仅1种子）。横条不是综合强度；经济、承伤、治疗与控制未计入时不填零。蜂后单体20种子校准另见说明。</p><table><thead><tr><th>建筑／分支</th>'+''.join('<th>'+str(i)+'级</th>' for i in range(1,6))+'</tr></thead><tbody>']
    for name,kind,branch in groups:
        matrix.append('<tr><td>'+html.escape(name)+'</td>')
        for tier in range(1,6):
            options=[r for r in rows if r['kind']==kind and r['tier']==tier and (tier<3 or r['branch']==branch or (kind==0 and r['branch']==2))];r=options[0] if options else None
            if not r:matrix.append('<td>—</td>');continue
            value=r['output_index'];native=r['native_output_index'];score=value if value is not None else native
            if score is None:matrix.append('<td title="辅助用实际有效收益对照评价">辅助待评分</td>');continue
            color='#d69828' if value is not None else '#278e81'
            matrix.append('<td title="累计费用 '+str(r['cost'])+'"><b>'+str(round(score))+'</b><div style="height:5px;background:#e5ece7;width:90px"><div style="height:5px;background:'+color+';width:'+str(min(100,score/1.5))+'%"></div></div></td>')
        matrix.append('</tr>')
    matrix.append('</tbody></table></section>')
    page=out/'index.html';page.write_text(page.read_text().replace('<select id="table">',''.join(matrix)+'<select id="table">'))
    print(json.dumps(dict(stages=len(rows),out=str(out),native_files=len(native_paths))))
    return data

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--base',type=Path,default=ROOT/'Docs/Validation/statistics/final/audit/report.json');p.add_argument('--config',type=Path,default=ROOT/'Config/Balance/candidate-v2.json');p.add_argument('--density',type=Path,default=ROOT/'Docs/Validation/statistics/final/density/density.json');p.add_argument('--output',type=Path,default=ROOT/'Docs/Validation/balance-v2');p.add_argument('--native',type=Path,nargs='*',default=[]);a=p.parse_args();generate(a.base,a.config,a.density,a.output,a.native)
if __name__=='__main__':main()
