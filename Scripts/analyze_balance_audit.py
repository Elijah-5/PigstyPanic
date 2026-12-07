#!/usr/bin/env python3
"""Turn native audit records into reproducible tables, plots and an offline report."""
import argparse
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import shutil
import statistics as st
import sys

NAMES={
 '0-1-0':'玉米田 I','0-2-0':'玉米田 II','0-3-1':'治疗玉米田 III','0-3-2':'收集站 III',
 '1-1-0':'玉米炮 I','1-2-0':'玉米炮 II','1-3-1':'穿甲 III','1-3-2':'连射 III',
 '1-4-1':'聚能 IV','1-4-2':'双联 IV','1-5-1':'日曜聚能 V','1-5-2':'加特林 V',
 '3-1-0':'迫击炮 I','3-2-0':'迫击炮 II','3-3-1':'重弹 III','3-3-2':'散射 III',
 '3-4-1':'核弹 IV','3-4-2':'开花集束 IV','3-5-1':'日冕核弹 V','3-5-2':'花雨集束 V',
 '5-1-0':'蜜蜂 I','5-2-0':'蜜蜂 II','5-3-1':'蜂群 III','5-3-2':'蜂后 III',
 '5-5-1':'治疗蜂群 V','5-4-1':'治疗蜂群 IV','5-4-2':'蜂后 IV','5-5-2':'蜂后 V',
}
BUDGETS=['蜂后 V＋玉米炮 II','聚能 V＋两座玉米炮','加特林 V＋穿甲等','单座日冕核弹 V',
         '单座花雨集束 V','双联×2＋散射＋玉米炮','深泥＋双联＋重弹＋穿甲']
SUITES=['core','random','moving','finite','mechanics','support','budget','strength']

def label(key):
    if key in NAMES:return NAMES[key]
    k,t,b=map(int,key.split('-'));names={2:'干草墙',4:'泥浆塔',6:'稻草人'}
    branches={2:{1:'加固',2:'荆棘'},4:{1:'深泥',2:'广域'},6:{1:'庇护',2:'反弹'}}
    return f'{branches.get(k,{}).get(b,names.get(k,"单位"))} {t}'

def average(rows,field):return st.mean(r[field] for r in rows) if rows else None
def summary(rows,field):
    values=[r[field] for r in rows]
    if not values:return {'mean':None,'sd':None,'ci95':None,'n':0}
    sd=st.stdev(values) if len(values)>1 else 0
    return {'mean':st.mean(values),'sd':sd,'ci95':1.96*sd/math.sqrt(len(values)) if len(values)>1 else None,
            'min':min(values),'max':max(values),'n':len(values)}
def normalized(stats):return {k.replace('_','').lower():v for k,v in stats.items()}

