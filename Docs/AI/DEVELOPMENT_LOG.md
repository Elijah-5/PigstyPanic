# AI 开发记录

日期：2026-12-04（America/Chicago）。开发工具为 Codex、内置 imagegen、UE 5.2.1 编辑器命令行；没有调用 Meshy API 生成或购买模型。

## 编码任务与修订

| 任务 | 首次结果 | 修订与证据 |
|---|---|---|
| 最小 C++ 插件与 Mac 构建 | 沙盒阻止写用户 Library 缓存 | 批准构建后完成；使用进程内 Xcode 版本查询兼容层与实际系统编译器，不修改引擎安装 |
| 游戏系统首次完整编译 | 未通过 | 修正 UE5 的 TObjectPtr 范围循环声明及 UE 5.2 Skylight API；随后通过编译 |
| 网格、经济、波次与战斗规则 | 首次运行通过 | 27 项规则检查、19 项真实炮塔三波检查、4 项失败检查通过 |
| 初始预算通关 | 首次运行通过；夹具编译有修订 | TPair 嵌套初始化不能编译，改为格子数组后运行；不发放额外资金，16 项检查通过，默认 200 玉米和实际收益击败 60 人，猪圈剩余 400 生命 |
| 初次渲染检查 | 发现显示问题 | 原生 UMG 树构建时机错误、GameMode 继承的隐藏标志使农场底板不可见；修正后重新截图检查 |
| 新增移动输入测试 | 首次未通过 | 最初检查映射安装时机并补充初始化入口；诊断最终发现平面约束阻止角色落地，长期停留在 Falling。移除约束后 D 键移动及 Walking 状态检查通过，失败报告保存在 Validation/history |
| 暂停与重开 | 初次相关测试通过 | 控制器暂停／恢复、重新加载后余额、波次、生命和运行时对象重置均有场景检查 |
| Mac 独立应用 | 未执行 | 打包命令未获批准；保留可审查的打包脚本，不宣称 `.app` 已通过 |
| 8 个正式模型导入 | 经修订后完成 | 用户提供全部 8 个 ZIP；校验来源哈希、FBX 面数与蒙皮状态，导入 32 张 PBR 贴图并绑定 Data Asset。首次朝向错误源于 Python Rotator 的位置参数顺序，改用 pitch/yaw/roll 关键字后恢复直立 |
| 模型渲染与输入交互 | 经修订 | 调整动态天空填光；修复鼠标移至升级按钮后丢失目标，保留建筑选择并屏蔽 UI 区域的地面预览 |
| 柔和光照 | 按用户反馈修订 | 找到默认天空采样距离排除程序天空的原因；调低阈值后恢复环境光。随后降低主光与投影强度、加入反向无投影填光，重新检查人物与炮塔近景 |
| 炮塔朝向 | 近景检查发现差异 | 玉米炮原始模型的正面与其他 FBX 不同；单独改为 yaw 180，使炮口与自动瞄准方向一致，八个模型重新归一化落地并复核 |
| 人物面部补光尝试 | 用户要求撤回 | 曾添加随动局部聚光，用户认为违和；已完全移除角色灯及对应参数。尝试截图保留为 Validation/history/Models_personal_fill_rejected.png |
| 统一明亮环境 | 按最新反馈修订 | 原配置确实关闭动态 GI；开启质量 2 的 SSGI，增强中性天空环境光，取消下半球黑色，改用前方／侧后方全局填光并降低 AO，使脸部与房檐统一受光 |
| 骨骼动画初版 | 原文件无骨骼 | 最初全部原始 FBX 均为静态网格，无 Skin、Bone、AnimationStack；后续低模派生骨架与运行验证见下方迭代记录 |

## 图像制作与迭代

最初角色过于写实，随后按用户反馈改为 low poly 和更紧凑的 Q 版比例；再降低夸张肌肉块面，增加自然柔和的体积。曾误用胡茬和粗犷成年脸，已根据原图改回 27 岁亚洲成年动漫脸。后续统一缩短、收细脖子，并为四种身份分别设计服装。

当前角色：农夫一片式蓝围裙，重装皮围裙与黑色贴身内衬，跑者绿色运动装与白色袜子，队长白金披肩与中央黑色上衣片。图片提示词与旧版参考保存在各素材目录，当前版本以 `main.png` 为准。生成图片是建模参考，实际 Meshy 网格另行生成与验收，不把参考图当作已交付 3D 模型。

用户确认参考信息足够后，已停止补充多视图图片；未完成的辅助视图不计为交付。Meshy 模型由用户生成、下载并提供，助手负责检查、导入、材质和游戏绑定；本轮未要求用户手工修代码。

## 记录方式

`chat_transcript.json` / `.md` 导出公开用户与助手消息及澄清问答，排除内部推理、系统／开发者指令、命令输出和嵌入图片字节；导出是实施中的快照。每个建模参考、辅助视图和插画旁保存实际生成提示词。原始测试 JSON 记录每项检查结果；最终归档到 `Docs/Validation`。

“首次成功”仅用于实际经过编译和功能检查的任务；编译通过、画面正常与完整游戏可运行分别记录。没有执行的测试、尚未交付的模型、未经验证的导入流程均保留待完成状态。

## 图标 UI、收成反馈与低模动画迭代

- 根据用户确认采用清爽卡通农场风格、英文短标签、按需血条、单次放置后退出。内置 imagegen 单独生成 11 个透明 PNG，实际提示词保存在 SourceArt/UI，无 CLI/API 回退。
- 新 UI 首次编译修正 Unity 构建中匿名命名空间颜色重名与变量遮蔽；后续将 UE 5.2 不支持的文本换行 setter 改为布局约束。图标首次布局被纵向容器拉宽，按反馈统一匹配源比例并 ScaleToFit，暂停内容居中，收成篮增至 40 并分两行显示产量／波次。
- 收成预测及真实事件首次规则测试通过；波中种植、升级、最后一波、重复结算与 UI 浮字数量均有检查。余额只在原经济系统发放。
- UI 按钮测试最初直接在指针仍位于工具栏时调用世界放置，被正确拦截；夹具改为先移至世界区域再放置，单次建造、锁定选中和升级检查通过。
- 用户追加现成玉米田后，主模型从原先 8 个变为 9 个；助手没有新增 Meshy 生成。Blender 从同一网格拆出土地、作物、果穗与炮塔部件，原始表面 UV 保留，切口补面。
- 用户补充的高模铁匠包含 8 个部位、1,040,776 面，仅作归一化关节参考。运行时仍为原低模约 5,690 面；其余三个角色同样保留原低模。
- 四个人形派生 14 骨骼结构及 12 个基础动作。首次 UE 预览发现材质缺少 SkeletalMesh 使用标记，以及物理体包围盒导致缩放／地面偏移错误；补标记并改用固定几何包围盒后修复。
- 动画首次运行时检查发现自动生成的 Skeleton 依赖未持久保存，导致只显示静态姿势。导入器改为显式保存 Skeleton 和整个模型目录，关闭无用物理资产生成后，实际脚骨运动、Walk 状态、炮身后坐与底座固定 22 项检查通过。
- 代码修订与资产处理均由助手完成，用户提供模型和艺术反馈；没有要求用户手工修代码。基础动作不宣称为完整 IK 或布料动画。

- 最终渲染检查确认收成篮、暂停与原生符号恢复正常；清理图标加载时无效的 T_ 备用路径，原生 Flag／Enemy 符号不再尝试读取纹理。验证场景等待编辑器着色器任务完成后再计算预热／截图时间，避免把准备中的天空采样当成最终光照。

- 最终 UI 在 1280×800、1600×1000、1920×1080 实际渲染并人工检查比例、居中、间距与可读性；模型近景已在着色器完成后重新捕获，四种角色的脚部走路姿态可见。

## 十关、牧师与护卫迭代

用户确认十个独立关卡、每关 5–8 波、永久解锁蓝图／专精、三级末级二选一。新增牧师、投石手、泥浆塔、蜂箱，随后明确要求独立蜜蜂；用户共提供 14 个模型 ZIP，超出原八槽位的部分均为后续明确追加。

内置 imagegen 制作两名人物、两座塔与蜜蜂的建模参考，牧师服装使用衣料连接的圣徽胸链，改版另存；新增四张 UI 图标。用户在开发同时提供全部新增模型，运行时改用正式低模：牧师 5,954、投石手 5,780、泥浆塔 4,160、蜂箱 3,774、蜜蜂 2,832 三角面。助手使用 Blender 派生六个人形的 18 个基础动作及塔／蜜蜂部件。

代码首次构建修正 TObjectPtr 的 auto 指针推导、动态按钮标题指针类型和空标题节点；后续编译通过。动画改为原生混合图，减少排队时反复重启动作。首轮护盾、治疗、专精、存档、队列检查通过；特写测试发现暂停当帧新生角色仍可更新一次冷却，增加显式暂停检查。

首轮实际预算测试在第一关第二波和第六关第一波失败。诊断分别是夹具过早扩种、缺少猪圈后备火力，以及后关第一波就投入完整支援组合。调整测试购买顺序与防线位置，并让每关护卫／队长／牧师／投石手分波出现；保留敌人分工及护盾、治疗强度。失败证据不作为通关结果。最终通关及渲染结果另存验证报告。

用户指出蜜蜂／蜂巢贴图错误，定位为拆分脚本仅删除可见对象，随后错误地选择了残留的隐藏木桶网格，而不是新导入的模型。修正为删除所有旧对象并仅接受本次导入的新网格，撤回对朝向的初步猜测。新增原始面数对照、面分区覆盖与逐面 UV 比较；切口新面单独标记。正确来源为泥浆塔 4,160、蜂箱 3,774、蜜蜂 2,832 面，12 项派生完整性检查通过。重新导入后实际 UE Supports.png 已人工复核，蜂巢和独立蜜蜂恢复正确几何与贴图。

关卡 A 策略已覆盖十关；B 策略改为四炮、支援优先与不同专精，避免两套夹具只换未购买的专精而实际相同。预算夹具不加钱、不加生命，但提供合法建造位置并波间收集掉落；模拟时间不能当作真人步行和思考时长。


用户要求减少验收并关闭闲置 UE 窗口。已确认编辑器未处于 Play、内容全部保存后关闭，并确认无残留 UE 编辑器进程；后续素材复核进程自动退出。按要求停止扩大测试范围，最新 B 策略、三分辨率六卡片 UI、六角色压力性能和真人关卡节奏留待体验，不沿用旧版证据宣称完成。

按追加要求加入鼠标滚轮缩放：普通视角使用平滑弹簧臂距离，特写使用暂停期间仍更新的独立镜头距离；UI 面板区域不响应镜头滚轮。首次编译通过。最新会话存档缓存同样编译通过，但未重跑对应新增运行断言。以上限制在验证归档中分别标明。


## 独立前端、实时经济、等级与特效

按用户确认拆分主菜单、选关、两种 3D 图鉴，图鉴可从暂停进入并用返回栈恢复。采用实际模型的独立 SceneCapture 展示，不生成可战斗 Actor；未解锁或未遇到内容保持剪影。图片继续使用 imagegen，新增四张前端图片、五张特效贴图；提示词逐个保存，工程内保存原始 alpha 与比例。UE 脚本生成两张参数化材质，池化组件及材质实例管理最多 64 个短时效果。

玉米田改为波次战斗时间生产可拾取玉米，取消快照发钱；小数余额、每田唯一累加堆、跨波进度、升级保留比例及收集站共用拾取接口。二级／三级收益及作物体积提高，塔旁常驻等级标签。后期编队增加二、三级敌人，分别提高生命、攻击、护盾、治疗与掉落，保留移速及技能边界。

首次编译修正 UObject 指针数组的 auto* 推导、Unity 命名冲突、条件格式字符串与旧快照测试引用。首次材质创建虽成功，但不存在资产的预查询被命令行记作错误；改为先查询是否存在，再创建或加载，重新导入通过。

用户提供五套带骨骼的农夫动作导出。源动作为 Walking 32 帧、Running 20 帧、Attack 85 帧、Block8 50 帧、Block10 17 帧，均 30 FPS。使用目标骨架肢体长度及源骨骼世界方向烘焙至六个原低模骨架，共 30 段；UV 与原网格不变，移除水平根位移，保留竖直重心。原待机及程序动作备份保留。运行时走跑按速度混合、攻击按间隔调整、停止移动且受盾保护时使用格挡。用户最终指定人物图鉴默认 Block10，其他动作可切换。

首次新规则检查发现动画虽然导入，却未保存到 Data Asset 的结构数组。显式回写每条记录并强制保存后，新进程中 27 项规则与 12 项实际骨骼队列检查通过。失败报告保存在 Saved/Validation/history/frontend_rules_before_animation_rebind.json；最终画面与预算结果另存，不宣称全十关重新平衡完成。


用户随后补充 Stand and Chat 并纠正待机选择：新增 156 帧、约 5.17 秒待机，同样重定向至六人。运行片段现为六类各六份，共 36 段，原程序待机保留备份。人物图鉴最终默认播放 Stand and Chat；Block8／Block10 留作战斗格挡与可选预览。


画面复核发现自动取景错误地包含 SceneCapture 的辅助组件，模型显示过小；改为仅统计模型组件，并增加随镜头变化的柔和背景。前端增大外边距、固定预览正方形比例、修正菜单图片源比例、约束列表宽度并降低信息密度。特效黑底定位到 DepthFade 实际输入引脚名为 Opacity，而非属性名 InOpacity；材质连接改为检查返回值，避免静默失败。用户另要求迫击炮能命中群体：改为每路两列、紧凑成对出生，直线缩短间距，弯道体型检查；基础爆炸半径增至 2.6 m，二级 2.8 m，重弹 1.9 m，散布 4.2 m，保留原伤害与射速。


