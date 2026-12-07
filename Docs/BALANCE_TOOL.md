# 可复用平衡审计工具

工具测量当前 UE 5.2 原生玩法逻辑，保存独立快照并生成离线报告。不自动修改塔、关卡或玩家存档，不替换正式 Mac app。它不等同于整关平衡验收。

## 新建快照

在项目目录执行：

```sh
python3 Scripts/balance_tool.py run --name baseline-001
```

默认先编译编辑器模块，再顺序执行八组原生套件。每组内部默认最多12个（--batch可选1至20个）相距120米的隔离测试区；使用60Hz固定游戏时间。场景使用正常价格与升级接口，但不验证真实地图格子的布阵可行性。测试界面、输入和角色移动关闭，用户存档使用临时隔离目录。

快照位于 `Saved/BalanceRuns/名称/`，包括源代码／模块指纹、原始数据、CSV、Markdown、可筛选的 `report/index.html` 和可选PNG曲线。绘图依赖可安装到自己的虚拟环境：

```sh
python3 -m pip install -r Scripts/requirements-balance.txt
```

无绘图库时仍可生成表格、JSON与交互报告。快照默认不能覆盖；同一源代码与时间步的中断运行可以恢复已经完成的套件：

```sh
python3 Scripts/balance_tool.py run --name baseline-001 --resume
```

源码、模块、平衡资产、原生运行脚本或时间步变化后必须使用新名称，避免恢复运行时混入不同版本。源码指纹包括`.inl`与模块构建文件；旧版缺少这些指纹的快照仍可阅读，但不能恢复运行。`--skip-build` 用于明确复用当前编辑器模块，快照会记录此选择和实际模块指纹。修改C++构造默认值并不保证现有数据资产同步改变；审计始终以实际加载的资产为准，不代替数据导入。

`run --suites core`可先保存局部数据，之后用同名`--resume`补齐；只有八组套件全部完成才能生成正式报告。可选固定频率为30／60／120Hz。

## 从已有数据生成报告

```sh
python3 Scripts/balance_tool.py report --input Saved/Validation/balance-audit --output Docs/Validation/balance-audit/final
```

八组套件为：全输出阶段静态1／3／4／6／8／12目标、20种子随机与狂暴拆解、移动靶、有限生命与换目标、护甲／共享盾／圣盾、经济／治疗／拦截／控制／组合辅助、1255玉米等预算组合，以及双背景阵容的有限生命成对强度场景。单独调试可运行：

```sh
python3 Scripts/run_balance_audit.py core --limit 2
python3 Scripts/run_balance_audit.py core --hz 120 --output Saved/Validation/audit120
```

完整报告只接受已完成且有成功原生检查报告的套件。同一报告中的协议与时间步必须一致。部分批次会落盘以便诊断，但不能作为完整证据交付。

修改测试队列、敌人归一化、计时或辅助隔离等测量规则时，应同步更新C++输出的`protocol`版本；不能将测量规则变化伪装成游戏平衡变化。原生测试数量或机制覆盖变化也需要更新相应夹具和验证。

## 比较改动前后

```sh
python3 Scripts/balance_tool.py compare --base Saved/BalanceRuns/baseline-001 --candidate Saved/BalanceRuns/candidate-01
```

输出累计造价、DPS、每100玉米收益变化。默认绝对变化达到20%标记待复核；可以用 `--flag-percent` 调整。这不是自动平衡算法，也不意味着优势场景中的高分必然需要削弱。协议或时间步不一致时拒绝直接对比。

## 数据口径

- `stage-value.csv`：每个阶段的造价、原生10／60秒输出、20种子波动、理论稳态值。
- `upgrade-marginal.csv`：本次升级费、增加的输出、边际每100玉米收益。
- `equal-budget.csv`：1255预算下实际消费、剩余、组合均值和种子波动。
- `moving-targets.csv`：1.08m/s移动靶通过总伤害、攻击机会时间、首次／末次命中。
- `mechanisms.csv`：生命与共享盾分别计数、圣盾实际扣除、未击破的截断窗口。
- `support-value.csv`：实际／请求治疗、拦截耐久、实际回血、敌方治疗、墙体撑住时间。
- `finite-targets.csv`：900生命目标死亡后0.5秒补位，显示溢出伤害与换目标代价。
- `queen-experiments.csv`：保留附魔，分别测当前狂暴与仅在诊断中清除狂暴。

静态目标持续补至5000／10000生命，避免死亡改变持续输出。此归一化生命不是游戏改动。治疗吞吐上限使用持续缺血目标，轻负载使用每秒5HP实际损伤；隔离墙体自修，避免重复计算。墙体另用六名不会被反伤杀死的四级农夫量化自身机制。熄火只测首次完成时间。共享盾／圣盾靶关闭AI和再充能，不能当作完整首领循环。

所有辅助组合保留原生相互作用。净协同应使用“组合总输出－各自单独输出”，不能同时把增益贡献再加回组合总伤害。实际治疗受浮点生命表示精度影响，校验保留小数容差。

游戏内统计、伤害数字、逐波压力与场景强度工具已接入；交互、数据与口径见 [COMBAT_STATISTICS.md](COMBAT_STATISTICS.md)。正式战斗数值仍未调整。

当前工具覆盖这七种塔及其现有机制。增加新塔种、等级或全新攻击／辅助机制时，需要补相应原生场景与理论公式；实测结果始终作为基准，不应沿用不匹配的旧公式。
