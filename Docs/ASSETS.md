# Pigsty Panic 素材清单

当前收到 **16 个主体模型与 3 个用户提供的 Meshy 配件模型**。原始八槽位之后，用户陆续追加人物、防御塔、独立蜜蜂及配件。助手没有调用 Meshy API 生成或购买模型。

| 槽位 | 用途 | 原始三角面 | 运行时表现 |
|---|---|---:|---|
| 01_pig | 小猪 Daisy | 2,894 | 静态模型 |
| 02_farmhand | 农夫 | 5,606 | 72 骨骼、原幅度待机／走路／跑步／攻击／两类格挡 |
| 03_runner | 跑者 | 4,730 | 72 骨骼、原幅度待机／走路／跑步／攻击／两类格挡 |
| 04_heavy | 铁匠护卫 | 5,690 | 72 骨骼、原幅度待机／走路／跑步／攻击／两类格挡 |
| 05_captain | 队长 | 5,682 | 72 骨骼、原幅度待机／走路／跑步／攻击／两类格挡 |
| 06_pigsty | 猪圈 | 3,588 | 静态模型 |
| 07_corn_launcher | 玉米炮 | 4,112 | 底座／炮身，瞄准与后坐 |
| 08_pumpkin_mortar | 南瓜炮 | 2,846 | 底座／炮身，瞄准与后坐 |
| 09_corn_patch | 玉米田 | 7,676 | 土地／作物，独立果穗用于掉落 |
| 10_priest | 牧师 | 5,954 | 72 骨骼、原幅度待机／走路／跑步／攻击／两类格挡 |
| 11_slinger | 投石手 | 5,780 | 72 骨骼、原幅度待机／走路／跑步／攻击／两类格挡 |
| 12_mud_sprinkler | 泥浆喷洒器 | 4,160 | 固定底座／旋转喷头 |
| 13_beehive | 蜂箱 | 3,774 | 底座／蜂箱，飞蜂独立 |
| 14_bee | 独立蜜蜂 | 2,832 | 身体／双翼拆分，扑向目标、返巢与扇翅 |
| 15_bee_crown | 蜂后冠翼 | 2,684 | 减至 1,600 面，飞行蜂后／蜂后四级蜂箱复用 |
| 16_mud_healing（历史导入 ID） | 蜂群治疗瓶架 | 6,712 | 减至 1,800 面，蜂群四级底部；独立治疗瓶 212 面 |
| 17_nuclear_pumpkin | 核南瓜弹头 | 2,312 | 减至 1,800 面，炮架／飞行／落地共用 |
| 18_saboteur | 火罐破坏者 | 6,264 | 72 骨骼、通用动作及投掷动作 |
| 19_tin_scarecrow | 铁皮稻草人 | 4,778 | 减至 2,800 面，静态主体与程序升级配件 |

原始 ZIP 哈希在 `SourceArt/Incoming/archive_sources.json`；当前绑定在 `bindings.json`。14 套 Base Color／Normal／Roughness／Metallic，共 56 张贴图，人物底色最大 2K，其余 PBR 贴图最大 1K。派生部件保留原表面 UV 并复用材质。

## 可编辑文件与参考

`SourceArt/Derived` 保存六个人形的 FBX、36 个原幅度动作和 Blender 工程（保留原程序动作备份），以及炮塔、作物、果穗、蜂箱与蜜蜂部件。原始文件不覆盖。当前人形使用用户提供的完整 72 骨骼结构；农夫采用用户原带权重低模，其余人物保留原低模拓扑并转移蒙皮，运行时原生混合图按实际速度驱动，未实现脚部 IK、手指或专门布料模拟；小猪仍为整体起伏。

用户提供的高模铁匠分段参考含 8 个部位、1,040,776 三角面，仅用于关节比例参考，不导入 Content 或游戏。运行时铁匠仍使用 5,690 面低模。

新增建模参考在 `SourceArt/Meshy/10_priest` 至 `14_bee`。牧师服装改版保存为 `ceremonial_chain_v2.png`，不覆盖初版。每张生成图均有实际提示词；使用内置 imagegen。

## UI 与原生图形