进一步复核发现材质单输入算子在该版本的编辑器引脚使用空名称，DepthFade 使用 Opacity；已从本机 UE 源码确认并检查全部连接返回值。修复后实际截图中矩形底色消失，图鉴模型恢复正常大小。随后统一主菜单按钮内图标和各操作行对齐，演示场景更新为两路紧凑双列小队，避免用旧的稀疏摆放展示新队形。


用户进一步指出按钮拥挤、边框过重和等级归属不清。前端去掉整屏大框，采用轻量次级按钮；人物六动作按钮合并为单一下拉框，保留复位和演示。塔／角色等级改为紧贴真实模型顶部或血条的 16 px 数字徽章，不再显示 LV 前缀及 A/B。牧师原始底色、法线、粗糙度和金属引用核对正确；图鉴增加自身纹理流送视角和模型贴图驻留，六个人物底色允许 2K，其他 PBR 图仍 1K。

紧凑双列后首个旧预算夹具失败于第一波：远处防线漏过两名残血敌人，且夹具仅在波间花钱，没有末端覆盖。保留失败报告，调整合法开局为猪圈附近两炮的交叉覆盖，预算与生命不加额外补助；新的通关结果另行记录。


最新首关真实预算夹具通过：3 项检查，216.85 秒模拟时间；规则 29 项、队列 12 项通过。夹具波间拾取，不包含真人走路与思考时间。牧师最终近景已人工复核，眼睛、衣饰恢复清晰，未替换原始贴图。

用户要求进一步简化盾牌／星星并重做主界面。使用内置 imagegen 分别生成 ShieldMini 和 StarMini 两张透明迷你图标，提示词与原图保存到 SourceArt/UI，导入时最大 128，运行时等比例显示为 17 px。状态图标位于血条上方独立一行，等级徽章位于旁边，避免互相遮挡。主菜单改为全屏农场插画、双行大标题、一个主要开始按钮及三枚选关／图鉴入口；取消长菜单按钮堆叠及边框。暂停／详情的次级按钮使用浅色、无描边样式。

用户再次明确把其他测试交给本人体验。本轮只做插件编译、两张素材导入与单一分辨率画面复核，不扩展通关、性能、多分辨率等测试。空闲编辑器显示 All Saved 后正常退出，后续离屏画面进程自动退出。


最终画面复核通过：四个页面与战斗截图均为 1600×1000，frontend-preview 的 3 项渲染检查通过。主菜单初次全屏接入时使用了导入纹理的运行时尺寸，导致原图比例丢失；已显式恢复 FarmMenu 的 1672×941 原始尺寸，再等比 ScaleToFill 裁边。选关图标 1536×1024、防御图鉴图标 1312×1199 同样固定原图比例；其余 UI PNG 为正方形，按源比例 ScaleToFit。最终主菜单截图已人工核对，小猪与房屋无横纵拉伸。未再扩大其他验收。


## 腿部扭转、草垛修复与前期减压

用户反馈尤其左腿扭曲。对原始运行片段采样发现，重定向后的跑步左脚局部相邻帧最大转角约 155.95°，右脚约 111.33°。旧算法只把一根方向向量用最短旋转对齐，脚尖经过接近反方向时无法确定骨骼滚转，产生大幅翻转。修改为腿部使用固定侧向参考构造正交朝向，统一四元数符号并使用线性关键帧；重新烘焙六角色、六类动作，原网格、UV、14 骨骼和水平根位移规则保留。源动作已在工程归档，修复首次运行发现 Downloads 原目录已不存在，改为优先读取归档源。

Blender 对农夫六类动作的复核中，跑步左脚最大相邻帧转角降为约 39.39°，右脚约 25.08°。修复前后数据分别保存在 leg_before.json / leg_after.json，36 个修正版片段再次导入原有 UE 骨架；不额外增加模型槽位。

世界玉米数量标签从固定 52×20 改为按文字长度收窄的 15 px 高标签，放在实际玉米模型顶部的侧上方，以细引线标明归属，避免覆盖果穗。没有改变任何 2D 图片宽高比。

草垛墙新增近距离付费修复按钮，准备或战斗中均可恢复至满血；价格为原建筑累计投入的一半乘缺血比例并向上取整，最少 1 玉米，维护费用不增加出售退款。满级两条专精均增加 4 HP/s 自修，暂停停止且不复活已摧毁建筑。

前 3 关开局各多 60 玉米，减少普通人／跑者和早期护卫数量，并扩大编队之间的出场间隔；每对敌人仍紧凑并排。第 4–10 关预算和编队保持。特效环初始透明度从 .42 到 .52、精灵从 .85 到 .98，衰减稍慢，组件数量与图片比例不变。

按用户要求仅做插件编译、基本维护规则与骨骼回放、一次画面复核；不重跑十关、不扩展性能或多分辨率测试。修改前源码、平衡与 36 动作备份在 Saved/Backups/pre_repair_animation。最终结果另存 Docs/Validation/maintenance。

基本检查首次通过 12 项维护／数值规则，动画检查因夹具使用 Blender 的 foot.L 名称，而 UE 导入后为 foot_L 而失败；已有队列夹具兼容两种命名，本次也改为查询真实骨骼名称并要求非零运动，防止以缺失骨骼的单位旋转作为通过证据。失败报告保存在 Saved/Validation/history/maintenance_before_ue_bone_name_fix.json。

更新后的 maintenance 基本检查 13 项通过；UE 内实际采样六个人物左右脚，最大相邻帧转角 33.23°，脚部存在非零运动。规则与片段回放检查未使用额外敌人削弱或游戏外补血来通过。

近景复核进一步发现源动作的完整摆臂、屈膝幅度不适合短肢低模，导致关节处明显收缩。对完成重定向后的局部旋转统一收敛：跑步 62%、攻击 80%、两类格挡 85%／80%、行走 95%，待机不变；只在整帧姿态求解后处理，避免子骨骼反向补偿。36 段再次导入后，仅重复相同基本检查与画面，不增加验收场景。


用户指出应修骨骼绑定而非缩小动作幅度，并提供可正常播放全部动作的原始骨架参考。本轮撤回全部幅度收敛，不把较小的关节转角当成最终修复。改用用户 FBX 中完整 72 根骨骼：农夫直接保留其原始带权重模型与蒙皮，只做统一尺寸归一化；其余五人的原低模和 UV 保留，通过对齐后的源表面重心插值转移该已验证蒙皮，最多四个归一化影响。新文件另存 MeshyHumanoid / EditableMeshyRig / MeshyActions，旧 14 骨骼文件保留基线。

曾尝试对闭合代理体做骨骼热扩散，但跑者仍有无权重点，未用于交付；最终采用原始已验证蒙皮转移。新绑定完整保留肩、肘、腕、髋、膝、踝及手部层级，36 段动作直接读取完整层级的局部旋转，不缩步幅、不夹关节。仅消除每循环净水平位移以配合路线移动，周期内髋部摆动和上下起伏保留。

UE 5.2 导入器首次修正 SkeletalMesh 材质读取 API，第二次使用已有 SkeletalMaterial 条目设置材质接口，避免新版构造参数在旧版不可用。未改动原贴图。最终骨骼复核单独记录为 rig-binding 与 rig-preview，不沿用收幅中间版的结果。

完整绑定导入后，骨架与 36 片段匹配通过；首个回放夹具用未缩放的组件空间距离判定移动，源 FBX 的单位与旧派生文件不同，改为按游戏实际世界单位计量。截图夹具首次因新场景未加入暂停期间 Tick 白名单而停在暂停；仅终止该自动进程并加入白名单，不改变正常游戏暂停行为。均保留为夹具修订，不计为角色动画修复。

在本机 UE 5.2 的 FbxMainImport.cpp 确认存在针对 Blender Armature 名称的根节点跳过逻辑；完整绑定首次渲染时动画丢失容器单位缩放，角色变成小点。将导出容器改为 PigstyMeshyRig，保留该非变形单位根节点；用户 72 骨骼层级和权重不变，UE 中共 73 节点。此为导出／绑定单位修正，不通过动画放缩或减幅掩盖。

最终完整绑定的 rig-binding 8 项通过，六人实际世界脚部运动范围约 48–55 cm，最大帧间转角 32.62°；rig-preview 1 项渲染检查通过。实际查看农夫、跑者多个运行时刻，模型比例、腿脚和手臂恢复完整，没有前版尖刺拉扯。未继续扩大测试，后续由用户直接检查。归档在 Docs/Validation/rig-binding。


## 解锁提示、三级外观、治疗反馈与维护平衡

用户确认保留实战三级专精通关门槛，要求明确锁定原因，并强调首次解锁必须有明显弹窗。将选关奖励、关卡文案及弹窗统一读取真实解锁配置。三级按钮增加琥珀色锁定说明，明确需通关关号；图鉴在条目首次解锁后可查看全部三级与两条专精，不改变实战权限。首次推进最高关卡记录待确认奖励，立即以遮罩卡片展示新建筑、专精和下一关，确认后保存；退出未确认时下次主页补显。重玩不重复提示，兼容原版本二存档的缺省空数组。

玉米田生产调整为每十秒 5／7.5／12.5，收集站保留二级 7.5，费用不变。用户最新明确允许升级同时满血并重置修复冷却：一级／二级／三级付费修复费率分别为累计建造升级投入的 90%／85%／75%，再乘缺血比例并向上取整；维护支出不计出售。修复有十二秒游戏时间冷却，暂停冻结；满级自修从每秒四点降低 25% 为三点。

六类防御通过低模基础部件增加二级加固、三级两种不同轮廓，运行和图鉴共用，保留原 Meshy 模型／朝向／材质。高级炮口、拖尾和爆炸追加多层反馈，牧师使用双层跟随光束、十字、地面印记、上升粒子；付费修复、升级回血及自动自修也有对应反馈。材质由两张扩展为四张，新增程序十字与实心光束；所有图片维持作者宽高比。仍共用最多六十四个组件并优先保留治疗及选中单位反馈，不加角色局部灯。

首次编译修正四处 TObjectPtr 数组迭代的 auto 指针推断，第二次编译通过。规则夹具首次把建造者放在占格中心，被已有防自堵规则正确拒绝；修正为邻格位置，未改变游戏规则。新一轮十八项基本检查通过，覆盖锁定不扣款、完整图鉴按钮、奖励映射、弹窗待确认序列化与去重、两次升级满血和重置、三级费率、暂停冷却和新小数产出。素材脚本首次运行成功，保留全部完整骨架绑定。

仅做本轮基本检查和单一分辨率 UI／效果截图，未跑十关或扩大性能验收；未修改人物骨架、蒙皮或动作幅度。用户当前打开的 UE 窗口保留，新二进制通过临时文件原子替换安装；需重启编辑器后加载。

画面复核确认选关奖励、图鉴全专精与锁定说明可读，解锁弹窗居中且大图标等比。随后只补充炮口内膛与外缘、去掉弹窗后透出的通关菜单，修墙图鉴写明本级费率与冷却。补文案时一次 C++ 换行转义错误已修正并重新编译通过；无角色或战斗数值改动。

最终编译再次通过；最终 frontend-unlock-preview 两项通过，五张 1600×1000 图片已人工查看，炮口内膛位置按实际轴向修正。解锁弹窗后层菜单已隐藏，三级散布炮管与两级描边可读。十八项维修／解锁／产出规则通过，证据归档 Docs/Validation/unlock-feedback。


## 玉米炮基础强化与迫击炮距离分圈

按用户反馈，玉米炮一级／二级／穿甲／连射伤害由 24／28／48／16 改为 30／32／52／17：基础加强 25%，后续相对加强约 14.3%／8.3%／6.25%，原射速与费用保留，使升级差距稍小但各形态仍强于前版。迫击炮四种形态统一 +25%，由 30／36／60／26 变为 37.5／45／75／32.5。

“衰减变为 50/25%，根据距离”按近中远三圈实施并在工作说明中明确：内半径三分之一全伤，中段至三分之二为半伤，最外段四分之一伤害，范围外不受伤。原统一伤害入口、护盾和爆炸抗性保持。面板及图鉴支持小数伤害，显示三圈倍率。新增资产脚本只修改这两座塔的四个伤害字段，不重置其他平衡、模型、材质、骨架或动画。

按此前用户要求只做编译及一个专用基本规则场景，检查实际弹丸、各距离边界、小数伤害、共享护盾及爆炸抗性，不扩展完整关卡或性能验收。

实施期间用户追加二级玉米田按一级提高 85%：二级和收集站从 7.5 改为 9.25，丰收仍为 12.5，费用不变。保留真实两位小数产出和拾取结算，专用基本场景一并覆盖。

用户随后要求全部玉米取整，覆盖前条精确 85% 的要求。改为二级 9（+80%，仍低于新建一株多 5）、丰收 13、收集站 9。钱包、拾取物、收成事件及漂浮数量使用 int32；等级掉落四舍五入到整数，实际伤害与生命维持浮点。保留通用数字格式函数的小数能力，避免一并隐藏伤害小数。

用户继续调整三级玉米田：两分支共同产出 13，原丰收分支改为治疗丰收，每六秒治疗一座 6.5 m 内缺血比例最低的防御塔；恢复量随后由用户从 25% 削弱为最大生命的 18%。收集站同样产出 13，收集范围从 6.5 m 扩大到 8.5 m。治疗只在战斗计时，暂停和准备冻结，复用已完成的治疗光束／十字。

