# 蜂后、治疗储能与核弹：最终 Mac 基本验收

交付：Build/Mac/PigstyPanic.app；Build/PigstyPanic-Mac-QueenNuclearUpdate.zip（Apple Silicon）。原 AppleSilicon ZIP 同步为同一内容。release.json 包含最终应用与 ZIP 指纹、源码指纹、三槽及旧存档不变校验。

| 实际独立应用场景（第 7 关夹具） | 检查数 | 结果 |
|---|---:|---|
| queen-blink-rules | 14 | PASS |
| healing-storage-rules | 6 | PASS |
| nuclear-rules | 8 | PASS |
| nuclear-preview，实际 Metal 渲染 | 4 | PASS |
| healing-storage-preview，实际 Metal 渲染 | 3 | PASS |
| 合计 | 35 | PASS |

规则检查包含实际购买／进化接口、蜂后 2.1／1.3 秒发射间隔、15.4 DPS、独立削弱 40% 的四段附魔额外命中、1／3／4 次即时毒伤、重复刷新而不叠加、暂停、目标中途死亡。治疗检查包含零至三次灰／绿罐对应、60 战斗秒储满、自动消耗、暂停、命中恢复 36% 生命、无效治疗返还。核弹包含三级重弹 280 玉米进化、25% 独立抽取、实际弹丸落地、2.5 秒引信、暂停、480／240／120 向外扩散、每人单次受击、7 m 外不受伤、共享盾与无友伤。

native 内保留最终独立应用的全部报告、日志及原始截图。NuclearArmed 可看辐射标志朝向与裂痕；NuclearBlast／NuclearRadiation 为中心爆发与扩散阶段。HealingStorage 从左到右分别为 0／1／3 次充能，HealingFlight／HealingImpact 显示方向与命中反馈。截图使用额外测试资金、高生命敌人及手动冻结的时间片，不代表实际预算通关。

首次增量 cook 漏掉默认 WorldGridMaterial 的一个 Metal 着色器，启动失败日志保留 failed-incremental-cook。完整 cook 后修复；随后仅更新截图夹具取景，复用完整 cooked 资产。打包启动检查已改为实际 Metal 渲染；codesign --verify --deep --strict 通过。ZIP 中的二进制和迁移 seed 均核对一致，NSHighResolutionCapable=True，原 1844 字节存档 SHA-256 未变。

本次不重跑整套旧回归、不进行十关实战平衡、多分辨率或压力 FPS 验收。此前拐角／全屏证据仍在 corner-fullscreen。新难度曲线仅是 CAMPAIGN.md 中待确认提案，实际出生表未调整。余下手感与平衡交由用户体验。
