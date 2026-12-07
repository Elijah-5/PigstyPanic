#!/usr/bin/env python3
"""Assemble reviewable balance suggestions; never writes game balance values."""
import json,sys,statistics,html,os
from pathlib import Path
os.environ.setdefault('MPLCONFIGDIR','/private/tmp/pigsty-playtest-mpl');sys.path.insert(0,'/private/tmp/pigsty-audit-plotting');sys.path.insert(0,str(Path(__file__).resolve().parent))
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib import font_manager
from strength_framework import csv_file
from analyze_latest_playtest import name
ROOT=Path(__file__).resolve().parents[1];out=ROOT/'Docs/Validation/map-strength';d=json.loads((out/'strength/strength.json').read_text());inv={r['key']:r for r in d['stages']}
for f in ['/System/Library/Fonts/PingFang.ttc','/System/Library/Fonts/Supplemental/Arial Unicode.ttf']:
 if Path(f).exists():font_manager.fontManager.addfont(f);plt.rcParams['font.family']=font_manager.FontProperties(fname=f).get_name();break
plt.rcParams['axes.unicode_minus']=False
for r in d['stages']:
 k,t,b=map(int,r['key'].split('-'));r['display_name']=name(k,t,b)
fig,ax=plt.subplots(figsize=(13,13),layout='constrained');rows=d['stages'];vals=[r['score'] or 0 for r in rows];colors=['#579987' if int(r['key'].split('-')[0]) in [0,2,4,6] or r['key'].startswith('5-') and r['key'].endswith('-1') else '#d69a38' for r in rows];ys=list(range(len(rows)));ax.barh(ys,vals,color=colors);ax.set_yticks(ys,[r['display_name'] for r in rows],fontsize=8);ax.invert_yaxis();ax.axvspan(80,125,color='#b9d9ba',alpha=.3);ax.axvline(100,color='#52725f',lw=1);ax.set_xlabel('固定小阵容的同预算边际强度指数 / 玉米炮参考 = 100');ax.set_title('46 档横评：输出与辅助均通过团队战果计分\n辅助仅在两个背景单位下测量，不能当作成熟大阵容的普适强度');
for i,r in enumerate(rows):ax.text(vals[i]+1,i,'—' if r['score'] is None else f"{r['score']:.1f}",va='center',fontsize=8)
fig.savefig(out/'all-tower-scores.png',dpi=150);plt.close(fig)
raw=json.loads((out/'output/comparison.json').read_text());curves=raw['curves'];costs={r['key']:r['cost'] for r in raw['stages']}
def measured(key,n=1):
 v=[r['native60'] for r in curves if r['key']==key and r['targets']==n and r['native60'] is not None];return statistics.mean(v) if v else None
proposals=[
 {'tower':'聚能玉米炮 IV / V','keys':['1-4-1','1-5-1'],'change':'IV 升级费 240→210，分层 DPS 60/120/210→90/160/210；V 升级费 630→500，分层 DPS 70/140/250/400→100/190/280/400。','cost_after':[415,915],'expected':'改善换目标后的前2–6秒，保留最高层伤害与2秒蓄能；3秒短目标约提升35%–43%，长时间主目标峰值不变。模型目标区间约80–105，尚未候选实测。'},
 {'tower':'重弹迫击炮 II / III / IV / V','keys':['3-2-0','3-3-1','3-4-1','3-5-1'],'change':'II 升级费80→70、伤害105→110；III 升级费120→100、伤害300→390、间隔5.6→5.2；IV 普通弹330→430、间隔5.5→5.2；V 普通弹400→480、升级费700→740。核弹和聚变弹载荷、概率保持。','cost_after':[180,280,580,1320],'expected':'III 普通弹中心持续输出约+40%；IV 含核弹单体期望约+20%；V 总期望约+4%，价格略升以控制最高阶。III/IV 是优先验证项，预计缩小成长断层；所有区间需固定原场景后重测。'},
 {'tower':'连射玉米炮 V','keys':['1-5-2'],'change':'仅升级费430→480，累计835→885。','cost_after':[885],'expected':'保留即时输出；若战果不变，同预算效率约下降5.6%，约131的指数回到124附近。'},
 {'tower':'散射 / 集束迫击炮','keys':['3-3-2','3-4-2','3-5-2'],'change':'分支伤害不变；继承II少10玉米的调整，累计变为310/570/1220。','cost_after':[310,570,1220],'expected':'各阶成本效率约提高0.8%–3.2%，保留对密集多目标的定位。'},
 {'tower':'蜂后 IV / V','keys':['5-4-2','5-5-2'],'change':'保持本版全部数值。','cost_after':[530,1280],'expected':'当前修订版在小阵容综合横评中约处于参考区间；保留伤害、抗治疗和连击表现，先用真实关卡验证是否仍形成必选。'},
 {'tower':'经济、墙、泥浆、稻草人、治疗蜂群','keys':['0-3-1','0-3-2','2-5-1','2-5-2','4-3-1','4-3-2','5-4-1','5-5-1','6-4-1','6-4-2'],'change':'本轮不按低分直接加强或降价。','cost_after':None,'expected':'固定背景只有两个单位，会压低成熟阵容治疗、易伤和保护的规模收益；先补真实回本、墙存活时间和多人受益数据，再选择具体改动。'}]
