// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
#include "FighterActor.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AFighterActor::AFighterActor()
{
	PrimaryActorTick.bCanEverTick = false; // GameMode steps us at 60 fps

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(35.0f, 90.0f);
	Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = Capsule;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(
		TEXT("/Engine/BasicShapes/Cube.Cube"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	BodyMesh->SetupAttachment(RootComponent);
	if (Cylinder.Succeeded()) { BodyMesh->SetStaticMesh(Cylinder.Object); }
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
	BodyMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 1.55f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	HeadMesh->SetupAttachment(RootComponent);
	if (Sphere.Succeeded()) { HeadMesh->SetStaticMesh(Sphere.Object); }
	HeadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
	HeadMesh->SetRelativeScale3D(FVector(0.55f));
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	FistMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Fist"));
	FistMesh->SetupAttachment(RootComponent);
	if (Cube.Succeeded()) { FistMesh->SetStaticMesh(Cube.Object); }
	FistMesh->SetRelativeLocation(FVector(45.0f, 0.0f, 35.0f));
	FistMesh->SetRelativeScale3D(FVector(0.32f));
	FistMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFighterActor::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* Base = BodyMesh->GetMaterial(0))
	{
		BodyMaterial = UMaterialInstanceDynamic::Create(Base, this);
		BodyMesh->SetMaterial(0, BodyMaterial);
		HeadMesh->SetMaterial(0, BodyMaterial);
		FistMesh->SetMaterial(0, BodyMaterial);
	}
	UpdateVisuals();
}

void AFighterActor::ResetForStage(float InMaxHp, float StartX,
	float InDamageScale, const FLinearColor& BodyColor,
	const FString& InDisplayName)
{
	MaxHp = Hp = InMaxHp;
	Guard = LumingCombat::GuardMax;
	DamageScale = InDamageScale;
	DisplayName = InDisplayName;
	State = EFighterState::Idle;
	StateFrame = StateDuration = MoveFrame = 0;
	CurrentMove = EMoveId::None;
	bMoveHasHit = bBlocking = false;
	ComboCount = 0;
	Stats = FFighterStats();
	SetActorLocation(FVector(StartX, 0.0f, LumingCombat::GroundZ));
	if (BodyMaterial)
	{
		BodyMaterial->SetVectorParameterValue(TEXT("Color"), BodyColor);
	}
	UpdateVisuals();
}

bool AFighterActor::StartMove(EMoveId Move)
{
	if (Move == EMoveId::None || !IsAlive()) { return false; }
	if (State == EFighterState::Attack)
	{
		// Only light -> special, only on hit, only inside the window.
		if (!(InCancelWindow() && Move == EMoveId::Special)) { return false; }
	}
	else if (!CanAct())
	{
		return false;
	}
	CurrentMove = Move;
	MoveFrame = 0;
	bMoveHasHit = false;
	State = EFighterState::Attack;
	StateFrame = 0;
	StateDuration = GetMoveTable()[Move].TotalFrames();
	bBlocking = false;
	// No positional lunge: Special's long RangeCm is its reach, exactly
	// as in the headless simulator (no hidden movement divergence).
	UpdateVisuals();
	return true;
}

bool AFighterActor::StartBlock(int32 Frame)
{
	if (!CanAct()) { return false; }
	if (!bBlocking) { BlockStartFrame = Frame; }
	bBlocking = true;
	UpdateVisuals();
	return true;
}

void AFighterActor::StopBlock()
{
	bBlocking = false;
	UpdateVisuals();
}

void AFighterActor::Walk(float Direction)
{
	if (!CanAct() || bBlocking) { return; }
	FVector Loc = GetActorLocation();
	Loc.X = FMath::Clamp(Loc.X + Direction * LumingCombat::WalkSpeedPerFrame,
		-LumingCombat::ArenaHalfWidth, LumingCombat::ArenaHalfWidth);
	SetActorLocation(Loc);
}

FString AFighterActor::GetMovePhase() const
{
	if (State != EFighterState::Attack || CurrentMove == EMoveId::None)
	{
		return FString();
	}
	const FMoveData& M = GetMoveTable()[CurrentMove];
	if (MoveFrame < M.Startup) { return TEXT("startup"); }
	if (MoveFrame < M.Startup + M.Active) { return TEXT("active"); }
	return TEXT("recovery");
}

bool AFighterActor::InCancelWindow() const
{
	if (State != EFighterState::Attack || CurrentMove == EMoveId::None
		|| !bMoveHasHit)
	{
		return false;
	}
	const FMoveData& M = GetMoveTable()[CurrentMove];
	return M.CancelStart >= 0
		&& MoveFrame >= M.CancelStart && MoveFrame <= M.CancelEnd;
}

void AFighterActor::FaceOpponent(const AFighterActor* Opponent)
{
	if (!Opponent || State == EFighterState::Attack) { return; }
	Facing = (Opponent->GetActorLocation().X >= GetActorLocation().X) ? 1 : -1;
	SetActorRotation(FRotator(0.0f, Facing > 0 ? 0.0f : 180.0f, 0.0f));
}

void AFighterActor::HealRatio(float Ratio)
{
	Hp = FMath::Min(MaxHp, Hp + MaxHp * Ratio);
}

void AFighterActor::ResetStateKeepHp(float StartX)
{
	State = EFighterState::Idle;
	StateFrame = StateDuration = MoveFrame = 0;
	CurrentMove = EMoveId::None;
	bMoveHasHit = bBlocking = false;
	ComboCount = 0;
	SetActorLocation(FVector(StartX, 0.0f, LumingCombat::GroundZ));
	UpdateVisuals();
}

void AFighterActor::EnterStun(EFighterState NewState, int32 Frames)
{
	State = NewState;
	StateFrame = 0;
	StateDuration = Frames;
	CurrentMove = EMoveId::None;
	bBlocking = false;
	UpdateVisuals();
}

void AFighterActor::StepFrame(int32 Frame)
{
	if (State == EFighterState::KO) { return; }
	++StateFrame;
	if (State == EFighterState::Attack)
	{
		++MoveFrame;
		if (MoveFrame >= StateDuration)
		{
			State = EFighterState::Idle;
			CurrentMove = EMoveId::None;
		}
	}
	else if (State == EFighterState::Hitstun || State == EFighterState::Blockstun
		|| State == EFighterState::Knockdown || State == EFighterState::GuardBreak)
	{
		if (StateFrame >= StateDuration)
		{
			const bool bWasGuardBreak = (State == EFighterState::GuardBreak);
			State = EFighterState::Idle;
			if (bWasGuardBreak) { Guard = LumingCombat::GuardMax * 0.5f; }
		}
	}
	if (State == EFighterState::Idle && !bBlocking)
	{
		Guard = FMath::Min(LumingCombat::GuardMax,
			Guard + LumingCombat::GuardRegenPerSecond
				/ static_cast<float>(LumingCombat::FramesPerSecond));
	}
	if (ComboCount > 0
		&& Frame - LastHitFrame > LumingCombat::ComboResetGapFrames)
	{
		ComboCount = 0;
	}
	UpdateVisuals();
}

bool AFighterActor::TryHit(AFighterActor* Defender, int32 Frame,
	FHitResult& OutResult)
{
	OutResult = FHitResult();
	if (!Defender || State != EFighterState::Attack || bMoveHasHit)
	{
		return false;
	}
	if (GetMovePhase() != TEXT("active")) { return false; }
	const FMoveData& M = GetMoveTable()[CurrentMove];
	const float Dx = Defender->GetActorLocation().X - GetActorLocation().X;
	if (FMath::Abs(Dx) > M.RangeCm) { return false; }
	if (Dx * Facing < 0.0f) { return false; } // whiff behind
	OutResult = Defender->ApplyHit(this, CurrentMove, Frame);
	return true;
}

FHitResult AFighterActor::ApplyHit(AFighterActor* Attacker, EMoveId Move,
	int32 Frame)
{
	// NOTE: `this` is the defender; Attacker->bMoveHasHit is set here,
	// mirroring combat_sim.apply_hit(attacker, defender, ...).
	FHitResult R;
	if (!Attacker || !IsAlive())
	{
		R.Outcome = EHitOutcome::AlreadyKO;
		return R;
	}
	const FMoveData& M = GetMoveTable()[Move];
	Attacker->bMoveHasHit = true;
	const FString DefenderPhase = GetMovePhase();

	// --- defense branch ---------------------------------------------------
	if (bBlocking && State == EFighterState::Idle)
	{
		const int32 BlockAge = Frame - BlockStartFrame;
		if (BlockAge <= LumingCombat::ParryWindowFrames)
		{
			// Perfect parry: no chip, no guard loss, attacker left open.
			++Stats.Parries;
			R.Outcome = EHitOutcome::Parried;
			EnterStun(EFighterState::Blockstun, FMath::Max(2, M.Blockstun / 3));
			if (Attacker->State == EFighterState::Attack)
			{
				Attacker->StateDuration += 12; // parry punish window
			}
			return R;
		}
		const float Chip = FMath::Max(static_cast<float>(LumingCombat::ChipDamageMin),
			FMath::FloorToFloat(M.Damage * LumingCombat::ChipDamageRatio));
		Hp -= Chip;
		Guard -= M.GuardDamage;
		++Stats.Blocks;
		Attacker->Stats.DamageDealt += Chip;
		R.Damage = Chip;
		if (Guard <= 0.0f)
		{
			Guard = 0.0f;
			R.bGuardBroken = true;
			R.Outcome = EHitOutcome::GuardBreak;
			EnterStun(EFighterState::GuardBreak,
				LumingCombat::GuardBreakStunFrames);
		}
		else
		{
			R.Outcome = EHitOutcome::Blocked;
			EnterStun(EFighterState::Blockstun, M.Blockstun);
		}
		FVector Loc = GetActorLocation();
		Loc.X = FMath::Clamp(Loc.X + Attacker->Facing * M.PushbackCm * 0.6f,
			-LumingCombat::ArenaHalfWidth, LumingCombat::ArenaHalfWidth);
		SetActorLocation(Loc);
		if (Hp <= 0.0f) { Hp = 0.0f; State = EFighterState::KO; R.bKO = true; }
		UpdateVisuals();
		return R;
	}

	// --- clean hit branch ---------------------------------------------------
	const bool bCounter = (DefenderPhase == TEXT("startup"));
	const float Scale = FMath::Max(LumingCombat::ComboScalingFloor,
		1.0f - LumingCombat::ComboScalingPerHit * Attacker->ComboCount);
	float Damage = M.Damage * Attacker->DamageScale * Scale;
	if (bCounter)
	{
		Damage *= LumingCombat::CounterHitDamageRatio;
		++Attacker->Stats.CounterHits;
	}
	++Attacker->ComboCount;
	Attacker->Stats.MaxCombo = FMath::Max(Attacker->Stats.MaxCombo,
		Attacker->ComboCount);
	++Attacker->Stats.HitsLanded;
	Attacker->Stats.DamageDealt += Damage;
	Attacker->LastHitFrame = Frame;

	Hp -= Damage;
	R.Outcome = EHitOutcome::Hit;
	R.Damage = Damage;
	R.bCounterHit = bCounter;
	R.ComboCount = Attacker->ComboCount;

	FVector Loc = GetActorLocation();
	Loc.X = FMath::Clamp(Loc.X + Attacker->Facing * M.PushbackCm
			* (1.0f + 0.15f * Attacker->ComboCount),
		-LumingCombat::ArenaHalfWidth, LumingCombat::ArenaHalfWidth);
	SetActorLocation(Loc);

	if (Hp <= 0.0f)
	{
		Hp = 0.0f;
		State = EFighterState::KO;
		R.bKO = true;
		UpdateVisuals();
		return R;
	}
	if (Attacker->ComboCount >= LumingCombat::MaxComboHitsBeforeBlowback)
	{
		// Anti-infinite: forced blowback knockdown ends the combo.
		R.bBlowback = true;
		EnterStun(EFighterState::Knockdown, 45);
		Loc = GetActorLocation();
		Loc.X = FMath::Clamp(Loc.X + Attacker->Facing * 120.0f,
			-LumingCombat::ArenaHalfWidth, LumingCombat::ArenaHalfWidth);
		SetActorLocation(Loc);
		Attacker->ComboCount = 0;
	}
	else if (M.bKnockdown)
	{
		EnterStun(EFighterState::Knockdown, M.Hitstun);
	}
	else
	{
		EnterStun(EFighterState::Hitstun,
			M.Hitstun + (bCounter
				? LumingCombat::CounterHitExtraHitstunFrames : 0));
	}
	UpdateVisuals();
	return R;
}

void AFighterActor::UpdateVisuals()
{
	// Procedural pose feedback: fist extends on active frames, body
	// crouches while blocking / knocked down, flashes via scale on stun.
	float FistX = 45.0f;
	if (State == EFighterState::Attack)
	{
		const FString Phase = GetMovePhase();
		FistX = (Phase == TEXT("active")) ? 95.0f
			: (Phase == TEXT("startup")) ? 25.0f : 55.0f;
	}
	if (FistMesh)
	{
		FistMesh->SetRelativeLocation(FVector(FistX, 0.0f,
			CurrentMove == EMoveId::Sweep ? -55.0f : 35.0f));
	}
	const float Squash = (State == EFighterState::Knockdown) ? 0.45f
		: bBlocking ? 0.8f : 1.0f;
	if (BodyMesh)
	{
		BodyMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 1.55f * Squash));
	}
}
