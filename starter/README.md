# 起始工程 · 鹿鸣营地横版格斗（Starter）

这是给实现者（学员 / Agent）的**起始工程**：工程骨架、模块、配置与数据模板已就绪，
战斗逻辑留作 TODO。完成标准见 `../docs/01-original-requirements.md` 的 AC-1…AC-8；
参考成品在 `../LumingCampFighter/`（先独立实现，再对照，不要直接抄）。

## 已提供

- `LumingCampStarter/LumingCampStarter.uproject`（UE 5.3，EnhancedInput 已启用）
- `Config/`：DefaultEngine（GlobalDefaultGameMode 指向待实现的 `LumingGameMode`）、DefaultInput（按键表注释）
- `Source/LumingCampStarter/`：模块文件 + `CombatTypes.h`（枚举与结构体已定义，常量待填）+ 各类头文件 TODO 桩
- `Content/Data/moves.template.json` / `stages.template.json`：数据模板（第一阶段示例已填，其余待补）
- `tests/test_starter_todo.py`：起始状态自检（确认模板可解析、TODO 未完成时明确报红）

## 你要实现的（按顺序）

1. **帧数据与状态机**：60fps 固定步进；招式 startup/active/recovery；轻拳命中取消必杀（窗口见模板）。
2. **防守**：按住防御=削血+防御槽消耗；命中前 6 帧内起防=完美格挡（无削血、攻方收招延长）；防御槽空=破防硬直。
3. **出招时机**：起手帧被击=Counter Hit（伤害×1.25、硬直+6）；收招可被惩罚；挥空无取消。
4. **重复命中**：连击计数、伤害衰减（每连 -15%，下限 40%）、间隔 45 帧断连、8 连强制吹飞倒地防无限连。
5. **三阶段**：守营门（防守）→林间试炼（时机）→夜巡首领（连击），敌方参数与达标线见需求文档。
6. **连续三次达标解锁**：达标=胜利+分数达标+阶段目标达成；按 1→2→3 顺序连续达标三次解锁附加挑战「夜巡无尽」；任一次未达标连达清零；刷第一阶段不解锁；解锁永久、阶段开放不回锁。
7. **可玩成品**：空关卡 Play 即可打（程序化灰盒角色/营地、横版相机、HUD 血条/防御槽/连达指示）。
8. **验收材料**：可执行测试（无头复刻逻辑亦可）+ Agent 试玩 rubric。

## 运行

UE 5.3+ 打开 `LumingCampStarter.uproject`，按提示生成工程文件并编译；
新建 Empty Level 按 Play。无 UE 环境时，先用 Python 复刻战斗逻辑跑通测试再移植 C++。
