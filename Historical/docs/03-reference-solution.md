> 基线资料。仅作历史追溯，原记录中的运行和交付状态不适用于新版。请以根目录 CANDIDATE.md 及随附复测记录为准。

# 参考成品逻辑说明

位置：`LumingCampFighter/`（UE5 工程）+ `tests/headless/combat_sim.py`（同规则无头复刻）。

## 架构

```
ALumingGameMode (60fps 固定步进, 输入轮询, 营地灰盒, 横版相机, 阶段流转)
 ├─ AFighterActor ×2   状态机/帧数据/防守/连段 (不自 Tick, 由 GameMode 步进)
 ├─ UEnemyBrain        按阶段参数决策 (攻击欲/格挡率/反应帧, 种子 RNG)
 ├─ UStageProgression  计分/达标/连达解锁 (纯逻辑, 可单测)
 └─ ALumingHUD         Canvas 程序化 HUD (血条/防御槽/连达/横幅)
Content/Data/moves.json + stages.json  ← 单一数据源
tests/headless/combat_sim.py           ← 加载同一 JSON 的无头复刻
```

关键设计决定：

1. **固定步进而非 DeltaTime**：格斗游戏规则以帧计。GameMode 累加器每 1/60s 步进一帧
   （单帧最多补 5 步防螺旋），输入→AI→命中判定→状态推进顺序固定，结果可复现。
2. **零二进制资产可玩**：角色=胶囊+圆柱+球头+方块拳（引擎 BasicShapes），营地=方块拼搭，
   HUD=Canvas 绘制，输入=`IsInputKeyDown` 轮询。空关卡 Play 即开打；
   Blueprint/UMG/EnhancedInput 升级路径见 `LumingCampFighter/Content/README_BLUEPRINTS.md`。
3. **双份逻辑防漂移**：C++ 常量镜像 JSON；`TestDataConsistency` grep 头文件校验
   完美格挡窗口/破防硬直/连击上限/达标线/目标文案与 JSON 一致，漂移即红。
4. **达标≠胜利**：胜利只开下一阶段；达标（胜+分+目标）才计连达。
   这是「连续三次达标」有含金量的核心，也是第一阶段 bot 曾 rush 获胜却未达标的实证（见改版记录）。
5. **防刷关**：连达必须按 1→2→3 顺序推进，刷第一阶段三次不解锁；失败清零但阶段开放不回锁，
   惩罚连达不清进度，专家难度与挫败感平衡。

## 战斗规则速查（与 JSON/测试一致）

- 防御：削血=max(1, floor(伤害×10%))，防御槽按招式扣（快拳 8/重击 22/必杀 16/扫腿 12），
  空槽破防 90 帧，脱战回复 8/秒；完美格挡窗口 6 帧，成功使攻方总帧 +12。
- 时机：Counter Hit 伤害×1.25、硬直+6；轻拳取消窗口 8–14 帧（仅命中时）→必杀。
- 连段：衰减 100/85/70/55/40…%（下限 40%），45 帧无命中断连，8 连吹飞倒地。
- 阶段：敌 HP 70/95/130，攻击欲 0.35/0.55/0.75，格挡率 0.15/0.35/0.50，
  反应帧 22/15/10，达标线 600/750/900，目标=防御≥3 / Counter≥2 / 连击≥4。

## 美术替换路径（可选升级，非验收项）

`assets/procedural/*.svg` 为全原创程序化占位图（营地背景/四角色剪影/招式图标，
由 `tools/generate_procedural_assets.py` 生成）；转 PNG 后可作 Paper2D 精灵或 UMG 图标，
替换 `AFighterActor` 的 BasicShapes 网格即可，战斗逻辑不动。
