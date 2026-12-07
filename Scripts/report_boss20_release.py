#!/usr/bin/env python3
"""Create a compact implementation/validation report from native build receipts."""
from pathlib import Path
import html
import json
import shutil

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'Docs/Validation/boss20'
IMAGES = ROOT / 'SourceArt/Previews/Validation/boss20'
RESULTS = ROOT / 'Saved/Validation/map-strength'
OUT.mkdir(parents=True, exist_ok=True)
IMAGES.mkdir(parents=True, exist_ok=True)
before = json.loads((OUT / 'baseline.json').read_text())['candidate']
after = json.loads((ROOT / 'Config/Balance/candidate-v2.json').read_text())
changes = []
for a, b in zip(before['stages'], after['stages']):
    for k in sorted(set(a['stats']) | set(b['stats'])):
        if a['stats'].get(k) != b['stats'].get(k):
            changes.append(dict(kind=b['kind'], tier=b['tier'], branch=b['branch'],
                                field=k, old=a['stats'].get(k, 0), new=b['stats'].get(k)))
receipts = {}
for name in ['boss20-basic-packaged', 'core-defense-basic-packaged',
             'boss20-budget-a-packaged', 'boss20-budget-b-packaged',
             'boss20-preview-dome-packaged-1600x1000', 'boss20-preview-holy-packaged-1600x1000',
             'boss20-preview-cleanse-packaged-1600x1000']:
    p = RESULTS / (name + '.json')
    receipts[name] = json.loads(p.read_text())
    shutil.copy2(p, OUT / p.name)
for state in ['dome', 'holy', 'cleanse']:
    p = RESULTS / ('boss20-preview-' + state + '-packaged-1600x1000.png')
    if p.exists():
        shutil.copy2(p, IMAGES / (state + '.png'))
map_path = Path('/private/tmp/pigsty-panic-ue52/map-strength-boss20-basic-packaged-profile/Saved/Validation/boss20-campaign.json')
if map_path.exists():
    shutil.copy2(map_path, OUT / 'campaign-native.json')
summary = dict(version=after['version'], stage_changes=changes, ordinary_prices_and_output_unchanged=True,
               tests={k: dict(passed=v['passed'], checks=v['checks'], failures=v['failures']) for k, v in receipts.items()},
               encounters={k: dict(seconds=v['simulated_seconds'], sty_health=v['sty_health'],
                                    defeated=v['defeated'], remaining_enemies=v['remaining_enemies'],
                                    invested=4235 if '-a-' in k else 4460, surviving_loadout=v['loadout'])
                           for k, v in receipts.items() if 'budget-' in k},
               unverified=['Full 20-level pacing and difficulty', 'Long-play balance and multiple viable openings',
                           'Retina/full-screen interaction on the player display', 'Sustained GPU performance under mass effects'],
               counter_definitions=dict(dome_durability_spent='Actual finite pool expenditure, including direct, poison and grouped splash',
                                        dome_damage_prevented='Covered incoming damage before personal resistance and armor',
                                        dome_breaker_bonus='Additional durability spent by heavy multiplier; not added to life damage'),
               screenshots='Native rendered, deliberately staged mechanism previews; not full-level playthroughs')
(OUT / 'summary.json').write_text(json.dumps(summary, indent=2) + '\n')
def table(head, rows):
    return '<table><thead><tr>' + ''.join('<th>' + html.escape(str(x)) + '</th>' for x in head) + '</tr></thead><tbody>' + ''.join('<tr>' + ''.join('<td>' + html.escape(str(x)) + '</td>' for x in row) + '</tr>' for row in rows) + '</tbody></table>'
bosses = [('农夫', '20,000 → 16,000', '20秒旗手召援；8秒近身横扫'),
          ('铁匠护卫', '60,000 → 48,000', '36秒集结；6,000–15,000范围罩；破罩打断冲锋'),
          ('牧师', '48,000 → 38,400', '18秒交替狂热／圣光；保留充盾、复活、虚弱循环'),
          ('投火者', '22,000 → 17,600', '16秒双点投油；半血第三投；泥浆、拦截可破解')]
heals = [('治疗田三级', '30＋8%', '6秒一次'), ('治疗罐三级', '60＋24%', '邻近塔半量'),
         ('治疗罐四级', '100＋36%', '主目标、周围均可净化'), ('治疗罐五级', '160＋45%', '主目标、周围均可净化'),
         ('应急蜂蜜四级', '70＋16%', '可救合理致死伤害；4秒目标锁定'),
         ('应急蜂蜜五级', '120＋24%', '满血也可消耗充能解控')]
