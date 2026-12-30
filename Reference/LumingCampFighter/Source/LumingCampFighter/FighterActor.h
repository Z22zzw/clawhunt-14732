// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
//
// AFighterActor - one side-scrolling fighter, procedural greybox body
// (capsule + cylinder + sphere head + cube fist, engine basic shapes).
// Combat is stepped by ALumingGameMode at a fixed 60 fps; this actor
// never ticks itself, which keeps hit resolution order deterministic
// and identical to tests/headless/combat_sim.py.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CombatTypes.h"
#include "FighterActor.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS(Blueprintable)
class LUMINGCAMPFIGHTER_API AFighterActor : public AActor
{
	GENERATED_BODY()

public:
	AFighterActor();

	virtual void BeginPlay() override;

	/** Reset HP/guard/position/stats for a new stage or bonus wave. */
	UFUNCTION(BlueprintCallable, Category = "Luming|Fighter")
	void ResetForStage(float InMaxHp, float StartX, float InDamageScale,
		const FLinearColor& BodyColor, const FString& InDisplayName);

	// --- actions (called by GameMode input / EnemyBrain) ----------------
	UFUNCTION(BlueprintCallable, Category = "Luming|Fighter")
	bool StartMove(EMoveId Move);

	UFUNCTION(BlueprintCallable, Category = "Luming|Fighter")
	bool StartBlock(int32 Frame);

	UFUNCTION(BlueprintCallable, Category = "Luming|Fighter")
	void StopBlock();

	UFUNCTION(BlueprintCallable, Category = "Luming|Fighter")
	void Walk(float Direction); // -1 left, +1 right, one frame of movement

	// --- simulation ------------------------------------------------------
	/** Advance exactly one 1/60s combat frame. */
	void StepFrame(int32 Frame);

	/** Hit test for the current move (active phase + range + facing). */
	bool TryHit(AFighterActor* Defender, int32 Frame, FLumingStrikeResult& OutResult);

	/** Resolve a connecting hit. Mirrors combat_sim.apply_hit(). */
	FLumingStrikeResult ApplyHit(AFighterActor* Attacker, EMoveId Move, int32 Frame);

	// --- queries ---------------------------------------------------------
	bool IsAlive() const { return Hp > 0.0f && State != EFighterState::KO; }
	bool CanAct() const { return IsAlive() && State == EFighterState::Idle; }
	bool IsBlocking() const { return bBlocking; }
	bool MoveHasHit() const { return bMoveHasHit; }
	EMoveId GetCurrentMove() const { return CurrentMove; }
	int32 GetMoveFrame() const { return MoveFrame; }
	EFighterState GetState() const { return State; }
	float GetHp() const { return Hp; }
	float GetMaxHp() const { return MaxHp; }
	float GetGuard() const { return Guard; }
	float GetDamageScale() const { return DamageScale; }
	int32 GetFacing() const { return Facing; }
	const FFighterStats& GetStats() const { return Stats; }
	FString GetDisplayName() const { return DisplayName; }

	/** "startup" | "active" | "recovery" | "" when not attacking. */
	FString GetMovePhase() const;
	bool InCancelWindow() const;
	void FaceOpponent(const AFighterActor* Opponent);
	void HealRatio(float Ratio);
	/** Bonus-wave transition: keep HP/stats, clear state, reposition. */
	void ResetStateKeepHp(float StartX);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Luming|Fighter")
	TObjectPtr<UCapsuleComponent> Capsule;

	UPROPERTY(VisibleAnywhere, Category = "Luming|Fighter")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Luming|Fighter")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, Category = "Luming|Fighter")
	TObjectPtr<UStaticMeshComponent> FistMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeadArm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RearArm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RearFist;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeadLeg;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RearLeg;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Luming|Fighter")
	FString DisplayName = TEXT("守营人·阿鹿");

private:
	void EnterStun(EFighterState NewState, int32 Frames);
	void UpdateVisuals();

	float MaxHp = 100.0f;
	float Hp = 100.0f;
	float Guard = LumingCombat::GuardMax;
	float DamageScale = 1.0f;
	int32 Facing = 1;

	EFighterState State = EFighterState::Idle;
	int32 StateFrame = 0;
	int32 StateDuration = 0;
	EMoveId CurrentMove = EMoveId::None;
	int32 MoveFrame = 0;
	bool bMoveHasHit = false;
    bool bLandedCleanHit = false;
	bool bBlocking = false;
	int32 BlockStartFrame = -1000000;

	int32 ComboCount = 0;
	int32 LastHitFrame = -1000000;
	FFighterStats Stats;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BodyMaterial;
};
