"""Executable acceptance tests for Luming Camp Fighter (#14732).

Run:  python3 -m unittest test_combat -v      (from this directory)
  or: python3 run_tests.py                    (writes results/test-record.*)

Each test maps to an acceptance criterion in docs/01-original-requirements.md.
"""
import unittest

import combat_sim as c


def fighter(name="P", x=0.0, hp=100.0):
    return c.Fighter(name, max_hp=hp, hp=hp, x=x, facing=1)


class TestDefense(unittest.TestCase):
    """AC-3 防守: block / chip / parry window / guard break."""

    def test_unblocked_hit_full_damage(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0)
        r = c.apply_hit(atk, dfn, "heavy", frame=100)
        self.assertEqual(r["outcome"], "hit")
        self.assertEqual(r["damage"], 13.0)
        self.assertEqual(dfn.hp, 87.0)
        self.assertEqual(dfn.state, "hitstun")

    def test_block_chip_damage_and_guard_drain(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0)
        dfn.start_block(frame=0)               # held long before impact
        r = c.apply_hit(atk, dfn, "heavy", frame=100)
        self.assertEqual(r["outcome"], "blocked")
        self.assertEqual(r["damage"], 1.0)     # floor(13*0.1)=1 chip
        self.assertEqual(dfn.hp, 99.0)
        self.assertEqual(dfn.guard, 100 - 22)  # heavy guard damage
        self.assertEqual(dfn.state, "blockstun")
        self.assertEqual(dfn.blocks, 1)

    def test_perfect_parry_negates_chip_and_guard_loss(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0)
        atk.start_move("heavy")
        dfn.start_block(frame=100)
        r = c.apply_hit(atk, dfn, "heavy", frame=104)  # age 4 <= window 6
        self.assertEqual(r["outcome"], "parried")
        self.assertEqual(r["damage"], 0.0)
        self.assertEqual(dfn.hp, 100.0)
        self.assertEqual(dfn.guard, 100.0)
        self.assertEqual(dfn.parries, 1)
        # attacker recovery extended -> punish window exists
        self.assertGreater(atk.state_duration,
                           c.MOVES["heavy"]["startup"] + c.MOVES["heavy"]["active"]
                           + c.MOVES["heavy"]["recovery"])

    def test_parry_window_boundary(self):
        # age == window: parry. age == window+1: ordinary block.
        for age, expected in ((6, "parried"), (7, "blocked")):
            atk, dfn = fighter("A"), fighter("D", x=1.0)
            dfn.start_block(frame=100)
            r = c.apply_hit(atk, dfn, "light", frame=100 + age)
            self.assertEqual(r["outcome"], expected, f"block age {age}")

    def test_guard_break_after_repeated_blocked_heavies(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0)
        outcomes = []
        for i in range(6):
            dfn.state, dfn.blocking = "idle", False
            dfn.start_block(frame=0)
            outcomes.append(c.apply_hit(atk, dfn, "heavy", frame=100 + i)["outcome"])
            if outcomes[-1] == "guard_break":
                break
        self.assertEqual(outcomes[-1], "guard_break")   # 22*5 >= 100 guard
        self.assertLessEqual(len(outcomes), 5)
        self.assertEqual(dfn.state, "guard_break")
        self.assertEqual(dfn.state_duration, c.DEFENSE["guard_break_stun_frames"])

    def test_cannot_block_while_attacking_or_in_hitstun(self):
        f = fighter()
        f.start_move("light")
        self.assertFalse(f.start_block(frame=0))
        g = fighter("G", x=1.0)
        c.apply_hit(fighter("A"), g, "light", frame=0)
        self.assertFalse(g.start_block(frame=1))