整数玉米改动的一次编译修正旧夹具里遗留的 9f 字面量；同时将旧小数产出夹具改为 9／13／27 整数预期。最新含治疗分支的插件编译通过，接下来执行只修改所需字段的资产更新和单一基本场景。

用户要求所有治疗特效半透明、动态且能辨认来源和目标：改为细双层连线与三次从施法者移向目标的光点，端点跟随双方，失去任一端时停止。透明度降低，减少大光团和地面印记；受治疗者只显示身体侧面的小十字和窄环，避免覆盖脸与血条。牧师、治疗丰收共用，维修和自修继续使用同套半透明接收反馈。新增仅两张时刻截图的定向治疗画面夹具。

最终编译通过；weapon-rules 基本场景一次通过 23 项，覆盖实际弹丸、爆炸分圈边界、共享盾／抗性、小数生命、整数产出／掉落、收集站八米拾取、治疗六秒计时／暂停／准备／选单目标／范围／满血上限。未改预算来让战斗通关，未跑整关。

首次定向画面检查通过组件上限，但发现暂停动作的夹具没有执行角色首次 Tick，暴露了旧牧师不透明底盘的默认可见状态；正常运行会在 Tick 中隐藏。改为创建时即隐藏旧牧师／队长底盘，避免首次帧或暂停时闪现，继续只用新半透明环。仅重复相同两帧画面检查。

最终治疗画面再次通过并已人工复核：角色与墙体清楚可见，旧实心底盘消失，玉米田→墙及牧师→队友的细光流明确，光点在两个时刻沿来源至目标方向移动。截图与最终构建日志归档 Docs/Validation/weapon-and-crop。用户现有编辑器保留，自动进程自行退出。


## 2026-12-05：三地图波形、蜂巢双四级与简化配件

本轮保留玉米经济、原人物骨架／蒙皮／动作幅度及免费拖延种田。地图按三份路径建立，65 波改为固定分批时刻、各入口独立顺延；生命预算包括护卫一份共享盾。三列行进与墙周围有限接敌槽位替代旧双列长队，没有人群伤害倍率。

按用户最新补充设置迫击炮三级 heavy 80 与 60/35 衰减、scatter 75/50，二级 60/35；深泥 75% 减速，广域每 9 秒随机定身 3 秒，不同慢速乘算。蜂箱二级减疗 50%，三级蜂群 55%/+15% 易伤，蜂后禁疗/+30%；4 秒持续时间，强弱状态独立计时，数值各取最大。玉米治疗分支降为 10%，所有产出继续整数 5/9/13，费用 40/45/90。

用户在实施期间澄清治疗四级属于蜂巢蜂群分支，原先误放广域泥浆的草稿已移除。蜂群四级 160 玉米，底部莲花瓶架，升级送一充能，20 战斗秒补一、最多三次，自动投瓶命中治疗 36% 最大生命。Queen 四级 240，蜂后一次飞行连击 2 个不同敌人，附魔 4 个；小蜂王每 8 秒给予随机攻击塔 6 秒 +80% 攻速/+35% 伤害，并储一份 10 秒下一轮 ×3 附魔。蜂后为视觉主角，小蜂王只辅助。

内置 imagegen 生成六格状态图集、透明漩涡、两件可选配件的第一版与更贴合蜂／灌溉身份的第二版，及十张未来三级配件参考。十张未来图只保存，建模与导入等待用户；本轮仅接入用户提供的两件配件。冠翼 2684→1600 面（-40.39%），莲花架 6712→1800（-73.18%），单材质 512 颜色贴图；原始模型、哈希与 UV 层保留。莲花瓶盖从已有附件分离后加简化球身／瓶颈，合计 212 面，不增加模型名额。

Queen／Royal 蜂蜡材质保留原始 UV 和原底色明暗，分别向紫色混合 48%/80%；四级以透明紫雾和环绕光笼罩蜂箱，附魔飞行使用金紫拖尾，不加角色局部灯。UI 保留图片／图集单元比例，新增五种优先级、手动目标清除、四级分支预览及真实价格；修正长详情文本裁切。

修订记录：首次扩展验证代码存在 UE 字段名和 TObjectPtr 范围循环类型错误，编译后修正。第一个配置检查发现四个早期波因整人数向下取整超过 10% 偏差，添加一个基础单位后全部 65 波满足预算误差；也修正测试夹具把 Builder 设在占格中心的问题。人群前弧槽位最初只产生 5/7 人攻击，扩展侧向接敌弧和观察至 25 模拟秒后实际峰值 9 人，无路线穿墙、无倍率补偿。UE5.2 Interchange 忽略纹理 destination_name，改用实际 imported_object_paths；紫色材质首版假定了不存在的资产命名及不匹配的 Desaturation 输入名，读取实际源资产并改为 DotProduct 明暗后完成。以上均是 AI 生成代码经本地修订完成，没有用户手工编辑冒充首轮成功。

截至本条：最终 arm64 插件构建通过，修订规则场景 33 项通过，已实际验证蜂后普通／附魔飞行、伤害状态、共享盾、治疗充能／抛瓶命中／暂停及目标策略切换。完整十关平衡、真人节奏和压力性能没有重新验收，按用户要求交由体验。新增测试进程自行退出，玩家现有 UE 窗口与存档保留，不打包独立应用。

最终画面复核另发现 Python Rotator 的位置参数导致冠饰轴向歧义，统一改为显式 pitch/yaw/roll 参数；治疗瓶架移至底部外侧以避开原支架遮挡，紫色雾光不透明度从 .25 提至 .55（仍乘 tint alpha 与寿命衰减）。

最后两张图鉴与一次战斗画面已再次通过并人工复核，冠饰正面与原蜂箱朝向一致、安装高度相接，治疗瓶架位于底部外侧；证据统一归档 Docs/Validation/three-maps-specialties。保留既有引擎启动数学自测诊断记录，未宣称解决该引擎问题。


## 2026-12-05：蜂后闪现刺击、紫色尾针与 8/5/3/1

按用户反馈将 Queen 攻击改为短突进（0.08 秒）、接触回弹（0.10 秒）、返巢（0.16 秒）的状态机；三级单目标、四级普通两个不同目标、附魔至多四个。演员的实际尾针指向命中点，身体留在侧边；低帧率消耗完整阶段，暂停冻结，死亡候选目标跳过而不消耗首击倍率。工蜂与辅助蜂王保持原动作。

用户指定附魔四连击为 8/5/3/1。按普通毒刺 DPS 数值作瞬时伤害基数，每次接触结算递减爆发；蜂毒保持原 DPS、四秒时效和最大值刷新规则，与爆发独立，均走统一易伤／共享护盾入口。移除旧的整轮毒刺 ×3。普通攻击配置间隔与毒刺 DPS 不变，实际飞行返巢更快。面板和图鉴同步新倍率。

原创 32 面／18 顶点紫色宝石尾针，由 Blender 脚本直接生成 FBX 与可编辑 blend；单材质 UV 高度渐变，不使用额外 Meshy 模型。附魔时身体、左右翅膀、冠饰使用对应原始 UV 的紫色材质，尾针始终鲜紫；紫色连线、闪光和短烟尾复用 64 槽特效池，无新增局部光源。

首次编译暴露 UE5.2 GetStaticMesh 返回 TObjectPtr 不能用 auto* 推导，改为显式 UStaticMesh* 后通过；原代码基线保留在 Saved/Backups/pre_queen_blink。专用规则场景十项首次运行通过，覆盖四段实际伤害、普通毒刺、接触时机、暂停、快速返巢、死亡目标跳过等。只做专用基本验证与两帧外观复核，不重跑完整关卡。

首次两帧外观夹具在编辑器冷启动编译新材质时超过了手动冻结蜂后的四秒兜底寿命，导致蜂后先销毁、材质／尾针检查失败。实际攻击规则十项通过；改为仅在渲染夹具中取消对象寿命，运行时快速攻击逻辑和兜底寿命不变，再复核两帧。

最终构建通过，专用蜂后规则十项及两帧渲染五项均通过并人工复核。实际尾针对准命中点，全蜂附魔紫色和 32 面几何已检查；证据保存 Docs/Validation/queen-blink。其他全关测试留给用户。

两帧机器检查通过后，人工复核发现同一 Tick 移动并请求截图会取到移动前的已渲染帧，故仅把截图延迟 0.05 秒、保持蜂后停在实际命中姿态；生产代码和四连击规则不变，重复相同两帧复核。

用户补充要求尾针接在尾巴、皇冠遮脸形成神秘无脸杀手，改为按原蜂身边界计算后端接点并内嵌 2 cm，皇冠前移 8／下移 12 cm，原创 24 面无眼孔面甲遮住原五官。与尾针共 56 面，均不增加 Meshy 模型名额；准备重新截取实际刺击瞬间。


### 2026-12-05：黑紫色蜂后残影与固定性能预算

用户要求取消额外面具、直接用原皇冠遮脸；残影改为蜂后自身尤其是尾针的黑紫色轮廓，并尽量节省性能。原面甲实验已从运行代码、导入脚本和 Content 移走，归档保留；原皇冠放大并按蜂身脸部中心下压。原始冠饰、蜜蜂贴图与 UV 不覆盖。

新增派生蜂身轮廓代理，Blender 将原 2,300 面降到 240 面，坐标框架保持原样；尾针仍 32 面。APigstyEffects 使用全场共享的两组 ISM、18 槽循环复用，总上限 4,896 三角面，不为每道残影分配 Actor／组件／MID，不增加灯、碰撞、导航或阴影；每帧每组只提交一次渲染更新。出生时间与强度作为实例数据，在无贴图的 unlit 半透明材质中按游戏时间淡出 0.34 秒，暂停停止；全部过期后隐藏两组组件，停止闲时绘制。每段移动在进度 0.2／0.5／0.8 留下三道过去姿态，尾针透明度高于蜂身。替换原先沿整条路线排列的亮色烟点，保留细紫色连线和短促命中闪光。

新材质与代理首次导入成功（UE 日志 0 errors），C++ 首次编译通过。验收仅运行蜂后专项规则与两帧真实刺击截图，不做全关卡或压力帧率测量；结论以本次报告为准。

本轮实际基本检查：queen-blink-rules 十项通过，queen-blink-preview 七项通过，后者验证尾针尖接触、全紫附魔、原皇冠无面甲，以及两组无阴影／无碰撞 ISM 共 18 槽、最多 4,896 面。两张截图均在真实命中后获取。首轮外观复核后仅提高残影初始透明强度（蜂身 0.72、尾针 0.95），不增加绘制数量或几何；最终截图按该版本更新。未测 FPS，不据此宣称帧率达标。UE 启动保留原有 VectorRound32-FloatMax 引擎诊断，与本轮专项结果分开记录。

最终轮廓复核：UE 按运行时相同变换测得原蜂身和 240 面代理中心差小于 0.23 cm，半长差小于 0.20 cm，未出现轴向或比例失配；记录在 queen_echo_bounds.json。最终加强透明强度后的预览仍 7 / 7 通过，截图与构建日志已更新归档。


### 2026-12-05：Mac 导出与三个独立存档

按用户要求快速导出 Apple Silicon Mac 应用：旧存档 1,844 字节先备份并记录 SHA-256，副本作为首次迁移 seed 随包。槽 1 保留原进度，槽 2 新战役，槽 3 全解锁测试，主页新增等宽切换按钮，未改变背景比例。旧文件不覆盖，新槽存在时绝不回灌 seed。首次编译遇 UE5.2 FString::Printf 要求格式为固定 TCHAR 数组，已改固定格式加前缀参数；后续结果见打包与专项报告。

用户追加指出两路间空地不可建造，并明确道路不可变宽、一个草垛应封住单格路。检查发现原视觉道路为 390 cm，但网格 200 cm，另有 300 cm 路肩限制。现恢复 CellSize 宽度，移除隐藏路肩；列偏移收回 -34／0／34，未接战避让限定在单格内。只新增三地图全空格合法性与单草垛完整封路的基本检查，不做完整关卡验收。

Mac 独立导出首次实做暴露原项目缺少游戏运行目标。添加最小 PigstyPanic 主模块、Game／Editor Target；编辑器仍由原插件运行，主模块仅 Game 目标加载。UE5.2 UAT 对含空格的嵌套 UbtArgs 引号解析错误，编译兼容参数移入 Target.cs，避免路径被识别为 ready／for 等目标。首次运行版编译还暴露 ADirectionalLight::GetComponent 仅编辑器可用，改为 GetLightComponent 后强转 DirectionalLightComponent，保留原有 0.16 阴影与 8 度光源角。首次资源烘焙完成后使用迭代烘焙复用缓存。旧存档再度核验未变；三槽与道路检查分别 9 项通过。

最终 Apple Silicon Mac Development 应用构建／迭代烘焙／归档成功；独立应用 save-slots、road-grid 各 9 / 9，通过隔离 UserDir 验证，不用编辑器 DLL；额外一次实际渲染主页截图正常退出，属于外观复核（0 条规则断言，不计入 18 条）。codesign --verify --deep --strict 通过，随包迁移 seed 的 SHA-256 与未变更原存档相同。交付 Build/Mac/PigstyPanic.app 及 Build/PigstyPanic-Mac-AppleSilicon.zip。未做全关卡或压力测试。


### 2026-12-05：入口不走、人群密度与堵墙修复

用户导出试玩发现入口停住；原基本检查漏掉连续自然移动。新增 crowd-motion，旧版本实际复现普通角色在 30／60／120 FPS 起步失败、减速停滞、弯道锁死与拆墙后停住。根因为 5 cm 单帧门槛、身体中心投影进度在偏移弯道不增长、接战结束时回路条件与横向归队抑制前进。

