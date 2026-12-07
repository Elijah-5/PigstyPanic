"""Archive only the narrow checks performed for the user's latest feedback."""
from pathlib import Path
import hashlib,json,shutil,re
from datetime import datetime,timezone
root=Path(__file__).resolve().parents[1]
source=root/'Saved/Validation';target=root/'Docs/Validation/maintenance';target.mkdir(parents=True,exist_ok=True)
scenarios=['maintenance','frontend-maintenance-preview']
for name in scenarios:
    data=json.loads((source/(name+'.json')).read_text())
    if not data['passed'] or data['failures']:raise SystemExit('Failed check cannot be archived as passed: '+name)
files=[n+'.json' for n in scenarios]+['leg_before.json','leg_after.json','mixamo_retarget.json','mixamo_import.json','campaign_import.json','UpdateCharacterCatalog.png','UpdateGrowthBattle.png']
for name in files:shutil.copy2(source/name,target/name)
tracked=list((root/'Plugins/PigstyGameplay/Source/PigstyGameplay').rglob('*.cpp'))+list((root/'Plugins/PigstyGameplay/Source/PigstyGameplay').rglob('*.h'))+[root/'Content/Pigsty/Data/DA_Balance.uasset']
snapshot={'archived_at_utc':datetime.now(timezone.utc).isoformat(),'checks':scenarios,'source_sha256':{p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in tracked},'scope':'Build, maintenance rules, six imported run clips and one 1600x1000 presentation scene. Full campaign, performance, additional resolutions and player feel left to user.'}
log=Path('/private/tmp/pigsty-panic-ue52/maintenance.log').read_text(errors='replace')
match=re.search(r'PIGSTY_LEG_MAX_FRAME_TURN ([\d.]+)',log)
if match:snapshot['ue_max_run_foot_step_degrees']=float(match.group(1))
(target/'snapshot.json').write_text(json.dumps(snapshot,indent=2)+'\n')
(target/'README.md').write_text('''# 体验反馈修复：基本验证

- 插件在 UE 5.2.1 / macOS 本地编译通过。
- maintenance：13 项通过，包含付费修复、满血不扣费、缺钱／距离／暂停校验、维护不增加出售退款、满级两专精自修和早期关卡配置。
- 同一基本场景逐帧回放六个人物导入后的跑步片段，检查左右脚无大角度瞬跳。
- frontend-maintenance-preview：单个 1600×1000 场景检查跑步图鉴、草垛修复按钮、玉米数量小标签及特效；是额外资金的美术夹具，不算预算通关。
- leg_before / leg_after 为 Blender 对原始与修正后六种动作的采样；36 段目标动作已重新导入原骨架，网格及 UV 保留。

按用户要求，前 3 关实际通关、新难度手感、其他分辨率和压力性能均留给用户试玩。本轮不沿用旧的首关或十关报告宣称新数值通过平衡验收。
''')
print('Archived basic maintenance checks and two captures; full gameplay testing left to user.')
