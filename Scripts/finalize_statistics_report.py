#!/usr/bin/env python3
"""Publish a completed, provenance-pinned native audit and clearly labelled candidate projections."""
from pathlib import Path
import argparse,json,subprocess,shutil,hashlib
from analyze_balance_audit import table,label
from balance_tool import fingerprints
ROOT=Path(__file__).resolve().parents[1]

def main():
    p=argparse.ArgumentParser();p.add_argument('--snapshot',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.snapshot=a.snapshot.resolve();a.output=a.output.resolve()
    meta=json.loads((a.snapshot/'snapshot.json').read_text());assert meta['complete']
    report=json.loads((a.snapshot/'report/report.json').read_text());assert report['complete']
    for command,folder in [('score','strength'),('propose','candidate')]:subprocess.run(['python3',str(ROOT/'Scripts/balance_tool.py'),command,'--input',str(a.snapshot),'--output',str(a.snapshot/folder)],check=True)
    a.output.mkdir(parents=True,exist_ok=True)
    for source,target in [('report','audit'),('strength','strength'),('candidate','candidate'),('native','native'),('compiled-source','audit-source'),('repair-source','audit-repair-source')]:
        if (a.snapshot/source).exists():shutil.copytree(a.snapshot/source,a.output/target,dirs_exist_ok=True)
    shutil.copy2(a.snapshot/'snapshot.json',a.output/'audit-snapshot.json')
    data={s['key']:s for s in report['stages']};strength=json.loads((a.snapshot/'strength/strength.json').read_text());stages=strength['stages'];rated=[s for s in stages if s['score'] is not None]
    cand=json.loads((a.snapshot/'candidate/candidate.json').read_text());expected={s['key']:s for s in cand['expected_stages']}
    keys=['1-4-1','1-5-1','1-4-2','1-5-2','3-3-1','3-4-1','3-5-1','3-3-2','3-4-2','3-5-2','5-3-2','5-4-2','5-5-2']
    lines=['# 本轮交付：统计、强度框架与候选预期','','正式平衡资产与关卡未改动。统计与逐次伤害数字已完成源码和独立测试包；按用户最新要求，原Mac app保留，不进行替换。候选仅为下一轮评审方案。','','## 使用','','按Tab／右上柱形图图标开关侧栏。金色输出、青绿色辅助合并一条横柱，按合计排序。放大后进入暂停的统计页；关闭恢复此前状态。完整页切换本波／本关、单塔／塔种和排行口径，悬停查看原始值。','','- [完整操作与字段说明](../../../COMBAT_STATISTICS.md)\n- [原生DPS／升级／等预算交互表](audit/index.html)\n- [场景强度：覆盖率、原始配对与暂定项](strength/index.html)\n- [全部45阶段 Expected outcome 与候选](candidate/CANDIDATE.md)／[可筛选表](candidate/index.html)\n- [人数与队形实测](density/index.html)\n- [试玩数据格式示例](playtest-example/index.html)（诊断夹具，不是真人试玩）','','## 当前原生结果','','以下是前60秒的实际生命DPS，包含蓄能、动作和概率时序；目标无护甲且持续存活。累计价是全部投入。不是改版后DPS。', '',table(['阶段','累计价','1人','3人','4人','6人','8人','12人'],[(label(k),data[k]['total_cost'],*[data[k][f'n{n}_dps60'] for n in [1,3,4,6,8,12]]) for k in keys]),'','![密度与队形](density/density-curves.png)','','## 可复用强度标准','','初始分场景权重：正常20%、快怪15%、密集20%、护甲15%、圣盾15%、火罐10%、经济5%。用同背景保留预算／参考玉米炮组合／候选塔三方对照，比较有效威胁消除、固定背景保全与经济结果；参考边际收益为100。价格已经进入等预算对照，不能再次除造价。完整公式与局限见说明，权重可编辑。','',''+f'{len(stages)}个合法阶段，{len(strength["scenes"])}组成对场景；{len(rated)}个阶段达到75%有效覆盖门槛。其余只显示暂定分与缺失原因，不标成零强度。当前结果是有限脚本交战，未覆盖完整首领循环、真实拥挤和任意地图布阵，不代表全关胜率。','','场景总分不应直接用于调价。先检查同阶段的原始收益、参考是否饱和、专长场景和机制差异；高分／低分均只是复核标记。完整45阶段和每场原始明细已保存。','','## 候选的预期','','候选预测和原生实测使用独立列。推荐重弹保持主目标高伤，限制次级溅射；集束负责更多目标的稳定覆盖。蜂后只留减疗辅助，失去自我狂暴与易伤，并缩小追击／终结覆盖。连射五级提高即时DPS；蜂群承接较温和且不能自用的攻速支援。其余支持根据有效收益保留，避免一律用面板DPS评判。','',''+table(['阶段','当前原生单体60秒DPS','候选单体预测','候选六人预测','备注'],[(label(k),data[k]['n1_dps60'],expected[k].get('n1_candidate_projection'),expected[k].get('n6_candidate_projection'),'蜂后为缩圈前上界' if k.startswith('5-') else '稳态计算，含命中时序损失须复测') for k in keys if k in expected]),'','蜂后表中的预测是去辅助拆解结果，并非最终目标；其三级／四级／五级自身输出目标改为85／165／330DPS，以平滑单位造价回报，需反推倍率后原生复测。伤害预测不是完整强度预测；无法把25%攻速、治疗、控制直接换成固定伤害再相加。候选综合分必须在修改后的原生配对场景重测，表中不填假精确分数。','','## 验收范围','',''+f'主协议{report["case_count"]}个原生用例，另有996个紧凑编队用例。打包版基本统计与战斗回归、三种分辨率和短时二十塔渲染检查的凭据保存在本目录。没有开展全关长时间试玩。二十塔夹具冻结人群移动，不代表完整AI／首领压力测试。','','现有存档与三个槽位保留，不生成ZIP；本轮不执行安装。保留状态与哈希校验见`delivery-state.json`。诊断／正式数据默认分开；统计只在本地写入。','','## 可复查性','','原生源代码、模块、平衡资产及协议指纹见`audit-snapshot.json`；原始测量源保存在`audit-source`，650组牧师修正源在`audit-repair-source`。本次是有明确来源的合并数据，原始与修正模块分开记录，`native/repair-manifest.json`按哈希固定全部来源；没有声称单一二进制生成了所有用例。正式构建后若仅修复UI或测试诊断，单独记录差异，不把新来源冒充旧测量。原始测试与脚本修订过程保留在Saved/BalanceRuns和本目录的迭代记录。']
    (a.output/'README.md').write_text('\n'.join(lines)+'\n')
    print(json.dumps({'cases':report['case_count'],'stages':len(stages),'rated_stages':len(rated),'output':str(a.output)}))
if __name__=='__main__':main()
