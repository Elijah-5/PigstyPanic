# 运行验证

UE 5.2.1 / macOS / Apple M1 Max。本目录为实际 UE 游戏进程输出，非浏览器复刻。

| 场景 | 通过检查 | 结果 |
|---|---:|---|
| rules | 39 | PASS |
| victory | 19 | PASS |
| budget | 16 | PASS |
| defeat | 4 | PASS |
| input | 14 | PASS |
| restart | 6 | PASS |
| motion | 22 | PASS |
| models | 46 | PASS |
| props | 46 | PASS |
| capture | 19 | PASS |
| stress | 21 | PASS |
| prepare | 4 | PASS |
| forecast | 5 | PASS |
| harvest | 6 | PASS |
| menu | 4 | PASS |
| prepare-1280x800 | 4 | PASS |
| prepare-1920x1080 | 4 | PASS |

合计 279 项场景断言；不同场景会重复检查基础配置与路线。

- rules：网格、位置限制、扣费、升级、生产快照、光环、重复死亡／拾取／结算、阻挡和溅射。
- victory：充足资金的炮塔夹具，真实弹丸完成三波、击败 60 人。
- budget：初始 200 玉米与实际收益，完成三波、击败 60 人，猪圈剩余 400 生命。波间使用合法建造位置并收集所有掉落，不计玩家步行耗时。
- input：注入 D 键经过 Enhanced Input 移动、实际落地，建造、保留选择后的升级、开波、暂停／恢复。
- restart／defeat：重新载入复位；无防御情况下失败且状态不可逆。
- models／props：四个人形 SkeletalMesh、原有静态模型与炮塔部件的运行时绑定、高度、落地、动画依赖和材质；确认 SSGI 已启用且角色无独立灯。截图人工检查脸部、服装、炮塔、房檐、光照和朝向。
- motion：检查四个人形实际脚骨位移与 Walk 播放状态、提取玉米与作物绑定、炮身后坐和底座固定。
- capture：完整游戏 HUD 与模型同场景渲染；不是一局真实玩家游玩录像。

- prepare／forecast／harvest／menu：图标、选中建筑、当波与下波产量、真实收成浮字和主菜单；prepare 另在 1280×800、1920×1080 渲染检查。
压力场景为 30 名存活敌人、20 座防御，1600 × 1000、Metal、无声、离屏窗口渲染。预热后采集 1905 帧，平均 **119.0 FPS**，95 百分位帧时 **9.18 ms**。这是本机原型场景测量，不等于所有设备或独立应用性能保证。

## 截图

- Models.png：四名人类与猪圈，统一明亮环境光及 SSGI。
- Props.png：两种炮塔近景，相同全局光照。
- Farm.png：实际高位游戏镜头与原生 UMG。

## 已知边界

- 原始 FBX 无骨骼；现在四个人形已派生 14 骨骼结构及各三种基础动作。人物走路、炮身后坐和底座固定通过 motion 场景检查。小猪仍为静态模型的整体起伏。
- SSGI 依赖屏幕可见信息近似间接反射；环境填光同时覆盖屏幕外方向。角色独立补光的尝试已按用户反馈撤回，截图留在 history。
- 音频已导入，以上默认场景禁声；本记录不宣称完成听感验收。
- 测试为编辑器 -game 进程；打包执行未获批准，没有独立 .app 验收。
- UE 5.2 在本机新系统上启动报告引擎自身 VectorRound32-FloatMax 数学测试错误（UnrealMathTest.cpp:3925/3926）。不隐藏该诊断，不将其计作项目测试通过。
- 初次移动测试失败报告在 history/input_before_grounding_fix.json，修复原因见 ../AI/DEVELOPMENT_LOG.md。
- snapshot.json 记录归档时源码哈希及各报告时间，不表示每份报告都运行于相同的源码快照。
- model_transforms.json 是原静态模型归一化时的历史记录；当前骨骼与拆件变换以 rig_import.json、part_import.json 为准。