22 张 UI PNG 在 `SourceArt/UI`：20 张透明图标及一张农场主菜单插画，含独立 ShieldMini／StarMini。原图尺寸与 alpha 保留；UE 使用 UI 纹理组、sRGB、无 mipmap，常规图标最大 512、迷你图标 128、主菜单插画 2048。图标等比例 ScaleToFit，主菜单背景等比例覆盖画面。每张图片旁保存实际提示词。

暂停、放大、锁定、升级、返回等符号，圆角面板、路线范围、受击血条、护盾条和状态徽标为原生 Slate/UMG。常驻 HUD 区分关卡与波次；详情显示专精、目标优先级、出售和暂停特写；收成提示显示实时生产倒计时、进度与待拾取数量。

## 环境、声音与许可

三种农场布局、两至三条道路、围栏、树、石头、木箱、木桶、干草和碎片使用引擎基础几何。统一环境光、全局填光、SSGI 和轻微 AO；角色没有独立补光。

23 个原创程序合成 WAV，单声道 22,050 Hz、16 bit，无外部音频采样。未把禁声测试当成听感验收。

Meshy 文件由用户提供，不声明为 CC0；引擎基础几何和字体适用引擎许可。没有下载第三方 Fab/CC0 模型。当前交付包含 UE 项目和 `Build/PigstyPanic.app` 原生 Mac 应用，直接替换应用并保留旧版本及存档。


SourceArt/Accessories 保存两版冠饰／瓶架参考和十张未来三级配件图，全部有实际 imagegen 提示词。未来三级图只保存、未生成或导入模型；当前新增配件仍仅两个，治疗瓶是现有附件的派生物。Status 图集为 3×2 六个方形单元，UI 通过 UV 区域使用，保留单元比例和 alpha；VortexSwirl 为独立透明漩涡特效。Queen／Royal 紫色蜂蜡材质复用原蜂巢底色，不改 UV。


蜂后新增原创紫色多面尾针：32 三角面、18 顶点、单材质、38 cm 长。源文件与可编辑工程在 SourceArt/Derived/BeeQueen，生成脚本为 create_queen_stinger_blender.py；不新增 Meshy 配额。附魔蜂身／双翼、冠饰分别复用原 UV／纹理明暗生成紫色材质，尾针用 UV 高度渐变，未生成新位图。

蜂后直接用原皇冠放大下压遮脸，不另配面甲。黑紫色残影使用原蜂身的 240 面代理与 32 面尾针，两组实例化组件、全场共享 18 槽（最多 4,896 三角面），GPU 淡出 0.34 秒；无残影专用贴图、灯光或逐个动态材质，不新增 Meshy 配额。未采用的面甲原型已归档到 Saved/Backups/pre_queen_blink/DiscardedFaceplate，不在 Content 中。

四级治疗蜂巢复用原 212 面莲花药瓶三次，配程序木架；空罐共享 M_HealingBottleEmpty 半透明灰色材质，充能药罐共用每座塔一份绿色材质实例。药罐数量与真实充能数绑定，投瓶仍使用原模型，不消耗新 Meshy 名额。治疗动态光线、脉冲、十字和双环使用已有材质与固定池，不增加角色灯光。

用户提供的 Meshy_AI_Radioactive_Pumpkin_Bomb_20261205_texture.zip 保存在 SourceArt/Incoming/17_nuclear_pumpkin；运行网格是 1,800 面派生版本，原模型 2,312 面，UV 及尺寸保持。原 albedo 1024 最大边长用于运行材质，其余源 PBR 图片留存；新 256 像素裂痕遮罩是程序生成的着色数据，没有编辑原 albedo。时间材质驱动不规则绿色自发光，原黑色辐射符号不发光。弹头最长尺寸 84 cm，同一网格复用于炮架、飞行及地面。

核弹配件参考图使用内置 imagegen，存于 SourceArt/Accessories/17_nuclear_pumpkin/NuclearPumpkinReference.png；原始完整提示词为同目录 prompt.txt。参考只作美术记录，实际运行模型使用用户提供的 Meshy 文件。

