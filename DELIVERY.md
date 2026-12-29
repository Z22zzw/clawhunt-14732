# DELIVERY · #14732 鹿鸣营地 UE5 横版格斗（专家）

本地交付，未公开传仓库、未提交平台。平台托管 $113，截止 2027-01-01 09:47 CST（委托口径）。

## 交付清单

| 题面要求 | 交付物 | 状态 |
|---|---|---|
| 原始需求 | `docs/01-original-requirements.md`（选题+AC-1…AC-8+计分+非目标） | ✅ |
| 起始工程/素材 | `starter/`（UE 工程骨架+TODO 桩+数据模板+自检测试） | ✅ |
| 可复现运行环境 | `docs/06-run-environment.md`（UE 5.3+ / Python 3.10+） | ✅ |
| 参考成品 | `LumingCampFighter/`（.uproject、Source C++ 7 类、Config×3、Content/Data JSON、Blueprint 说明） | ✅ 代码齐全，真机未跑（见未验证） |
| 三阶段关卡数据 | `Content/Data/stages.json` + C++ 阶段表（守营门/林间试炼/夜巡首领，目标=防御≥3/Counter≥2/连击≥4，达标线 600/750/900） | ✅ |
| 连续三次达标解锁 | `StageProgression`（C++）+ `combat_sim.StageProgression`：达标=胜∧分∧目标，1→2→3 顺序连达解锁「夜巡无尽」，失败清零、防刷关、解锁永久、阶段不回锁 | ✅ 无头实测 |
| 可执行测试 | `tests/headless/`（模拟器加载同一 JSON；防守/时机/重复命中/连达/一致性/试玩） | ✅ 33/33 通过 |
| 测试记录 | `tests/results/test-record.md` + `.json`（自动生成） | ✅ |
| Agent 试玩+rubric | `playtest/agent_playtest.py` + `docs/04-agent-playtest-rubric.md`（100 分 rubric+一票否决） | ✅ 无头试玩完成 |
| 来源授权 | `SOURCE_AND_RIGHTS.md`（全原创程序化，覆盖 AI 训练/评测与改写加工） | ✅ |
| 加分项 | `docs/05-design-changelog-ai-trace.md`（改版记录/AI 轨迹/试玩反馈） | ✅ |

## 测试结果（亲验，2026-12-29 容器内）

- `python3 tests/headless/run_tests.py` → **33 tests OK，退出码 0**
  （防守 6、时机 7、重复命中 6、三阶段/解锁 8、计分/数据 2、数据一致性 1、Agent 试玩 3）。
- `python3 playtest/agent_playtest.py` → 三阶段 KO 达标：
  守营门 16.33s 满血 1112/600（完美格挡×3）；林间试炼 10.72s 1125/750（Counter×2、最高连击 7）；
  夜巡首领 16.27s 1301/900（Counter×5、连击 4）；连达 3/3，附加挑战解锁 ✅。
- 起始工程自检：模板解析绿，TODO 未填项按设计报红并列清单（作业状态正确）。
- 全部 JSON 可解析；6 张程序化 SVG 合法 XML；无密钥/隐私字符串；共 60 个文件，约 312K。

## 未验证项（明说）

1. **UE5 真机未跑**：容器无 Unreal Engine，C++ 未经 UBT 编译、未在编辑器 Play 验证。
   代码按 UE 5.3 API 编写并与无头模拟逐条对齐（一致性测试防数据漂移），
   但编译错误/运行时表现需验收方在 UE 5.3+ 首开时确认；若有编译问题，
   优先查 `CombatTypes.h` 静态表与 `LumingHUD` Canvas 接口。
2. **无二进制资产**：.umap/.uasset 刻意不随附（零资产代码生成可玩），
   Blueprint/UMG/EnhancedInput 为文档中的可选升级路径，未实作。
3. **真人手感未验**：6 帧完美格挡窗口对真人偏严（bot 帧级反应），
   调参入口 `moves.json defense.parry_window_frames`（改后同步 C++ 常量）。
4. 未公开仓库、未提交平台——按委托要求停在本地，等 William/Evan 指示。
