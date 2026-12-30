// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
#include "FighterActor.h"
#include "LumingRules.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMesh.h"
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
	if (Sphere.Succeeded()) { FistMesh->SetStaticMesh(Sphere.Object); }
    auto Part=[&](const TCHAR* Id,UStaticMesh* Mesh,USceneComponent* Parent,FVector Pos,FVector Scale,float Angle=0.f){
        UStaticMeshComponent* Piece=CreateDefaultSubobject<UStaticMeshComponent>(FName(Id));
        Piece->SetupAttachment(Parent);
        Piece->SetStaticMesh(Mesh);
        Piece->SetRelativeLocation(Pos);
        Piece->SetRelativeScale3D(Scale);
        Piece->SetRelativeRotation(FRotator(Angle,0.f,0.f));
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Piece;
    };
    LeadArm=Part(TEXT("LeadArm"),Cylinder.Object,RootComponent,FVector::ZeroVector,FVector(1));
    RearArm=Part(TEXT("RearArm"),Cylinder.Object,RootComponent,FVector::ZeroVector,FVector(1));
    RearFist=Part(TEXT("RearFist"),Sphere.Object,RootComponent,FVector::ZeroVector,FVector(.28f));
    LeadLeg=Part(TEXT("LeadLeg"),Cylinder.Object,RootComponent,FVector::ZeroVector,FVector(1));
    RearLeg=Part(TEXT("RearLeg"),Cylinder.Object,RootComponent,FVector::ZeroVector,FVector(1));
    Part(TEXT("Muzzle"),Sphere.Object,HeadMesh,FVector(39,0,-13),FVector(.54,.68,.37));
    Part(TEXT("CrestL"),Cube.Object,HeadMesh,FVector(-21,22,59),FVector(.13,.12,.72),-25);
    Part(TEXT("CrestR"),Cube.Object,HeadMesh,FVector(14,-22,62),FVector(.13,.12,.7),18);
    Part(TEXT("BranchL"),Cube.Object,HeadMesh,FVector(-35,22,62),FVector(.11,.11,.36),45);
    Part(TEXT("BranchR"),Cube.Object,HeadMesh,FVector(34,-22,68),FVector(.11,.11,.37),-42);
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
        RearFist->SetMaterial(0,BodyMaterial);
        RearLeg->SetMaterial(0,BodyMaterial);
        LeadLeg->SetMaterial(0,BodyMaterial);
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
	bLandedCleanHit = bMoveHasHit = bBlocking = false;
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
	bLandedCleanHit = bMoveHasHit = false;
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
	Loc.X = FMath::Clamp(static_cast<float>(Loc.X) + Direction * LumingCombat::WalkSpeedPerFrame,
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
	if (LumingRules::Active(MoveFrame, M.Startup, M.Active)) { return TEXT("active"); }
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
	return LumingRules::CanCancel(bLandedCleanHit, MoveFrame, M.CancelStart, M.CancelEnd);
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
	bLandedCleanHit = bMoveHasHit = bBlocking = false;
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
	FLumingStrikeResult& OutResult)
{
	OutResult = FLumingStrikeResult();
	if (!Defender || State != EFighterState::Attack || bMoveHasHit)
	{
		return false;
	}
	if (GetMovePhase() != TEXT("active")) { return false; }
	const FMoveData& M = GetMoveTable()[CurrentMove];
	const float Dx = static_cast<float>(Defender->GetActorLocation().X - GetActorLocation().X);
	if (!LumingRules::CanConnect(true, bMoveHasHit, Defender->IsAlive(), Dx * Facing, M.RangeCm)) { return false; } // whiff behind
	OutResult = Defender->ApplyHit(this, CurrentMove, Frame);
	return true;
}

