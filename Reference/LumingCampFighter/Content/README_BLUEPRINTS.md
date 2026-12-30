> 基线资料。仅作历史追溯，原记录中的运行和交付状态不适用于新版。请以根目录 CANDIDATE.md 及随附复测记录为准。

# Content 说明（Blueprint / 资产）

本工程**不含二进制 .uasset**，这是刻意设计：交付在无 UE 环境下也可完整审查，
且空关卡 Play 即可游玩（全部由 C++ 程序化生成）。

- `Data/moves.json` / `Data/stages.json`：帧数据与阶段数据的单一数据源
  （C++ 常量镜像之，无头测试加载之，一致性测试防漂移）。
- `Maps/README.md`：如何固化竞技场地图。

## 可选 Blueprint 升级路径（非验收项）

1. **角色表现**：以 `AFighterActor` 为父类建 `BP_Fighter`，把 BasicShapes 网格换成
   SkeletalMesh/Flipbook，`UpdateVisuals()` 的姿势反馈改为动画状态机；
   战斗状态机接口（StartMove/StartBlock/StepFrame）不变。
2. **输入**：EnhancedInput 插件已启用；建 IA_Move/IA_Block/IA_Light… 与 IMC_Fighter，
   在 PlayerController 中绑定到 `ALumingGameMode::PollPlayerInput` 的等价调用，
   替换 `IsInputKeyDown` 轮询。
3. **HUD**：UMG Widget 绑定 `ALumingGameMode` 的 Player/Enemy/Progression 只读接口，
   替换 `ALumingHUD` Canvas 绘制；`assets/procedural/move_icons.svg` 转 PNG 作技能图标。
4. **关卡美术**：`assets/procedural/camp_background.svg` 转 PNG 作背景平面贴图，
   或按其构图（营门/帐篷/篝火/松林）摆静态网格。
