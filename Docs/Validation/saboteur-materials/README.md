# 破坏者材质基础核对

最终版本：胸部局部修复，脸颊／耳部柔和红晕，无汗珠。

- 原始身体顶点与 UV 保留，三角面仍为 6,264，单材质；汗珠几何为零。
- 底色、法线、粗糙度仍为 2048×2048，在 UV 像素范围 `[966,482,1086,586]` 之外逐像素与原图一致。
- FBX／GLB 导出、GLB 顶点颜色与三角面数量核对通过；GameColor 用于局部红晕。
- UE 导入成功，路径 `/Game/Pigsty/Models/18_saboteur`；使用一个材质，无新增灯光或透明材质。
- Preview.png 为 Blender 材质预览，已目视检查无汗珠与脸部红晕；没有把它当作游戏运行截图。

依据为 final_checks.json、preparation.json、unreal_import.json。源文件及实际 imagegen 提示词在 SourceArt/Derived/18_saboteur。原模型没有骨骼，本轮没有动作绑定、新敌人战斗接入或应用打包，不声明这些已通过测试。