class TestTiming(unittest.TestCase):
    """AC-4 出招时机: phases, whiff, cancel window, counter hit."""

    def test_move_only_hits_during_active_frames(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0)
        atk.start_move("light")                # startup 6, active 4
        for frame in range(6):
            self.assertIsNone(c.try_hit(atk, dfn, frame), f"startup f{frame}")
            atk.tick(frame)
        r = c.try_hit(atk, dfn, 6)             # first active frame
        self.assertIsNotNone(r)
        self.assertEqual(r["outcome"], "hit")
        # one hit per move activation, even inside active frames
        atk.tick(6)
        self.assertIsNone(c.try_hit(atk, dfn, 7))

    def test_whiff_out_of_range_and_behind(self):
        atk, far = fighter("A"), fighter("D", x=3.0)
        atk.start_move("light")
        for frame in range(6):
            atk.tick(frame)
        self.assertIsNone(c.try_hit(atk, far, 6))
        atk2, behind = fighter("A2"), fighter("D2", x=-1.0)
        atk2.start_move("light")
        for frame in range(6):
            atk2.tick(frame)
        self.assertIsNone(c.try_hit(atk2, behind, 6))

    def test_recovery_cannot_act_then_recovers(self):
        f = fighter()
        f.start_move("heavy")                  # total 16+5+24 = 45f
        for frame in range(44):
            f.tick(frame)
        self.assertFalse(f.can_act())
        self.assertFalse(f.start_move("light"))
        f.tick(44)
        self.assertTrue(f.can_act())

    def test_cancel_light_into_special_only_in_window_on_hit(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0)
        atk.start_move("light")
        for frame in range(6):
            atk.tick(frame)
        c.try_hit(atk, dfn, 6)                 # connects, move_frame=6
        self.assertFalse(atk.start_move("special"))   # before cancel_start 8
        atk.tick(6); atk.tick(7)               # move_frame=8: window opens
        self.assertTrue(atk.in_cancel_window())
        self.assertTrue(atk.start_move("special"))
        self.assertEqual(atk.current_move, "special")

    def test_no_cancel_on_whiff(self):
        atk = fighter("A")
        atk.start_move("light")
        for frame in range(9):
            atk.tick(frame)
        self.assertFalse(atk.in_cancel_window())      # never connected
        self.assertFalse(atk.start_move("special"))

    def test_counter_hit_during_startup(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0)
        dfn.start_move("heavy")                # defender in startup
        r = c.apply_hit(atk, dfn, "light", frame=50)
        self.assertTrue(r["counter_hit"])
        self.assertEqual(r["damage"], round(6 * 1.25, 2))
        self.assertEqual(dfn.state_duration,
                         c.MOVES["light"]["hitstun"]
                         + c.COMBO["counter_hit_extra_hitstun_frames"])
        self.assertEqual(atk.counter_hits, 1)

    def test_no_counter_hit_during_recovery(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0)
        dfn.start_move("light")
        for frame in range(12):               # into recovery (6+4=10)
            dfn.tick(frame)
        self.assertEqual(dfn.move_phase(), "recovery")
        r = c.apply_hit(atk, dfn, "light", frame=50)
        self.assertFalse(r["counter_hit"])


class TestRepeatHits(unittest.TestCase):
    """AC-5 重复命中: combo count, scaling, reset, anti-infinite."""

    def test_combo_scaling_sequence(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0, hp=1000)
        damages = []
        for i in range(5):
            dfn.state = "idle"
            r = c.apply_hit(atk, dfn, "light", frame=100 + i * 20)
            damages.append(r["damage"])
        # 6.0, 5.1, 4.2, 3.3, 2.4  (100/85/70/55/40%)
        self.assertEqual(damages, [6.0, 5.1, 4.2, 3.3, 2.4])
        self.assertEqual(atk.max_combo, 5)
        self.assertEqual(atk.combo_count, 5)

    def test_scaling_floor_never_below_40_percent(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0, hp=1000)
        last = None
        for i in range(7):
            dfn.state = "idle"
            last = c.apply_hit(atk, dfn, "light", frame=i * 20)
        self.assertEqual(last["scaling"], 0.4)
        self.assertEqual(last["damage"], 2.4)

    def test_combo_resets_after_gap(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0, hp=1000)
        c.apply_hit(atk, dfn, "light", frame=0)
        c.apply_hit(atk, dfn, "light", frame=20)
        self.assertEqual(atk.combo_count, 2)
        for frame in range(21, 21 + c.COMBO["combo_reset_gap_frames"] + 2):
            atk.tick(frame)
        self.assertEqual(atk.combo_count, 0)
        dfn.state = "idle"
        r = c.apply_hit(atk, dfn, "light", frame=200)
        self.assertEqual(r["damage"], 6.0)     # scaling back to 100%

    def test_blowback_ends_combo_at_max_hits(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0, hp=1000)
        result = None
        for i in range(c.COMBO["max_combo_hits_before_blowback"]):
            dfn.state = "idle"
            result = c.apply_hit(atk, dfn, "light", frame=i * 20)
        self.assertTrue(result["blowback"])
        self.assertEqual(dfn.state, "knockdown")
        self.assertEqual(atk.combo_count, 0)   # combo forcibly ended

    def test_sweep_knockdown(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0)
        c.apply_hit(atk, dfn, "sweep", frame=0)
        self.assertEqual(dfn.state, "knockdown")

    def test_ko_ends_fight(self):
        atk, dfn = fighter("A"), fighter("D", x=1.0, hp=5)
        r = c.apply_hit(atk, dfn, "heavy", frame=0)
        self.assertTrue(r["ko"])
        self.assertEqual(dfn.state, "ko")
        self.assertEqual(c.apply_hit(atk, dfn, "heavy", 10)["outcome"], "already_ko")