def theory(stage,n,layout='queue'):
    s=normalized(stage['stats']);kind=stage['kind'];tier=stage['tier'];branch=stage['branch']
    if kind==1:
        beam=s['beamdps']
        if beam:return sum(reversed(beam[-min(n,len(beam) if tier==5 else 1):]))
        return s['damage']*s['burstcount']/s['interval']
    if kind==3:
        distances=[i*75 if layout=='queue' else math.hypot(i//3*75,(i%3)*60) for i in range(n)]
        def coeff(radius,mid,edge):
            return sum(1 if d<=radius/3 else mid if d<=radius*2/3 else edge if d<=radius else 0 for d in distances)
        regular=s['damage']*coeff(s['radius'],s['middamage'],s['edgedamage'])
        return ((1-s['nuclearchance']-s['superchance'])*regular
                +s['nuclearchance']*s['nucleardamage']*coeff(s['nuclearradius'],.5,.25)
                +s['superchance']*s['superdamage']*coeff(s['superradius'],.5,.25)
                +min(n,s['clustercount'])*s['clusterdamage'])/s['interval']
    if kind==5:
        if tier>=4 and branch==2:return None # Timing and probabilistic finisher need the native fixture.
        ticks=2 if tier==3 and branch==2 else 1
        return min(n,s['targets'])*s['stingdps']*(1+ticks/s['interval'])*(1+s['vulnerability'])
    return 0

def write_csv(path,rows):
    if not rows:return
    fields=list(dict.fromkeys(k for r in rows for k in r))
    with path.open('w',newline='',encoding='utf-8-sig') as f:
        w=csv.DictWriter(f,fieldnames=fields);w.writeheader()
        w.writerows({k:json.dumps(v,ensure_ascii=False) if isinstance(v,(list,dict)) else v for k,v in r.items()} for r in rows)

def table(headers,rows):
    def value(v):
        if v is None:return '—'
        if isinstance(v,float):return f'{v:.2f}'
        return str(v).replace('|','／')
    return '\n'.join(['| '+' | '.join(headers)+' |','|'+'---|'*len(headers)]+['| '+' | '.join(value(v) for v in row)+' |' for row in rows])

def extract(input_dir):
    records=[];inventory=None;proofs=[];protocol=None;step=None
    repair_path=input_dir/'repair-manifest.json';repair=json.loads(repair_path.read_text()) if repair_path.exists() else None
    if repair:
        assert repair['schema']=='pigsty.audit-repair.v1' and repair['replaced_cases']==650
        for name,digest in {**repair['source_hashes'],**repair['unmodified_suite_hashes'],'strength.audit.json':repair['assembled_strength_sha256']}.items():
            assert hashlib.sha256((input_dir/name).read_bytes()).hexdigest()==digest,('Repair provenance changed',name)
    for suite in SUITES:
        p=input_dir/(suite+'.audit.json')
        if not p.exists():continue
        data=json.loads(p.read_text());assert data['build_errors']==0,p
        assert data.get('complete',False),f'incomplete audit: {p}'
        assert data.get('schema')=='pigsty.balance-audit.v1' and data.get('suite')==suite,'Invalid native audit schema or suite'
        assert len(data['cases'])==data['expected_cases'] and all(r['suite']==suite for r in data['cases']),'Truncated or mixed native cases'
        if protocol is None:protocol=data['protocol'];step=data['time_step_seconds']
        assert data['protocol']==protocol and abs(data['time_step_seconds']-step)<1.e-6,'Benchmark protocols/timesteps differ'
        if inventory is None:inventory=data['inventory']
        assert inventory==data['inventory'],'Inventory changed between audit suites'
        proof=input_dir/(suite+'.json');assert proof.exists(),proof
        checked=json.loads(proof.read_text());assert checked['passed'] and not checked.get('failures'),proof
        records.extend(data['cases']);proofs.append({'suite':suite,'cases':len(data['cases']),'sha256':hashlib.sha256(p.read_bytes()).hexdigest()})
    required=8 if 'strength-v' in protocol else 7
    assert len(proofs)==required,'A complete report requires every native suite for its protocol'
    assert inventory and len(inventory) in (45,46),'A complete native inventory is required'
    inv={r['key']:r for r in inventory}
    for r in records:
        assert r['total_cost']==sum(inv[l['key']]['total_cost'] for l in r['loadout']),r
        assert r['duration']>0 and all(math.isfinite(r[k]) for k in ['life_damage','shield_damage','dps10','dps60']),r
        if r['mode']=='encounter':assert r['duration']+.02>=(240 if r['profile']=='economy' else 60) or r['objective_health']<=0,'Invalid early encounter termination'
        if r['mode']=='wall' and r['loadout'][0]['key'] in ['2-4-1','2-5-1']:
            assert r.get('incoming_hits',0)>6,'Fortified wall re-contact fixture is invalid; rerun current native support suite'
        assert r['healing_actual']<=r['healing_requested']+max(.5,r['healing_requested']*.005),r
    if repair:protocol=repair['protocol']
    return records,inv,proofs,protocol,step

def build_data(input_dir):
    records,inv,proofs,protocol,step=extract(input_dir);stages=[];marginal=[]
    layout='compact' if protocol.startswith('compact') else 'queue'
    densities=sorted({r['targets'] for r in records if r['suite']=='core'})
    for key,s in inv.items():
        if s['kind'] not in [1,3,5]:continue
        row={'key':key,'name':label(key),'kind':s['kind'],'tier':s['tier'],'branch':s['branch'],
             'total_cost':s['total_cost'],'upgrade_cost':s['upgrade_cost'],'range_m':s['stats']['range']/100,
             'stats':s['stats']}
        for n in densities:
            chosen=[r for r in records if r['suite']=='random' and r['mode']=='static' and not r['rage_disabled_experiment'] and r['targets']==n and len(r['loadout'])==1 and r['loadout'][0]['key']==key]
            if not chosen:chosen=[r for r in records if r['suite']=='core' and r['targets']==n and len(r['loadout'])==1 and r['loadout'][0]['key']==key]
            r60=summary(chosen,'dps60');row[f'n{n}_dps60']=r60['mean'];row[f'n{n}_dps10']=average(chosen,'dps10');row[f'n{n}_stats']=r60;row[f'n{n}_theory_steady']=theory(s,n,layout)
            row[f'n{n}_per100']=r60['mean']/s['total_cost']*100 if r60['mean'] is not None else None
        stages.append(row)
    lookup={r['key']:r for r in stages}
    for row in stages:
        k,t,b=row['kind'],row['tier'],row['branch']
        previous=f'{k}-{t-1}-{0 if t<=3 else b}'
        if t==1 or previous not in lookup:continue
        old=lookup[previous];delta=row['total_cost']-old['total_cost']
        r={'key':row['key'],'name':row['name'],'from':old['name'],'added_cost':delta,'cost_ratio':row['total_cost']/old['total_cost']}
        for n in densities:
            a,z=old[f'n{n}_dps60'],row[f'n{n}_dps60']
            r[f'n{n}_added_dps']=z-a if a is not None and z is not None else None
            r[f'n{n}_added_dps_per100']=(z-a)/delta*100 if a is not None and z is not None else None
            r[f'n{n}_output_ratio']=z/a if a else None
        marginal.append(r)
    budgets=[]
    for name in sorted({r['label'] for r in records if r['suite']=='budget'}):
        for n in densities:
            rows=[r for r in records if r['suite']=='budget' and r['label']==name and r['targets']==n]
            if not rows:continue
            stats=summary(rows,'dps60');i=int(name.split('_')[-1]);budgets.append({'id':name,'name':BUDGETS[i],'targets':n,'budget':1255,'spent':rows[0]['total_cost'],'unspent':1255-rows[0]['total_cost'],
             'dps10':average(rows,'dps10'),'dps60':stats['mean'],'sd':stats['sd'],'ci95':stats['ci95'],'min':stats['min'],'max':stats['max'],'seeds':stats['n'],'per100':stats['mean']/rows[0]['total_cost']*100,'loadout':rows[0]['loadout']})
    support=[]
    groups={}
    for r in records:
        if r['suite']!='support':continue
        key=(r['mode'],r['label'],tuple(l['key'] for l in r['loadout']),r['targets'])
        groups.setdefault(key,[]).append(r)
    for (mode,name,loads,n),rows in groups.items():
        support.append({'mode':mode,'label':name,'loadout':list(loads),'name':name or '＋'.join(label(k) for k in loads),'targets':n,'seeds':len(rows),'cost':rows[0]['total_cost'],
          **{k:average(rows,k) for k in ['dps10','dps60','life_damage','defense_damage_taken','guard_durability_spent','healing_requested','healing_actual','healing_main','healing_nearby','guard_healed','enemy_healed','rage_uptime','shield_break','hold_seconds','guard_blocks','guard_rolls'] if k in rows[0]},
          'production_actual':average(rows,'production_actual') if 'production_actual' in rows[0] else None})
    moving=[{'key':r['loadout'][0]['key'],'name':label(r['loadout'][0]['key']),'targets':r['targets'],'cost':r['total_cost'],'damage_per_pass':r['life_damage'],'in_range_seconds':r['target_in_range_seconds'],'first_hit':r['first_hit'],'last_hit':r['last_hit']} for r in records if r['suite']=='moving']
    mechanics=[{k:r[k] for k in ['profile','targets','duration','dps10','dps60','shield_damage','shield_break','seals_removed','seal_break','hits']}|{'key':r['loadout'][0]['key'],'name':label(r['loadout'][0]['key'])} for r in records if r['suite']=='mechanics']
    finite=[{'key':r['loadout'][0]['key'],'name':label(r['loadout'][0]['key']),'targets':r['targets'],'dps10':r['dps10'],'dps60':r['dps60'],'kills':r['kills']} for r in records if r['suite']=='finite']
    experiments=[]
    for tier in [4,5]:
        for n in densities:
            key=f'5-{tier}-2'
            for disabled in [False,True]:
                rows=[r for r in records if r['suite']=='random' and r['loadout'][0]['key']==key and r['targets']==n and r['rage_disabled_experiment']==disabled]
                if rows:experiments.append({'key':key,'targets':n,'rage_disabled_experiment':disabled,'dps60':average(rows,'dps60'),'dps10':average(rows,'dps10'),'rage_uptime':average(rows,'rage_uptime'),'finishes':sum(r['finish_count'] for r in rows),'criticals':sum(r['critical_count'] for r in rows),'seeds':len(rows)})
    return {'schema':'pigsty.balance-report.v1','protocol':protocol,'time_step_seconds':step,'densities':densities,'complete':len(proofs)==(8 if 'strength-v' in protocol else 7),'suite_proofs':proofs,'case_count':len(records),'inventory':list(inv.values()),'stages':stages,'marginal':marginal,'budgets':budgets,'support':support,'moving':moving,'mechanics':mechanics,'finite':finite,'experiments':experiments,'strength_records':[{k:v for k,v in r.items() if k!='samples'} for r in records if r['suite']=='strength'],'records':records}

def plots(data,out):
    cache=Path('/private/tmp/pigsty-audit-matplotlib');cache.mkdir(exist_ok=True);os.environ.setdefault('MPLCONFIGDIR',str(cache))
    try:import matplotlib
    except ImportError:
        sys.path.insert(0,'/private/tmp/pigsty-audit-plotting')
        try:import matplotlib
        except ImportError:return []
    matplotlib.use('Agg');import matplotlib.pyplot as plt
    plt.rcParams.update({'font.family':'DejaVu Sans','figure.facecolor':'#f7f9fc','axes.facecolor':'white','axes.spines.top':False,'axes.spines.right':False,'axes.grid':True,'grid.alpha':.15,'font.size':10})
    lines=[('Corn beam',['1-1-0','1-2-0','1-3-1','1-4-1','1-5-1']),('Corn rapid',['1-1-0','1-2-0','1-3-2','1-4-2','1-5-2']),('Mortar heavy',['3-1-0','3-2-0','3-3-1','3-4-1','3-5-1']),('Mortar cluster',['3-1-0','3-2-0','3-3-2','3-4-2','3-5-2']),('Queen hive',['5-1-0','5-2-0','5-3-2','5-4-2','5-5-2'])]
    lookup={s['key']:s for s in data['stages']};paths=[]
    fig,axes=plt.subplots(1,2,figsize=(13,5),layout='constrained')
    for ax,n in zip(axes,[1,6]):
        for name,keys in lines:
            rows=[lookup[k] for k in keys if k in lookup and lookup[k][f'n{n}_dps60'] is not None]
            ax.errorbar([r['total_cost'] for r in rows],[r[f'n{n}_dps60'] for r in rows],yerr=[r[f'n{n}_stats']['ci95'] or 0 for r in rows],marker='o',capsize=3,label=name)
        ax.set(title=f'{n} target(s): native first-60s DPS',xlabel='Cumulative corn',ylabel='DPS')
    axes[0].legend(fontsize=8);fig.suptitle('Current evolution curves | 75cm stationary queue | isolated towers')
    fig.savefig(out/'evolution-curves.png',dpi=170);plt.close(fig);paths.append('evolution-curves.png')
    fig,axes=plt.subplots(1,2,figsize=(13,5),layout='constrained')
    for ax,n in zip(axes,[1,6]):
        for name,keys in lines:
            rows=[lookup[k] for k in keys if k in lookup and lookup[k][f'n{n}_per100'] is not None]
            ax.plot([r['tier'] for r in rows],[r[f'n{n}_per100'] for r in rows],marker='o',label=name)
        ax.set(title=f'{n} target(s): damage / investment',xlabel='Tier',ylabel='DPS per 100 corn',xticks=[1,2,3,4,5])
    axes[0].legend(fontsize=8);fig.savefig(out/'investment-efficiency.png',dpi=170);plt.close(fig);paths.append('investment-efficiency.png')
    fig,ax=plt.subplots(figsize=(11,5),layout='constrained')
    for key,name in [('1-4-1','Corn beam IV'),('1-5-1','Corn beam V'),('1-5-2','Gatling V'),('3-5-1','Nuclear V'),('5-4-2','Queen IV'),('5-5-2','Queen V')]:
        cases=[r for r in data['records'] if r['suite']==('random' if key in ['3-5-1','5-4-2','5-5-2'] else 'core') and r['targets']==1 and len(r['loadout'])==1 and r['loadout'][0]['key']==key and not r['rage_disabled_experiment']]
        if not cases:continue
        x=range(1,61);y=[]
        for t in x:
            values=[]
            for r in cases:
                sample=min(r['samples'],key=lambda z:abs(z['t']-t));values.append(sample['life_damage']/max(.01,sample['t']))
            y.append(st.mean(values))
        ax.plot(list(x),y,label=name)
    ax.set(title='Cold-start cumulative DPS over the first minute',xlabel='Seconds since construction',ylabel='Cumulative life damage / elapsed time');ax.legend(ncol=2,fontsize=8)
    fig.savefig(out/'first-minute-curves.png',dpi=170);plt.close(fig);paths.append('first-minute-curves.png')
    return paths

def markdown(data,out):
    inv={r['key']:r for r in data['inventory']}
    b4=inv['1-4-1']['stats']['beamDPS'][-1];b5=inv['1-5-1']['stats']['beamDPS'][-1]
    patch=[inv[k] for k in ['0-1-0','0-2-0','0-3-1']];rates=[r['stats']['production']/r['stats']['productionInterval'] for r in patch]
    paybacks=[r['total_cost']/v for r,v in zip(patch,rates)]
    marginal_payback=[patch[i]['upgrade_cost']/(rates[i]-rates[i-1]) if rates[i]>rates[i-1] else None for i in [1,2]]
    economy=f'当前纯产量回本：一级{paybacks[0]:.2f}s；二级整株{paybacks[1]:.2f}s；三级整株{paybacks[2]:.2f}s。升级新增产量回本（二／三级）：'+', '.join(f'{v:.2f}s' if v is not None else '无正产量增益' for v in marginal_payback)+'。收集便利和治疗另列。'
    s=[]
    s+=['# Pigsty Panic：原生平衡审计','',f'共 **{data["case_count"]}** 个受控场景，覆盖 **{len(data["inventory"])}** 个合法建筑阶段。完整套件：**{data["complete"]}**。',
        '', '本报告测量当前版本，不修改塔、关卡、存档或正式 app。静态场景按报告密度选项对照（当前协议1／3／4／6／8／12人），队列间距0.75m；目标每帧补至5000／10000生命，防止死亡影响持续输出。前10秒与前60秒均从冷启动计时。四／五级蜂后保留当前自我狂暴；核弹和蜂后采用20组固定种子。95%区间描述种子样本均值的不确定性，不是所有玩法的置信范围。',
        '', '## 全等级累计收益','',table(['阶段','累计玉米','单体10s','单体60s','六目标60s','单体DPS／100玉米','种子数'],[(r['name'],r['total_cost'],r['n1_dps10'],r['n1_dps60'],r['n6_dps60'],r['n1_per100'],r['n1_stats']['n']) for r in data['stages']]),
        '', f'射线理论满层与实际冷启动分开：四／五级单体满层为{b4:g}／{b5:g}；实测表含蓄能、弹丸飞行及动作限制。六人场景的爆炸半径和衰减已通过实际命中计算。',
        '', '## 每次升级的边际收益','',table(['升级','新增玉米','新增单体DPS','新增六目标DPS','新增单体DPS／100玉米','累计造价倍率','单体输出倍率'],[(r['name'],r['added_cost'],r['n1_added_dps'],r['n6_added_dps'],r['n1_added_dps_per100'],r['cost_ratio'],r['n1_output_ratio']) for r in data['marginal']]),
        '', '## 1255玉米预算组合','',table(['阵容','目标数','实际花费','剩余','60s DPS均值','种子标准差','均值95%半宽','种子数'],[(r['name'],r['targets'],r['spent'],r['unspent'],r['dps60'],r['sd'],r['ci95'],r['seeds']) for r in data['budgets']]),
        '', '静态组合无敌人攻击，因此不能代表防御生存或整关通关。相同预算下保留实际剩余玉米，不虚增收益。',
        '', '## 蜂后的自我增益拆解','',table(['阶段','目标数','关闭狂暴实验','60s DPS','狂暴覆盖率','终结次数合计','暴击次数合计'],[(label(r['key']),r['targets'],r['rage_disabled_experiment'],r['dps60'],r['rage_uptime'],r['finishes'],r['criticals']) for r in data['experiments']]),
        '', '“关闭狂暴”仅在隔离实验中于攻击前清除狂暴，保留附魔和终结技；不是修改后的游戏版本。组合协同用“二者一起−各自单独”的差值表示，包含增益重分配、易伤和输出损失，不能再重复加到总DPS上。',
        '', '## 范围与移动靶','',table(['阶段','目标数','单次通过总伤害','至少一目标在索敌范围内秒数','首次命中','最后命中'],[(r['name'],r['targets'],r['damage_per_pass'],r['in_range_seconds'],r['first_hit'],r['last_hit']) for r in data['moving']]),
        '', '移动靶基速1.08m/s，沿80m直线穿过火力区；索敌范围、飞行追踪、核弹延迟、传导和伤害范围通过实际路径共同生效。不是射程圆面积倍率。',
        '', '## 护甲、共享盾与圣盾','',table(['阶段','条件','目标数','实际时长','生命DPS','盾伤','共享盾击破秒数','圣盾扣除','圣盾全破秒数'],[(r['name'],r['profile'],r['targets'],r['duration'],r['dps60'],r['shield_damage'],r['shield_break'],r['seals_removed'],r['seal_break']) for r in data['mechanics']]),
        '', '护甲场景采用原生铁匠的6护甲与爆炸抗性并隔离共享盾；共享盾为一份真实有限池；圣盾以当前五层×120开始。敌人AI关闭，圣盾充能、复活、护盾再生不在这些持续输出夹具中运行。负一表示窗口内未发生／未击破，不能解释为零秒。',
        '', '## 辅助实测','',table(['场景','单位／标签','目标数','花费','实际治疗','治疗请求','友方承伤','稻草人耐久消耗','稻草人回血','被拦截数','敌方实际治疗'],[(r['mode'],r['name'],r['targets'],r['cost'],r.get('healing_actual'),r.get('healing_requested'),r.get('defense_damage_taken'),r.get('guard_durability_spent'),r.get('guard_healed'),r.get('guard_blocks'),r.get('enemy_healed')) for r in data['support'] if r['label'] not in ['factorial_beam','factorial_queen','factorial_pair']]),
        '', '治疗上限夹具持续保持受伤，低负载夹具每秒造成5HP损伤；两者均隔离墙体自修。治疗统计使用实际恢复值，请求与实际之差为过量治疗。墙体夹具另测原生自修、疲劳和反伤；六名四级农夫持续攻击且不被反伤杀死；击退后按原生击退时长加位移／基础移速重新接触，不运行完整人群避让。稻草人夹具每秒一发44.2命中／12.75持续燃烧的原生火罐，统计自身耐久消耗和实际回血。熄火只测第一次原生熄火完成时间，敌人技能循环不在夹具中运行。',
        '', '## 经济与非输出阶段','',table(['阶段','累计造价','本级费用','产量／10s','生命','减速倍率','治疗比例','拦截概率','反弹概率'],[(label(r['key']),r['total_cost'],r['upgrade_cost'],r['stats']['production'],r['stats']['health'],r['stats']['slow'],r['stats']['healFraction'],r['stats']['blockChance'],r['stats']['reflectChance']) for r in data['inventory'] if r['kind'] not in [1,3,5]]),
        '', economy,
        '', '## 证据与限制','', '数据来自原生UE受控场景；不是完整关卡通关、真人操作成本或平均帧率验收。有限900生命／0.5秒补位场景单列于 finite-targets.csv，用于观察过量伤害与换目标。当前结果只用于识别可疑差距，不自动加强或削弱。',
        '', '原始逐秒记录：native/。机器可读总表：report.json。三个核心表：stage-value.csv、upgrade-marginal.csv、equal-budget.csv。']
    for p in data.get('plots',[]):s+=['',f'![{p}]({p})']
    (out/'REPORT.md').write_text('\n'.join(s)+'\n')

def dashboard(data,out):
    payload=json.dumps({k:data[k] for k in ['schema','complete','case_count','stages','marginal','budgets','moving','experiments','support','densities']},ensure_ascii=False).replace('</','<\\/')
    html=r'''<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Pigsty Balance Lab</title><style>
body{font:15px system-ui,-apple-system,sans-serif;background:#f3f6fa;color:#183348;margin:0}main{max-width:1280px;margin:auto;padding:32px}h1{font-size:30px;margin:0}p{line-height:1.65;color:#52667a}.bar{display:flex;gap:12px;flex-wrap:wrap;align-items:center;background:white;padding:18px;border-radius:14px;margin:20px 0}select,input,button{font:inherit;padding:9px 12px;border:1px solid #c9d6df;border-radius:8px;background:white}button{cursor:pointer;color:#146e66}section{background:white;padding:20px;border-radius:14px;margin:18px 0;overflow:auto}table{border-collapse:collapse;width:100%;font-variant-numeric:tabular-nums;white-space:nowrap}th,td{text-align:right;padding:11px;border-bottom:1px solid #e3eaf0}th:first-child,td:first-child{text-align:left}th{color:#52667a}svg{width:100%;height:auto;display:block}.tag{background:#e0f1eb;padding:6px 12px;border-radius:30px;color:#196c58}.muted{color:#6a7d8c;font-size:13px}.cards{display:flex;gap:14px;flex-wrap:wrap}.card{background:#eaf0f6;padding:16px;border-radius:12px;flex:1;min-width:160px}.card b{font-size:24px;display:block}.small{font-size:13px}a{color:#096f66}</style><main><h1>Pigsty Balance Lab</h1><p>原生受控强度审计 · 实测与理论分开 · 不自动修改游戏配置</p><div class="cards"><div class="card"><b id="caseCount"></b>原生场景</div><div class="card"><b>__STAGES__</b>合法建筑阶段</div><div class="card"><b>20</b>随机种子</div><div class="card"><b>10s / 60s</b>冷启动窗口</div></div><div class="bar"><label>视图 <select id="view"><option value="stages">全等级收益</option><option value="marginal">升级边际</option><option value="budgets">等预算组合</option><option value="moving">移动靶</option><option value="experiments">蜂后自增益拆解</option><option value="support">辅助与耐久分项</option></select></label><label>目标 <select id="density"><option value="1">1目标</option><option value="3">3目标</option><option value="4">4目标</option><option value="6">6目标</option><option value="8">8目标</option><option value="12">12目标</option></select></label><label>指标 <select id="metric"><option value="dps60">60秒DPS</option><option value="dps10">10秒DPS</option><option value="per100">每100玉米DPS</option></select></label><input id="search" placeholder="搜索阶段／阵容"><button id="export">导出当前表 CSV</button></div><section><svg id="chart" viewBox="0 0 1100 350" role="img" aria-label="累计造价与收益散点图"></svg><p class="muted">静态目标相距0.75m。范围收益请切换“移动靶”。点位可悬停查看；数值受冷启动和随机种子影响。</p></section><section><table id="table"></table></section><p class="small">这是本地离线报告，不上传数据。完整口径和限制见 <a href="REPORT.md">REPORT.md</a>；机器可读数据见 <a href="report.json">report.json</a>。制作新快照：<code>python3 Scripts/balance_tool.py run --name 名称</code>。对比快照：<code>python3 Scripts/balance_tool.py compare --base 旧快照 --candidate 新快照</code>。</p></main><script>const D=__DATA__;
const $=id=>document.getElementById(id),esc=s=>String(s??'—').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c])),fmt=v=>typeof v==='number'?(Number.isInteger(v)?v.toFixed(0):v.toFixed(2)):String(v??'—');let shown=[];
function render(){let v=$('view').value,n=+$('density').value,m=$('metric').value,q=$('search').value.trim();let rows=[],headers=[];
if(v==='stages'){headers=['阶段','累计玉米','10s DPS','60s DPS','每100玉米DPS','索敌m','种子数'];rows=D.stages.map(r=>({name:r.name,cost:r.total_cost,y:r['n'+n+'_'+m],values:[r.name,r.total_cost,r['n'+n+'_dps10'],r['n'+n+'_dps60'],r['n'+n+'_per100'],r.range_m,r['n'+n+'_stats'].n]}));}
if(v==='marginal'){headers=['升级','新增玉米','新增DPS','新增DPS/100玉米','累计造价倍率','输出倍率'];rows=D.marginal.map(r=>({name:r.name,cost:r.added_cost,y:r['n'+n+'_added_dps'],values:[r.name,r.added_cost,r['n'+n+'_added_dps'],r['n'+n+'_added_dps_per100'],r.cost_ratio,r['n'+n+'_output_ratio']]}));}
if(v==='budgets'){headers=['阵容','花费','剩余','10s DPS','60s DPS','均值95%半宽','种子数'];rows=D.budgets.filter(r=>r.targets===n).map(r=>({name:r.name,cost:r.spent,y:r[m],values:[r.name,r.spent,r.unspent,r.dps10,r.dps60,r.ci95,r.seeds]}));}
if(v==='moving'){headers=['阶段','花费','通过总伤害','有目标在射程内(s)','首次命中','最后命中'];rows=D.moving.filter(r=>r.targets===n).map(r=>({name:r.name,cost:r.cost,y:r.damage_per_pass,values:[r.name,r.cost,r.damage_per_pass,r.in_range_seconds,r.first_hit,r.last_hit]}));}
if(v==='experiments'){headers=['阶段','实验条件','10s DPS','60s DPS','狂暴覆盖率','终结次数','暴击次数'];rows=D.experiments.filter(r=>r.targets===n).map(r=>({name:r.key+(r.rage_disabled_experiment?' 关闭狂暴':' 当前'),cost:0,y:r.dps60,values:[r.key,r.rage_disabled_experiment?'关闭狂暴，保留附魔':'当前规则',r.dps10,r.dps60,r.rage_uptime,r.finishes,r.criticals]}));}
if(v==='support'){headers=['场景','单位／组合','目标数','花费','实际治疗','治疗请求','友方承伤','稻草人耐久消耗','稻草人回血','拦截数','敌方治疗','撑住秒数'];rows=D.support.map(r=>({name:r.mode+' '+r.name,cost:r.cost,y:null,values:[r.mode,r.name,r.targets,r.cost,r.healing_actual,r.healing_requested,r.defense_damage_taken,r.guard_durability_spent,r.guard_healed,r.guard_blocks,r.enemy_healed,r.hold_seconds]}));}
rows=rows.filter(r=>!q||r.name.includes(q));shown=[headers,...rows.map(r=>r.values)];$('table').innerHTML='<thead><tr>'+headers.map(h=>'<th>'+esc(h)+'</th>').join('')+'</tr></thead><tbody>'+rows.map(r=>'<tr>'+r.values.map(x=>'<td>'+esc(fmt(x))+'</td>').join('')+'</tr>').join('')+'</tbody>';
const valid=rows.filter(r=>Number.isFinite(r.y)),maxX=Math.max(1,...valid.map(r=>r.cost)),maxY=Math.max(1,...valid.map(r=>r.y)),minY=Math.min(0,...valid.map(r=>r.y)),X=x=>70+x/maxX*980,Y=y=>300-(y-minY)/(maxY-minY)*265;let svg='<line x1="70" y1="300" x2="1050" y2="300" stroke="#ccd9e2"/><line x1="70" y1="35" x2="70" y2="300" stroke="#ccd9e2"/>';
for(let i=0;i<=4;i++){let value=minY+(maxY-minY)*i/4,y=Y(value);svg+='<line x1="70" y1="'+y+'" x2="1050" y2="'+y+'" stroke="#eef2f6"/><text x="60" y="'+(y+4)+'" text-anchor="end" font-size="12" fill="#5b7186">'+value.toFixed(0)+'</text>';}
valid.forEach((r,i)=>{let x=v==='experiments'?100+i*850/Math.max(1,valid.length-1):X(r.cost),y=Y(r.y);svg+='<circle cx="'+x+'" cy="'+y+'" r="7" fill="'+(['#16877c','#e99235','#7176c5','#c15c8d'][i%4])+'"><title>'+esc(r.name+' · 玉米 '+r.cost+' · 收益 '+fmt(r.y))+'</title></circle>';});svg+='<text x="550" y="338" text-anchor="middle" fill="#5b7186" font-size="13">'+(v==='moving'?'累计造价 → 单次通过总伤害':v==='marginal'?'本次升级费 → 新增DPS':'累计造价 → 当前所选收益')+'</text>';$('chart').innerHTML=v==='support'?'<text x="550" y="170" text-anchor="middle" fill="#52667a">辅助指标单位不同，保留分项，不混成一个未经验证的强度分。</text>':svg;}
['view','density','metric','search'].forEach(id=>$(id).addEventListener(id==='search'?'input':'change',render));$('export').onclick=()=>{const csv='\ufeff'+shown.map(row=>row.map(v=>'"'+String(v??'').replaceAll('"','""')+'"').join(',')).join('\n'),a=document.createElement('a');a.href=URL.createObjectURL(new Blob([csv],{type:'text/csv;charset=utf-8'}));a.download='pigsty-'+$('view').value+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);};$('caseCount').textContent=D.case_count;render();</script></html>'''
    (out/'index.html').write_text(html.replace('__STAGES__',str(len(data['inventory']))).replace('__DATA__',payload))

def findings(data,out):
    stages={r['key']:r for r in data['stages']}
    text=['# 本次审计的主要发现','','以下结论仅对应本报告的受控场景。没有修改任何正式价格、伤害、射程、辅助能力或关卡。',
          '',f'覆盖{len(data["inventory"])}个建筑阶段、{data["case_count"]}个原生场景；随机核弹与蜂后各采用20组固定种子。表中DPS包含前60秒冷启动；射线满层稳态另列。','']
    if all(k in stages and stages[k]['n1_dps60'] is not None for k in ['5-4-2','5-5-2']):
        a,b=stages['5-4-2'],stages['5-5-2']
        text+=['## 蜂后升级曲线','',f'四级到五级累计造价从{a["total_cost"]}升至{b["total_cost"]}，约{b["total_cost"]/a["total_cost"]:.2f}倍；单体平均DPS从{a["n1_dps60"]:.2f}升至{b["n1_dps60"]:.2f}，约{b["n1_dps60"]/a["n1_dps60"]:.2f}倍。六目标从{a["n6_dps60"]:.2f}升至{b["n6_dps60"]:.2f}。索敌距离由{a["range_m"]:g}m变为{b["range_m"]:g}m；团队支援另列。',
               '',f'五级蜂后的单体种子标准差为{b["n1_stats"]["sd"]:.2f} DPS，对群为{b["n6_stats"]["sd"]:.2f}；单局体验受暴击波动影响，应结合20种子均值及造价增幅判断升级收益。']
        for n in [1,6]:
            rows=[r for r in data['experiments'] if r['key']=='5-5-2' and r['targets']==n];off=next((r for r in rows if r['rage_disabled_experiment']),None);on=next((r for r in rows if not r['rage_disabled_experiment']),None)
            if off and on:text+=['',f'{n}目标：当前均值{on["dps60"]:.2f}；仅在实验中关闭狂暴并保留附魔／终结技后为{off["dps60"]:.2f}。这用于拆解能力，不是已决定实施的削弱。']
    if data['budgets']:
        text+=['','## 等预算差距仍然存在','']
        for n in [1,6]:
            rows=[r for r in data['budgets'] if r['targets']==n];q=next((r for r in rows if r['id']=='budget_0'),None);beam=next((r for r in rows if r['id']=='budget_1'),None)
            if q and beam:text+=[f'- {n}目标：蜂后组合花{q["spent"]}，平均{q["dps60"]:.2f} DPS；聚能组合花{beam["spent"]}，平均{beam["dps60"]:.2f} DPS，前者约高{(q["dps60"]/beam["dps60"]-1)*100:.1f}%。']
        text+=['','这支持“蜂后可能造成强度跳跃”的观察，尚不能证明后期关卡不带蜂后无法通关。静态组合没有评价墙体生存、熄火或实际走位成本。']
    text+=['','## 其他曲线也需要复核','']
    for before,after in [('3-2-0','3-3-1'),('3-2-0','3-3-2')]:
        if stages.get(before,{}).get('n6_dps60') is not None and stages.get(after,{}).get('n6_dps60') is not None:
            a,b=stages[before],stages[after];text+=[f'- {a["name"]}→{b["name"]}，累计造价{a["total_cost"]}→{b["total_cost"]}；六目标DPS {a["n6_dps60"]:.2f}→{b["n6_dps60"]:.2f}。范围与定位改变要单列，不能仅按升级后的面板伤害判断。']
    for k in ['1-1-0','1-3-2','1-5-2']:
        if stages.get(k,{}).get('n1_per100') is not None:text+=[f'- {stages[k]["name"]}每100玉米单体实测DPS：{stages[k]["n1_per100"]:.2f}。高阶的射程、命中频率和省格子需要作为补偿收益继续评价。']
    if stages.get('3-5-1',{}).get('n6_dps60') is not None:
        a,b=stages['3-5-1'],stages['3-5-2'];text+=['',f'六目标下，五级重弹核弹平均{a["n6_dps60"]:.2f}，集束{b["n6_dps60"]:.2f} DPS；前者有较大随机波动，后者较稳定。该差距应优先复核；更高密度、移动和短窗口仍应分场景评价。']
    text+=['','## 辅助不能全部归为偏弱','']
    for r in data['support']:
        if r['mode']=='healing_ceiling' and r['loadout'] in [['0-3-1'],['5-4-1']]:text+=[f'- {r["name"]}：持续缺血上限，主目标实际{r["healing_main"]/60:.2f} HP/s，周围合计{r["healing_nearby"]/60:.2f} HP/s；未计墙体自修。轻负载结果在详细表中单列，不能把上限当作任意战斗的固定收益。']
        if r['mode']=='guard' and r['loadout']==['6-4-2']:text+=[f'- 四级反弹稻草人：本火罐夹具60秒平均自耗{r["guard_durability_spent"]:.2f}耐久、实际回血{r["guard_healed"]:.2f}。它在持续远程压力下可能有很强续航，但这里没有混合近战和首领范围技能。']
    for n in [1,6]:
        rows=[r for r in data['support'] if r['targets']==n and r['label'] in ['factorial_beam','factorial_queen','factorial_pair']];d={r['label']:r for r in rows}
        if len(d)==3:
            synergy=d['factorial_pair']['dps60']-d['factorial_beam']['dps60']-d['factorial_queen']['dps60']
            text+=[f'- 聚能V＋蜂后V，{n}目标组合输出{d["factorial_pair"]["dps60"]:.2f} DPS；相对各自单独之和的净协同约{synergy:.2f} DPS。协同包含狂暴分配与易伤，不可再重复加到全队伤害中。']
    text+=['','## 接下来的决策顺序','','先用这些数据讨论已有塔的进化曲线、价格和辅助预算，再规划新机制。场景强度初始模型、游戏内统计、逐波压力和开局分析已另行交付，见本轮统计报告；场景权重仍待校准，这张DPS表本身不等于统一强度分。','', '完整数据与口径：[REPORT.md](REPORT.md)；交互筛选：[index.html](index.html)。']
    (out/'FINDINGS.md').write_text('\n'.join(text)+'\n')

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--input',type=Path,required=True);p.add_argument('--output',type=Path,required=True);args=p.parse_args()
    args.output.mkdir(parents=True,exist_ok=True);data=build_data(args.input)
    native=args.output/'native';native.mkdir(exist_ok=True)
    for suite in SUITES:
        for suffix in ['.json','.audit.json']:
            f=args.input/(suite+suffix)
            if f.exists() and f.resolve()!=(native/f.name).resolve():shutil.copy2(f,native/f.name)
    if (args.input/'repair-manifest.json').exists():
        if (args.input/'repair-manifest.json').resolve()!=(native/'repair-manifest.json').resolve():shutil.copy2(args.input/'repair-manifest.json',native/'repair-manifest.json')
        if (args.input/'sources').resolve()!=(native/'sources').resolve():shutil.copytree(args.input/'sources',native/'sources',dirs_exist_ok=True)
    for name,key in [('stage-value','stages'),('upgrade-marginal','marginal'),('equal-budget','budgets'),('support-value','support'),('moving-targets','moving'),('mechanisms','mechanics'),('finite-targets','finite'),('queen-experiments','experiments')]:write_csv(args.output/(name+'.csv'),data[key])
    data['plots']=plots(data,args.output)
    (args.output/'report.json').write_text(json.dumps({k:v for k,v in data.items() if k!='records'},indent=2,ensure_ascii=False)+'\n')
    markdown(data,args.output);dashboard(data,args.output);findings(data,args.output)
    print(json.dumps({'complete':data['complete'],'cases':data['case_count'],'stages':len(data['inventory']),'report':str(args.output/'REPORT.md'),'dashboard':str(args.output/'index.html'),'plots':data['plots']},ensure_ascii=False))

if __name__=='__main__':main()
