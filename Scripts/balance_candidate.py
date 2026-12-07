"""Analytic candidate projections, explicitly separated from measured native outcomes."""
import copy
import math
import os
import sys
from strength_framework import read_report, reference_firepower, write_json, csv_file, dashboard
from analyze_balance_audit import label

DENSITIES=(1,3,4,6,8,12)
DENSITY_WEIGHTS={1:.25,3:.15,4:.20,6:.15,8:.15,12:.10}

def projection_plot(out,curves):
    try:
        os.environ.setdefault('MPLCONFIGDIR','/private/tmp/pigsty-audit-matplotlib')
        try:import matplotlib
        except ImportError:
            sys.path.insert(0,'/private/tmp/pigsty-audit-plotting');import matplotlib
        matplotlib.use('Agg');import matplotlib.pyplot as plt
        fig,axes=plt.subplots(2,3,figsize=(13,7),layout='constrained')
        pairs=[('3-3-1','Heavy III'),('3-5-1','Nuclear V (probability mean)'),('3-5-2','Cluster V'),('1-5-2','Rapid V'),('1-5-1','Beam V (fully charged)'),('5-5-2','Queen V (candidate upper bound)')]
        for ax,(key,title) in zip(axes.flat,pairs):
            rows=sorted((r for r in curves if r['key']==key and r['layout']=='queue'),key=lambda r:r['targets'])
            old=[r['current_steady_projection'] if r['current_steady_projection'] is not None else r['current_native60'] for r in rows]
            ax.plot([r['targets'] for r in rows],old,color='#c78626',marker='o',label='Current steady' if key[0]!='5' else 'Current native 60s')
            ax.plot([r['targets'] for r in rows],[r['candidate_projection'] for r in rows],color='#298e83',marker='^',linestyle='--',label='Candidate projection')
            ax.set(title=title,xlabel='Targets / 0.75m queue',ylabel='Damage per second',xticks=list(DENSITIES),ylim=(0,None));ax.grid(alpha=.18);ax.legend(fontsize=8)
        fig.suptitle('Expected output changes | analytic proposal, not a modified native build')
        fig.savefig(out/'expected-curves.png',dpi=150);plt.close(fig)
    except ImportError:pass