for r in proposals:r['status']='proposal_only_not_applied';r['measured_before']=[{'stage':k,'cost':inv[k]['cost'],'score':inv[k]['score'],'ci95':inv[k].get('ci95')} for k in r['keys']]
(out/'proposals.json').write_text(json.dumps(proposals,ensure_ascii=False,indent=2)+'\n');csv_file(out/'proposals.csv',proposals)
score_rows=[{'阶段':r['display_name'],'编号':r['key'],'累计玉米':r['cost'],'综合指数':r['score'],'有效覆盖':r['coverage'],'保守置信半宽':r.get('ci95'),'优势场景':r['best_scenario'],'单体实测DPS60':measured(r['key'],1),'六人实测DPS60':measured(r['key'],6),'十二人实测DPS60':measured(r['key'],12)} for r in rows];csv_file(out/'all-towers.csv',score_rows)
body=['# 本轮交付与横评结论\n','游戏已接入状态图标、0.4秒持续伤害数字合并、核弹延迟预测、六张后期布局与波次节拍、宽路分格挡墙及更完整的本地统计。前九关出场保持，十五关敌人总数与等级总量保持。所有运行时塔价与战斗参数保持 candidate-v2 基线；以下只是候选。\n','## 数据口径\n','46档均完成七类场景、四种背景和60/240秒窗口的原生成对对照。输出另有1/3/4/6/8/12人两种队形、前10/60秒结果；核弹与蜂后两种队形均有20组攻击随机种子。六个主要随机分支追加20组综合样本，其余采用5组或确定性复用。\n','强度模型固定为60%净消耗敌人生命、30%猪圈/背景建筑保全、10%剩余经济。敌人分母使用完整预定时间的同一威胁总量，避免拖延越久反而因多遇到增援扣分；游戏失败时剩余财富不计分。产出只有收集后才能再投资，经济场景按8秒收集一次地块产物；本模型排除击杀玉米，因此不能用它单独决定经济塔的全关价格。\n','一级高价塔的对照包括已可购买的二级玉米炮，使用相同环境的原生记录并补差额现金；不会把110玉米的塔只对比一座60玉米炮。射程按真实攻击窗口体现，没有使用圆面积乘数。\n','## 结论边界\n','绿色区间80–125是复核线，不是要求每座塔硬凑的目标。当前辅助是在两个背景单位下测试，其得分不代表支援十几座高级塔时的收益。经济塔、墙与辅助塔的低分不能直接推导为应大幅加强。升级边际表是跨预算模型估算，不是同一场景内“旧塔+保留升级费”与“升级后”的直接试验。\n','当前更明确的输出改进方向是聚能炮的换目标损失、中阶重弹的回报，以及五级连射的小幅价格校正。蜂后先保留本版；旧版蜂后的全覆盖自增益已不在本版中。\n','## 候选（尚未应用）\n']
for r in proposals:body+=['### '+r['tower']+'\n',r['change']+'\n',r['expected']+'\n']
body+=['## 建议试玩\n','1. 第10关沿用经济开局。\n2. 同一关少种田、提前两路火力，比较首次承压与失败原因。\n3. 第15关以聚能/连射为主要输出并带治疗蜂群，观察不依赖蜂后的体验及首领空档。\n','正常预算，不必补测全部46档。胜利与失败都保留；退出回菜单使记录完整。额外记下最紧、最无聊和升级最有感的波次即可。完整关卡与长时间性能验收留给玩家。\n']
(out/'REPORT.md').write_text('\n'.join(body))
links=[('strength/index.html','全塔强度、升级边际与等预算组合'),('output/index.html','输出与造价明细'),('REPORT.md','结论、限制与完整数值候选'),('all-towers.csv','46档横向数据 CSV'),('proposals.json','只读调整候选 JSON'),('campaign.json','实际关卡与地图数据'),('release.json','安装与存档保留证明')]
page='''<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Pigsty 本轮交付</title><style>body{font:16px system-ui;color:#244a3c;background:#f6f5eb;margin:0}main{max-width:1160px;margin:auto;padding:28px}h1{font-size:30px}p{line-height:1.75}nav{display:flex;gap:12px;flex-wrap:wrap}a{color:#256c57;background:white;border-radius:8px;padding:10px;text-decoration:none}img{max-width:100%;height:auto;border-radius:12px;background:white;margin:20px 0}.note{background:#fff3c9;padding:14px;border-radius:10px}</style><main><h1>本轮交付：图标、宽路、节奏与全塔横评</h1><p>46档建筑完成原生场景横评；游戏只修命中可靠性与布局节拍，数值候选留待选择。</p><nav>'''+''.join(f'<a href="{u}">{html.escape(t)}</a>' for u,t in links)+'''</nav><p class="note">综合分是固定小阵容的同预算边际收益。辅助与经济有规模和时间条件，不能只按总分把所有塔拉到100。新数值候选尚未应用。</p><img src="all-tower-scores.png" alt="全塔横评"><img src="late-maps.png" alt="六张后期地图"><img src="late-wave-timing.png" alt="后期出场节奏"></main></html>'''
(out/'index.html').write_text(page);print('Assembled 46-stage score chart, proposal-only numbers, and delivery dashboard.')