新增两张白底独立建模立绘：`SourceArt/Meshy/18_saboteur/main.png`（火罐破坏者）与 `SourceArt/Meshy/19_tin_scarecrow/main.png`（铁皮稻草人）。均使用内置 imagegen，分别参考现有投石手和泥浆塔的低模风格；各目录保存完整实际提示词与来源说明。双火罐和两面锅盖设计为可从主模型拆分的部件。当前仅交付概念图，未新增运行模型或修改游戏逻辑。

铁皮稻草人可爱修订版另存 `SourceArt/Meshy/19_tin_scarecrow/cute_volume_v2.png`：圆鼓草包头身、微笑与腮红、厚帽檐、凸面锅盖，保持低模、双盾与简单底座。内置 imagegen 编辑初版，完整实际提示词与来源元数据在同目录；保留原图尺寸与初版，尚未导入模型。

火罐破坏者正式 Meshy 源文件已收到，位于 SourceArt/Incoming/18_saboteur，单网格、6,264 三角面、无骨骼。SourceArt/Derived/18_saboteur 保存胸部底色／法线／粗糙度局部修复、FBX、GLB、打包 Blender 工程和顶点颜色红晕。汗珠原型按用户反馈完全移除，最终仍为 6,264 面、一个材质；原身体顶点及 UV 保留，修复范围外三张贴图逐像素一致。底色修复源由内置 imagegen 制作并保存实际提示词，后续严格 UV 合成与表面数据修复由 Blender 原生材质节点完成。素材已导入 /Game/Pigsty/Models/18_saboteur，尚未接入新敌人的动画或战斗。

火罐破坏者另存两种服装方案于 `SourceArt/Meshy/18_saboteur/variants`：`02_work_shorts` 保留原 Q 版外观搭配黑色皮短裤；`03_mature_leather` 为独立生成的成熟成年男性，皮质系带下装和乳环。两版都有腰侧双火罐、胸前斜带一只火罐，共三只。使用内置 imagegen，原图、完整提示词与生成记录均保留，未覆盖初版或接入游戏。

用户要求统一比例、肤色与细短颈部后，另存 `05_work_mature_baseline`：直接在原皮短裤图上修改成熟面部，避免重新生成整个人体。此图是画风基准，未完成被工具审核拦截的内衣版本精修，也未完成追加的囊袋体积调整。完整提示词和来源元数据仍逐图保存。

核爆蘑菇云为原创程序网格：680 三角面，经体素合并去除交叠内表面；顶点色、单组件与一份接收原环境光的半透明材质，不使用新贴图或光源。源 FBX、生成脚本和几何统计分别在 SourceArt/Derived/17_nuclear_pumpkin、Scripts/create_nuclear_cloud_blender.py、Saved/Validation/nuclear_cloud_geometry.json。

2026-12-05 接入更新：18_saboteur 已完成 72 骨骼低模绑定及六个通用动作，作为火罐破坏者接入战斗；旧六种人物的模型、材质、缩放、朝向和动作引用已比对保留。用户提供的 Crouch_Charge_and_Throw 与 mage_soell_cast 分别移植为破坏者 Throw、牧师 Cast，保留原动作幅度，仅移除平面根位移；来源指纹见 SourceArt/AnimationSource/skill_sources.json。首领冠饰、圣盾分层条、旗帜、油地及状态标记由程序几何／UI 绘制，无新增外部图像来源。19_tin_scarecrow 尚未接入本轮战斗。

战斗专用原创音效：nuclear_blast（3.2 秒，低频冲击／余震）、queen_dash（0.095 秒破风）、queen_sting（0.155 秒尖锐刺击），48 kHz 单声道 PCM，全部由 synthesize_combat_audio.py 合成，无外部采样。分别限制 3／4／6 个并发声部并轻度压低旧声部；普通迫击炮仍用原爆炸音效。

牧师状态 UI（2026-12-05）：PigstyPriestPresentation.cpp 原生矢量绘制盾牌、复活上箭头和碎裂圣印三种方形图标；分别使用金色、薄荷绿和青蓝色，同时以单层耐久条／剩余层数、目标括号和流动弧线、碎星轨道和虚弱倒计时区分。图标按统一方形坐标等比绘制，无新增位图、模型下载或外部素材；复用现有池化半透明地面环与三颗小碎片，未添加角色局部灯光。牧师 Boss 冠饰圆盘替换为三个小型金色几何饰件，避免遮脸。

