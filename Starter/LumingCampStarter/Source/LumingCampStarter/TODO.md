> 基线资料。仅作历史追溯，原记录中的运行和交付状态不适用于新版。请以根目录 CANDIDATE.md 及随附复测记录为准。

# Source TODO 桩清单

按此顺序新建文件实现（接口设计可参考需求文档 AC，不要先看参考成品源码）：

| 文件 | 职责 | 关键验收 |
|---|---|---|
| `LumingCampStarter.h/.cpp` + `LumingCampStarter.Build.cs` | 模块 | 能编译（Core/CoreUObject/Engine/InputCore/EnhancedInput） |
| `CombatTypes.h` | 帧数据/阶段表/常量 | 与 `Content/Data/*.json` 一致 |
| `FighterActor.h/.cpp` | 角色状态机、防守/格挡/破防、连击衰减、程序化灰盒身体 | AC-3/4/5 |
| `StageProgression.h/.cpp` | 计分、达标判定、连达解锁 | AC-2/6 |
| `EnemyBrain.h/.cpp` | 按阶段参数的敌方 AI | AC-2 |
| `LumingGameMode.h/.cpp` | 60fps 固定步进、输入轮询、营地灰盒、横版相机、阶段流转、附加挑战 | AC-1/7 |
| `LumingHUD.h/.cpp` | 血条/防御槽/连达/横幅（Canvas 程序化绘制） | AC-7 |

提示：角色 Actor 不要自己 Tick，由 GameMode 统一固定步进，命中判定顺序才确定；
输入用 `IsInputKeyDown` 轮询即可零资产可玩，Enhanced Input 资产是可选升级。