按用户要求将步行避让半径缩至 0.78，前方单位允许短暂小穿插，保留稳定让行方向；支援不阻挡后方护卫，角色面朝路径而非瞬时避让，待机缓冲延至 0.3 秒，不改动画幅度或绑定。分离切向进度积分与渐进横向归队，完整解决上述三类卡死。

先完成编辑器专项再打包：crowd-motion 第 6 关 19／19 通过，包括六职业×三个帧率、90% 减速与定身释放、三地图所有入口首个转弯、6／18／36 人混合密度、24 人墙前围攻／不穿墙／拆墙恢复，以及真实第一波调度。三密度实际 10 秒数据与动画切换、瞬时方向翻转记在日志；加血测试墙只供观察碰撞与通行，不作为平衡证据。后续截图与包内验证单独记录。

用户复核截图发现旧的 240 度围墙槽让人物离开道路。接受纠正，未打包该状态；改为路内两列稳定侧别与按路程排列的行列，前两排接战，后排等待，投石手留在路上远程攻击。墙前角色同样沿偏移路线推进，不再用草地侧后槽。路边界采用较大的步行半径限制，接战小幅重叠只作用于人与人，不允许越出道路。新增逐帧身体边缘约束后 crowd-motion 20／20 通过：24 人墙测最多 4 人攻击，最大身体边缘距中心 99 cm（道路半宽 100 cm），拆墙后 10 秒 8 人通过；6／18／36 人场景最慢角色在 10 秒前进 719.9／611.8／600.9 cm，最大动画状态切换 1／3／7 次。原越界截图单独归档，不作为交付截图。

用户进一步澄清不希望改成双列排队限四人，允许挤在一起同时打墙，只禁止明显跑到草地，允许轻微越界并快速回路。双列方案因此撤回（未打包），改为三列紧密多排软目标和小接战碰撞半径，攻击只按实际距离，不要求精确到槽；边缘只允许 12 cm 的小幅肩部余量，保持持续回列。保留 6／18／36 人密度、24 人堵墙与拆墙测试，并将同时攻击验收提高到至少七名近战单位。投石手保留路上后排射击距离。

最终路内拥挤方案的 crowd-motion：20／20 通过；24 人测试同时攻击墙人数 9，16 秒造成 1,692 伤害（测试墙加血保持观察），身体代理边缘最大 110.99 cm，道路半宽 100 cm，仅约 11 cm 肩部越界，没有侧后方草地目标；拆墙后 10 秒 8 人通过。6／18／36 人移动数据保持通过。只有真正的攻击距离限制接战，不再有双列四人的限制。

拆墙实际渲染曾在 4.7 秒内达不到 3 人通过，发现碰撞尺度从 0.4 突增 0.78 导致拥挤人群互堵；现以每秒 0.12 渐进恢复，最终20项规则与实渲染拆墙检查均通过，规则10秒通过人数增至10。已人工复核最终近景，前方多人挤在路内攻击，拆墙后继续通行。开始打包修复版，只复用没有改动的既有 cooked 素材，后续直接在独立应用验证。

最终独立 Mac 修复版使用既有未变素材重新构建、归档与签名；packaged-crowd-motion 20 / 20、packaged-crowd-wall-preview 1 / 1。真实 Mac 截图和构建／运行日志归档 Docs/Validation/movement-fix/native，release.json 记录新二进制 SHA-256、原存档不变及三槽保留。codesign 深度严格校验通过；交付 MovementFix ZIP，并同步原 AppleSilicon ZIP 链接为修复内容。未进行完整关卡平衡或 GPU 压力验收。

### 2026-12-05：第七关连续转弯、Retina 全屏与附魔伤害

用户补充第七关左路仅三人且含护卫、杀死其中一人即恢复移动。孤立弯道与理想三人队测试首先全部通过，不能据此宣称修好；增加完整路线连续追踪后复现 18 个失败用例（包含重复的排列），明确两类原因：前一弯的避让使实际位置领先于积分路程，下一弯继续向路外目标前进而被边界拦住；支援角色永远等待已进入猪圈接敌状态、不再更新行进路程的护卫。

保留道路宽度与原动作，只在切向漂移超过 2 cm 时，按单位自身偏移路径的局部线段校正路程记录，不移动或传送 Actor；支援只跟随尚在行进的护卫。中途局部人群测试曾出现终点排队导致的五人／六人通过数误判，修订为通过测试弯 200 cm 后移出局部流量夹具；真实猪圈的全程三人测试不移除任何人。最终原生 corner-regression 14／14、crowd-motion 第 6 关 20／20。

Mac 初步仅启用 Retina 并关闭 UE 二次全屏鼠标缩放仍不充分。原生 Cocoa 几何诊断实际测出内容起点 Y=66，而 Slate 缓存 Y=0。新增 Mac 项目级桥接，按系统内容视图动态同步 Slate 起点，不写死偏移、不移动窗口、不修改已安装引擎。打包前设置 NSHighResolutionCapable=True 并重新签名。真实原生全屏／回窗口的 17 项检查通过；通过引擎鼠标入口投递中心点击并观察页面和暂停状态。exclusive 全屏尝试未完成，不计验收；GUI 自动化读取曾超时，未据此作界面结论。

用户将四级蜂后附魔额外命中先调整为 25／15／10／5，随后确定为 30／20／15／8 倍毒伤 DPS。最终更新闪刺伤害、HUD、附魔就绪提示与图鉴；普通持续毒伤不乘这些倍率。专项 10／10，通过同一伤害入口保留护盾、易伤与暂停规则。未新增贴图、模型或灯光。

本轮实现需要修订，并非首次尝试全部成功：夹具编译中的 TObjectPtr 推断和 UE5.2 GameUserSettings 头文件路径按编译反馈修正；完整路线及 Cocoa 几何诊断补齐了原先测试覆盖不足。原生最终四个场景合计 61 项通过，codesign 深度严格校验通过，隔离测试未更改原存档。十关逐波压力设计写入 CAMPAIGN.md 待确认段落，没有修改实际波形和塔经济；全战役体验继续交给用户。

### 2026-12-05：蜂后削弱、即时毒伤、可见储能与南瓜核弹

按最后确认的数值实施：四级 Royal 持续毒伤 22→15.4 DPS，附魔额外四击从旧 30／20／15／8 倍基础独立削弱 40%，结果为 396／264／198／105.6（易伤、狂暴、共享盾前）。三级／四级 Queen 发射间隔分别为 2.1／1.3 秒。普通工蜂到达目标后即时结算一次自身每秒毒伤，三级／四级蜂后分别三／四次；附魔额外伤害与即时毒伤合并进入一次统一伤害结算。重复毒刺刷新四秒而不相加 DPS；界面同步数值。工蜂过去出巢即上毒的旧逻辑改为真正接触后触发，headless 与渲染逻辑一致。

治疗蜂巢以三只原 212 面莲花药瓶表现真实充能；空罐共用透明灰色，满罐用明显绿色，数量变化轻微脉冲，投瓶从消耗的那一罐发出，返还同步恢复绿色。强化半透明的指向连线、飞行尾迹、十字与双圈，不增加灯光或特效池容量。36% 治疗、20 秒一充能及升级立即一次保持不变。

重弹三级可花 280 玉米进化：每发 25% 核弹，原重弹 80／6 秒保留。核弹飞行 1.6 秒、落地引信 2.5 秒；7 m 内三等距带按 480／240／120 向外结算，各间隔 0.35 秒，每枚每名敌人最多受击一次。统一爆炸入口承接护盾、抗性与易伤，发射时快照狂暴，无友伤，暂停冻结。用户提供的 Radioactive Pumpkin Bomb 从 2312 降到 1800 三角面，UV 和边界保留；辐射标志正面烘焙为 +X，装填／飞行／落地复用并向摄像头展示。原 albedo 未改；新增 256 像素裂痕遮罩和材质颜色门控，仅橙色外壳出现脉冲荧光。实际模型来源是用户 ZIP；imagegen 参考图及原提示词另存 SourceArt/Accessories/17_nuclear_pumpkin。

不是首次全部成功：C++ TObjectPtr 自动推断、重复局部变量按编译反馈修正；治疗测试初始建造点踩格导致失败，修正为站在格外后通过。UE5.2 材质参数需要 set_editor_property，首次直接赋值失败后改用该接口。最初烟雾平面在实际截图里过淡、轮廓弱，改为一份 348 面顶点色蘑菇云，单组件、单透明材质；从俯视角调整云柱高度与四瓣云顶，配件移到炮架前侧，近景核对标志。迭代没有修改道路、骨骼或镜头主视角。后续最终原生检查与打包指纹记入 Docs/Validation/queen-nuclear-update。

本轮只验收新功能与实际素材，所有规则夹具使用隔离存档和额外测试资金；不将夹具通过当作真实预算通关或性能测量。逐关前／中／后期压力仍为待确认设计，没有修改出生表。

首次增量烘焙包的 28 项 NullRHI 规则检查通过，但实际 Metal 启动发现 WorldGridMaterial 缺少一个着色器资源，不能交付。保留失败日志后完整重新烘焙，随后实际应用两项渲染场景共 7 项、三项规则共 28 项通过。打包脚本新增 --full-cook，并将包内启动检查从 NullRHI 改为实际 Metal 离屏启动，避免此类问题被无渲染检查漏过。最终仅移动核爆截图夹具的镜头目标，以免 HUD 遮住云顶，复用已完整烘焙的素材；最后再核验同一交付包。没有修改玩家镜头或波形。

最终交付二进制的五个基本场景共 35 项通过，实际核爆／储能截图已人工复核；深度严格签名校验通过，ZIP 二进制与被测应用相同，原 1844 字节存档及随包 seed 指纹一致。完整证据与验收边界在 Docs/Validation/queen-nuclear-update/release.json 和 README.md。输出 QueenNuclearUpdate ZIP 并同步通用 AppleSilicon ZIP，历史修复包不覆盖。

### 2026-12-05：迫击炮全面增强、蜂后固定两次毒伤与专属音效

用户要求迫击炮全面提高，尤其四级普通炮弹。本次一级 37.5→50、二级 45→60、三级重弹 80→100、三级散布 32.5→45、四级普通重弹 80→150，核弹 480→600，中／外圈相应变为 300／150。射速、范围、衰减、费用和出生表保留。只同步迫击炮伤害资产字段，不重新生成战役。

用户随后要求蜂后每次命中固定两次即时毒伤，与等级无关；普通工蜂仍一次。四连附魔额外伤害按用户最后说的 45% 幅度，在上一版再降低 45%，即 217.8／145.2／108.9／58.08（修正前）。持续 DPS 及不叠加规则不变，HUD、图鉴与实际命中同步。

蘑菇云改为体素合并、减至 680 三角面的单表面，避免多个半透明球交叠造成的深色圈；接收原有环境光塑形，不添灯，较高浓度保持一秒后淡出。裂痕加粗以保留远景 mip 可见度，橙色壳体增加亮灭闪光，落地由游戏时间驱动并临近爆炸加快；原辐射符号不染色。初次复核发现暗帧的底层自发光也过强，进一步降低常态能量，保留高亮闪光。带音效的编辑器预览又暴露贴图编译卡顿使测试用弹丸六秒寿命提前耗尽；将只供手动逐帧预览的弹丸／弹头寿命关闭，实战寿命与游戏计时不变。失败预览日志保留在 mortar-queen-audio/iteration，不计为通过。

原创程序音频新增 nuclear_blast（3.2 秒，重低频冲击、谐波和低通噪声余震）、queen_dash（0.095 秒高频破风）、queen_sting（0.155 秒锐利命中）。48 kHz 单声道、源 PCM 峰值 0.84；仅音频结构与无削顶的技术检查，不冒充主观听感验收。音效分别限制 3／4／6 声部并对旧声部轻度衰减；核弹在爆炸时触发，蜂后在每次突进／实际命中时触发，返巢不播放攻击声。普通炮弹不改用核爆音效。没有外部音频采样或新图片生成。

用户明确改为直接替换原 app，不再生成 ZIP。检测到用户运行 Build/PigstyPanic.app，最终在基本验收后替换此位置；保留原 app 备份和三槽存档，不强行结束用户正在进行的游戏。最终证据见 Docs/Validation/mortar-queen-audio。

实施中用户再次调整蜂后：三级 15→10.5、四级 15.4→10.78 DPS，四级攻击间隔 1.3→1.95 秒。按已向用户说明的解释，第二名及后续目标总伤害衰减 50%：持续毒由四秒变两秒、即时两次变一次，DPS 不重复减半，附魔额外伤害也减半。首个实际命中的目标才算首击，跳过死亡目标不消耗首击。附魔额外伤害与这次 DPS 削弱继续独立，四段额外值为 217.8／72.6／54.45／29.04。面板、图鉴、资产与规则检查一起更新。

最新毒伤值 22×0.49 在浮点存储中为 10.780000686，与十进制字面量相差约百万分之一，首次严格默认容差造成三个检查失败，但实际伤害与时长检查通过；改为明确 0.0001 的数值容差，不调整玩法来迁就断言。失败记录保留 iteration/float-tolerance-*。

用户最终将三级／四级出击间隔确定为 3／2.2 秒，另要求突刺更易看清。每段冲刺 .08→.12 秒、命中停留 .10→.14 秒、返巢 .16→.20 秒；普通两目标约 .72 秒，附魔四目标约 1.24 秒。更新手动动画检查的采样时刻，首击仍只在真正接触时触发。