2026-12-05 稻草人接入：用户提供 `Meshy_AI_Sunny_Shield_Guardian_20261205_texture.zip`，原包与 SHA 在 `SourceArt/Incoming/19_tin_scarecrow`。原 4,778 三角面减至 2,800，保留 UV、草帽、圆鼓身体和双锅盖轮廓；可编辑 FBX／Blender 在 `SourceArt/Derived/19_tin_scarecrow`。运行时使用原 PBR 贴图、最大 1K，路径 `/Game/Pigsty/Models/19_tin_scarecrow`。七号建造卡的透明 512×512 图标由同一模型正交渲染，按等比例 ScaleToFit 显示；没有为此调用 imagegen。原六座防御塔模型绑定及数值变换逐项保留。三级／四级的小型青色或蓝色附件、嘲讽波纹、抵挡／反弹反馈、泥浆射流与治疗扩散均复用程序几何及固定效果池，不新增局部光源。

同日稻草人图标修订：用户要求与其余建造图标保持一致，使用内置 imagegen，以 Hive.png 为风格参考、原稻草人渲染为造型参考，生成暖金色块面、深绿描边、双锅盖和青色盾徽的透明图标。最终文件 `SourceArt/UI/Scarecrow.png`，原始 1254×1254、alpha 与比例完整保留；实际提示词和来源分别为同名 `.prompt.txt` 与 `.source.json`。旧正交渲染仍保存在 Derived 目录，游戏 UI 已替换为新插画，最大运行尺寸 512，继续等比例显示。保护连线与目标盾光复用已有池化材质，无新增效果贴图或灯光。

用户随后要求去掉保护连线，改为抛出虚影盾。最终使用原创程序锅盖代理 `SourceArt/Derived/19_tin_scarecrow/GhostPanLid.fbx`／`.blend`，130 三角面、72 几何顶点，约 1m 直径，0 个新增 Meshy 模型。运行资产 `/Game/Pigsty/FX/GhostPanLid` 与 `M_GhostPanLid` 使用顶点色控制透明度和边沿发光，不添加贴图或灯光；沿短弧线飞出，反弹时翻转，命中后淡出并散出三颗已有池化小碎光。仍受全局 64 槽特效池约束，无新逐次生成的特效 Actor。首次 140 面闭合版本因背面重复叠色显得像光球，去掉背面后保留外沿与中央凸钮，降低中心亮度；原审阅图单独归档。


2026-12-06 五级蜂巢美术：用户确认的黑暗双翼蜂冠方案保存在 `SourceArt/Concepts/EmperorHive/EmperorHive-v2.png`，由内置 imagegen 参考原 `BeeRoyal-v2.png` 生成；同目录保存完整提示词和来源。首版普通王冠方案已弃用，保留为修订记录。新增 `SourceArt/FX/EmperorWaxCracks.png`（自然分叉裂缝）与 `QueenGroundFracture.png`（透明裂地特效），均为内置 imagegen 原始输出，未裁剪、拉伸或重绘，提示词与来源分别在同名 `.prompt.txt`、`.source.json`。模型空间投影避免旧 Meshy UV 碎片造成乱纹；原四级材质保持原样。

两层冠饰复用原 1,600 面蜂翼冠；下层贴住蜂巢顶面，上层缩小、低位浮动。新增蜂巢孔是原创 40 面共享 OBJ（`SourceArt/Derived/EmperorHive/EmperorHexSocket.obj`），配视角相关的紫色内壁材质；黑色尖刺按引擎锥体真实底面定位并埋入主体，不新增 Meshy 名额。裂地改为一个两三角面透明面片，继续使用全局 64 槽效果池。蜂后终结声音为原创无采样合成 `SourceArt/Audio/queen_finish.wav`，0.43 秒、48kHz，制作脚本和幅度检测记录保存在项目中。

