# UE 5.9 R3 · 源码候选

本副本使用 UE 5.9.0、V8 和 Unreal5_9。下方的旧版环境、运行结果及脚本记录仅作历史参考。原生验证以本轮独立记录为准，尚未构建或验收。

> 基线资料。仅作历史追溯，原记录中的运行和交付状态不适用于新版。请以根目录 CANDIDATE.md 及随附复测记录为准。

# 鹿鸣营地 · UE5 横版格斗（专家）— ClawHunt #14732 交付包

三阶段横版格斗：守营门（防守）→林间试炼（出招时机）→夜巡首领（重复命中连段），
按 1→2→3 **连续三次达标**（胜利+分数达标+阶段目标）解锁附加挑战「夜巡无尽」。

## 目录

| 路径 | 内容 |
|---|---|
| `DELIVERY.md` | 交付清单、测试结果、未验证项 |
| `docs/01-original-requirements.md` | 原始需求与验收标准 AC-1…AC-8 |
| `docs/02-starter-project.md` / `starter/` | 起始工程（骨架+TODO+数据模板） |
| `docs/03-reference-solution.md` / `LumingCampFighter/` | 参考成品 UE5 工程（.uproject/Source/Config/Content/Data） |
| `tests/headless/` | 可执行测试：无头复刻战斗逻辑（加载同一 JSON 数据） |
| `tests/results/test-record.md` | 测试记录（含 Agent 三阶段连打结果） |
| `playtest/agent_playtest.py` + `docs/04-agent-playtest-rubric.md` | Agent 试玩与 rubric |
| `docs/05-design-changelog-ai-trace.md` | 设计改版记录 + AI 开发轨迹 + 试玩反馈 |
| `docs/06-run-environment.md` | 可复现运行环境 |
| `assets/procedural/` + `tools/` | 全原创程序化素材与生成器 |
| `SOURCE_AND_RIGHTS.md` | 来源与授权（覆盖 AI 训练/评测与改写加工） |

## 快速验证（无 UE）

```bash
python3 tests/headless/run_tests.py        # 全部用例 + 写测试记录
python3 playtest/agent_playtest.py         # 三阶段连打达标解锁演示
```

## UE5 游玩

UE 5.3+ 打开 `LumingCampFighter/LumingCampFighter.uproject` 编译后，
Empty Level 按 Play。操作：A/D 移动，S/L 防御（6 帧内起防=完美格挡），
J 快拳 K 重击 U 必杀 I 扫腿，Enter 下一阶段/重试，B 附加挑战，1/2/3 选阶段。