放慢连刺后规则检查暴露段落浮点边界：float32 的接触时间累计为 0.1399999857，原 T<1 提前跳出并丢弃约 0.13 秒剩余帧时间，使第四次命中延后。加入 0.00001 秒完成容差，保留剩余帧时间与完整动作幅度，并输出四目标实际命中诊断。另修复核弹清完最后一波时云团被立即清理：已爆炸云团继续淡出，未爆弹仍立即移除，波间停止所有剩余伤害。

最终独立应用四个场景共 41 项通过（13 核弹规则、14 蜂后规则、7 核弹渲染／音效、7 蜂后渲染／音效）。已逐文件比对被测包与直接替换后的 Build/PigstyPanic.app，一致；原 app 备份到 Build/PreviousApps/PigstyPanic-before-combat-update-20261205-111059.app，深度严格签名校验通过，原 1844 字节存档与种子指纹保留，未新建 ZIP、未结束用户旧进程。release.json 保存完整指纹与最终数值。

### 2026-12-05：落实十关前／中／后期压力方案

用户授权把此前待确认的关卡设计写入实际游戏。用 SourceArt/Data/campaign_pressure.json 独立描述 65 波的主攻入口、批次、人数、间隔与角色模板，脚本生成 C++ 配方。编队包括基础队、跑者侧袭、护卫、队长、牧师、破墙投石、完整护送和三段终局；不按玩家资金或塔数加怪，不通过削弱满级塔解决滚雪球。保留原有三地图与单格道路、开局玉米、波末奖励、所有武器数值、模型和动作绑定及解锁。

第 4／5／8 关第三波、第 10 关第四波短缓冲，下一波超过缓冲前峰值；第 9 关持续递增。第三入口试探不再把原两路主队删成基础小队。按猪圈前 20 m 参考点、不同路线长度和编队行军速度安排部署时间；果园固定短路探路小队填补长路行军空窗。HUD 准备阶段给主攻入口、主队角色和组数，战斗中给下一批入口／角色／部署倒计时，完整战术作悬浮说明。

C++ 编译与资产导入首次成功；首次配置检查发现第 3 关第三波威胁提升只有约 5%，没有达到所需转折，增加一名随行农夫后通过。同时修整第 5 关换侧后的压力下降和第 6 关牧师首次编队。原首关真实预算自动基线与第 7 关真实第三波调度先通过，最终包重新检查。渲染预览使用真实调度与移动逻辑快进，而非手摆敌人；高生命测试墙仅用于观察，不算平衡通关。为避免重复计数，预览截图等待帧与断言分开。

最终独立 app：pressure-rules 14 项、pressure-flow 5 项、pressure-preview 5 项、首关预算基线 3 项，共 27 项。第 7 关第三波两个外路实际接战约 36.4／37.4 秒，测试墙峰值 9 名攻击者；首关真实预算五波、猪圈 400／400、剩余 73 玉米。没有宣称十关真人通关、多阵容可行或 FPS 压力测试完成。证据见 Docs/Validation/campaign-pressure，继续直接替换原 app 并保留旧 app 和存档，不生成 ZIP。

十关更新已完成直接替换：Build/PigstyPanic.app；旧应用备份 Build/PreviousApps/PigstyPanic-before-campaign-pressure-20261205-115452.app。27 项最终包检查通过，逐文件与被测 bundle 一致，签名和原存档／迁移 seed 校验通过；同步编辑器模块成功，没有生成新 ZIP。

### 2026-12-05：破坏者与铁皮稻草人建模立绘

用户确认新增敌人与防御塔的设计方向，要求先出两张立绘，破坏者沿用此前美术风格。使用内置 imagegen，以现有投石手及泥浆塔分别作为风格参考，每个资产独立生成，首次输出均保留。破坏者为明确成年、短颈紧凑比例的 low poly 工匠，灰蓝短发、护目镜、橙围裙和双火罐；稻草人为草帽、木柱和两面铰接大锅盖，强调保护职责和简单轮廓。两张均为白底完整单体，无拼版，原始尺寸与比例保留。

项目交付 SourceArt/Meshy/18_saboteur 与 19_tin_scarecrow，各有 main.png、完整实际 prompt.txt、来源和建模建议。目视检查完整边界、两只手脚／两面锅盖、低模风格与背景；字节校验确保拷贝未改图。此轮仅生成参考图，没有修改运行逻辑、正式模型、应用或存档，不进行游戏回归测试。

### 2026-12-05：破坏者两种服装方案

用户要求同时制作此前提出的两种方向，成熟版另加乳环。内置 imagegen 分别制作：原 Q 版外观的黑色皮短裤版本，以及独立生成、脸型与头身比明确成熟的成年男性皮质简装版本；两版均含三只火罐。第一版引用原立绘，第二版使用独立文字提示生成。首次输出均保留，目视核对完整人物、三只火罐、服装与成熟版配饰，保存完整实际提示词、生成元数据及未改比例的原始图片。路径为 SourceArt/Meshy/18_saboteur/variants，未覆盖初版，未替换模型、应用或存档。

### 2026-12-05：成熟脸版本比例修订

用户指出成熟版不应改变整体头身比例，要求与原 Q 版一致，并缩小前片。第一轮内置 imagegen 输出保留成熟脸与配饰，前片缩小，比例改为紧凑卡通；目视发现仍偏大头短腿，继续统一比例时图像工具在 output 阶段以 sexual 分类拦截。未绕过或重试拦截；将已成功输出保存为 04_mature_compact/main.png 预览，并明确记录比例未完全对齐、精修未完成。两个实际提示词和生成／失败元数据均保留，未修改运行内容。

### 2026-12-05：修正比例、肤色与颈宽基准

用户反馈上一版头身比、肤色不一致且颈部过粗。向用户说明以原皮短裤图完成安全替代基准后，直接用该图进行面部局部修改，保留暖桃色皮肤、原身体尺度与细短颈部，增加成年面部特征与轻微胡茬。内置 imagegen 首次输出通过，目视对照后保存至 05_work_mature_baseline，原尺寸与提示词留存。用户追加希望囊袋鼓起；该项及原内衣版本精修仍未完成，没有重试此前被拦截的服装编辑。此轮不修改游戏模型或运行内容。

### 2026-12-05：稻草人可爱与体积感修订

用户要求稻草人更可爱、体积感更强。以内置 imagegen 编辑原塔参考，把细木柱躯干改为圆鼓草包、头部改圆，补微笑与腮红、加厚帽檐和两面凸锅盖，保留金黄草色、木底座、青色护盾标记和简洁低模块面。首次输出保留，目视核对完整单体、两面锅盖、头身和帽檐厚度及白底，字节校验拷贝未改变尺寸比例。输出 SourceArt/Meshy/19_tin_scarecrow/cute_volume_v2.png，提示词和元数据同目录；不覆盖初版或修改运行内容。

### 2026-12-05：破坏者 Meshy 模型接收、胸部修复与红晕

用户提供 Goggleclad Fire Adventurer 模型，要求修复胸部不均匀肤色，随后要求受热／运动血色与汗珠。原包单网格 6,264 面，无骨骼，保留原文件及 ZIP 哈希。无光照模型预览确认底色内有方形黄斑；内置 imagegen 首次生成的修复源可用，实际提示词和原始 AI 输出留存。为保护 UV，使用 Blender 原生 UV 平面材质与合成器，仅覆盖限定区域；光照预览发现法线和粗糙度也含补丁边缘，一并局部修复。

处理脚本经过修订：适配 Blender 4.5 的 BoxMask Size 输入，防止误把节点 UI 宽度当遮罩宽度；修正 GLB 颜色导出选项及 FBX 顶点颜色层；UE VertexColor 输出连接由默认端口接入。最初两颗极简汗珠增加 48 面，用户认为不清楚后要求去掉，最终完全移除，仅加强脸颊和耳部柔和红晕，并简化材质图。一次额外 BVH 定位探针崩溃，未作为验收依据；不影响最终文件的像素、UV、导入和预览检查。

最终保留原身体顶点、UV、6,264 面及一个材质，红晕使用 GameColor 顶点色。基础检查三张 2048 贴图在修复范围外逐像素一致；FBX／GLB／Blender 与 UE 静态素材导入核对，未进行新敌人骨骼绑定、战斗逻辑、全关测试或应用打包。输出与来源在 SourceArt/Derived/18_saboteur，检查记录归档到 Docs/Validation/saboteur-materials。


## 2026-12-05 — Fifteen-stage elite and boss implementation

Implemented actual-healing-driven priest seals, one revival per soul, weakness, finite guard cover with siege spending, market rallies, oil/ignition and mud washing. Existing six character bindings were numerically verified unchanged. New supplied Crouch_Charge_and_Throw and mage_soell_cast motions were baked onto the existing 72-bone target skeletons with original motion amplitude; horizontal root travel only was removed. Source hashes are in SourceArt/AnimationSource/skill_sources.json. No new generated character models were required.

Initial core rules passed 23 checks; expanded rules including actual healing and version-two save migration passed 26. The initial importer assertion compared struct display strings containing memory addresses; it was corrected to compare actual numeric transforms. Subsequent roster comparison passed. First fixed-budget firing-line checks showed that uniform life scaling was unnecessary; after user feedback, strength was separated by role: blacksmith life/shared pool, priest seal durability, farmer rallies and saboteur oil/douse accumulation. Final package checks are recorded in Docs/Validation/elite-bosses.

The original million-health-wall/sty fixture was explicitly reclassified as a damage/visual diagnostic, not a playable balance test. Replaced it with a 3,800-corn local encounter: legally purchased upgrades, normal building health and 400 sty HP, full-health elite escorts, no manual repairs, no seeded priest seals. This still excludes economy development and stops on boss body death, not full escort cleanup. Initial all-boss targeting lost to escort leakage against Heavy. Final A changes only targeting; final B also changes its corn launchers to the same-price armor branch. Saved earlier runs separately so the failed controls remain reviewable.

Final split-target A costs 3,795 and defeats farmer/Heavy/priest/saboteur at 34.4/128.1/35.1/37.0 seconds. Farmer leaves only 40 sty HP, so this is not evidence of a safe full-wave win. B costs 3,735, loses its sty to farmer at 35.2 seconds with 5,309 boss HP remaining, then independently defeats Heavy/priest/saboteur at 161.9/45.0/49.2 seconds with 400 sty HP. Both builds interrupt Heavy's siege by breaking its finite shared shield. These are one run per setup, not statistical balance estimates.

Priest is countered before charge in both final builds: actual healing peaks 286/440 against the 600 threshold. A separate transient antiheal-disabled diagnostic, with all A towers targeting boss and no artificial seals, charges naturally at 26.63s, loses layers at 32.07 and 37.63s, then dies at 38.70s with three layers remaining. Revival charge peaks 158/600; no actual revival or complete-break weakness occurred in that encounter. Those transitions pass isolated rules, but the natural combat lifecycle remains unverified and needs encounter/charge tuning. Do not present rule assertions or seeded visual screenshots as natural revival evidence. Measured curves, per-second samples and per-frame events are in elite-bosses/split-target-review.

Expanded elite-rules now passes 28 checks including oil burn/wash, pause, same-soul revival exclusions, zero shield healing and version-two progress migration. One short rendered preview checks presentation only and uses deliberately immortal structures/seeded seals. No claim of full fifteen-stage playthrough, full-screen input validation, or performance acceptance is made.

Final full cook and native Metal startup succeeded. The packaged app independently passes all 28 elite-rules checks. Replaced Build/PigstyPanic.app directly after matching all 454 bundle entries against the tested Build/Mac app and verifying deep strict signing. Previous app is under Build/PreviousApps/PigstyPanic-before-elite-bosses-20261205-173923.app. Both discovered persistent save files, the legacy project save and migration seed retain their original hashes. No distribution ZIP was generated. Final release metadata is Docs/Validation/elite-bosses/release.json.

### 2026-12-05 — Make the priest's natural combat cycle observable

User requested earlier priest shields, a lower revival threshold and more life, followed by normal A/B tower testing. Boss priest HP changed from 20,000 to 48,000; actual-healing seal threshold from 600 to 120. Initial revival threshold 90 produced a full natural cycle in B, but A's two-second casts repeatedly met the next layer-break interrupt before completion. That unsuccessful control is retained in Docs/Validation/priest-cycle/iteration1. Final revival threshold is 60; shield durability remains five times 200, full-break weakness eight seconds, revive windup two seconds, and breaking any full layer still cancels revival. Elite ranks three/four, other enemy stats, tower stats/layout/costs/priorities, full antiheal, shared shields and healing amounts are unchanged.

Added priest-balance as a priest-only run of the existing paid normal-health local encounter, with explicit checks for natural shield activation, a completed revival, all five layers breaking, survival through eight-second weakness and return to charge. No precharged shields, disabled antiheal, immortal structures or manually forced corpse deaths are used. Exact event snapshots now include boss HP, layers, seal durability and actual healing; revive cancellations are recorded. Centralized boss thresholds feed gameplay, codex and UI meters consistently.

Final editor-runtime A: first seal 8.50s, first completed revival 19.60s, first full-break weakness 37.93s, recovery 45.93s, next seal 53.23s, death 106.90s; three seal cycles, six distinct revived souls, two weakness cycles. B: seal 14.47s, revival 20.80s, weakness 99.50s, recovery 107.50s, next seal 123.70s, death 200.95s; two seal cycles, sixteen distinct revived souls, one weakness cycle. Sty remains 400 in both. The report script asserts all serialized tower stats, placements, costs and targeting match the previous normal A/B baseline. Scope remains a fixed-budget local encounter ending at boss body death, not a whole-level or economy balance claim. Curves and raw events are generated from JSON by Scripts/report_priest_cycle.py.

