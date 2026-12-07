#!/usr/bin/env python3
"""Archive only current, actually completed checks; keep earlier campaign evidence as history."""
from datetime import datetime,timezone
import hashlib,json,shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SCENARIOS=('frontend-rules','queue','frontend-preview','campaign-L1-A')
def main():
 source=ROOT/'Saved/Validation';target=ROOT/'Docs/Validation';target.mkdir(parents=True,exist_ok=True)
 reports={n:json.loads((source/(n+'.json')).read_text()) for n in SCENARIOS}
 for n,d in reports.items():
  if not d.get('passed') or d.get('failures'):raise SystemExit('Cannot archive failed report: '+n)
 snapshot=target/'snapshot.json'
 if snapshot.exists() and not json.loads(snapshot.read_text()).get('frontend_archive'):
  history=target/'history/pre_frontend_campaign';history.mkdir(parents=True,exist_ok=True)
  for p in list(target.iterdir()):
   if p.is_file():shutil.move(str(p),history/p.name)
 files=[n+'.json' for n in SCENARIOS]+['frontend_import.json','mixamo_import.json','mixamo_retarget.json','mini_icons.json','portrait_textures.json','priest_material.json','Home.png','LevelSelect.png','DefenseCatalog.png','CharacterCatalog.png','GrowthBattle.png']
 for n in files:shutil.copy2(source/n,target/n)
 history=target/'history';history.mkdir(exist_ok=True)
 for p in (source/'history').glob('frontend*.json'):shutil.copy2(p,history/p.name)
 tracked=[p for p in sorted((ROOT/'Plugins/PigstyGameplay/Source/PigstyGameplay').rglob('*')) if p.is_file()]+list((ROOT/'Config').glob('*.ini'))+[ROOT/'Content/Pigsty/Data/DA_Balance.uasset']
 metadata={'frontend_archive':True,'archived_at_utc':datetime.now(timezone.utc).isoformat(),'source_snapshot_sha256':{p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in tracked},'report_modified_utc':{n:datetime.fromtimestamp((source/(n+'.json')).stat().st_mtime,timezone.utc).isoformat() for n in SCENARIOS},'note':'Sources are the archive-time snapshot; individual reports retain their iteration timestamps. Rule/queue and budget checks preceded the last visual-only menu/icon changes. Remaining full-campaign/multi-resolution/performance acceptance was reduced at user request.','packaged_app_tested':False}
 snapshot.write_text(json.dumps(metadata,indent=2)+'\n')
 rows=['# 实时经济、独立页面与动画验证','', 'UE 5.2.1 / macOS Apple Silicon。按用户要求收窄范围，以下为实际 UE 输出。','', '| 场景 | 检查 | 结果 |','|---|---:|---|']
 for n,d in reports.items():rows.append(f"| {n} | {len(d['checks'])} | PASS |")
 rows+=['','- frontend-rules：小数经济、实时生产、合并拾取、暂停、升级、收集站、无重复波末收入、敌人成长、发现记录、旧档迁移和页面返回。','- queue：实际脚骨运动、拥堵间距与原生混合动画；最终新增待机另在图鉴画面检查。','- frontend-preview：单个渲染进程顺序捕获四个页面和战斗画面，1600×1000；资金充足的美术夹具，不计为预算通关。','- campaign-L1-A：首关实际预算与收益，真实弹丸。夹具使用合法建造位置、波间拾取全部玉米，不包含玩家走路与思考时间。','', '## 画面与资产','', '- Home / LevelSelect：全屏农场插画主菜单与独立选关。','- DefenseCatalog / CharacterCatalog：实际模型 3D 展示；人物默认 Stand and Chat。','- GrowthBattle：紧凑数字等级、独立迷你盾牌／星星图标、玉米田成长、待拾取玉米及战斗反馈。','- mixamo_retarget：六套用户源动作、36 段目标动作；固定水平根位移，网格和 UV 保留。mixamo_import 记录实际资产及骨架绑定。','', '## 验收边界','', '- 中后关完整平衡、多策略、其他分辨率、二十塔压力性能和操作手感留给用户体验，未标记完成。','- history/pre_frontend_campaign 保留旧快照经济的十关报告，不能作为当前经济或敌人等级的通关证据。','- snapshot.json 区分归档源码与各报告时间；不宣称最终源码整套重跑。','- 动画仍使用现有简化蒙皮，没有手指、脚部 IK 或布料模拟；原程序动作保留备份。','- 没有独立 .app 验收。UE 新系统启动的 VectorRound32-FloatMax 引擎诊断继续单独保留。','']
 (target/'README.md').write_text('\n'.join(rows))
 print('Archived',len(reports),'current reports and five captures; broader acceptance remains pending.')
if __name__=='__main__':main()