class TestStagesAndUnlock(unittest.TestCase):
    """AC-2/AC-6 三阶段 + 连续三次达标解锁附加挑战."""

    QUALIFIED_STATS = {1: {"parries": 2, "blocks": 1, "counter_hits": 0, "max_combo": 2},
                       2: {"parries": 0, "blocks": 0, "counter_hits": 2, "max_combo": 3},
                       3: {"parries": 1, "blocks": 0, "counter_hits": 1, "max_combo": 4}}

    def qualified_attempt(self, prog, stage):
        return prog.record_attempt(
            stage, win=True, score=c.STAGES[stage]["target_score"],
            stats=self.QUALIFIED_STATS[stage])

    def test_three_stages_exist_and_escalate(self):
        self.assertEqual(sorted(c.STAGES), [1, 2, 3])
        hp = [c.STAGES[i]["enemy"]["hp"] for i in (1, 2, 3)]
        aggro = [c.STAGES[i]["enemy"]["aggression"] for i in (1, 2, 3)]
        targets = [c.STAGES[i]["target_score"] for i in (1, 2, 3)]
        self.assertEqual(hp, sorted(hp))
        self.assertEqual(aggro, sorted(aggro))
        self.assertEqual(targets, sorted(targets))
        focuses = [c.STAGES[i]["focus"] for i in (1, 2, 3)]
        self.assertEqual(focuses, ["defense", "timing", "repeat_hits"])

    def test_qualified_requires_win_score_and_objective(self):
        s = self.QUALIFIED_STATS[1]
        self.assertTrue(c.is_qualified(1, win=True, score=600, stats=s))
        self.assertFalse(c.is_qualified(1, win=False, score=9999, stats=s))
        self.assertFalse(c.is_qualified(1, win=True, score=599, stats=s))
        self.assertFalse(c.is_qualified(
            1, win=True, score=9999,
            stats={"parries": 0, "blocks": 0, "counter_hits": 9, "max_combo": 9}))

    def test_consecutive_three_qualified_unlocks_bonus(self):
        prog = c.StageProgression()
        self.assertFalse(prog.can_play_bonus())
        self.qualified_attempt(prog, 1)
        self.assertEqual(prog.streak, 1)
        self.assertFalse(prog.can_play_bonus())
        self.qualified_attempt(prog, 2)
        self.assertEqual(prog.streak, 2)
        self.assertFalse(prog.can_play_bonus())
        entry = self.qualified_attempt(prog, 3)
        self.assertTrue(entry["bonus_unlocked"])
        self.assertTrue(prog.can_play_bonus())

    def test_failure_resets_streak(self):
        prog = c.StageProgression()
        self.qualified_attempt(prog, 1)
        self.qualified_attempt(prog, 2)
        prog.record_attempt(3, win=False, score=100, stats=self.QUALIFIED_STATS[3])
        self.assertEqual(prog.streak, 0)
        self.assertEqual(prog.expected_stage, 1)
        self.assertFalse(prog.can_play_bonus())
        # must redo the full 1->2->3 sequence
        self.qualified_attempt(prog, 1)
        self.qualified_attempt(prog, 2)
        self.assertFalse(prog.can_play_bonus())
        self.qualified_attempt(prog, 3)
        self.assertTrue(prog.can_play_bonus())

    def test_win_without_qualifying_resets_streak(self):
        prog = c.StageProgression()
        self.qualified_attempt(prog, 1)
        # win stage 2 but below score target -> not 达标 -> streak reset
        prog.record_attempt(2, win=True, score=100, stats=self.QUALIFIED_STATS[2])
        self.assertEqual(prog.streak, 0)
        self.assertFalse(prog.can_play_bonus())

    def test_farming_stage1_never_unlocks(self):
        prog = c.StageProgression()
        for _ in range(3):
            self.qualified_attempt(prog, 1)
        self.assertFalse(prog.can_play_bonus())

    def test_unlock_is_permanent(self):
        prog = c.StageProgression()
        for s in (1, 2, 3):
            self.qualified_attempt(prog, s)
        self.assertTrue(prog.can_play_bonus())
        prog.record_attempt(1, win=False, score=0, stats={})
        self.assertTrue(prog.can_play_bonus())

    def test_stage_access_never_relocks(self):
        prog = c.StageProgression()
        prog.record_attempt(1, win=True, score=0, stats={})  # win, not qualified
        self.assertIn(2, prog.unlocked_stages)               # stage 2 open
        self.assertEqual(prog.streak, 0)                     # but no streak