FLumingStrikeResult AFighterActor::ApplyHit(AFighterActor* Attacker, EMoveId Move,
	int32 Frame)
{
	// NOTE: `this` is the defender; Attacker->bMoveHasHit is set here,
	// mirroring combat_sim.apply_hit(attacker, defender, ...).
	FLumingStrikeResult R;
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
		if (LumingRules::Parry(BlockAge, LumingCombat::ParryWindowFrames))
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
		Loc.X = FMath::Clamp(static_cast<float>(Loc.X) + Attacker->Facing * M.PushbackCm * 0.6f,
			-LumingCombat::ArenaHalfWidth, LumingCombat::ArenaHalfWidth);
		SetActorLocation(Loc);
		if (Hp <= 0.0f) { Hp = 0.0f; State = EFighterState::KO; R.bKO = true; }
		UpdateVisuals();
		return R;
	}

	// --- clean hit branch ---------------------------------------------------
	const bool bCounter = (DefenderPhase == TEXT("startup"));
	Attacker->bLandedCleanHit = true;
    Attacker->ComboCount = LumingRules::PreviousHits(Attacker->ComboCount,
        Attacker->LastHitFrame, Frame, LumingCombat::ComboResetGapFrames);
    const float Scale = LumingRules::DamageScale(Attacker->ComboCount,
        LumingCombat::ComboScalingPerHit, LumingCombat::ComboScalingFloor);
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
	Loc.X = FMath::Clamp(static_cast<float>(Loc.X) + Attacker->Facing * M.PushbackCm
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
	if (LumingRules::Blowback(Attacker->ComboCount,LumingCombat::MaxComboHitsBeforeBlowback))
	{
		// Anti-infinite: forced blowback knockdown ends the combo.
		R.bBlowback = true;
		EnterStun(EFighterState::Knockdown, 45);
		Loc = GetActorLocation();
		Loc.X = FMath::Clamp(static_cast<float>(Loc.X) + Attacker->Facing * 120.0f,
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
    const bool Down=State==EFighterState::Knockdown || State==EFighterState::KO;
    const bool Guarding=bBlocking||State==EFighterState::Blockstun;
    const bool Stunned=State==EFighterState::Hitstun || State==EFighterState::GuardBreak;
    const FString Phase=GetMovePhase();
    const bool Striking=Phase==TEXT("active");
    const bool Sweep=Striking && CurrentMove==EMoveId::Sweep;
    const float Reach=Striking ? GetMoveTable()[CurrentMove].RangeCm-30.f : Phase==TEXT("startup")? 10.f:45.f;
    const float Lean=Stunned?-22.f:Striking?15.f:0.f;
    const float Z=Down?-66.f:Guarding?-12.f:0.f;
    BodyMesh->SetRelativeLocation(FVector(Lean*.5f,0,Z+5));
    BodyMesh->SetRelativeRotation(FRotator(Down?82.f:-Lean,0,0));
    BodyMesh->SetRelativeScale3D(FVector(.57,.54,.81));
    HeadMesh->SetRelativeLocation(FVector(Down?-52:Lean,0,Z+(Down?4:66)));
    const FVector F(Down?20:Guarding?34:Sweep?23:Reach,-22,Z+(Down?2:Guarding?62:34));
    const FVector B(Down?-20:Guarding?32:17,24,Z+(Down?3:Guarding?40:49));
    FistMesh->SetRelativeLocation(F); RearFist->SetRelativeLocation(B);
    auto Link=[](UStaticMeshComponent* Part,FVector A,FVector End,float Width){
        Part->SetRelativeLocation((A+End)*.5);
        Part->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,(End-A).GetSafeNormal()));
        Part->SetRelativeScale3D(FVector(Width,Width,(End-A).Size()*.01+.08));
    };
    Link(LeadArm,FVector(Lean,-18,Z+25),F,.19f);
    Link(RearArm,FVector(Lean,18,Z+25),B,.20f);
    Link(LeadLeg,FVector(9,-12,Z-20),FVector(Down?63:Sweep?Reach:31,-12,Sweep?-55:-86),.25f);
    Link(RearLeg,FVector(-9,12,Z-20),FVector(Down?55:-32,12,-86),.26f);
}
