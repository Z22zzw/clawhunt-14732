// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
#include "LumingGameMode.h"
#include "FighterActor.h"
#include "StageProgression.h"
#include "EnemyBrain.h"
#include "LumingHUD.h"
#include "Camera/CameraActor.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

ALumingGameMode::ALumingGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	HUDClass = ALumingHUD::StaticClass();
	// No pawn possession: fighters are code-driven actors, input is
	// polled from the player controller. This keeps the project
	// playable with zero binary assets.
	DefaultPawnClass = nullptr;
}

void ALumingGameMode::BeginPlay()
{
	Super::BeginPlay();
	Progression = NewObject<UStageProgression>(this);
	Brain = NewObject<UEnemyBrain>(this);

	SpawnArena();

	Player = GetWorld()->SpawnActor<AFighterActor>(
		FVector(-160.0f, 0.0f, LumingCombat::GroundZ), FRotator::ZeroRotator);
	Enemy = GetWorld()->SpawnActor<AFighterActor>(
		FVector(160.0f, 0.0f, LumingCombat::GroundZ),
		FRotator(0.0f, 180.0f, 0.0f));

	// Fixed side camera (横版): looking down +Y at the X/Z plane.
	ACameraActor* Camera = GetWorld()->SpawnActor<ACameraActor>(
		FVector(0.0f, -950.0f, 260.0f), FRotator(-8.0f, 90.0f, 0.0f));
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetViewTarget(Camera);
		PC->bShowMouseCursor = false;
	}
	StartStage(1);
}

void ALumingGameMode::SpawnArena()
{
	// Procedural greybox camp: ground, back wall, two gate posts,
	// tent cones and a watch-fire block. Engine basic shapes only.
	auto SpawnBox = [this](const FVector& Loc, const FVector& Scale)
	{
		AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(
			Loc, FRotator::ZeroRotator);
		if (Actor)
		{
			if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr,
				TEXT("/Engine/BasicShapes/Cube.Cube")))
			{
				Actor->GetStaticMeshComponent()->SetStaticMesh(Cube);
			}
			Actor->SetActorScale3D(Scale);
			Actor->GetStaticMeshComponent()->SetCollisionEnabled(
				ECollisionEnabled::NoCollision);
		}
		return Actor;
	};
	SpawnBox(FVector(0.0f, 0.0f, -25.0f), FVector(14.0f, 6.0f, 0.5f));   // ground
	SpawnBox(FVector(0.0f, 320.0f, 300.0f), FVector(14.0f, 0.5f, 7.0f)); // backdrop
	SpawnBox(FVector(-520.0f, 0.0f, 180.0f), FVector(0.6f, 0.6f, 3.6f)); // gate L
	SpawnBox(FVector(520.0f, 0.0f, 180.0f), FVector(0.6f, 0.6f, 3.6f));  // gate R
	SpawnBox(FVector(-380.0f, 180.0f, 90.0f), FVector(2.2f, 2.2f, 1.8f));// tent block
	SpawnBox(FVector(380.0f, 180.0f, 90.0f), FVector(2.2f, 2.2f, 1.8f));
	SpawnBox(FVector(0.0f, 220.0f, 40.0f), FVector(1.2f, 1.2f, 0.8f));   // watch fire
}

void ALumingGameMode::StartStage(int32 StageId)
{
	CurrentStage = FMath::Clamp(StageId, 1, 3);
	BonusWave = 0;
	const FStageData& Stage = GetStageTable()[CurrentStage - 1];
	Player->ResetForStage(100.0f, -160.0f, 1.0f,
		FLinearColor(0.20f, 0.55f, 0.85f), TEXT("守营人·阿鹿"));
	Enemy->ResetForStage(Stage.EnemyHp, 160.0f, Stage.EnemyDamageScale,
		Stage.EnemyColor, Stage.EnemyName);
	Brain->Configure(Stage, 14732 + CurrentStage * 1000);
	RoundFrame = 0;
	RoundFrameLimit = Stage.TimeLimitSeconds * LumingCombat::FramesPerSecond;
	Phase = ERoundPhase::Fighting;
	Banner = Stage.StageName;
	SubBanner = FString::Printf(TEXT("目标：%s｜达标线 %d 分"),
		*Stage.ObjectiveLabel, Stage.TargetScore);
}

void ALumingGameMode::StartBonusWave(int32 Wave)
{
	BonusWave = Wave;
	Phase = ERoundPhase::BonusWave;
	// stages.json bonus: +12 HP/wave, heal 25% between waves.
	const float EnemyHp = 80.0f + 12.0f * Wave;
	if (Wave > 1)
	{
		Player->HealRatio(0.25f);
		Player->ResetStateKeepHp(-160.0f);
	}
	else
	{
		Player->ResetForStage(100.0f, -160.0f, 1.0f,
			FLinearColor(0.20f, 0.55f, 0.85f), TEXT("守营人·阿鹿"));
	}
	Enemy->ResetForStage(EnemyHp, 160.0f, 1.0f + 0.05f * Wave,
		FLinearColor(0.45f, 0.15f, 0.45f),
		FString::Printf(TEXT("夜巡傀儡·第%d波"), Wave));
	Brain->ConfigureBonusWave(Wave, 14732);
	RoundFrame = 0;
	RoundFrameLimit = 99 * LumingCombat::FramesPerSecond;
	Banner = FString::Printf(TEXT("附加挑战·夜巡无尽 第 %d 波"), Wave);
	SubBanner = TEXT("存活波次即成绩；失败不回收解锁");
}

int32 ALumingGameMode::GetTimeRemainingSeconds() const
{
	return FMath::Max(0, (RoundFrameLimit - RoundFrame)
		/ LumingCombat::FramesPerSecond);
}

void ALumingGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Accumulator += DeltaSeconds;
	const float Step = 1.0f / static_cast<float>(LumingCombat::FramesPerSecond);
	int32 Steps = 0;
	while (Accumulator >= Step && Steps < 5) // cap: no spiral of death
	{
		Accumulator -= Step;
		++Steps;
		++Frame;
		if (Phase == ERoundPhase::RoundOver)
		{
			PollMenuInput();
		}
		else
		{
			StepCombatFrame();
		}
	}
}

void ALumingGameMode::StepCombatFrame()
{
	++RoundFrame;
	Player->FaceOpponent(Enemy);
	Enemy->FaceOpponent(Player);
	PollPlayerInput();
	Brain->Decide(Frame, Enemy, Player);
	ResolveHits();
	Player->StepFrame(Frame);
	Enemy->StepFrame(Frame);

	if (!Enemy->IsAlive())
	{
		if (Phase == ERoundPhase::BonusWave)
		{
			StartBonusWave(BonusWave + 1);
		}
		else
		{
			EndRound(true, false);
		}
	}
	else if (!Player->IsAlive())
	{
		EndRound(false, false);
	}
	else if (RoundFrame >= RoundFrameLimit)
	{
		// Timeout: higher HP ratio wins the round (score gate still
		// decides 达标, exactly as in the headless simulator).
		const bool bPlayerWon =
			(Player->GetHp() / Player->GetMaxHp())
			> (Enemy->GetHp() / Enemy->GetMaxHp());
		EndRound(bPlayerWon, true);
	}
}

void ALumingGameMode::ResolveHits()
{
	FHitResult R;
	Player->TryHit(Enemy, Frame, R);
	Enemy->TryHit(Player, Frame, R);
}

void ALumingGameMode::PollPlayerInput()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !Player->IsAlive()) { return; }
	auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };

	// Defense first: hold S or L to block. Starting block inside the
	// 6-frame parry window before impact = perfect parry.
	if (Down(EKeys::S) || Down(EKeys::L))
	{
		Player->StartBlock(Frame);
	}
	else
	{
		Player->StopBlock();
	}
	if (Down(EKeys::A)) { Player->Walk(-1.0f); }
	if (Down(EKeys::D)) { Player->Walk(1.0f); }

	// Moves are edge-triggered by the state machine itself: StartMove
	// fails while attacking (except the light->special cancel), so
	// holding a key cannot queue extra moves.
	if (Down(EKeys::J)) { Player->StartMove(EMoveId::Light); }
	if (Down(EKeys::K)) { Player->StartMove(EMoveId::Heavy); }
	if (Down(EKeys::U)) { Player->StartMove(EMoveId::Special); }
	if (Down(EKeys::I)) { Player->StartMove(EMoveId::Sweep); }
}

void ALumingGameMode::PollMenuInput()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) { return; }
	const bool bEnter = PC->IsInputKeyDown(EKeys::Enter);
	const bool bBonus = PC->IsInputKeyDown(EKeys::B);
	if (bEnter && !bPrevEnter)
	{
		// Enter: next stage after a win, retry after a loss.
		const int32 Next = FMath::Min(3, CurrentStage
			+ (Banner.Contains(TEXT("胜利")) ? 1 : 0));
		StartStage(Next);
	}
	else if (bBonus && !bPrevBonus && Progression->CanPlayBonus())
	{
		StartBonusWave(1);
	}
	else if (PC->IsInputKeyDown(EKeys::One) && Progression->IsStageUnlocked(1))
	{
		StartStage(1);
	}
	else if (PC->IsInputKeyDown(EKeys::Two) && Progression->IsStageUnlocked(2))
	{
		StartStage(2);
	}
	else if (PC->IsInputKeyDown(EKeys::Three) && Progression->IsStageUnlocked(3))
	{
		StartStage(3);
	}
	bPrevEnter = bEnter;
	bPrevBonus = bBonus;
}

void ALumingGameMode::EndRound(bool bPlayerWon, bool bTimeout)
{
	Phase = ERoundPhase::RoundOver;
	if (BonusWave > 0)
	{
		Banner = FString::Printf(TEXT("夜巡无尽结束：存活 %d 波"), BonusWave);
		SubBanner = TEXT("Enter 返回阶段｜B 再次挑战附加关");
		BonusWave = 0;
		CurrentStage = 3;
		return;
	}
	const FStageData& Stage = GetStageTable()[CurrentStage - 1];
	const int32 Score = UStageProgression::ComputeScore(bPlayerWon,
		Player->GetHp(), static_cast<float>(GetTimeRemainingSeconds()),
		Player->GetStats());
	const FAttemptResult R = Progression->RecordAttempt(
		CurrentStage, bPlayerWon, Score, Player->GetStats());

	Banner = bPlayerWon
		? FString::Printf(TEXT("%s 胜利%s"), *Stage.StageName,
			bTimeout ? TEXT("（判定）") : TEXT(""))
		: FString::Printf(TEXT("%s 失败"), *Stage.StageName);
	SubBanner = FString::Printf(
		TEXT("得分 %d / 达标线 %d｜目标%s｜%s｜连达 %d/3%s｜Enter %s"),
		Score, Stage.TargetScore,
		UStageProgression::ObjectiveMet(CurrentStage, Player->GetStats())
			? TEXT("达成") : TEXT("未达成"),
		R.bQualified ? TEXT("达标") : TEXT("未达标"),
		R.StreakAfter,
		R.bBonusUnlocked ? TEXT("｜附加挑战已解锁（按 B）") : TEXT(""),
		bPlayerWon ? TEXT("下一阶段") : TEXT("重试"));
}