另新增内置 imagegen 的 `SourceArt/FX/AbyssPortal.png`、`DivineBlessing.png`，各自保存原始提示词与来源。传送门为单个透明面片，赐福复用同图的羽瓣区域与固定池；均无角色局部补光。所有新位图按原始比例消费，未改变现有 UI 图片比例。

2026-12-06 状态图标统一：内置 imagegen 生成 `SourceArt/UI/StatusCoreAtlas.png`、`StatusSupportAtlas.png`，每张为 3×3 等方格、共 18 个透明迷你图标，完整提示词与来源保存在同名文本和 JSON。运行纹理最大边长限制为 128，引擎实际生成 78×78 图集、每个格约 26 像素，原始输出完整保留。绘制时按方形 UV 格等比例取图，不添加图标底框或数字底框；角标只用小号白字和细描边。血条高 10、盾条高 3，盾条贴在血条下，状态图标统一置于下方；牧师金盾显示当前层耐久，铁匠蓝盾显示共享池耐久，剩余层数／充能数在图标右下角。


## 2026-12-06 — Compact interface symbols and catalog presentation

Added code-native Slate property/action glyphs consistent with the existing flat UI symbols. The editable 4×4 source sheet contains 16 base shapes at `SourceArt/UI/CompactInterfaceSymbols.svg`; semantic names, layout, source location and SHA-256 are in the adjacent `.source.json`. Runtime rendering is vector geometry in `UPigstySymbol::NativePaint`, with additional composed variants. No raster image generation, new model or external art source was needed for this revision. Existing character/tower portraits and status atlases are reused, with uniform fitting; the home background retains uniform cover cropping.

Catalog summaries share the live defense/enemy presentation formatter and include short tier/branch-specific flavor text for defenses. Full mechanics are available only on expansion. Fixed the catalog's level-five hive material selection to use `M_EmperorWax`, matching the existing live model; fourth-tier materials remain unchanged. Final unedited native page captures are in `Docs/Validation/ui-clarity/final`.

## 2026-12-06 — Wall ability symbols and high-tier accessories

`SourceArt/UI/WallAbilities.svg` contains three square 64px vector cells (Repel, Briar vulnerability, Fatigue), authored with Codex and rendered by matching native Slate paths. No raster resizing, new texture imports or Meshy models. Tier 4/5 walls reuse basic cubes, cylinders and cones inside the existing one-cell footprint: timber braces and push plates for fortified walls; vines and thorn caps for briar walls. Existing Meshy meshes, material bindings, orientations and rigged animation paths are retained.

## 2026-12-06 — High-tier corn / mortar ordnance

- `SourceArt/Derived/Ordnance/MiniPumpkin.obj`: original procedural 48-triangle fruit with a small stem, used through a fixed shared 128-instance pool. No new Meshy model required.
- `M_MiniPumpkinSurface`: dedicated orange, rough, instancing-enabled surface. After reimport, run `Scripts/finalize_ordnance_mesh.py` in a fresh editor process to commit and verify the material binding before cooking; UE5.2 Interchange can leave the import package partially loaded.
- `SourceArt/UI/OrdnanceAbilities.svg`: three independent square vector cells (Beam, Cluster, Solar); native Slate glyphs match the established icon style. No bitmap stretching.
- `M_CornBeam`: procedural UV-based white-gold core with corn-green fringe; up to four reusable planes per ray tower, no extra lights or per-frame actor spawning.
- `M_SolarWarhead`: derivative of the supplied nuclear pumpkin's existing base/crack textures, preserving the radiation-symbol UV placement and camera-facing behavior. Original fourth-tier material is retained.
- `SourceArt/Audio/beam_loop.wav`, `beam_charge.wav`, `solar_blast.wav`: original sample-free procedural synthesis, 48kHz PCM. Source metadata and peak levels are in `SourceArt/Derived/Ordnance/source.json`; sound concurrency caps are 4/4/1.
- Other upgraded accessories use existing corn/pumpkin bodies and simple engine shapes: leaf focus rings, corn magazines, seed pods and a compact reactor. Existing Meshy meshes, material bindings, scale/orientation and rigged animations are preserved.
