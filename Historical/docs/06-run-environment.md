> 基线资料。仅作历史追溯，原记录中的运行和交付状态不适用于新版。请以根目录 CANDIDATE.md 及随附复测记录为准。

# 可复现运行环境

## 参考成品（UE5）

- Unreal Engine **5.3+**（`.uproject` EngineAssociation=5.3；5.4/5.5 亦可，首次打开按提示升级/生成工程文件）。
- 平台：Windows / macOS / Linux 均可；需 C++ 工具链（Windows: VS2022 + Windows SDK；
  macOS: Xcode；Linux: clang 工具链）以编译 Source 模块。
- 步骤：打开 `LumingCampFighter/LumingCampFighter.uproject` → 提示缺模块时选「是」编译 →
  新建 **Empty Level** → Play。无需任何二进制资产：营地/角色/相机/HUD 全部代码生成。
- 固化地图（可选）：把空关卡另存为 `Content/Maps/LumingArena.umap`，
  取消 `Config/DefaultEngine.ini` 中两行地图注释。
- 起始工程同理：`starter/LumingCampStarter/LumingCampStarter.uproject`。

## 可执行测试（无 UE 环境）

- Python **3.10+** 标准库即可（无第三方依赖）。
- `python3 tests/headless/run_tests.py`：跑全部用例并写 `tests/results/test-record.{md,json}`，
  全绿退出码 0。
- `python3 playtest/agent_playtest.py --seed 14732`：Agent 三阶段连打试玩日志。
- `python3 tools/generate_procedural_assets.py`：重新生成程序化 SVG 素材。

## 确定性

无头模拟与试玩均为固定种子确定性复现；UE5 侧战斗为 60fps 固定步进，
敌方 AI 种子固定（14732+阶段×1000），同操作序列结果一致（真机未验，见 DELIVERY.md）。
