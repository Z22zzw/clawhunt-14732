"""Headless replica of the Luming Camp Fighter combat rules.

This module is the executable specification of the UE5 reference logic.
It loads the SAME data files the UE5 project ships
(LumingCampFighter/Content/Data/moves.json + stages.json) so frame data,
stage targets and scoring cannot silently drift between the two.

Rules implemented (mirrored in Source/LumingCampFighter/*.cpp):
  * 60 fps deterministic frame simulation
  * startup / active / recovery move phases, cancel window (light -> special)
  * defense: block (chip damage + guard-meter drain), perfect parry
    (block started within parry_window_frames before impact),
    guard break when the guard meter empties
  * timing: counter hit when struck during startup (+damage, +hitstun)
  * repeat hits: combo counter, per-hit damage scaling with a floor,
    combo reset after a gap, forced blowback knockdown at max combo
  * three stages, qualified-clear (达标) definition, consecutive-three
    streak unlocking the bonus challenge
  * stage scoring

Stdlib only. No UE5 required.
"""
from __future__ import annotations

import json
import math
import random
from dataclasses import dataclass, field
from pathlib import Path

DATA_DIR = Path(__file__).resolve().parents[2] / "LumingCampFighter" / "Content" / "Data"


def load_data(data_dir: Path = DATA_DIR):
    moves = json.loads((data_dir / "moves.json").read_text(encoding="utf-8"))
    stages = json.loads((data_dir / "stages.json").read_text(encoding="utf-8"))
    return moves, stages


MOVES_DATA, STAGES_DATA = load_data()
FPS = MOVES_DATA["fps"]
DEFENSE = MOVES_DATA["defense"]
COMBO = MOVES_DATA["combo"]
MOVES = MOVES_DATA["moves"]
STAGES = {s["id"]: s for s in STAGES_DATA["stages"]}
SCORING = STAGES_DATA["scoring"]


@dataclass
class Fighter:
    name: str
    max_hp: float = 100.0
    hp: float = 100.0
    guard_max: float = float(DEFENSE["guard_max"])
    guard: float = float(DEFENSE["guard_max"])
    x: float = 0.0
    facing: int = 1
    state: str = "idle"            # idle|attack|hitstun|blockstun|knockdown|guard_break|ko
    state_frame: int = 0           # frames elapsed in current state
    state_duration: int = 0
    current_move: str | None = None
    move_frame: int = 0            # frames elapsed since move start
    move_has_hit: bool = False
    blocking: bool = False
    block_start_frame: int = -10**9
    # combo bookkeeping (as attacker)
    combo_count: int = 0
    combo_damage: float = 0.0
    max_combo: int = 0
    last_hit_frame: int = -10**9
    # stats
    hits_landed: int = 0
    counter_hits: int = 0
    blocks: int = 0
    parries: int = 0
    damage_dealt: float = 0.0
    damage_scale: float = 1.0

    @property
    def alive(self) -> bool:
        return self.hp > 0 and self.state != "ko"

    def can_act(self) -> bool:
        return self.alive and self.state == "idle"

    def move_phase(self) -> str | None:
        if self.state != "attack" or not self.current_move:
            return None
        m = MOVES[self.current_move]
        if self.move_frame < m["startup"]:
            return "startup"
        if self.move_frame < m["startup"] + m["active"]:
            return "active"
        return "recovery"

    def in_cancel_window(self) -> bool:
        if self.state != "attack" or not self.current_move or not self.move_has_hit:
            return False
        m = MOVES[self.current_move]
        return m["cancel_start"] >= 0 and m["cancel_start"] <= self.move_frame <= m["cancel_end"]

    def start_move(self, move_id: str) -> bool:
        """Start a move if idle, or cancel light->special inside the window."""
        if move_id not in MOVES or not self.alive:
            return False
        if self.state == "attack":
            if not (self.in_cancel_window() and move_id == "special"):
                return False
        elif not self.can_act():
            return False
        m = MOVES[move_id]
        self.state = "attack"
        self.current_move = move_id
        self.move_frame = 0
        self.move_has_hit = False
        self.state_frame = 0
        self.state_duration = m["startup"] + m["active"] + m["recovery"]
        self.blocking = False
        return True

    def start_block(self, frame: int) -> bool:
        if not self.can_act():
            return False
        if not self.blocking:
            self.block_start_frame = frame
        self.blocking = True
        return True

    def stop_block(self) -> None:
        self.blocking = False

    def tick(self, frame: int) -> None:
        if self.state == "ko":
            return
        self.state_frame += 1
        if self.state == "attack":
            self.move_frame += 1
            if self.move_frame >= self.state_duration:
                self.state, self.current_move = "idle", None
        elif self.state in ("hitstun", "blockstun", "knockdown", "guard_break"):
            if self.state_frame >= self.state_duration:
                self.state = "idle"
                if self.state == "guard_break":
                    self.guard = self.guard_max * 0.5
        # guard regen only while free to act and not holding block
        if self.state == "idle" and not self.blocking:
            self.guard = min(self.guard_max,
                             self.guard + DEFENSE["guard_regen_per_second"] / FPS)
        # combo drops when the defender has recovered and the gap elapsed
        if self.combo_count and frame - self.last_hit_frame > COMBO["combo_reset_gap_frames"]:
            self.combo_count = 0
            self.combo_damage = 0.0


