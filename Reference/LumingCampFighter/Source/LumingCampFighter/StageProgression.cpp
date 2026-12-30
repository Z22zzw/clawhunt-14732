// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
#include "StageProgression.h"
#include "LumingRules.h"

namespace
{
	const FStageData* FindStage(int32 StageId)
	{
		for (const FStageData& S : GetStageTable())
		{
			if (S.StageId == StageId) { return &S; }
		}
		return nullptr;
	}
}

int32 UStageProgression::ComputeScore(bool bWin, float HpRemaining,
	float TimeRemainingSeconds, const FFighterStats& Stats)
{
	// stages.json scoring: win_base 300, hp 3/pt, time 2/s, parry 40,
	// block 10, counter 50, max_combo 30/hit, damage 1/pt.
	if (!bWin)
	{
		return static_cast<int32>(Stats.DamageDealt);
	}
	return static_cast<int32>(
		300.0f
		+ HpRemaining * 3.0f
		+ FMath::Max(0.0f, TimeRemainingSeconds) * 2.0f
		+ Stats.Parries * 40.0f
		+ Stats.Blocks * 10.0f
		+ Stats.CounterHits * 50.0f
		+ Stats.MaxCombo * 30.0f
		+ Stats.DamageDealt);
}

bool UStageProgression::ObjectiveMet(int32 StageId, const FFighterStats& Stats)
{
	const FStageData* Stage = FindStage(StageId);
	if (!Stage) { return false; }
	int32 Value = 0;
	if (Stage->Focus == TEXT("defense"))
	{
		Value = Stats.Parries + Stats.Blocks;
	}
	else if (Stage->Focus == TEXT("timing"))
	{
		Value = Stats.CounterHits;
	}
	else if (Stage->Focus == TEXT("repeat_hits"))
	{
		Value = Stats.MaxCombo;
	}
	return Value >= Stage->ObjectiveThreshold;
}

bool UStageProgression::IsQualified(int32 StageId, bool bWin, int32 Score,
	const FFighterStats& Stats)
{
	const FStageData* Stage = FindStage(StageId);
	if (!Stage) { return false; }
	return LumingRules::Qualified(bWin,Score,Stage->TargetScore,ObjectiveMet(StageId, Stats));
}

FAttemptResult UStageProgression::RecordAttempt(int32 StageId, bool bWin,
	int32 Score, const FFighterStats& Stats)
{
	FAttemptResult R;
	R.StageId = StageId;
	R.bWin = bWin;
	R.Score = Score;
	R.bQualified = IsQualified(StageId, bWin, Score, Stats);
	R.bInSequence = (StageId == ExpectedStage);

	if (bWin && StageId < 3)
	{
		UnlockedStages.Add(StageId + 1); // access never re-locks
	}

    const auto Run = LumingRules::Next({Streak,ExpectedStage,bBonusUnlocked}, StageId, R.bQualified);
    Streak = Run.streak;
    ExpectedStage = Run.expected;
    bBonusUnlocked = Run.unlocked;
	R.StreakAfter = Streak;
	R.ExpectedNext = ExpectedStage;
	R.bBonusUnlocked = bBonusUnlocked;
	return R;
}
