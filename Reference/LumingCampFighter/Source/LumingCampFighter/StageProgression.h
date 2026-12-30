// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
//
// UStageProgression - three-stage ladder + consecutive-three unlock.
// Mirrors tests/headless/combat_sim.py::StageProgression exactly:
//   * 达标 (qualified) = win AND score >= target AND objective met
//   * streak advances only on qualified clears in sequence 1->2->3
//   * any non-qualified attempt resets streak/expected to 0/1
//   * farming stage 1 three times never unlocks the bonus
//   * bonus unlock is permanent; ordinary stage access never re-locks
#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "CombatTypes.h"
#include "GameFramework/SaveGame.h"
#include "StageProgression.generated.h"

UCLASS()
class LUMINGCAMPFIGHTER_API ULumingSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 HighestOpen = 1;
    UPROPERTY(SaveGame) bool bNightWatch = false;
};

USTRUCT(BlueprintType)
struct FAttemptResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) int32 StageId = 0;
	UPROPERTY(BlueprintReadOnly) bool bWin = false;
	UPROPERTY(BlueprintReadOnly) int32 Score = 0;
	UPROPERTY(BlueprintReadOnly) bool bQualified = false;
	UPROPERTY(BlueprintReadOnly) bool bInSequence = false;
	UPROPERTY(BlueprintReadOnly) int32 StreakAfter = 0;
	UPROPERTY(BlueprintReadOnly) int32 ExpectedNext = 1;
	UPROPERTY(BlueprintReadOnly) bool bBonusUnlocked = false;
};

UCLASS(Blueprintable)
class LUMINGCAMPFIGHTER_API UStageProgression : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Luming|Progression")
	FAttemptResult RecordAttempt(int32 StageId, bool bWin, int32 Score,
		const FFighterStats& Stats);

	UFUNCTION(BlueprintPure, Category = "Luming|Progression")
	bool CanPlayBonus() const { return bBonusUnlocked; }

	UFUNCTION(BlueprintPure, Category = "Luming|Progression")
	bool IsStageUnlocked(int32 StageId) const
	{
		return UnlockedStages.Contains(StageId);
	}

	UFUNCTION(BlueprintPure, Category = "Luming|Progression")
	int32 GetStreak() const { return Streak; }

	UFUNCTION(BlueprintPure, Category = "Luming|Progression")
	int32 GetExpectedStage() const { return ExpectedStage; }

	/** Scoring formula; identical to stages.json "scoring". */
	UFUNCTION(BlueprintPure, Category = "Luming|Progression")
	static int32 ComputeScore(bool bWin, float HpRemaining,
		float TimeRemainingSeconds, const FFighterStats& Stats);

	UFUNCTION(BlueprintPure, Category = "Luming|Progression")
	static bool ObjectiveMet(int32 StageId, const FFighterStats& Stats);

	UFUNCTION(BlueprintPure, Category = "Luming|Progression")
	static bool IsQualified(int32 StageId, bool bWin, int32 Score,
		const FFighterStats& Stats);

    void Restore(const ULumingSave* Save)
    {
        if (!Save) return;
        for(int32 i=1;i<=FMath::Clamp(Save->HighestOpen,1,3);++i) UnlockedStages.Add(i);
        bBonusUnlocked=Save->bNightWatch;
    }
private:
	int32 Streak = 0;
	int32 ExpectedStage = 1;
	bool bBonusUnlocked = false;
	TSet<int32> UnlockedStages = { 1 };
};