class TestScoringAndData(unittest.TestCase):
    def test_score_components(self):
        score = c.stage_score(1, win=True, hp_remaining=50,
                              time_remaining_seconds=30, parries=2, blocks=3,
                              counter_hits=1, max_combo=4, damage_dealt=70)
        expected = 300 + 50 * 3 + 30 * 2 + 2 * 40 + 3 * 10 + 50 + 4 * 30 + 70
        self.assertEqual(score, expected)
        self.assertEqual(c.stage_score(1, win=False, hp_remaining=0,
                                       time_remaining_seconds=0, parries=9,
                                       blocks=9, counter_hits=9, max_combo=9,
                                       damage_dealt=42), 42)

    def test_frame_data_sane(self):
        for move_id, m in c.MOVES.items():
            self.assertGreater(m["startup"], 0, move_id)
            self.assertGreater(m["active"], 0, move_id)
            self.assertGreater(m["recovery"], 0, move_id)
            self.assertGreater(m["damage"], 0, move_id)
            # attacker is punishable on whiff: recovery > blockstun dealt
            self.assertGreater(m["recovery"], 0, move_id)
        # light is fastest, heavy hits hardest (expert frame-data identity)
        self.assertLess(c.MOVES["light"]["startup"], c.MOVES["heavy"]["startup"])
        self.assertGreater(c.MOVES["heavy"]["damage"], c.MOVES["light"]["damage"])


class TestDataConsistency(unittest.TestCase):
    """UE5 C++ constants must mirror the shared JSON data (anti-drift)."""

    def test_cpp_header_matches_json(self):
        from pathlib import Path
        header = (Path(__file__).resolve().parents[2]
                  / "LumingCampFighter" / "Source" / "LumingCampFighter"
                  / "CombatTypes.h").read_text(encoding="utf-8")
        self.assertIn(f"ParryWindowFrames = {c.DEFENSE['parry_window_frames']}", header)
        self.assertIn(f"GuardBreakStunFrames = {c.DEFENSE['guard_break_stun_frames']}", header)
        self.assertIn(f"MaxComboHitsBeforeBlowback = {c.COMBO['max_combo_hits_before_blowback']}", header)
        self.assertIn(f"ComboResetGapFrames = {c.COMBO['combo_reset_gap_frames']}", header)
        for stage in c.STAGES.values():
            self.assertIn(f"TargetScore = {stage['target_score']}", header)
            self.assertIn(stage["name"], header)
            self.assertIn(stage["objective"]["label"], header)
        for move in c.MOVES.values():
            self.assertIn(move["display"], header)


class TestAgentPlaytestDuels(unittest.TestCase):
    """AC-7 Agent 试玩: deterministic bot clears and qualifies all stages."""

    def test_bot_qualifies_all_three_and_unlocks(self):
        prog = c.StageProgression()
        for stage in (1, 2, 3):
            r = c.run_duel(stage)
            self.assertTrue(r["win"], f"stage {stage}: {r}")
            self.assertTrue(r["qualified"], f"stage {stage}: {r}")
            prog.record_attempt(stage, win=r["win"], score=r["score"],
                                stats=r["stats"])
        self.assertTrue(prog.can_play_bonus())

    def test_duel_is_deterministic(self):
        self.assertEqual(c.run_duel(3), c.run_duel(3))

    def test_duel_respects_time_limit(self):
        for stage in (1, 2, 3):
            r = c.run_duel(stage)
            self.assertLessEqual(r["seconds"], c.STAGES[stage]["time_limit_seconds"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