def distances(n,layout):
    points=[(i*.75,0) if layout=='queue' else (i//3*.75,(i%3-1)*.6) for i in range(n)]
    x,y=points[0]
    return [math.hypot(a-x,b-y) for a,b in points]

def mortar_dps(v,n,layout,candidate=False,heavy=False):
    ds=distances(n,layout)
    def blast(damage,radius,mid,edge):
        return damage*sum(1 if d<=radius/3 else mid if d<=radius*2/3 else edge for d in ds if d<=radius)
    def proposed(damage,radius):
        # One primary retains full damage, secondary targets share a deliberately lower payload.
        return damage*sum(1 if i==0 else .35*(1-.4*(d/radius)**2) for i,d in enumerate(ds) if d<=radius)
    p,q=v['nuclearchance'],v['superchance']
    if candidate:
        primary=proposed(v['damage'],v['radius']/100) if heavy else v['damage']*sum(d<=v['radius']/100 for d in ds)
        nuclear=proposed(v['nucleardamage'],v['nuclearradius']/100) if p else 0
        fusion=proposed(v['superdamage'],v['superradius']/100) if q else 0
        # Cluster follow-ups go to other targets; the main primary is excluded.
        extra=min(max(0,sum(d<=v['radius']/100 for d in ds)-1),v['clustercount'])*v['clusterdamage']
    else:
        primary=blast(v['damage'],v['radius']/100,v['middamage'],v['edgedamage'])
        nuclear=blast(v['nucleardamage'],v['nuclearradius']/100,.5,.25) if p else 0
        fusion=blast(v['superdamage'],v['superradius']/100,.5,.25) if q else 0
        extra=min(sum(d<=v['radius']/100 for d in ds),v['clustercount'])*v['clusterdamage']
    return ((1-p-q)*primary+p*nuclear+q*fusion+extra)/v['interval']

def corn_steady(s,n):
    v={k.lower():v for k,v in s['stats'].items()};beam=v['beamdps']
    if beam:return sum(beam[-min(n,len(beam) if s['tier']==5 else 1):])
    return v['damage']*v['burstcount']/v['interval']

def propose_command(a):
    report=read_report(a.input);inventory={r['key']:r for r in report['inventory']};measured={r['key']:r for r in report['stages']}
    strength_path=a.input/'strength/strength.json' if a.input.is_dir() else a.input.parent/'strength/strength.json'
    strength={r['key']:r for r in __import__('json').loads(strength_path.read_text())['stages']} if strength_path.exists() else {}
    rows=[];payloads={}
    for key,s in inventory.items():
        if s['kind']!=3:continue
        v={k.lower():v for k,v in s['stats'].items()};cost=s['total_cost'];tier=s['tier'];heavy=s['branch']==1;shared=tier<3
        available=[r for r in report['stages'] if r['tier']<=tier]
        ref,loadout=reference_firepower(available,cost)
        target=4 if heavy or shared else 8
        projected=mortar_dps(v,target,'compact',True,heavy)
        scale=max(1,ref*1.1/max(.01,projected))
        # Explicitly keep crowd branch ahead of same-tier heavy in a close eight-person group.
        counterpart=payloads.get(f'3-{tier}-1')
        if counterpart and not heavy and not shared:
            scale=max(scale,mortar_dps(counterpart,8,'compact',True,True)*1.1/max(.01,projected))
        candidate=copy.deepcopy(v)
        for field in ['damage','nucleardamage','superdamage','clusterdamage']:
            candidate[field]=int(math.ceil(v[field]*scale/5)*5) if v[field] else 0
        payloads[key]=candidate
        rows.append({'key':key,'tier':tier,'role':'heavy' if heavy else 'shared' if shared else 'crowd','cost':cost,'old_damage':v['damage'],'candidate_damage':candidate['damage'],'interval':v['interval'],'candidate_nuclear_damage':candidate['nucleardamage'],'candidate_super_damage':candidate['superdamage'],'candidate_cluster_damage':candidate['clusterdamage'],'threshold_targets':target,'reference_dps60':ref,'reference_loadout':loadout,'compact_threshold_prediction':mortar_dps(candidate,target,'compact',True,heavy),'damage_rule':'primary100%; secondary35% × (1−0.4r²)' if heavy else 'flat AoE; cluster excludes main primary','status':'analytic candidate, not active or native-validated'})
    queen=[]
    for s in report['stages']:
        if s['kind']==5 and s['branch']==2:queen.append({'key':s['key'],'cost':s['total_cost'],'keep':'poison, anti-heal, own enchantment','remove':'team rage and vulnerability (including self-rage)','target_range_m':14 if s['tier']==5 else s['range_m'],'max_chain_hop_m':3,'finisher_radius_m':1.2 if s['tier']==5 else 0,'target_single_dps':{3:85,4:165,5:330}[s['tier']],'target_dps_per100':100*{3:85,4:165,5:330}[s['tier']]/s['total_cost'],'damage_change':'fit direct-impact/enchantment coefficients to the stage goal; no-rage projection is an ablation result, not the final desired output','status':'design goal; coefficients require modified native timing validation'})
    support=[{'branch':'swarm IV','candidate_rate_bonus':.25,'candidate_damage_bonus':0,'interval_seconds':8,'duration_seconds':6,'targets':1,'allow_self':False,'existing_healing':'retain initially; price healing and transferred support together','expected':'one eligible tower gets at most +18.75% mean rate at full uptime; effective gain depends on targets and downtime','status':'proposal, not active'}]
    others=[{'key':'1-5-2','change':'kernel damage30→36 (+20%)','expected':'steady single DPS281.25→337.50; +20% output before armor, overkill and travel; no new support'},
            {'key':'6-4-2','change':'optional: reflection self-heal30%→15% max HP, with a separate4s heal cooldown','expected':'interception and reflection still operate normally; cap healing frequency to stop the pure-projectile positive feedback loop; native cadence retest required'},
            {'key':'other stages','change':'retain initially','expected':'native baseline retained; specialized support is not rated by zero panel DPS'}]
    expected=[];curves=[]
    for key,s in inventory.items():
        observed=measured.get(key);kind=s['kind'];row={'key':key,'name':label(key),'tier':s['tier'],'branch':s['branch'],'cost':s['total_cost'],'current_strength':strength.get(key,{}).get('score'),'current_coverage':strength.get(key,{}).get('coverage'),'current_provisional_strength':strength.get(key,{}).get('provisional_score'),'current_strength_status':strength.get(key,{}).get('status'),'candidate_strength':'requires modified native paired test; not inferred from DPS alone','status':'unchanged baseline'}
        v={k.lower():v for k,v in s['stats'].items()}
        row.update(target_range_m=v['range']/100,damage_radius_m=v['radius']/100,
                   candidate_range_m=14 if key=='5-5-2' else v['range']/100,
                   candidate_damage_radius_m=1.2 if key=='5-5-2' else v['radius']/100)
        if kind in [1,3,5]:
            for n in DENSITIES:
                native=observed.get(f'n{n}_dps60') if observed else None
                row[f'n{n}_native_dps60']=native
                row[f'n{n}_native_per100']=native/s['total_cost']*100 if native is not None else None
                for layout in ['queue','compact']:
                    old=new=None;basis='unchanged measured baseline'
                    if kind==3:
                        old=mortar_dps(v,n,layout);new=mortar_dps(payloads[key],n,layout,True,s['branch']==1);basis='steady geometry projection, no overkill/motion/charge/landing loss'
                    elif kind==1:
                        old=corn_steady(s,n);new=old*(1.2 if key=='1-5-2' else 1);basis='steady charged DPS; charge loss excluded'
                    elif s['branch']==2:
                        exp=next((r for r in report['experiments'] if r['key']==key and r['targets']==n and r['rage_disabled_experiment']),None)
                        new=(exp['dps60'] if exp else native)/(1+v['vulnerability']) if native is not None else None
                        basis='native no-rage divided by self-vulnerability; upper bound before reduced finisher/target reach'
                    else:new=native
                    curves.append({'key':key,'targets':n,'layout':layout,'current_native60':native,'current_steady_projection':old,'candidate_projection':new,'projection_change_percent':100*(new/old-1) if old else None,'basis':basis})
                    if layout=='queue':
                        row[f'n{n}_candidate_projection']=new
                        row[f'n{n}_candidate_per100_projection']=new/s['total_cost']*100 if new is not None else None
            if kind==3:row.update(status='candidate AoE redesign',expected='shared/crowd clear groups without falloff; heavy concentrates damage on one primary plus limited splash; larger groups favor cluster')
            elif kind==5 and s['branch']==2:row.update(status='candidate queen role reduction',target_single_dps={3:85,4:165,5:330}[s['tier']],target_dps_per100=100*{3:85,4:165,5:330}[s['tier']]/s['total_cost'],expected='no-rage projection is an ablation, not the desired final output; fit direct/enchantment damage to85/165/330DPS while removing universal team support')
            elif key=='5-4-1':row.update(status='candidate transferred support',expected='healing retained; up to18.75% mean attack-rate gain to one other tower; no self-buff')
            elif key=='1-5-2':row.update(status='candidate rapid-fire buff',expected='20% more immediate DPS at the same cost; no change to beam ramp identity')
        elif key=='6-4-2':row.update(status='optional reflection adjustment',expected='half self-heal plus a separate4s healing cooldown; interception/reflection unaffected; test actual net durability')
        else:row['expected']='retain current economy/heal/control/protection; use scene score and effective outcomes, not panel DPS'
        expected.append(row)
    a.output.mkdir(parents=True,exist_ok=True)
    result={'schema':'pigsty.balance-candidate.v2','production_changed':False,'assumptions':'all predictions are proposals; counts alone do not imply coverage. Native60 and analytic steady values are deliberately separate. No predicted aggregate utility is fabricated.','density_weights_for_output_only':DENSITY_WEIGHTS,'mortar':rows,'queen':queen,'swarm':support,'other':others,'expected_stages':expected,'expected_curves':curves}
    write_json(a.output/'candidate.json',result);csv_file(a.output/'candidate-mortar.csv',rows);csv_file(a.output/'expected-stages.csv',expected);csv_file(a.output/'expected-curves.csv',curves)
    projection_plot(a.output,curves)
    dashboard(a.output,'Pigsty：候选与预期变化',{'全阶段预期':expected,'人数与队形预测':curves,'迫击炮载荷候选':rows,'蜂后定位':queen,'蜂群辅助':support,'其他候选':others},result['assumptions'])
    lines=['# 候选平衡与 Expected outcome（未应用）','','本表提出下一轮可实际对照的方案。当前强度来自原生配对场景；候选DPS是计算预测，不能替代改版后的同场景复测。`expected-stages.csv`覆盖全部45阶段，`expected-curves.csv`按1／3／4／6／8／12人、队列／紧凑编队分别列出。','','## 建议采用的区别：重弹集中、集束清群','','仅把所有核爆改成浅衰减，会让重弹再次覆盖集束的长处。因此建议重弹（含核弹）保留一名100%伤害主目标，其余敌人承受35%伤害再按`1−0.4×(距离/半径)²`衰减；主目标是爆心最近的一名敌人，距离相同按出生顺序。散射与共用一／二级无距离衰减；集束副弹排除主目标，每个其他目标仍最多一颗。此机制只是候选，正式代码尚未改动。','','以同预算、至多六格、同级及以下玉米炮组合为参考，先让重弹在紧凑四人场景超过参考约10%；集束在紧凑八人场景超过参考与同级重弹。队列更分散时不承诺同样交叉点；必须一起查看实际覆盖人数，不能把“场上有八人”当成“八人都在爆炸中”。','','|阶段|累计价|原中心→候选|核弹／聚变候选|副弹|门槛人数|紧凑预测DPS|同预算参考DPS|','|---|---:|---:|---:|---:|---:|---:|---:|']
    for r in rows:lines.append(f'|{r["key"]}|{r["cost"]}|{r["old_damage"]}→{r["candidate_damage"]}|{r["candidate_nuclear_damage"]}/{r["candidate_super_damage"]}|{r["candidate_cluster_damage"]}|{r["threshold_targets"]}|{r["compact_threshold_prediction"]:.1f}|{r["reference_dps60"]:.1f}|')
    lines+=['','## 其他预期变化','','- 蜂后：仅保留减疗这一种辅助；保留刺击、持续毒与自身附魔的攻击形式，直击／附魔倍率按下方目标重新拟合；去掉团队狂暴与易伤，自我狂暴一起消失。五级索敌16→14m、后续连击限上一目标3m内、终结范围1.8→1.2m。预期从“跨场全能塔”变为精英／首领刺客。表中预测基于原生关闭狂暴实验再去除自身易伤，尚未扣除缩圈、追击失败和移动空窗，是上界。','','- 连射五级：每颗30→36，稳态281.25→337.5DPS；同预算效率提高20%，保留即时击杀和次数盾优势。聚能保持当前数值与蓄能代价。','','- 蜂群四级：保留治疗，候选每8秒给一座其他攻击塔6秒攻速+25%，无伤害加成、不强化自身。理想单目标平均增速上限18.75%；实际贡献取决于持续开火机会。避免把蜂后的全覆盖自强化搬过来。','','- 反弹稻草人四级：成功反弹回血30%→15%，期望自回血减半。仍可能在纯弹丸场景净回血，先做连续攻击对照后决定是否再加上限。','','- 玉米田、墙、泥浆及其余阶段：先保留，使用场景有效收益识别专长；低覆盖／饱和参考不等于弱塔。尚不重做关卡。','','## 验收预期','','重弹的优势点应靠近四名密集敌人，集束应在八名以上且实际覆盖时占优；单体火力仍由玉米炮与蜂后承担。升级回报看新增输出／新增花费，并同步检查10秒起步、60秒持续、移动靶、机制盾、有效辅助和格子成本。候选总强度不能只把DPS倍率乘到当前综合分上，需重新运行相同原生配对测试；报告对此留空而不填写假精确分数。']
    lines+=['','## 蜂后最终目标与拆解实验分开','','移除自我狂暴和易伤后的17／46／264DPS只是拆解结果，不能当作最终平衡值，否则三级／四级太弱，四升五断层仍然存在。建议反推自身直击／附魔倍率，使三级／四级／五级单体稳态目标分别为85／165／330DPS；累计价290／530／1130，对应每100玉米约29.3／31.1／29.2DPS。减疗是唯一辅助，自己的招牌附魔和突刺保留。具体倍率需要改版原生时序核验后定，目标值不是已测结果。','','反弹稻草人仅将回血减半仍可能净回血，因此可选进一步增加独立4秒回血冷却；挡弹与反弹本身的概率／冷却保持现状。此项可与输出平衡分开评审。']
    lines=[line.replace('反弹稻草人四级：成功反弹回血30%→15%，期望自回血减半。仍可能在纯弹丸场景净回血，先做连续攻击对照后决定是否再加上限。','反弹稻草人四级可选：成功反弹回血30%→15%，并给回血增加独立4秒冷却；不降低挡弹或反弹本身的频率。需做连续攻击对照，避免只减半后仍然净回血。') for line in lines]
    if (a.output/'expected-curves.png').exists():lines+=['','![拆解／候选输出曲线（蜂后图不是最终目标值）](expected-curves.png)']
    (a.output/'CANDIDATE.md').write_text('\n'.join(lines)+'\n')
    print('Candidate + expected outcomes:',a.output)
