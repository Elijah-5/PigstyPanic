# Pigsty Panic

使用 Unreal Engine **5.2.1** 制作的单人农场塔防游戏，主要开发平台为 **macOS Apple Silicon**。操控小猪建造防御、种植和收集玉米，抵御沿固定路线推进的敌人；包含分支升级、首领机制、独立存档和实时战斗统计。

## 运行与构建

需要安装 UE 5.2 和 Xcode；引擎默认位置为 `/Users/Shared/Epic Games/UE_5.2`，其他位置可通过 `UE_ROOT` 指定。

```sh
git clone https://github.com/Elijah-5/PigstyPanic.git
cd PigstyPanic
python3 Scripts/build_macos.py
python3 Scripts/play.py
```

也可打开 `PigstyPanic.uproject` 并点击 Play。默认地图为 `/Game/Maps/Farm`，场景和游戏对象在运行时生成。首次打开 C++ 工程时，请允许 UE 编译模块。

```sh
# 本地 Mac 应用打包
python3 Scripts/package_macos.py
# 规则与队列检查；结果写入 Saved/Validation
python3 Scripts/validate_project.py frontend-rules queue
```

已有本地可玩应用位于 `Build/PigstyPanic.app`；安装包和编译产物不包含在 Git 中。构建工具使用临时宿主工程及进程内 Xcode 版本兼容层，具体见 `Scripts/ue_tools.py`。

## 操作

| 操作 | 按键 |
|---|---|
| 移动 | WASD / 方向键 |
| 拉近／拉远 | 鼠标滚轮 |
| 选择七种防御 | 1–7 |
| 放置／取消建造 | 鼠标左键／右键 |
| 选择已建建筑 | 退出建造后左键 |
| 升级 | E 或升级按钮 |
| 开始下一波 | 空格 |
| 选中后暂停特写／返回 | F |
| 实时战斗统计 | Tab |
| 暂停／继续 | Esc |

干草墙放在道路上，其余防御放在路外。靠近掉落玉米即可拾取；建造与升级需要接近目标。详情面板和图鉴显示当前数值与完整机制。

## 项目文件

| 目录 | 内容 |
|---|---|
| `Content/` | 完整 UE 地图、导入模型、动画、材质、UI、音效、平衡资产及初始存档 |
| `Plugins/PigstyGameplay/Source/` | 游戏逻辑、界面、特效与原生检查场景 |
| `Source/`、`Config/` | 构建目标、引擎设置、平衡配置及路线历史 |
| `Scripts/` | 编译、打包、验证、分析及素材处理工具 |
| `SourceArt/` | 轻量数据、提示词、来源记录、程序几何及 UI／特效／音频源文件 |
| `Docs/` | 架构、玩法、美术台账、开发记录与分析报告 |

仓库保留运行与构建所需的已导入资源。大型 Blender／FBX 原文件、模型原贴图、概念图、预览截图、原始审计轨迹、构建缓存和备份留在本地，并通过 `.gitignore` 排除；聊天原始记录也不提交。重新导入模型或运行依赖原始美术文件的工具时，需要补齐对应的本地 `SourceArt` 文件。历史报告中的截图与原始轨迹链接也需要本地材料。

## 开发资料

- [架构](Docs/ARCHITECTURE.md)、[关卡与玩法记录](Docs/CAMPAIGN.md)
- [素材台账](Docs/ASSETS.md)、[开发日志](Docs/AI/DEVELOPMENT_LOG.md)
- [战斗统计](Docs/COMBAT_STATISTICS.md)、[平衡工具](Docs/BALANCE_TOOL.md)
- [验证记录](Docs/Validation/README.md)、[文件整理说明](Docs/Workspace/README.md)

历史验证对应各自版本，不代表当前版本已重新完成全部关卡、分辨率与性能测试。模型素材由用户提供，不声明为 CC0；生成插画保留提示词和来源记录，音频由项目脚本原创合成。