Independent packaged verification passed 29 core rules plus six normal-encounter lifecycle checks for each original A/B loadout. Final published curves use packaged traces, not editor traces: A reproduced the values above; B first shield/revival 14.47/20.80s, full break 99.13s, recovery 107.13s, next shield 109.57s, defeat 200.95s; eleven distinct revived souls and two weakness entries. Both normal loadouts naturally completed shield -> actual revival -> complete shield break -> eight-second weakness -> recovery -> re-shield with all antiheal enabled. No extra character HP or tower changes were made after the 48,000 / 120 / 60 candidate.

Replaced Build/PigstyPanic.app after verifying all 454 bundle entries match the independently tested Build/Mac app, strict deep code signing and native Metal startup. Previous app is Build/PreviousApps/PigstyPanic-before-priest-cycle-20261205-175803.app. All four pre-change save/seed hashes remain unchanged; no ZIP created. Final traces, CSVs, curves, test reports, build/package logs and release metadata are under Docs/Validation/priest-cycle/final. Editor traces and the unsuccessful 90-threshold iteration remain separately archived; no statistical or full-campaign acceptance is claimed.

### 2026-12-05 — Actual priest-state screenshots

User requested real images to assess holy seal bars, revival targets and full-break weakness. Added a render-only priest-visuals capture path to the existing normal A encounter; tower stats, layout, investment and priorities are asserted identical to the previous measured A. No preset seals, forced corpse deaths, disabled antiheal or immortal structures. Only the camera and normal selection are set for framing. Gameplay and UI presentation were not changed; the installed app remains the prior verified release.

One native Metal editor game run naturally captured five layers (985 durability), a two-second revival cast targeting a rank-three priest, and zero layers with 7.6 seconds of weakness. The same run completed one actual revival before weakness. Three untouched 1600x1000 PNGs, event/capture snapshots, run report and SHA256 manifest are archived in Docs/Validation/priest-cycle/screenshots. A normal rendered variable-frame run is not timing-equivalent to the earlier fixed-step balance traces; screenshot timing is not presented as a replacement balance result. Review finds the gold segmented bar and REVIVE/WEAK text distinguish states, but the shield bar is small, the source-target line is thin amid gold combat effects, and weakness relies mainly on UI rather than a distinctive body pose. No images were generated or retouched, and the capture instance exited.

### 2026-12-05 — Distinct priest-state presentation and single-layer shield display

User authorized stronger but unobtrusive UI/VFX and requested only basic verification. Added PigstyPriestPresentation native vector drawing: square shield, revival arrow and cracked seal marks; a larger overhead meter and an expanded compact boss card; gold holy shields, mint revival and blue weakness. Revival now shows a dark-backed target plaque, hollow target brackets, a curved outlined semi-transparent source link, moving pulses and a direction arrow. Weakness shows orbiting blue shards above the head, broken ground arcs and a countdown, while details explicitly show zero movement and disabled healing/revival. Pooled low-opacity effects stay near the feet; no new bitmap assets, lights, animation clips or skeletal edits.

During work the user changed the shield display to one current-layer durability bar plus remaining/total layers (e.g. 186/200 and 5/5). Both overhead and boss cards now use the same active-layer arithmetic as the existing mechanic details; emptying a layer immediately switches to the next full layer and decrements the count. Revival still shows the gold current-layer meter alongside its mint cast state. Actual holy durability, resistance, healing/revival thresholds, timers, tower stats and priorities remain unchanged.

First compilation required correcting the UE5.2 MakeLines argument order; the single-layer revision also required a literal FString::Printf format. Actual screenshot review caught a separate clipped-range-ring chord and a revival plaque overlapping an ally's lower leg: fixed the arc clipping and moved the plaque below/aside the target. The priest's filled crown disk was also replaced with three small gold geometric accents to expose the face. The first reviewed visual iteration is preserved separately.

Final native Mac package passes 29 core rules and the short normal-A state capture (two fixture/capture checks). The rendered run naturally captures five remaining layers at 986 total durability (186 current layer), an active revival at four layers and 646 total (46 current), and full-break weakness at zero; it also completes an actual revival. Tower rows exactly match the earlier A baseline, with antiheal enabled. Final untouched 1600x1000 PNGs and capture trace, reports, hashes and release metadata are in Docs/Validation/priest-presentation/final. Basic screenshot inspection confirms the single-layer counter, distinct colors/shapes, face visibility, absence of the range-ring diagonal and removal of revival marks in weakness. No full-campaign or FPS acceptance is claimed.

Build/PigstyPanic.app was replaced directly with the tested app after comparing all 454 bundle entries and strict deep signature verification. Previous app: Build/PreviousApps/PigstyPanic-before-priest-presentation-20261205-192644.app. All four original persistent-save/legacy/seed hashes remain unchanged; no ZIP was created. Editor module is synchronized separately to the same final source.

## 2026-12-05 — Guardian, ranged passage and Hive support

Implemented the seventh defense using the supplied Sunny Shield Guardian model, reduced from 4,778 to 2,800 triangles with UVs retained. Its square transparent card icon is an orthographic model render, not a new imagegen output. Old six tower mesh bindings and numeric transforms were compared unchanged. Level seven unlocks the tower, level eight its two specialties; both branches evolve to level four. Existing completed saves receive a one-time unlock notice without replacing their progress or changing the save version.

Taunts affect only enemies at or below the tower level and spend 8 durability per affected human. Blocking spends max(12, half incoming damage); reflection costs another 50%. The final action resolves even if payment destroys the guardian. Level-four mirror heals itself by 30% max HP only when the returned projectile actually hits and the guardian is still alive. This self-heal is independent of allied healing reduction. The final user revision is 50% received allied healing for level-four range only, 25% for every other guardian. Both real fire-can and stone paths use a single interception attempt, with original victims and oil ignition protected when intercepted.

All Bosses, fire throwers and slingers yield crowd space rather than blocking later humans. Wall packing, sty slots, entry clearance and reinforcement placement use the same rule; existing one-cell road clamping is retained. Taunted melee units continue along the road rather than moving out to a tower. Ordinary throwers now accumulate mud exposure and are temporarily prevented from throwing after being doused; stronger ranks retain higher thresholds. Mud jet, wash/douse labels and the selected extended range make its fire counter visible.

Healing Hive range increases to 12m. Bottles heal the primary target for 36% of its own maximum, and neighbors within 3.5m for 18% of each neighbor's maximum. All Hive healing adds half its nominal instant amount as non-stacking regeneration over 18 seconds, subject to the same target healing factor. Bottle impact cleanses existing burn once; later burn is not removed by regeneration. Directed healing effects and splash/cleanse pulses reuse fixed pools and translucent materials.

Initial C++ compilation needed a shadowed local rename and explicit TObjectPtr conversion in a test loop. First Python import hit a read-only texture property and was corrected to set_editor_property. The first targeted run caught the old six-type construction guard and prompted a real placement fix. Screenshot review caught the missing raster-icon allowlist entry; fixed that, shortened the context text and kept fourth-tier catalog selection stable when switching guardian branches. These were revisions rather than first-attempt successes. Initial editor rules pass 22 new support checks plus the existing 29 elite checks; rendered demonstration is a staged support fixture, not evidence of campaign balance. Original save/seed hashes were checked unchanged. Final native release evidence is recorded separately below after packaging.

The first fully cooked package exposed another integration defect during its real Metal startup check: a qualified existing progress profile opened the new guardian unlock reward, but that modal still indexed a six-entry icon array. Startup failed before release replacement. Added the seventh entry and compile-time roster-size assertions for the build, catalog and unlock icon tables. Expanded the focused rules to actually construct both guardian blueprint and specialty reward popups. Preserved the failed package startup log; did not replace the working root app with that build.

Final native app passed 25 guardian/support checks, 29 existing elite checks, the real Metal startup check and a short rendered support preview (3 fixture/capture checks). The untouched PNG visibly confirms the seventh raster icon, shortened guardian details, taunted humans, a doused fire thrower countdown and regenerating buildings. The support scene has staged injuries and upgrades; it is not a campaign or economy balance result. No complete-campaign, stress/FPS or broad playthrough claim is made; those remain user experience tests.

Directly replaced Build/PigstyPanic.app after checking all 454 bundle file/symlink entries against the tested bundle and strict deep signature verification. Previous root app is Build/PreviousApps/PigstyPanic-before-guardian-support-20261205-213406.app. All four original persistent-save/legacy/seed hashes remain unchanged, and no ZIP was created. Final reports, image, geometry/import evidence and release metadata are in Docs/Validation/guardian-support/final; failed startup and first reviewed image remain separately archived. Editor binaries match the final source.

## 2026-12-05 — Actual fire-can protection correction

User reported no visible interception of fire cans, a mismatched icon and overflowing bottom cards. Initial investigation incorrectly broadened the discussion to melee. User clarified protection is for ranged projectiles only; no melee damage path was changed. The concrete spatial defect was level-one 6m and level-two 7m displayed circles with only 3.5m interception, including no second-tier cover improvement. Unified cover with the displayed circle: 6/7m, level-three range/mirror 8.5/7m, level-four range/mirror 10/8m. Coverage now depends only on the attacked ally's location, independently of projectile flight position. A successful block marks the actual target and draws a short pooled link from guardian to target.

User revised cooldown values during implementation; final successful-block cooldowns are exactly 2/1.2/0.8/0 seconds by level, both branches. Chance and durability costs are retained, and the new cooldown and blocked-projectile count are visible in details. Allied healing remains 50% for level-four range, 25% for other guardians. Outer card sizes now include button padding within the fixed width; a geometry check verifies all seven real click rectangles fit inside the toolbar without overlap. New transparent icon uses built-in imagegen with the existing Hive icon's faceted illustrated style; original size, alpha, references and exact prompt are preserved in SourceArt/UI.

Added a live-fire diagnostic with an unchanged ordinary thrower on the actual road, a legally placed level-two guardian, and a normally purchased 420HP mortar kept from attacking to isolate interception. The victim is 632.456cm away, outside level-one but inside level-two protection. No interception probability is forced. First editor run: 8 actual throws, 8 rolls, 4 blocks. Every blocked shot leaves ally HP unchanged and adds no burn, while guardian pays 12HP. The other shots damage and burn normally. CSV includes each launch/impact, HP, burn and cooldown; this is a protection diagnostic, not a campaign balance test. Additional support rules pass 27 checks, including the serialized range/cooldown matrix.

First new test compilation needed explicit UButton* conversion for a TObjectPtr array. Screenshot review found its HUD values were from the frame before the intercepted shot, so capture now waits for the next UI update. Initial PNG reimport failed to save a partially loaded package despite the script reaching its final log; fixed by loading the old asset first, using TextureFactory with PNG Interchange disabled, and asserting save success plus the actual source filename. The new icon then saved correctly. Native release evidence follows after packaging.

User then requested a thrown ghost shield instead of the beam. Removed the protection link and created an original pan-lid proxy (final 130 triangles, no new Meshy model). One translucent pooled mesh follows a short arc from the guardian toward the victim, flips for a reflection, then fades with three existing pooled motes. Incoming cans and stones now continue to the interception point before being destroyed or returned; reflections originate from the actual hit location rather than teleporting to the guardian. Their original one-roll decision, durability costs, cooldowns and successful-return healing are preserved. The reflection rule fixture was updated to wait for the additional physical return leg and passes.

The material importer initially required editor-property setters for parameter names. First cold screenshot skipped the short effect while compiling its shader; moved asset loading to the effect pool's initial setup and bounded the ghost's visual timestep during a hitch. The next image exposed excessive white opacity from the proxy's back cap; removed that cap and applied vertex-weighted emission to retain the blue rim and central knob. First reviews remain under ghost-first-review. No character skeletal animation or melee damage path was modified.

Final native build passes 27 support rules plus the actual eight-throw diagnostic (7 assertions): 8 real fire cans, 8 rolls, 4 blocks at 6.32456m, unchanged 45% level-two probability. Every successful interception preserves the ally's life, adds no burn and spends 12 guardian HP. A native Metal run passes 5 visual/fixture checks, saves both launch and impact PNGs, and confirms the new illustrated seventh icon, cooldown/blocked counter, ghost shield without the beam and seven contained click rectangles. Earlier 1280x800 layout checks also pass; subsequent changes are limited to visual assets and interception timing. These are targeted protection checks, not campaign/FPS acceptance.

Replaced Build/PigstyPanic.app directly with the tested bundle, verified all 454 file/symlink entries and strict deep signature, and confirmed all four current user-save/legacy/seed hashes unchanged. Previous app: Build/PreviousApps/PigstyPanic-before-guardian-fire-fix-20261205-235713.app. No ZIP generated. Final reports, eight-shot CSV, 130-triangle geometry/import report, exact icon prompt and two native PNGs are in Docs/Validation/guardian-fire-fix/final. Editor binaries are synchronized to the same source.


## 2026-12-06 — Shared boss portals, reactive blessings and Emperor hive

Implemented the accepted threat/support revision without changing existing mesh bindings, skinning, character animations or environment lighting. Scarecrow interception is now 60/80/100/100 percent with the agreed 2/1.2/0.8/0 second cooldowns. Fire saboteurs approach to 5.5/6/6.5 m, enter an extra half-meter before throwing, then advance 1.5/1 m; their movement and impact/burn threat increased. Fourth elites have six times base life (previously 2.2), increased damage, and stronger finite guard pools. Boss life remains separate.

