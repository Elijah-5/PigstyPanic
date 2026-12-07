# 项目文件整理

- 当前可玩版：`Build/PigstyPanic.app`。
- 本地素材统一入口：`SourceArt/index.html`。原始模型、低模工程、动画、UI、特效、音效和提示词都在本地 SourceArt。
- UE 导入资源仍在 Content，保证资源引用与重新导入路径。
- 仅保留一份旧 App：`Build/PreviousApps/PigstyPanic-before-tier5-evolution-20261207-114833.app`。
- 仅保留一份项目恢复快照：`Saved/Backups/CurrentProject`，含当前 Content、源码、配置、工具和存档副本。

已清理候选及过期打包包、旧 App、多余备份、Blender 自动备份、编译和烘焙缓存。唯一的模型、贴图、动作、可编辑工程、AI 使用记录与有效分析报告保留。实机预览归入 SourceArt/Previews，文档原链接通过相对链接保留。

清理路径及大小见 cleanup-result.json，素材迁移见 asset-organization.json，校验结果见 verification.json。历史报告中提到的旧候选和备份路径已按本次清理要求移除。后续成功打包自动清理过期构建，当前安装流程仅保留最近一个旧 App。

## Git 提交范围（2026-12-07）

Git 保留完整 Content、源码、配置、工具、开发文档和轻量美术源文件。大型 Blender／FBX、模型原贴图、概念图、预览截图、原始审计轨迹、日志、聊天原始记录和本机整理 JSON 不提交；这些材料继续保存在本地。历史文档中的相关路径是本地记录，不保证在新克隆中存在。

本轮额外清除可重新生成的 Intermediate、Cooked、StagedBuilds、Shaders、临时目录和 Python 缓存；当前应用、回退应用、项目恢复快照、存档及唯一美术源文件保留。无需重新导入素材即可使用已提交的 Content 构建游戏；运行模型导入和原始轨迹分析工具需先补齐本地源文件。
