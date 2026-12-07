# 46档平衡候选：试玩入口与数据

正式平衡资产、原 Build/PigstyPanic.app 及现有存档保留。候选配置为 Config/Balance/candidate-v2.json，独立应用位于 Build/BalanceCandidate/PigstyPanic.app；该应用的 bundled marker 明确启用候选，不影响原 app。

横向对比见 index.html：全部46档价格、物理收益及输出投资分。比较覆盖1/3/4/6/8/12人、单列/紧凑队形及10/60秒。核弹预测是概率期望，基本原生单种子测量另列。综合分没有有效V2对照时留空，辅助建筑不当作零强度。

蜂后直击参数以20个固定种子的0/100伤害响应反算，再验证85/165/330单体DPS目标。普通攻击、持续毒、附魔和动作时序分别保留。全部配置通过分支阶段价格查询，旧建筑出售按真实投入计算。

游戏内 Tab 打开默认隐藏的统计，输出与辅助共用双色横条。统计自动保存在 Saved/Playtests，每场包括 run.json、events.jsonl：版本与配置哈希、建造升级、伤害和辅助、波次压力、经济投入、建造位置及开局顺序。诊断与正式试玩分开。

试玩后可运行：

```sh
python3 Scripts/analyze_local_playtests.py
```

它只读取项目和标准Mac游戏目录内的本地导出，生成 Docs/Validation/playtest-feedback；不会上传、改存档或自动调整数值。开局相似不等于关卡强迫同一种开局，需结合失败、压力与不同开局的可行性判断。

可选完整评分工具已扩展四种背景（两种带墙、无墙、远程庇护）与60/240秒窗口；场景权重固定，长场景有固定再投资与增援，经济场景90秒后施压。当前只执行基本验收，没有跑完整综合评分或整关体验。

```sh
python3 Scripts/run_balance_audit.py strength --strength-v2 --candidate Config/Balance/candidate-v2.json --output Saved/Validation/balance-v2/full-strength
```

V2评分拒绝直接复用旧V1场景；弱参考或覆盖不足保持空值，不能用临时改权重掩盖。

完整评分（仅在需要时运行）：

```sh
python3 Scripts/strength_framework.py score --input Saved/Validation/balance-v2/full-strength/strength.audit.json --profile Config/Balance/strength-v2.json --output Docs/Validation/balance-v2/strength
```

基本验收已通过：编辑器及打包版各30项断言；两种队形共288个静态输出夹具；蜂后20种子验证均值约85/165/330 DPS。打包版未传候选命令行参数，确认随包标记能够自动启用。完整关卡和综合评分未执行。