def _enter_stun(f: Fighter, state: str, frames: int) -> None:
    f.state, f.state_frame, f.state_duration = state, 0, frames
    f.current_move = None
    f.blocking = False


def apply_hit(attacker: Fighter, defender: Fighter, move_id: str, frame: int) -> dict:
    """Resolve one connecting hit. Caller checks range/active phase.

    Returns a result dict describing exactly what happened; tests assert
    on these fields.
    """
    m = MOVES[move_id]
    result = {"move": move_id, "frame": frame, "outcome": None, "damage": 0.0,
              "counter_hit": False, "combo_count": 0, "guard_broken": False,
              "blowback": False, "ko": False}
    if not defender.alive:
        result["outcome"] = "already_ko"
        return result

    attacker.move_has_hit = True
    defender_phase = defender.move_phase()

    # --- defense branch -------------------------------------------------
    if defender.blocking and defender.state == "idle":
        block_age = frame - defender.block_start_frame
        if block_age <= DEFENSE["parry_window_frames"]:
            # Perfect parry: no chip, no guard loss, attacker left open.
            defender.parries += 1
            result["outcome"] = "parried"
            _enter_stun(defender, "blockstun", max(2, m["blockstun"] // 3))
            # attacker recovery is extended: parry punish window
            if attacker.state == "attack":
                attacker.state_duration += 12
            return result
        chip = max(DEFENSE["chip_damage_min"],
                   math.floor(m["damage"] * DEFENSE["chip_damage_ratio"]))
        defender.hp -= chip
        defender.guard -= m["guard_damage"]
        defender.blocks += 1
        attacker.damage_dealt += chip
        result.update(outcome="blocked", damage=float(chip))
        if defender.guard <= 0:
            defender.guard = 0.0
            result["guard_broken"] = True
            result["outcome"] = "guard_break"
            _enter_stun(defender, "guard_break", DEFENSE["guard_break_stun_frames"])
        else:
            _enter_stun(defender, "blockstun", m["blockstun"])
        defender.x += attacker.facing * m["pushback"] * 0.6
        if defender.hp <= 0:
            defender.hp, defender.state = 0.0, "ko"
            result["ko"] = True
        return result

    # --- clean hit branch ------------------------------------------------
    counter = defender_phase == "startup"
    # repeat-hit scaling: 1st hit 100%, then -15% per hit, floor 40%
    scale = max(COMBO["scaling_floor"],
                1.0 - COMBO["scaling_per_hit"] * attacker.combo_count)
    damage = m["damage"] * attacker.damage_scale * scale
    if counter:
        damage *= COMBO["counter_hit_damage_ratio"]
        attacker.counter_hits += 1
    damage = round(damage, 2)

    attacker.combo_count += 1
    attacker.combo_damage += damage
    attacker.max_combo = max(attacker.max_combo, attacker.combo_count)
    attacker.hits_landed += 1
    attacker.damage_dealt += damage
    attacker.last_hit_frame = frame

    defender.hp -= damage
    hitstun = m["hitstun"] + (COMBO["counter_hit_extra_hitstun_frames"] if counter else 0)
    result.update(outcome="hit", damage=damage, counter_hit=counter,
                  combo_count=attacker.combo_count,
                  scaling=round(scale, 3))
    defender.x += attacker.facing * m["pushback"] * (1 + 0.15 * attacker.combo_count)

    if defender.hp <= 0:
        defender.hp, defender.state = 0.0, "ko"
        result["ko"] = True
        return result
    if attacker.combo_count >= COMBO["max_combo_hits_before_blowback"]:
        # anti-infinite: forced blowback knockdown ends the combo
        result["blowback"] = True
        _enter_stun(defender, "knockdown", 45)
        defender.x += attacker.facing * 1.2
        attacker.combo_count = 0
        attacker.combo_damage = 0.0
    elif m.get("knockdown"):
        _enter_stun(defender, "knockdown", hitstun)
    else:
        _enter_stun(defender, "hitstun", hitstun)
    return result


def try_hit(attacker: Fighter, defender: Fighter, frame: int) -> dict | None:
    """Hit test for the attacker's current move: phase + range + once/move."""
    if attacker.state != "attack" or attacker.move_has_hit:
        return None
    if attacker.move_phase() != "active":
        return None
    m = MOVES[attacker.current_move]
    if abs(defender.x - attacker.x) > m["range"]:
        return None
    if (defender.x - attacker.x) * attacker.facing < 0:
        return None  # whiff behind the attacker
    return apply_hit(attacker, defender, attacker.current_move, frame)


# ---------------------------------------------------------------- scoring
def stage_score(stage_id: int, *, win: bool, hp_remaining: float,
                time_remaining_seconds: float, parries: int, blocks: int,
                counter_hits: int, max_combo: int, damage_dealt: float) -> int:
    if not win:
        return int(damage_dealt * SCORING["damage_dealt_per_point"])
    return int(
        SCORING["win_base"]
        + hp_remaining * SCORING["hp_remaining_per_point"]
        + max(0.0, time_remaining_seconds) * SCORING["time_remaining_per_second"]
        + parries * SCORING["parry_each"]
        + blocks * SCORING["block_each"]
        + counter_hits * SCORING["counter_hit_each"]
        + max_combo * SCORING["max_combo_per_hit"]
        + damage_dealt * SCORING["damage_dealt_per_point"]
    )


def objective_met(stage_id: int, stats: dict) -> bool:
    obj = STAGES[stage_id]["objective"]
    t = obj["type"]
    if t == "parry_or_block":
        value = stats.get("parries", 0) + stats.get("blocks", 0)
    elif t == "counter_hits":
        value = stats.get("counter_hits", 0)
    elif t == "max_combo":
        value = stats.get("max_combo", 0)
    else:  # pragma: no cover - data guard
        raise ValueError(f"unknown objective type {t}")
    return value >= obj["threshold"]


def is_qualified(stage_id: int, *, win: bool, score: int, stats: dict) -> bool:
    """达标 = win AND score target AND stage objective. All three required."""
    return bool(win and score >= STAGES[stage_id]["target_score"]
                and objective_met(stage_id, stats))


# ------------------------------------------------------------- progression
@dataclass
class StageProgression:
    """Consecutive-three qualified clears (1->2->3) unlock the bonus.

    * expected_stage advances 1->2->3 only on a qualified clear.
    * any non-qualified attempt (loss, low score, missed objective,
      or playing out of sequence) resets streak to 0 / expected to 1.
    * farming stage 1 three times therefore never unlocks the bonus.
    * once unlocked, the bonus stays unlocked forever.
    * ordinary stage access is separate and never re-locks.
    """
    streak: int = 0
    expected_stage: int = 1
    bonus_unlocked: bool = False
    unlocked_stages: set = field(default_factory=lambda: {1})
    history: list = field(default_factory=list)

    def record_attempt(self, stage_id: int, *, win: bool, score: int,
                       stats: dict) -> dict:
        qualified = is_qualified(stage_id, win=win, score=score, stats=stats)
        in_sequence = stage_id == self.expected_stage
        if win and stage_id < 3:
            self.unlocked_stages.add(stage_id + 1)
        if qualified and in_sequence:
            self.streak += 1
            if self.streak >= 3:
                self.bonus_unlocked = True
                self.expected_stage = 1
                self.streak = 3  # cap display; unlock is permanent
            else:
                self.expected_stage = stage_id + 1
        else:
            self.streak = 0
            self.expected_stage = 1
        entry = {"stage": stage_id, "win": win, "score": score,
                 "qualified": qualified, "in_sequence": in_sequence,
                 "streak_after": self.streak,
                 "expected_next": self.expected_stage,
                 "bonus_unlocked": self.bonus_unlocked}
        self.history.append(entry)
        return entry

    def can_play_bonus(self) -> bool:
        return self.bonus_unlocked


# ------------------------------------------------------------------- duel
def run_duel(stage_id: int, seed: int = 14732, player_policy: str = "bot",
             max_frames: int | None = None) -> dict:
    """Deterministic bot-vs-AI duel used by the agent playtest.

    The bot policy is frame-aware (it is an agent, not a human): it
    parries on reaction to enemy startup, punishes recovery, chains
    light->special on hit, and backs off when its guard is low.
    The enemy AI uses the stage's aggression/block/reaction parameters.
    """
    stage = STAGES[stage_id]
    rng = random.Random(seed + stage_id * 1000)
    limit = max_frames or stage["time_limit_seconds"] * FPS
    p = Fighter(STAGES_DATA["player"]["name"], max_hp=100, hp=100, x=-1.6, facing=1)
    e = Fighter(stage["enemy"]["name"], max_hp=stage["enemy"]["hp"],
                hp=stage["enemy"]["hp"], x=1.6, facing=-1,
                damage_scale=stage["enemy"]["damage_scale"])
    events = []
    ai_next_decision = 0
    bot_next_action = 0

    for frame in range(limit):
        for f, foe in ((p, e), (e, p)):
            f.facing = 1 if foe.x >= f.x else -1
        dist = abs(e.x - p.x)

        # ---- player bot ---------------------------------------------
        # Objective-aware: on the defense stage, bait attacks and bank
        # 3 blocks/parries before going on offense.
        baiting = (stage["focus"] == "defense"
                   and p.parries + p.blocks < stage["objective"]["threshold"]
                   and e.state not in ("hitstun", "guard_break", "knockdown"))
        if p.alive and frame >= bot_next_action:
            if e.state == "attack" and e.move_phase() == "startup" and dist < 1.8:
                # start block so impact lands inside the parry window
                startup_left = MOVES[e.current_move]["startup"] - e.move_frame
                if startup_left <= DEFENSE["parry_window_frames"]:
                    p.stop_block()
                    p.start_block(frame)
                    bot_next_action = frame + 4
            elif p.can_act() and baiting and not (
                    e.state == "attack" and e.move_phase() == "recovery"):
                # hold bait range, do not initiate
                if dist > 1.35:
                    p.x += 0.05 * p.facing
                elif dist < 1.0:
                    p.x -= 0.05 * p.facing
            elif p.can_act():
                p.stop_block()
                if dist > 1.05:
                    p.x += 0.055 * p.facing
                elif p.guard < 25 and rng.random() < 0.5:
                    p.x -= 0.05 * p.facing  # guard recovery spacing
                else:
                    # punish recovery / counter startup with light,
                    # otherwise mix heavy & sweep for combo/objectives
                    if e.state == "attack" or e.state in ("hitstun", "guard_break", "knockdown"):
                        move = "light"
                    else:
                        move = rng.choice(["light", "light", "heavy", "sweep"])
                    if p.start_move(move):
                        bot_next_action = frame + 3
            elif p.in_cancel_window():
                p.start_move("special")
                bot_next_action = frame + 3
            elif p.state == "attack" and p.current_move == "light" and p.move_has_hit \
                    and dist <= 1.3 and p.move_frame >= MOVES["light"]["cancel_start"]:
                p.start_move("special")
                bot_next_action = frame + 3
        # keep chaining lights while enemy is in hitstun (combo building)
        if p.can_act() and e.state == "hitstun" and dist <= 1.15:
            p.start_move("light")

        # ---- enemy AI -------------------------------------------------
        if e.alive and frame >= ai_next_decision and e.can_act():
            ai_next_decision = frame + stage["enemy"]["reaction_frames"]
            if p.state == "attack" and p.move_phase() == "startup" \
                    and dist < 1.6 and rng.random() < stage["enemy"]["block_chance"]:
                e.start_block(frame)
            elif dist > 1.05:
                e.stop_block()
                e.x += 0.045 * e.facing
            elif rng.random() < stage["enemy"]["aggression"]:
                e.stop_block()
                e.start_move(rng.choice(["light", "light", "heavy", "sweep"]))
            else:
                e.stop_block()
        if e.blocking and p.state != "attack":
            e.stop_block()

        # ---- resolve hits, then advance frames -----------------------
        for atk, dfn in ((p, e), (e, p)):
            r = try_hit(atk, dfn, frame)
            if r and r["outcome"] in ("hit", "parried", "guard_break", "ko"):
                events.append({"frame": frame, "attacker": atk.name, **r})
        p.tick(frame)
        e.tick(frame)
        # arena bounds
        p.x = max(-4.5, min(4.5, p.x))
        e.x = max(-4.5, min(4.5, e.x))
        if not e.alive or not p.alive:
            break

    frames_used = frame + 1
    win = e.hp <= 0 and p.hp > 0
    if e.hp > 0 and p.hp > 0:  # timeout: higher HP ratio wins the round,
        win = (p.hp / p.max_hp) > (e.hp / e.max_hp)  # but see score gate
    stats = {"parries": p.parries, "blocks": p.blocks,
             "counter_hits": p.counter_hits, "max_combo": p.max_combo}
    score = stage_score(stage_id, win=win, hp_remaining=p.hp,
                        time_remaining_seconds=(limit - frames_used) / FPS,
                        damage_dealt=p.damage_dealt, **stats)
    return {
        "stage": stage_id, "stage_name": stage["name"], "seed": seed,
        "win": win, "ko": e.hp <= 0 or p.hp <= 0,
        "frames": frames_used, "seconds": round(frames_used / FPS, 2),
        "player_hp": round(p.hp, 1), "enemy_hp": round(e.hp, 1),
        "score": score, "target_score": stage["target_score"],
        "objective": stage["objective"]["label"],
        "objective_met": objective_met(stage_id, stats),
        "qualified": is_qualified(stage_id, win=win, score=score, stats=stats),
        "stats": stats, "hits_landed": p.hits_landed,
        "damage_dealt": round(p.damage_dealt, 1),
        "key_events": events[:40],
    }