Priest bosses now earn five 120-hit seals. Batch revival reserves up to three souls, casts in 1.4 s, restores 75 percent life and grants three seconds of half damage, with no extra loot or repeat resurrection. The ultimate grants twelve nonstacking Divine Blessings; nearby allies consume one on a life-damaging hit for an immediate actual heal, resolved before depletion so a lethal hit can be rescued. Healing reduction applies; the target lock is 0.8 s, healing is capped at 900, and weakness suppresses triggers. Every boss shares a clearly sourced, 2.5-second telegraphed abyss portal behind its own route position; staggered stronger escorts use a shared live/pending/revival cap. Interrupting a portal cancels pending arrivals without killing living minions. Initial paid-dropping elite escorts were added to boss formations. Enemy summons keep up with their owner without going backwards or bypassing a live wall.

Hive healing reduction is capped at 75 percent with lower earlier tiers. The fifth Queen costs 600 after Royal Queen, targets within 18 m, uses a 1.8 s base interval and unchanged dash/flight timing, and applies 40 percent vulnerability using strongest-source rules. Its king supports one attacker every three seconds for six seconds (+120 percent attack rate, +35 percent damage), prefers unbuffed towers, and enchants the next sortie. Four enchanted stabs add a vertical finish centered on the first target: first-contact base damage, one 25-percent sixfold critical roll, a 3 m area falling to half damage at the boundary, and no extra venom instance or critical-multiplied poison ticks. The generated ground fracture is cosmetic and fades; one shared two-triangle sprite replaced eighteen segment meshes.

User rejected the first procedural scratch texture and generic crown concept. Accepted second built-in-imagegen concept preserves the original insect crown, paired veined wings, honeycomb band and antennae. Implemented it by retaining the original hive, applying a newly generated sparse fissure texture with object-space projection, seating the large original crown directly on the top and floating a smaller copy ten centimeters above with three-centimeter motion. Cone roots use actual mesh bounds and are buried inside the hive. One original forty-triangle OBJ socket provides sixteen reused honeycomb details. No additional Meshy model was consumed. Four-tier wax file hash is preserved through the importer. All original imagegen files, exact prompts and provenance remain in SourceArt.

User subsequently requested compact status presentation. Added one shared badge collector and renderer for all live units, defenses and boss cards. Timed statuses disappear from their real gameplay fields; counters reflect live stacks, charges or percentages. Removed status sentences and countdowns from world labels and simplified selected details; hover reveals a short name. Health bars are 10 pixels high with a 3-pixel blue shared-shield or gold active-seal bar immediately below. Icon rows follow beneath, and stable priority-based spacing plus small leader marks separates close units. Eighteen newly generated flat miniature icons share two 128-maximum-size atlases; UE builds them at 78x78, approximately 26 pixels per cell. Uniform square UVs preserve aspect ratios. Both icon backgrounds and separate numeric backgrounds were removed; small digits use only a thin shadow. Revival target links/brackets remain, with ordinal icons replacing text panels.

Revisions found by actual compilation/rendering: corrected ComponentMask input pin names after grey fallback planes, fixed swapped lane/tier arguments in a showcase fixture, adjusted the comparison camera, corrected OBJ axis orientation and partially-loaded reimport saves, and used an angle-based cavity shader when the OBJ importer combined material slots. Fixed the smoke-only level clamp so Level 15 evidence actually uses Level 15. Targeted mechanics pass 46 checks, earlier elite rules 29 and original Queen contacts 14. Native screenshots are staged readability demonstrations, not a balance playthrough. No full-campaign, eight-minute pacing or large-scene FPS acceptance is claimed. Final package/signature/save and native-art evidence is recorded with the release JSON after installation.

Final native Mac release passes 46 targeted mechanic/status checks and 13 rendered fixture checks (6 Emperor/art, 7 support). New atlas resources are verified at 78x78 in the packaged process, not just an editor-only maximum-size property. First native compilation caught that MaxTextureSize is stripped from runtime builds; the fixture now checks actual dimensions. All seven final PNGs are untouched 1600x1000 native captures. Source editor module is synchronized. Replaced Build/PigstyPanic.app directly after all 454 bundle file/symlink entries matched the tested source and strict deep signature verification passed. Previous app: Build/PreviousApps/PigstyPanic-before-emperor-support-20261206-031428.app. All four original save/legacy/seed hashes remain unchanged; no ZIP created. Evidence: Docs/Validation/threat-support/final.


## 2026-12-06 — Soft crowd movement and Level 15 priest entrance fix

Reproduced the reported Gate 2 jam with the actual Level 15 routes, priest boss, fourth-rank escorts and live portal tickets. The original six- and ten-escort fixtures advanced the boss only 23.53 cm in 32 simulated seconds. The front guard's hard leash waited for the boss, the boss waited behind a nearer guard, and the nearer guard waited for the front rank to clear the turn. Continuous healing also occupied almost the complete healing interval with a stationary pose.

Following the user's request, replaced human-body blocking with soft pacing throughout the route system. Fixed columns remain inside the existing one-cell road. Close followers match forward speed with a nonzero 40-percent movement floor; nearby humans never reject a step or cause a sideways avoidance search. Escort pacing slows distant allies toward their owner's actual movement, with a nonzero crawl while the owner casts, rather than imposing a hard progress limit. Walls, real structures, roots and explicit skill stops retain their effects. Healing uses a 0.65-second full cast animation window without altering skeletal binding or animation amplitude; healing amount and interval remain unchanged.

Normal wave entries, portal arrivals and revival share one arrival placement helper: prefer clear columns (and nearby upstream rows for revival), otherwise choose the least crowded on-road candidate and allow overlap. Space occupancy no longer indefinitely delays a scheduled arrival or a resurrection. Existing boss relay gates, summon caps and 96-unit ceiling remain enforced. No road widening, off-road detour, model, texture or lighting change was made.

Added focused real-runtime fixtures for 3/6/10 escorts at 30/60/120 Hz, repeated portal groups, continuous healing, three-corpse revival, twelve followers passing a rooted guard, and fully occupied wave/portal entrances. The existing density fixture originally placed its lead actor at progress 4700 on a 4800 cm route, so attacking at the pigsty was misreported as a movement stall. Moved that fixture's start inside the route; did not relax its progress or animation assertions. The first new fixture compilation required explicit UObject pointer types in ranged loops. Rendering also verified that the softer escort pace keeps the convoy near the priest instead of letting rallied front ranks sprint away.

Final packaged build passes 22 escort/arrival checks, 20 crowd/wall checks, 46 support-mechanic checks and one approximately 21-second native rendered fixture (89 assertions total). Six/eighteen/thirty-six mixed crowds each advanced at least 6.7 m in their ten-second movement fixture, with one animation transition and zero sharp reversals. Nine melee units attacked the single-cell wall together; no unit crossed it alive, and 21 units passed after destruction. Native captures show the Level 15 convoy leaving Gate 2 and continuing through its first bend. These are basic targeted checks, not a full campaign or balance acceptance.

Installed the tested bundle directly at Build/PigstyPanic.app. All 454 bundle entries match the tested source, strict deep code signature verification passes, and the four fresh pre-change save/legacy/seed hashes remain unchanged. Previous app: Build/PreviousApps/PigstyPanic-before-soft-crowd-20261206-035948.app. No ZIP generated. Reports, baseline failure evidence, native captures and release receipt: Docs/Validation/priest-crowd/.


## 2026-12-06 — Whole-interface clarity revision and Queen V range adjustment

Implemented the approved three-layer UI: permanent icons/numbers, short hover/selection summaries, and a complete read panel. The user chose to retain every active status icon, automatically pause when reading details, and apply the same hierarchy to all major pages. The HUD now shows corn, available harvest and pigsty health without production prose; the battle strip uses wave/count icons, deployment progress, limited incoming portraits and an info button. Conditional boss arrivals show the relay condition rather than an indefinite zero-second countdown. The build rail fits beside the compact context card; locked specialties retain an explicit short clear-level requirement. Main actions show currency costs; target priority is a direct six-choice grid; selling and manual targeting move into More.

Added a shared summary/detail formatter for live units and catalogs. The read session preserves original pause ownership and camera across detail/close-up transitions, blocks combat mutations, safely releases invalid targets, and hands off correctly to the frontend. Full mechanism paragraphs use regular-weight text in a scrollable panel. Home, level cards, catalogs, pause/end screens and unlock rewards were simplified; the unlock popup remains blocking, visible and audible. State icons remain complete, with no countdown labels or corner-number backgrounds. Health/shield bars stay touching; label displacement is bounded to 24 logical pixels and selected labels render in front. Boss strips use cached portraits and compact status rows. All bitmap fitting remains uniform.

The user subsequently requested a short, plain-language flavor paragraph describing each defense tier/specialty. Added catalog-only descriptions covering the 34 valid defense stage/branch combinations. These do not add text to the combat context card. The user also reduced fifth Queen targeting to 16m and clarified that the vertical finisher radius should be 1.8m. Updated both the serialized tier-five range and C++ default, finisher hit/falloff boundary, ground-fracture scale, shared details and tests. Existing damage, interval, poison, king support and critical rules are preserved. `Scripts/update_queen5_range.py` records before/after values and verifies the other tier-five fields remain unchanged.

Iteration evidence: initial compilation caught shadowed variable names and a conditional formatting string that UE requires as a TCHAR array. Native review exposed branch caption overflow, boss portraits painted below their card, and the catalog's old tier-five material fallback. Fixed the card layout and paint layer, and selected the existing Emperor material. Separated capture requests from state changes to prevent screenshots of the following page. A real size assertion caught a context card above 260 logical pixels; tightened internal padding rather than relaxing the assertion. Final selected card heights were approximately 172 pixels for advanced hive/scarecrow and 235 for locked mortar. Manual targeting closes its popover before the next world click.

Final packaged checks: 32 UI interaction/data assertions, 16 page/layout assertions, 10 assertions at 1280×800, 10 at 2560×1600, 17 native Retina/fullscreen click assertions, and 46 support/Queen mechanic assertions (131 total). Actual fullscreen Cocoa and Slate origins/sizes matched at DPI 2.0; navigation, back, pause and resume hit tests and clicks passed in fullscreen and windowed modes. The finisher hits its 1.8m boundary for half edge damage and does not hit the 1.85m probe. Native screenshots are staged diagnostic scenes, not campaign balance or frame-rate acceptance. Broader playtesting remains with the user.

Installed the tested bundle directly at Build/PigstyPanic.app after all 454 entries matched and strict deep signature verification passed. Four fresh pre-change save/legacy/seed hashes remain unchanged; no ZIP created. Previous app: Build/PreviousApps/PigstyPanic-before-ui-clarity-20261206-123004.app. Source editor binaries are synchronized. Evidence, asset import receipt, three-resolution captures, fullscreen click logs and release receipt: Docs/Validation/ui-clarity/final.

## 2026-12-06 — Six-person melee contact and wall evolutions

Separated per-wall damage authorization from soft crowd locomotion. Up to six ordinary/elite melee units retain stable attack reservations. Bosses and ranged attacks are exempt. Basic attacks, elite shield bash impact and attack animation use the same authorization. Real structures still block a road; NPCs remain soft and road width is unchanged. Frontliners release reservations when removed, out of reach, taunted away or knocked back.

Both hay branches now evolve to tiers four and five. Final user revisions: tier two and fortified tiers 3/4/5 gain a further 20% health (660/1440/2880/5040); briar health stays 960/1920/3360. Fortified tier 4/5 pushes up to six melee targets 1m/1.6m every 8s/6s along their original road, with half distance on rank 3/4 elites and boss immunity. Briar retaliation changes from fixed 18/36/60 damage to 25/35/45% of actual incoming basic melee damage. Briar vulnerability is 10%/20% at tiers 4/5; same type takes the highest active effect, with independent expiry and fallback. Different types add to one damage-taken multiplier before shared shields/resistance; 40% venom plus 20% briar produces 60%, with one combined status badge.

Fatigue is a separate tier 4/5 wall ability shared by both branches, not part of thorns. Tier four caps at one stack, tier five at three. Each independently lasts eight seconds and reduces basic attack rate by ten percent. A tier-four source cannot sustain higher-tier stacks. Existing animation amplitudes and skill cooldowns remain unchanged. Below tier five, self-repair halves until five undamaged game seconds; burns, projectiles and melee all reset this timer. Tier five always uses full self-repair. Paid repair pricing/cooldown and upgrade full-heal/reset are retained.

Unlocks after levels six and ten have stage-specific modal/level rewards and short locked-button hints. Catalog entries expose both branches at tier five while retaining full information once the hay blueprint is unlocked. Save version four migrates old milestone progress into one-time wall-only notices without clearing completion. Three slots and the test slot remain. Native vector icons and low-poly accessories use existing render primitives; no new generated bitmap/model assets were required.

Added a two-second intra-formation break after six members on levels 1–6; on the first half of levels 7–10, a 1.5-second break follows member eight. Loaded-data import verifies eleven affected groups while retaining roster, rank, timings of initial groups, other towers, enemies, Meshy paths and maps. Assets inheriting C++ constructor defaults already show the updated timing before explicit import, so the receipt separately reports actual pacing groups rather than treating zero changed timestamps as missing changes.

Iteration record: native compile caught UE TObjectPtr range-loop deduction; corrected the explicit actor type. Asset invariant comparison initially used unstable Python struct repr; replaced it with numeric/path snapshots before saving. Initial finite-attacker stress allowed briar retaliation to eliminate six rank-four runners (660 HP each), making that branch live longer than fortified. Added constant-DPS and continuously replenished crowd comparisons to distinguish structural durability from counterattack benefit. All final counts, native images, logs and installation/save verification will be recorded in Docs/Validation/wall-growth/final. Baseline source, balance asset and fresh save hashes are retained in Saved/Backups/pre_wall_growth_20261206.

