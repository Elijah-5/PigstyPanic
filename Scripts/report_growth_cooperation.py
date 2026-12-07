#!/usr/bin/env python3
"""Versioned evidence for the growth/cooperation release; never edits balance."""
from pathlib import Path
import json,csv,statistics,sys,os
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'Docs/Validation/growth-cooperation';OUT.mkdir(parents=True,exist_ok=True)
from candidate_balance_v2 import stages
base=json.loads((ROOT/'Docs/Validation/statistics/final/audit/report.json').read_text());cfg=json.loads((ROOT/'Config/Balance/candidate-v2.json').read_text());oldcfg=json.loads((ROOT/'Saved/Backups/growth-cooperation-before/Config/Balance/candidate-v2.json').read_text());before={r['key']:r for r in stages(base,oldcfg)};after=stages(base,cfg)
def savecsv(name,rows):
 with (OUT/name).open('w',newline='',encoding='utf-8-sig') as f:
  w=csv.DictWriter(f,list(rows[0]));w.writeheader();w.writerows(rows)
rows=[]
for a in after:
 b=before[a['key']];rows.append(dict(key=a['key'],name=a['name'],previous_total=b['cost'],new_total=a['cost'],previous_stage_price=b['upgrade_cost'],new_stage_price=a['upgrade_cost'],previous_stats=json.dumps(b['stats'],ensure_ascii=False),new_stats=json.dumps(a['stats'],ensure_ascii=False)))
savecsv('all-stage-changes.csv',rows)
native=[]
for layout in ('queue','compact'):
 old=json.loads((ROOT/f'Saved/Validation/map-strength/{layout}/core.audit.json').read_text());op={(r['loadout'][0]['key'],r['targets']):r for r in old['cases']}
 new=json.loads((ROOT/f'Saved/Validation/growth-cooperation/{layout}/core.audit.json').read_text());assert new['balance_version']==cfg['version'] and new['complete']
 for a in new['cases']:
  key=a['loadout'][0]['key'];b=op[(key,a['targets'])];native.append(dict(key=key,layout=layout,targets=a['targets'],previous10=b['dps10'],new10=a['dps10'],previous60=b['dps60'],new60=a['dps60'],new_total=a['total_cost'],seed=a['seed']))
savecsv('damage-comparison.csv',native)
specs=json.loads((ROOT/'Config/Balance/audit-enemies.json').read_text());hp={s['index']:s['health'] for s in specs['enemies']}
def health(k,t):return hp[k]*specs['tier_multipliers'][str(min(t,4 if k in specs['elite_kinds'] else 3))]
def outcome(r):
 n=r['targets'];t=r['enemy_tier'];holy=r['profile']=='holy';initial=sum(health(4 if i==0 else 2 if i==1 else 0,t) if holy else health(0,t) for i in range(n));packet=sum(health(4 if i%4==0 else 0,t) if holy else health(0,t) for i in range(n));planned=initial+packet
 threat=min(1,max(0,r['life_damage']-r['enemy_healed'])/planned);wealth=(r['cash_available']+r['candidate_resale_value'])/r['candidate_budget'] if r['objective_health']>0 else 0
 return .6*threat+.3*r['asset_retention']+.1*wealth
u=json.loads((ROOT/'Saved/Validation/growth-cooperation/queue/upgrade.audit.json').read_text());assert u['complete'] and u['balance_version']==cfg['version'];groups={}
for r in u['cases']:groups.setdefault((r['study'],r['profile']),{}).setdefault(r['variant'],[]).append(r)
up=[]
for (key,scene),v in sorted(groups.items()):
 old=v['previous_plus_cash'];new=v['upgraded'];up.append(dict(key=key,scenario=scene,budget=new[0]['candidate_budget'],old_plus_cash_outcome=statistics.mean(map(outcome,old)),upgraded_outcome=statistics.mean(map(outcome,new)),delta_points=100*(statistics.mean(map(outcome,new))-statistics.mean(map(outcome,old))),previous_samples=len(old),upgraded_samples=len(new),scope='60-second fixed scene; not a seven-scenario composite score'))
