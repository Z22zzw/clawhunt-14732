// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
#include "EnemyBrain.h"
#include "FighterActor.h"

void UEnemyBrain::Configure(const FStageData& Stage, int32 Seed)
{
	Aggression = Stage.EnemyAggression;
	BlockChance = Stage.EnemyBlockChance;
	ReactionFrames = Stage.EnemyReactionFrames;
	NextDecisionFrame = 0;
	Rng.Initialize(Seed);
}

void UEnemyBrain::ConfigureBonusWave(int32 Wave, int32 Seed)
{
	// stages.json bonus_challenge.wave_scaling
	Aggression = FMath::Min(0.95f, 0.55f + 0.04f * Wave);
	BlockChance = FMath::Min(0.70f, 0.30f + 0.03f * Wave);
	ReactionFrames = FMath::Max(7, 16 - Wave);
	NextDecisionFrame = 0;
	Rng.Initialize(Seed + Wave * 7919);
}

void UEnemyBrain::Decide(int32 Frame, AFighterActor* Self,
	AFighterActor* Opponent)
{
	if (!Self || !Opponent || !Self->IsAlive()) { return; }
	if (Self->IsBlocking() && Opponent->GetState() != EFighterState::Attack)
	{
		Self->StopBlock();
	}
	if (!Self->CanAct()) { return; }
    const double Gap = FMath::Abs(Opponent->GetActorLocation().X - Self->GetActorLocation().X);
    if (Frame < NextDecisionFrame)
    {
        if (Gap > 105.0 && !Self->IsBlocking()) Self->Walk(static_cast<float>(Self->GetFacing()));
        return;
    }
	NextDecisionFrame = Frame + ReactionFrames;

	const float DistCm = static_cast<float>(Gap);

	// React to opponent startup with a block (never a frame-perfect
	// parry on purpose: reaction cadence keeps it human-like).
	if (Opponent->GetState() == EFighterState::Attack
		&& Opponent->GetMovePhase() == TEXT("startup")
		&& DistCm < 160.0f && Rng.FRand() < BlockChance)
	{
		Self->StartBlock(Frame);
		return;
	}
	if (DistCm > 105.0f)
	{
		Self->StopBlock();
		Self->Walk(static_cast<float>(Self->GetFacing()));
		return;
	}
	if (Rng.FRand() < Aggression)
	{
		Self->StopBlock();
		const float Roll = Rng.FRand();
		const EMoveId Move = (Roll < 0.5f) ? EMoveId::Light
			: (Roll < 0.75f) ? EMoveId::Heavy : EMoveId::Sweep;
		Self->StartMove(Move);
	}
	else
	{
		Self->StopBlock();
	}
}
