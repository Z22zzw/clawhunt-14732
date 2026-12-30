# DELIVERY — #14732 鹿鸣营地（LumingCampFighter）

## 实际结果

2026-12-30 实际 UE5.9 Windows 原生验证已通过，独立视觉亲验 ≥80 放行。最终剪纸夜营版双工程编辑器编译、两项原生自动化用例、Windows成品构建和真实实机均exit0，22张唯一原图。三阶段1190/600、1310/750、1271/900全部达标，连续3/3解锁附加挑战并实测进入夜巡；保持原版规则、输入时点与102文件工作流比对一致。视觉层原生UE Canvas依据实际角色位置、动作和状态实时绘制；未使用GDI模拟冒充实机。平台完整题面当前HTTP403，按Evan的实际委托核对。

- [可编辑起始工程](Starter/LumingCampStarter/LumingCampStarter.uproject)
- [可玩参考工程](Reference/LumingCampFighter/LumingCampFighter.uproject)
- [需求原文](Original.md) · [来源说明](Rights.md) · [重新构建脚本](Verify/RebuildNative.ps1)
- [真实输入/打包/测试索引](Evidence/NativeIndex.json) · [最终运行退出](Evidence/Play/exit.json) · [UE原生规则结果](Evidence/tests/Report/index.json) · [完整实机原图](Evidence/Frames) · [文件哈希与去敏清单](Evidence/Manifest.json)。

## 如何运行、复验和构建

安装合法 UE 5.9、Visual Studio 2022 17.14+ 或 Visual Studio 2026 18.0+ 的适用 C++ 工具链、Windows SDK 10.0.22621 或以上、.NET Framework 4.8 SDK。以参考工程 .uproject 打开编辑器，点击 Play，按画面底栏键位开始、试玩。可在 UE Automation 测试中运行 Luming.Combat.GuardAndTiming 与 Luming.Progression.ThreeClear。Windows PowerShell 从仓库根目录执行：
    
    powershell -NoProfile -File Verify/RebuildNative.ps1 -EngineRoot "E:\UnrealEditor"

替换为本机实际引擎安装路径。相对路径脚本按已验证的原生构建参数整理，已经执行并有回执的是 Evidence 中记录的原始构建/测试，而非声称这个发布副本已重新下载复跑。Windows 打包成功后，在 LocalBuild/Archive/Windows 启动 LumingCampFighter.exe。

## Windows 成品公开边界

原始Windows包已真实打包并完整游戏实测，原始EXE/PAK的哈希、字节和运行回执在 NativeIndex 中。因原始编译产物内有本机工程路径，按交付方要求，**原始 EXE/PDB/PAK 不随公共仓库、也不随 Release 公开**。源码参考工程可编辑、Play及重新打包；没有附独立可下载EXE。临时缓存和调试符号不入仓。保留本地原始文件，公开日志仅对绝对本机路径和个人标识去敏；清单记录原件及副本各自SHA-256，不把去敏副本冒充原始。截图原图未改。

所述视觉亲验不等于买家验收或回款。
