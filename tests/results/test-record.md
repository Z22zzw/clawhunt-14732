# 测试记录 · 鹿鸣营地横版格斗（#14732）

- 生成时间（UTC）：2026-12-29T15:24:10.495434+00:00
- 环境：Python 3.12.3 on Linux (headless; no UE5 in this container)
- 说明：容器无 UE5，本记录为无头复刻战斗逻辑的实测；模拟器加载与 UE5 工程相同的 `Content/Data/moves.json` / `stages.json`。
  UE5 真机编译/运行未验证（见 DELIVERY.md 未验证项）。

## 可执行测试结果

- 用例总数：33，失败：0，错误：0，结论：全部通过

```
test_bot_qualifies_all_three_and_unlocks (test_combat.TestAgentPlaytestDuels.test_bot_qualifies_all_three_and_unlocks) ... ok
test_duel_is_deterministic (test_combat.TestAgentPlaytestDuels.test_duel_is_deterministic) ... ok
test_duel_respects_time_limit (test_combat.TestAgentPlaytestDuels.test_duel_respects_time_limit) ... ok
test_cpp_header_matches_json (test_combat.TestDataConsistency.test_cpp_header_matches_json) ... ok
test_block_chip_damage_and_guard_drain (test_combat.TestDefense.test_block_chip_damage_and_guard_drain) ... ok
test_cannot_block_while_attacking_or_in_hitstun (test_combat.TestDefense.test_cannot_block_while_attacking_or_in_hitstun) ... ok
test_guard_break_after_repeated_blocked_heavies (test_combat.TestDefense.test_guard_break_after_repeated_blocked_heavies) ... ok
test_parry_window_boundary (test_combat.TestDefense.test_parry_window_boundary) ... ok
test_perfect_parry_negates_chip_and_guard_loss (test_combat.TestDefense.test_perfect_parry_negates_chip_and_guard_loss) ... ok
test_unblocked_hit_full_damage (test_combat.TestDefense.test_unblocked_hit_full_damage) ... ok
test_blowback_ends_combo_at_max_hits (test_combat.TestRepeatHits.test_blowback_ends_combo_at_max_hits) ... ok
test_combo_resets_after_gap (test_combat.TestRepeatHits.test_combo_resets_after_gap) ... ok
test_combo_scaling_sequence (test_combat.TestRepeatHits.test_combo_scaling_sequence) ... ok
test_ko_ends_fight (test_combat.TestRepeatHits.test_ko_ends_fight) ... ok
test_scaling_floor_never_below_40_percent (test_combat.TestRepeatHits.test_scaling_floor_never_below_40_percent) ... ok
test_sweep_knockdown (test_combat.TestRepeatHits.test_sweep_knockdown) ... ok
test_frame_data_sane (test_combat.TestScoringAndData.test_frame_data_sane) ... ok
test_score_components (test_combat.TestScoringAndData.test_score_components) ... ok
test_consecutive_three_qualified_unlocks_bonus (test_combat.TestStagesAndUnlock.test_consecutive_three_qualified_unlocks_bonus) ... ok
test_failure_resets_streak (test_combat.TestStagesAndUnlock.test_failure_resets_streak) ... ok
test_farming_stage1_never_unlocks (test_combat.TestStagesAndUnlock.test_farming_stage1_never_unlocks) ... ok
test_qualified_requires_win_score_and_objective (test_combat.TestStagesAndUnlock.test_qualified_requires_win_score_and_objective) ... ok
test_stage_access_never_relocks (test_combat.TestStagesAndUnlock.test_stage_access_never_relocks) ... ok
test_three_stages_exist_and_escalate (test_combat.TestStagesAndUnlock.test_three_stages_exist_and_escalate) ... ok
test_unlock_is_permanent (test_combat.TestStagesAndUnlock.test_unlock_is_permanent) ... ok
test_win_without_qualifying_resets_streak (test_combat.TestStagesAndUnlock.test_win_without_qualifying_resets_streak) ... ok
test_cancel_light_into_special_only_in_window_on_hit (test_combat.TestTiming.test_cancel_light_into_special_only_in_window_on_hit) ... ok
test_counter_hit_during_startup (test_combat.TestTiming.test_counter_hit_during_startup) ... ok
test_move_only_hits_during_active_frames (test_combat.TestTiming.test_move_only_hits_during_active_frames) ... ok
test_no_cancel_on_whiff (test_combat.TestTiming.test_no_cancel_on_whiff) ... ok
test_no_counter_hit_during_recovery (test_combat.TestTiming.test_no_counter_hit_during_recovery) ... ok
test_recovery_cannot_act_then_recovers (test_combat.TestTiming.test_recovery_cannot_act_then_recovers) ... ok
test_whiff_out_of_range_and_behind (test_combat.TestTiming.test_whiff_out_of_range_and_behind) ... ok

----------------------------------------------------------------------
Ran 33 tests in 0.039s

OK
```

## Agent 试玩（三阶段连打，目标感知 bot，固定种子 14732）

| 阶段 | 结果 | 用时(s) | 玩家HP | 分数/达标线 | 阶段目标 | 达标 | 连达 |
|---|---|---|---|---|---|---|---|
| 第一阶段·守营门 | KO胜 | 16.33 | 100 | 1112/600 | 成功防御（格挡或完美格挡）至少 3 次：达成 | 是 | 1 |
| 第二阶段·林间试炼 | KO胜 | 10.72 | 87.0 | 1125/750 | 打出反击命中（Counter Hit）至少 2 次：达成 | 是 | 2 |
| 第三阶段·夜巡首领 | KO胜 | 16.27 | 83.8 | 1301/900 | 单次连段至少 4 连击：达成 | 是 | 3 |

- 三阶段连续达标后附加挑战「夜巡无尽」解锁：是
- bot 策略：第一阶段先 bait 防御攒满 3 次格挡/完美格挡再进攻；见敌方起手帧在完美格挡窗口内起防、惩罚收招、轻拳命中取消必杀、防御槽低时拉开距离。详见 docs/04-agent-playtest-rubric.md。
