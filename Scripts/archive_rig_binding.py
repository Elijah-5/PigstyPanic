"""Archive the original-amplitude full-rig fix, separately from earlier attempts."""
from pathlib import Path
import json,shutil,hashlib
from datetime import datetime,timezone
root=Path(__file__).resolve().parents[1];source=root/'Saved/Validation';target=root/'Docs/Validation/rig-binding';target.mkdir(parents=True,exist_ok=True)
for name in ['rig-binding','rig-preview']:
 data=json.loads((source/(name+'.json')).read_text())
 if not data['passed'] or data['failures']:raise SystemExit('Only passed current rig checks can be archived: '+name)
files=['rig-binding.json','rig-preview.json','meshy_bindings.json','meshy_full_actions.json','meshy_full_import.json']+[f'Rig{kind}{i}.png' for kind in ['Farmhand','Runner'] for i in range(1,4)]
for file in files:shutil.copy2(source/file,target/file)
paths=list((root/'Plugins/PigstyGameplay/Source/PigstyGameplay').rglob('*.cpp'))+list((root/'Plugins/PigstyGameplay/Source/PigstyGameplay').rglob('*.h'))+[root/'Content/Pigsty/Data/DA_Balance.uasset']
(target/'snapshot.json').write_text(json.dumps({'archived_at_utc':datetime.now(timezone.utc).isoformat(),'source_sha256':{p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in paths},'limb_motion_gain':1.0,'notes':'Only basic binding/playback checks and farmhand/runner catalog frames. No campaign, performance or extended playtesting.'},indent=2)+'\n')
(target/'README.md').write_text('''# 完整原骨架绑定修复

最终采用用户提供的 72 骨骼，不采用缩小动作幅度的中间方案。

- 农夫：原动画 FBX 内的模型与原蒙皮，统一尺寸归一化。
- 其余五人：保留原低模拓扑和 UV，拟合完整源骨架并转移原蒙皮；没有无权重点。
- 36 段：原完整层级局部旋转，幅度为 100%，没有缩步幅或关节夹角限制；保留髋部周期摆动，仅消除循环净水平漂移。
- rig-binding：新进程检查六人骨架、36 段骨架匹配及真实世界单位的脚部回放。
- rig-preview：单个 1600×1000 渲染进程，农夫／跑者各三个运行时刻。

旧 14 骨骼和收幅尝试均为历史，不作为当前绑定通过证据。其余动作细节、其他人物权重细修和游戏体验留给用户检查，没有重跑十关或性能验收。
''')
print('Archived full Meshy binding and original-amplitude basic playback evidence.')
