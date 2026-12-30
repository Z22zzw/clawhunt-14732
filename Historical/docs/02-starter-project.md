> 基线资料。仅作历史追溯，原记录中的运行和交付状态不适用于新版。请以根目录 CANDIDATE.md 及随附复测记录为准。

# 起始工程说明

位置：`starter/`（说明见 `starter/README.md`，此处为交付视角摘要）。

- **形态**：UE 5.3 工程骨架 `LumingCampStarter`——`.uproject`、Config（GameMode 指向待实现类、
  按键表）、模块文件、Target 文件齐全；`CombatTypes.h` 给出枚举/结构体，帧数据与阶段表留 TODO。
- **数据模板**：`Content/Data/moves.template.json` / `stages.template.json`，
  第一阶段为已填示例，二、三阶段与附加挑战/计分留空待设计。
- **任务桩**：`Source/LumingCampStarter/TODO.md` 按文件列职责与对应 AC；
  实现顺序：帧数据→状态机→防守→时机→连段→三阶段→连达解锁→HUD→验收材料。
- **自检**：`starter/tests/test_starter_todo.py`——模板可解析为绿；
  TODO 未填完明确报红并列出剩余字段（这就是作业清单）。
- **与参考成品的关系**：起始工程是参考成品的「挖空版」；实现者应先独立完成再对照
  `LumingCampFighter/`，差异点即评审讨论点。两者数据 schema 相同（`moves@1`/`stages@1`）。
