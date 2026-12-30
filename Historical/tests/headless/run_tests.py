#!/usr/bin/env python3
"""Run the full headless acceptance suite and write the test record.

Usage: python3 run_tests.py
Outputs: ../results/test-record.md and ../results/test-record.json
Exit code 0 only if every test passes.
"""
import io
import json
import platform
import sys
import unittest
from datetime import datetime, timezone
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import combat_sim as c  # noqa: E402
import test_combat  # noqa: E402


def main() -> int:
    suite = unittest.defaultTestLoader.loadTestsFromModule(test_combat)
    stream = io.StringIO()
    result = unittest.TextTestRunner(stream=stream, verbosity=2).run(suite)
    log = stream.getvalue()
    print(log)

    # Agent playtest ladder: bot attempts stages 1->2->3 in sequence.
    prog = c.StageProgression()
    ladder = []
    for stage in (1, 2, 3):
        r = c.run_duel(stage)
        entry = prog.record_attempt(stage, win=r["win"], score=r["score"],
                                    stats=r["stats"])
        ladder.append({k: r[k] for k in (
            "stage", "stage_name", "win", "ko", "seconds", "player_hp",
            "enemy_hp", "score", "target_score", "objective",
            "objective_met", "qualified", "stats", "hits_landed")}
            | {"streak_after": entry["streak_after"],
               "bonus_unlocked": entry["bonus_unlocked"]})

    record = {
        "generated_at_utc": datetime.now(timezone.utc).isoformat(),
        "environment": f"Python {platform.python_version()} on {platform.system()} "
                       f"(headless; no UE5 in this container)",
        "tests_run": result.testsRun,
        "failures": len(result.failures),
        "errors": len(result.errors),
        "passed": result.wasSuccessful(),
        "agent_playtest_ladder": ladder,
        "bonus_unlocked_after_ladder": prog.can_play_bonus(),
    }
    results_dir = HERE.parent / "results"
    results_dir.mkdir(parents=True, exist_ok=True)
    (results_dir / "test-record.json").write_text(
        json.dumps(record, ensure_ascii=False, indent=2), encoding="utf-8")

    lines = [
        "# 测试记录 · 鹿鸣营地横版格斗（#14732）",
        "",
        f"- 生成时间（UTC）：{record['generated_at_utc']}",
        f"- 环境：{record['environment']}",
        "- 说明：容器无 UE5，本记录为无头复刻战斗逻辑的实测；"
        "模拟器加载与 UE5 工程相同的 `Content/Data/moves.json` / `stages.json`。",
        "  UE5 真机编译/运行未验证（见 DELIVERY.md 未验证项）。",
        "",
        "## 可执行测试结果",
        "",
        f"- 用例总数：{result.testsRun}，失败：{len(result.failures)}，"
        f"错误：{len(result.errors)}，结论："
        f"{'全部通过' if result.wasSuccessful() else '存在失败'}",
        "",
        "```",
        log.strip(),
        "```",
        "",
        "## Agent 试玩（三阶段连打，目标感知 bot，固定种子 14732）",
        "",
        "| 阶段 | 结果 | 用时(s) | 玩家HP | 分数/达标线 | 阶段目标 | 达标 | 连达 |",
        "|---|---|---|---|---|---|---|---|",
    ]
    for r in ladder:
        lines.append(
            f"| {r['stage_name']} | {'KO胜' if r['ko'] and r['win'] else r['win']} "
            f"| {r['seconds']} | {r['player_hp']} | {r['score']}/{r['target_score']} "
            f"| {r['objective']}：{'达成' if r['objective_met'] else '未达成'} "
            f"| {'是' if r['qualified'] else '否'} | {r['streak_after']} |")
    lines += [
        "",
        f"- 三阶段连续达标后附加挑战「夜巡无尽」解锁："
        f"{'是' if prog.can_play_bonus() else '否'}",
        "- bot 策略：第一阶段先 bait 防御攒满 3 次格挡/完美格挡再进攻；"
        "见敌方起手帧在完美格挡窗口内起防、惩罚收招、轻拳命中取消必杀、"
        "防御槽低时拉开距离。详见 docs/04-agent-playtest-rubric.md。",
        "",
    ]
    (results_dir / "test-record.md").write_text("\n".join(lines), encoding="utf-8")
    print(f"record written: {results_dir / 'test-record.md'}")
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    raise SystemExit(main())
