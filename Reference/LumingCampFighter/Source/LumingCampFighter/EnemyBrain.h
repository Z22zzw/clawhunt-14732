// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
//
// UEnemyBrain - stage-parameterised enemy AI. Decision cadence,
// aggression and block chance come from FStageData (stages.json);
// the same policy shape is used by the headless simulator's enemy.
#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "CombatTypes.h"
#include "EnemyBrain.generated.h"

class AFighterActor;

UCLASS(Blueprintable)
class LUMINGCAMPFIGHTER_API UEnemyBrain : public UObject
{
	GENERATED_BODY()

public:
	void Configure(const FStageData& Stage, int32 Seed);
	void ConfigureBonusWave(int32 Wave, int32 Seed);

	/** Called once per combat frame by the GameMode. */
	void Decide(int32 Frame, AFighterActor* Self, AFighterActor* Opponent);

private:
	float Aggression = 0.35f;
	float BlockChance = 0.15f;
	int32 ReactionFrames = 22;
	int32 NextDecisionFrame = 0;
	FRandomStream Rng;
};