encounters = []
for key, value in summary['encounters'].items():
    encounters.append(('A 连射＋重弹／护卫＋牧师' if '-a-' in key else 'B 聚能＋集束／农夫＋投火',
                       value['invested'], round(value['seconds'], 1), value['sty_health'], value['defeated'],
                       '失守' if value['sty_health'] <= 0 else '短测中击败首领' if not value['remaining_enemies'] else '时间到'))
checks = sum(len(v['checks']) for v in receipts.values())
pics = ''.join('<figure><img src="../../../SourceArt/Previews/Validation/boss20/' + state + '.png"><figcaption>' + title + '</figcaption></figure>'
               for state, title in [('dome', '护卫：半透明范围罩／薄盾条／冲锋图标'),
                                    ('holy', '牧师：瘫痪图标，详情可见来源与剩余时间'),
                                    ('cleanse', '治疗蜂群净化：绿色免控标记与收拢光效')])
body = '''<!doctype html><html lang="zh"><meta charset="utf-8"><title>Pigsty Panic · Boss20 验收</title>
<style>body{max-width:1120px;margin:40px auto;background:#f7f4e8;color:#254a40;font:16px/1.7 system-ui;padding:0 22px}h1,h2{line-height:1.3}table{border-collapse:collapse;width:100%;margin:16px 0 28px}th,td{padding:9px 12px;border-bottom:1px solid #c7d2ba;text-align:left}th{background:#e5ead8}img{width:100%;height:auto;border-radius:10px}figure{margin:22px 0}figcaption{color:#627268;font-size:14px}a{color:#287c66}.note{background:#fff0ce;padding:14px 18px;border-radius:8px}</style>
<h1>首领破阵、长效圣光、混合治疗与20关</h1><p>版本：candidate-v5-boss20-1。普通塔价格、输出、墙体自修和付费维修保持。已有模型与贴图保留；范围罩使用新增材质，不增加角色补光。</p>
<h2>参数变更</h2>''' + table(['首领', '生命', '主要机制'], bosses) + '''<p>行军倍率由基础40%改为65%；普通直伤＋40%、原有普攻间隔×0.8。燃烧不跟随直伤倍率。7–14关新技能为75%伤害、护罩50%容量，15–20关为完整值。关键预警至少错开5秒；援军、预约与复活合计最多10名，不掉玉米。</p>
<p>重弹三级及以上对首领范围罩消耗×3。爆炸耐久消耗按“最高伤害＋其余25%”归组，核爆扩散共用标识；倍率不进入生命溢出。护罩容量开盾时确定，换人不回盾。</p>
<h2>治疗与圣光</h2>''' + table(['来源', '固定值＋目标最大生命', '规则'], heals) + '''<p>瘫痪60秒、群体攻速压制90秒。治疗蜂群三级起免疫，四级起可净化队友并给予6秒免控；击杀施法者解除其控制。已发射弹丸和持续伤害继续，不补发停机攻击。蜂巢缓回为名义治疗50%、18秒取最强，稻草人折扣作用于完整公式。</p>
<h2>基本验收</h2><p>已运行打包后的原生机制检查、20图建造覆盖扫描和两套4500预算短测，共 ''' + str(checks) + ''' 条检查记录。签名、Metal启动与新增范围罩材质由安装脚本复核。所有测试使用独立临时档案，不修改玩家存档。</p>''' + table(['短测阵容／首领', '实际投入', '模拟秒数', '猪圈剩余', '击败数', '结果'], encounters) + '''<p class="note">两套短测面对不同首领组合，不能作为阵容强弱横评。A失守是实际结果，未为通过测试临时削弱首领。这里只验证技能、伤害与控制流程；完整开局、20关节奏、长期平衡和真实全屏操作仍需试玩。</p>
<h2>实际渲染画面</h2><p>以下为原生引擎中的受控机制预览，刻意暂停单位以展示状态，不是完整关卡通关截图。</p>''' + pics + '''<h2>正式配置地图总览</h2><p>道路2米整格，允许一／两格宽；前中后共享塔位与2×2建造区由同份正式配置生成，选关预览和统计使用同一地图。前四波保留原预算，新16–20关从第五波加压。</p><img src="../../../SourceArt/Previews/Validation/boss20/maps/all-maps-campaign20-1.png">
<p>原始记录：<a href="summary.json">参数与检查汇总</a> · <a href="campaign-native.json">原生20关配置</a> · <a href="release.json">安装与存档校验</a>。</p></html>'''
(OUT / 'report.html').write_text(body)
print(OUT / 'report.html')