savecsv('direct-upgrade-comparison.csv',up)
support=json.loads((ROOT/'Saved/Validation/growth-cooperation/queue/support.audit.json').read_text());assert support['complete'];sup=[dict(mode=r['mode'],stage=r['loadout'][0]['key'] if r['loadout'] else 'baseline',receivers=r['targets'],actual_healing=r['healing_actual'],requested_healing=r['healing_requested'],duration=r['duration']) for r in support['cases']];savecsv('six-building-healing.csv',sup)
summary={'version':cfg['version'],'stages':46,'changed_output_cases':len(native),'moving_cases':len(json.loads((ROOT/'Saved/Validation/growth-cooperation/queue/moving.audit.json').read_text())['cases']),'direct_upgrade_cases':len(u['cases']),'six_building_cases':len(sup),'full_new_composite_scores':False,'opening_testing':'delegated to user; automatic opening runs stopped on request','campaign_counts_and_ranks':'preserved; no additional wave changes made from opening probes'};(OUT/'summary.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2)+'\n')
text='''# 成长曲线与自动协作更新

已应用本轮批准的价格与战斗候选。原app替换情况见 release.json；完整开局和波次体验按要求交由你测试。

## 本轮实际完成

- 聚能四／五级早期分层加强，最高层保持；连射五级升级费480。
- 重弹二至五级基础伤害及中阶间隔更新，核弹载荷、概率保持。
- 蜂巢入门90、二级升级60；一／二级毒伤10／13，三级蜂群与后续蜂群8。四级两个分支的累计价格仍580／530。
- 泥浆三级成功灭火或冲油后，8秒内最多给予一次4秒泥壳，解除燃烧并减半新施加的燃烧DPS；直接伤害保持。
- 四／五级蜜浆与伤害同次结算，足够时在销毁前急救；完整保留过量伤害，不能靠截断负血救活；同目标锁4秒。
- 第10／13／14关前沿抢粮：前两波在3米晒场内累计4／8次正常击杀，各30玉米。第11／12／15关第二／四波20–45秒限时抢收，近身按住E两秒，每次30玉米。召唤／复活不计抢粮，每关最多60。
- 状态、目标图标、世界提示与右上角紧凑目标计数；泥壳与急救来源进入统计，记录前三次建造、首次专精和首次承压。

## 实测与公式的区别

以下原生输出采用无甲、足够生命、固定种子的60秒场景。核弹单种子会波动，不把一次结果当长期期望。完整随机概率本轮未重跑20种子；爆炸载荷与概率规则保持。移动目标、207项升级直接对照、六建筑治疗均单独存表。

| 阶段 | 旧单体前10秒 | 新单体前10秒 | 旧单体60秒 | 新单体60秒 |
|---|---:|---:|---:|---:|
'''
for key in ['1-4-1','1-5-1','3-3-1','5-1-0','5-2-0','5-3-1','5-3-2']:
 r=next(r for r in native if r['key']==key and r['layout']=='queue' and r['targets']==1);text+=f"| {before[key]['name']} | {r['previous10']:.1f} | {r['new10']:.1f} | {r['previous60']:.1f} | {r['new60']:.1f} |\n"
text+='''
聚能前三秒平均输出的公式改善为约42%／39%；三级重弹中心长期公式改善40%，四级含核弹中心期望约20%，五级约4%。飞行、动作与发射边界会使原生短测不同。

本轮没有伪造新的46档综合分，也不沿用旧分数评价新版本。direct-upgrade-comparison.csv 是相同预算、敌人、位置及共同种子下“旧塔＋现金”与“升级后”的直接结果，包含固定完整时间威胁分母和失败后财富归零，仍只覆盖60秒、普通／密集／圣盾三个代表场景。

六建筑治疗数据分别显示高承伤上限与低承伤实际回复；过量治疗单独保留。它不等同于对成熟阵容的完整综合强度。

## 接下来由你测试

- 第10关：经济、火力、毒控开局，以及前压奖励是否值得拿。
- 第11／12关：限时抢收是否清楚，泥浆与稻草人、治疗蜂群配合是否有感。
- 第15关：不依赖五级蜂后的阵容及后期节拍。

不要求全部通关。告诉我最紧、最无聊、最有感的升级即可，正常试玩数据会保留版本与目标结果。开发侧未继续因自动开局结果修改波次；此前的探测不作为通关验收结论。

附件：all-stage-changes.csv（46档完整新旧表）、damage-comparison.csv（两种队形）、direct-upgrade-comparison.csv、six-building-healing.csv、summary.json。
'''
(OUT/'REPORT.md').write_text(text)
print(json.dumps(summary,ensure_ascii=False))
