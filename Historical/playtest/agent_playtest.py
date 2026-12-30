#!/usr/bin/env python3
"""Agent playtest: objective-aware bot plays stages 1->2->3 in sequence.

Usage: python3 playtest/agent_playtest.py [--seed 14732]
Prints a trial log and the rubric self-assessment inputs (see
docs/04-agent-playtest-rubric.md). Deterministic for a given seed.
"""
import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tests" / "headless"))
import combat_sim as c  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", type=int, default=14732)
    args = ap.parse_args()

    prog = c.StageProgression()
    print(f"=== 鹿鸣营地 Agent 试玩 (seed={args.seed}) ===")
    print("策略: 第一阶段 bait 防御攒目标; 敌方起手 6 帧窗口内起防(完美格挡);")
    print("      惩罚收招; 轻拳命中取消必杀; 防御槽低时拉开; 连段追打。")
    all_qualified = True
    for stage in (1, 2, 3):
        r = c.run_duel(stage, seed=args.seed)
        entry = prog.record_attempt(stage, win=r["win"], score=r["score"],
                                    stats=r["stats"])
        all_qualified &= r["qualified"]
        print(f"\n[{r['stage_name']}] {'KO胜' if r['ko'] and r['win'] else '胜' if r['win'] else '负'}"
              f" 用时{r['seconds']}s 玩家HP{r['player_hp']} 敌HP{r['enemy_hp']}")
        print(f"  分数 {r['score']}/{r['target_score']} 目标[{r['objective']}]"
              f" {'达成' if r['objective_met'] else '未达成'}"
              f" -> {'达标' if r['qualified'] else '未达标'} 连达{entry['streak_after']}/3")
        print(f"  统计 {json.dumps(r['stats'], ensure_ascii=False)}"
              f" 命中{r['hits_landed']} 总伤害{r['damage_dealt']}")
    print(f"\n附加挑战「夜巡无尽」解锁: {'是' if prog.can_play_bonus() else '否'}")
    print("rubric 自评输入见 docs/04-agent-playtest-rubric.md; "
          "本日志为确定性复现, 同 seed 结果一致。")
    return 0 if all_qualified and prog.can_play_bonus() else 1


if __name__ == "__main__":
    raise SystemExit(main())