Final delivery: 181 packaged basic assertions passed (46 wall assertions each on levels 1, 7 and 15; 20 crowd movement checks on level 7; 22 priest-escort/portal crowd checks on level 15; one native two-appearance preview). The level labels represent map-specific staged mechanics fixtures, not full-level budget playthroughs. Affected pacing data includes eleven loaded formation gaps. Final fixed-100-DPS hold times were 53.63s fortified versus 35.77s briar; continuously replenished elite crowd 18.50s versus 11.63s; finite six-runner fixture fortified reached the 20s limit with 237.8 HP while briar broke at 12.53s. These checks isolate mechanics and distinguish retaliation kills from base durability. Native captures use a deliberately staged wave-0/high-wallet scene and are archived as diagnostic appearance evidence.

Installed the tested bundle at Build/PigstyPanic.app; all 454 bundle entries matched and strict/deep signature verification passed. Fresh pre-task save, legacy and seed hashes remain unchanged. The previous app is retained at Build/PreviousApps/PigstyPanic-before-wall-growth-20261206-134754.app. No ZIP was created. Editor binaries and the packaged runtime match the final sources. Full campaign and subjective balance testing remain with the user. Release receipt, comparison results, six reports/logs, asset import receipt and both native captures are under Docs/Validation/wall-growth/final.

## 2026-12-06 — Corn and mortar tiers four / five

Implemented the approved four roles: sustained armor-piercing sunlight, immediate multi-kernel fire, heavy nuclear payloads and distinct-target bloom clusters. Beam uses persistent primary identity, deterministic .2s damage packets, a two-second per-layer charge and up to four linked targets. Five-tier damage uses 4/3/2/1 layer values, with each hop at most 3m across lanes and beyond the turret's primary range. Secondary replacement does not reset main charge. Damage stays in the shared vulnerability/shield/resistance entry; attack-speed buffs scale DPS without creating more mechanic hits. Beam planes and loop audio are reused, stopped on target loss/wave end/death, and pause freezes charge. Pending corn kernels reselect on target loss while launched kernels retain prior behavior.

Added branch-specific stage prices/gates and catalog selection instead of hard-coded single-branch mortar/hive rules. Save version five preserves existing progress and queues typed migration notices for Corn IV, Scatter IV, Corn V and Mortar V only. Legacy wall-only reward prompts remain independently acknowledgeable. UI uses short stage names, vector ability glyphs, a beam-layer badge and optional full details; no new HUD paragraphs.

Mortar base/upgraded numbers follow the approved small increase. Tier-five heavy rolls exactly one mutually exclusive payload: 50% normal, 45% fission, 5% fusion. Nuclear landings replace ordinary impact blasts; each enemy is hit once by the expanding 100/50/25 bands. Fusion retains the supplied camera-facing radioactive pumpkin but uses white-gold cracks, a larger mushroom and original bass-heavy audio. Clusters select unique post-blast survivors; a central manager simulates .35s flights and shared 48-triangle instances, independently of visual availability, with no extra area hits or redistribution after target death.

AI production/iteration record: C++ compilation passed on the first complete compile. A text-edit assertion caught a spacing mismatch before applying the projectile refactor; resumed from the untouched section. Initial solar-material import referenced old proposed texture names rather than the actual imported Meshy/NuclearCracks names; corrected both paths and reran successfully. The first runtime suite passed all checks except one assertion incorrectly assuming 100% holy resistance means immunity; the existing resistance curve maps resistance one to 20% damage. The assertion now checks that preserved curve and the exact five ordinary mechanic hits per second, without altering priest balance. All assets are procedural/vector/audio or derived from supplied textures; no image-generation call or new Meshy slot was needed.

Verification and direct-app delivery evidence will be recorded under Docs/Validation/ordnance/final. Initial source/scripts, balance asset and fresh save hashes are retained in Saved/Backups/pre_ordnance_20261206. Full campaign playtesting remains with the user.

Native-review corrections: the first stress fixture incorrectly passed the builder's position as the placement cell, so the existing "step out" validation rejected every tower. Corrected the fixture to use a builder 2.2m away, separated tower-count and FPS assertions, and retained the 30-FPS threshold. Actual twenty-tower scenes then ran near 120 FPS. Screenshot timing now holds staged cluster flights and warhead age until render resources are uploaded; nuclear preview lifespans are disabled only for those frozen diagnostic actors. This avoids missing effects during shader warm-up. Mini-projectiles initially used the farm material through an instance constant; packaged logs exposed missing instanced-static-mesh usage and a grey fallback. Added a dedicated instancing-enabled opaque pumpkin surface. A more elaborate local-position stem mask hit UE5.2 node/pin incompatibilities; replaced it with the simpler orange surface. Geometry and damage behavior were unchanged. Solar flash energy was reduced on the broad shell while preserving white-gold cracks. Final verification will reject material fallback warnings and inspect the actual packaged colors.

Packaged material follow-up: the first instancing-enabled material existed, but the reimported MiniPumpkin package was only partially loaded, so its save failed and the old farm instance stayed bound. The editor wrapper did not classify that editor warning as an execution failure. Added a separate fresh-process finalizer with an asserted save result and a binding receipt. It confirms the dedicated surface is bound on disk before recooking; the rejected grey screenshot and partial-save log are retained in material-review.

Final delivery: all 88 targeted packaged assertions passed (38 ordnance, 46 wall regression, 4 native render/fixture checks). The last cluster capture shows the intended warm orange surface and the packaged render log has no missing-ISM-usage, default-material or failed-material-compilation warning. All six untouched 1600x1000 native PNGs, reports, package/startup logs and the fresh-process material-binding receipt are archived in Docs/Validation/ordnance/final. A concurrent wall-check launch did not produce a report; its isolated rerun passed all 46 assertions. No gameplay failure was hidden or assertion relaxed.

The short twenty-defense/thirty-two-human render diagnostic averaged 117.09 FPS with a 9.05ms p95 frame time on Apple M1 Max. Enemy locomotion is deliberately frozen in that staged rendering scene; this is a bounded effects check, not a full campaign or general performance guarantee. Full-level balance/pacing testing remains with the user.

Replaced Build/PigstyPanic.app directly with the tested final bundle. All 454 file/symlink entries match the tested source and strict/deep signature verification passed. All four saved progress/legacy/seed file hashes remain unchanged, including the three-slot progress and all-unlocked test slot; the installer never writes user save files. Previous app: Build/PreviousApps/PigstyPanic-before-ordnance-20261206-150358.app. No ZIP created. Release receipt and bundle manifest are archived beside the reports.

## 2026-12-06 — Native balance audit and reusable snapshot tool

Implemented the requested measurement-only stage. Added an explicitly enabled `balance-audit` smoke driver plus passive damage, healing and harvest observers. Ordinary gameplay retains its existing values, RNG and support delivery behavior. The diagnostic preserves rendered king-bee delivery timing under NullRHI and uses reproducible per-trial queen critical seeds. Towers are purchased/upgraded through current price interfaces; isolated runtime arenas do not prove legal placement on campaign maps. Targets use normalized wounded life for sustained output; separate 900HP/replacement fixtures capture deaths and switching. Shared and holy shields are finite fixtures with enemy AI/recharge disabled, rather than full priest cycles.

Final accepted snapshot: `Saved/BalanceRuns/baseline-20261206-final`. It completed 953 native cases over seven suites and all 45 valid defense stages. Nuclear/queen/guardian and equal-budget comparisons use 20 fixed seeds where applicable. Separate outputs cover 10/60-second DPS, cumulative prices, upgrade marginal return, 1255-corn combinations, movement/attack windows, armor/shared/holy shields, finite targets, economy, actual healing/overhealing, interception durability, anti-heal, mud/dousing and factorial synergy. Auxiliary units remain in their own units; no unsupported combined strength score was fabricated.

The native results support prioritizing the queen growth jump: IV→V cost 530→1130 (2.13×), first-60-second single DPS 85.59→518.14 (6.05×). Near-equal-budget queen/beam combinations produce 660.40/453.90 single DPS and 1263.13/877.23 six-target DPS. Mortar II→heavy III loses six-queue output (45.43→39.33), while heavy V/cluster V produce 566.41/168.00 six-target DPS. These observations do not establish that queen-free campaign clears are impossible. Current numerical assets and all campaign layouts/pacing remain unchanged.

Reusable CLI: `Scripts/balance_tool.py` creates non-overwriting named snapshots, resumes only compatible versions, builds offline HTML/CSV/Markdown/PNG reports, and compares matched protocols with review flags for DPS, price efficiency and moving-pass damage. Snapshot v2 fingerprints source including `.inl`/build rules, actual module, balance asset and runner. Older v1 snapshots remain readable but cannot resume. Incomplete/truncated/mixed-protocol data and the invalid fortified-wall fixture are rejected. Six tool integration checks pass, including price-only changes and incompatible resume; the offline dashboard passes twelve view/density combinations, CSV and escaping checks. Full future scenario scoring and in-game statistics are recorded as unimplemented requirements in `BALANCE_FRAMEWORK_BACKLOG.md`.

Iteration record: first compilation found two native API issues (unneeded shared-ref conversion and fire-can parameter order), both corrected. An audit stalled after five batches because the supposedly disabled pig still had a live CharacterMovement component, fell beyond world bounds and was collected; disabled that component at a safe location and stopped requiring the pig after initialization. A development 953-case run exposed invalid high-tier wall evidence: native repel releases melee authorization, but the AI-isolated fixture did not reacquire it. Added explicitly documented kinematic re-contact after native knockback/travel time, asserted repeated actual hits, and reran all seven suites. The prior snapshot is marked rejected, with its original raw native data retained. Final fortified IV/V received 175/340 real hits and lasted 45.35/121.13 seconds against the controlled six-farmhand fixture. This is not full crowd/navigation acceptance.

Report iteration corrected JavaScript CSV newline escaping, retained fractional-HP tolerance, and replaced stale hardcoded report values with loaded inventory values. Thirty-Hz debug output initially used a relative path resolved by UE into its own engine process directory; fixed the runner to pass absolute report paths, reran both frequencies and moved only those two diagnostic files back to the project review directory. No engine source was changed. Optional matplotlib was installed in a temporary dependency directory; HTML/CSV/report generation still works without it. Known engine startup math diagnostics remain separate from project assertions.

Final checks: 28 native audit assertions, 84 ordnance/wall regression assertions, twelve 30/60/120Hz ray timing comparisons, six snapshot-tool checks and twelve dashboard view combinations passed. PNG evolution curves were visually inspected. SHA-256 checks confirm unchanged balance asset, save seed, both existing user save files (the test slot is among them), and original app executable/pak. No app packaging/replacement, gameplay UI, new generated art or balance tuning occurred. Evidence, raw cases, logs, charts, tests and protected-file hashes are archived under `Docs/Validation/balance-audit/final`; measurement assumptions are in `Docs/BALANCE_TOOL.md`.


## 2026-12-06 — Combat statistics and scenario strength framework

Implemented a per-game stable-source recorder, source snapshots retained by delayed attacks/poison/healing, life/shield/mechanic separation, estimated external amplification, actual healing/overheal, net interception, effective control, production, investment history and local per-wave/pressure/opening export. The opt-in Tab sidebar and paused detail report use aspect-preserving tower icons with one gold-output/teal-support bar sorted by their sum. Per-hit colored damage numbers remain separate, bold criticals, with fixed display caps and a shared Slate layer. Voluntary sales are distinct from destroyed assets; paid repairs do not earn healing support. Modal statistics prevents nested inspection pause states. Existing assets are reused; no new image generation, models or balance asset edits.

Extended native densities to 1/3/4/6/8/12, added compact formations and 630 paired scene groups across two backgrounds. Equal-budget reference uses an integer-cost, six-slot corn loadout. The initial editable utility model measures finite defense decisions, not full-campaign intrinsic strength: 38 of 45 stages meet coverage, seven remain provisional. Economy horizons can be cut short by defeat; saturated high-tier references and missing full-boss/multiwave cases remain explicit limitations. Queen ablation is separated from proposed final 85/165/330 single-DPS stage goals; mortar payloads, crowd roles and transferred swarm support are proposals only.

Iteration: corrected UE5.2 APIs and unity naming, volatile paints and explicit bar tint; improved source ownership, canonical loaded-balance fingerprints, fixed-background denominators, objective proxy, elite/fire timer advancement, repair accounting and sale/pressure distinction. An early v2 strength draft was rejected. The first completed v3 data was also rejected by the reporter: the standalone holy-shield fixture exit accidentally applied to encounters (160 zero-duration and 490 prematurely truncated holy cases). Fixed the encounter guard, advanced protocol to v4, added native horizon assertions, passed a three-case pilot, and remeasured all 650 affected cases. Preserved 6385 unaffected main cases and assembled 7035 valid cases with immutable original/repair data, source trees and hashes in repair-manifest.json; no claim that one binary generated the composite. The separate compact run contains 996 cases.

Packaged basic verification: 172 targeted assertions, three resolution captures, and a short twenty-tower/frozen-crowd rendered stress fixture. Earlier fullscreen attempts were inconsistent; retained failed receipts, compared the preserved app, added hit-path diagnostics and passed the final center-click/native-geometry check. No production pointer transform was changed on that evidence. Six snapshot tests, nine framework tests and 36 DPS-dashboard view/density combinations pass; generic analysis CSV/filter views pass. Full campaigns were not playtested.

At the user's latest instruction, do not install or replace the original Mac app. Independent test bundle remains in Build/Mac; original Build/PigstyPanic.app executable/pak, balance asset, migration seed and both existing save files all retain original hashes. No ZIP was produced. Current numerical candidates and expected outcomes are for review and have not been native-validated as a modified balance build. Delivery-state.json records the preserved status.
