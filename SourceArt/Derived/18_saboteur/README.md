# 火罐破坏者：胸部贴图修复与红晕

来源为用户提供的 Meshy_AI_Goggleclad_Fire_Adventurer_20261205_texture.zip，原始文件完整保存在 ../../Incoming/18_saboteur，来源及哈希见该目录 source.json。

最终文件：

- `Saboteur_HeatReady.blend`：已打包纹理的可编辑工程。
- `Saboteur_HeatReady.fbx`、`Saboteur_HeatReady.glb`：保留原身体和 UV 的导出，包含 GameColor 顶点颜色红晕。
- `Saboteur_BaseColor_Fixed.png`、`Saboteur_Normal_Fixed.png`、`Saboteur_Roughness_Fixed.png`：局部修复后的三张 2048×2048 贴图。Metallic 复用原始贴图。
- `Preview.png`：最终红晕版本的 Blender 材质预览；不是游戏截图。

胸部底色用内置 imagegen 制作局部修复源，完整实际提示词为 albedo_repair.prompt.txt，AI 输出为 AI_RepairSource.png。原生 Blender UV 材质与合成器严格限制实际覆盖范围，同时修正同一区域的法线和粗糙度；范围外逐像素保留原贴图。修复范围以 final_checks.json 为准。

红晕以 GameColor 顶点颜色表现，集中在脸颊与耳部，保持柔和过渡；最终按用户要求完全移除汗珠。最终 6,264 三角面、一个材质，不新增几何、灯光、透明材质或粒子。

已作为静态素材导入 /Game/Pigsty/Models/18_saboteur。原包没有骨骼，当前未绑定新敌人的动作或战斗逻辑，也没有更改现有敌人配置或重新打包应用。

可复现命令：`Blender --background --factory-startup --python Scripts/prepare_saboteur_blender.py`；已有三张修复贴图时可追加 `-- --reuse-repair`。UE 导入为 `python3 Scripts/editor_task.py Scripts/import_saboteur_material.py`。
