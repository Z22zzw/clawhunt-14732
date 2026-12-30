// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
//
// ALumingGameMode - owns the fixed-step (60 fps) combat loop, arena
// greybox, side camera, keyboard input polling, stage flow and the
// bonus challenge. Press Play in any empty level: everything spawns
// from code, no binary map/Blueprint assets are required.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CombatTypes.h"
#include "LumingGameMode.generated.h"

class AFighterActor;
class UStageProgression;
class UEnemyBrain;

UENUM(BlueprintType)
enum class ERoundPhase : uint8
{
	Fighting,
	RoundOver,   // waiting for Enter / stage select / bonus key
	BonusWave    // endless night patrol (unlocked by 3x qualified)
};

UCLASS()
class LUMINGCAMPFIGHTER_API ALumingGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALumingGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// Read by ALumingHUD
	AFighterActor* GetPlayer() const { return Player; }
	AFighterActor* GetEnemy() const { return Enemy; }
	UStageProgression* GetProgression() const { return Progression; }
	int32 GetCurrentStage() const { return CurrentStage; }
	ERoundPhase GetPhase() const { return Phase; }
	FString GetBanner() const { return Banner; }
	FString GetSubBanner() const { return SubBanner; }
	int32 GetTimeRemainingSeconds() const;
	int32 GetBonusWave() const { return BonusWave; }
	bool IsBonusMode() const { return Phase == ERoundPhase::BonusWave; }

private:
	void SpawnArena();
	void StartStage(int32 StageId);
	void StartBonusWave(int32 Wave);
	void EndRound(bool bPlayerWon, bool bTimeout);
	void StepCombatFrame();
	void PollPlayerInput();
	void PollMenuInput();
	void ResolveHits();

	UPROPERTY() TObjectPtr<AFighterActor> Player;
	UPROPERTY() TObjectPtr<AFighterActor> Enemy;
	UPROPERTY() TObjectPtr<UStageProgression> Progression;
	UPROPERTY() TObjectPtr<UEnemyBrain> Brain;

	ERoundPhase Phase = ERoundPhase::Fighting;
	int32 CurrentStage = 1;
	int32 BonusWave = 0;
	int32 Frame = 0;
	int32 RoundFrame = 0;
	int32 RoundFrameLimit = 90 * 60;
	float Accumulator = 0.0f;
	FString Banner;
	FString SubBanner;
	// edge detection for menu keys
	bool bPrevEnter = false;
	bool bPrevBonus = false;
};
