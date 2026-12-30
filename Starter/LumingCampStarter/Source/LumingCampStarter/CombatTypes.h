// Starter stub - original work for ClawHunt #14732.
// Enums/structs are given; constants and tables are TODO (see
// ../../Content/Data/*.template.json and ../../../docs/01-original-requirements.md).
#pragma once

#include "CoreMinimal.h"
#include "CombatTypes.generated.h"

namespace LumingCombat
{
	constexpr int32 FramesPerSecond = 60;
	// TODO: ParryWindowFrames, ChipDamageRatio, GuardMax,
	// GuardBreakStunFrames, ComboScalingPerHit/Floor,
	// MaxComboHitsBeforeBlowback, ComboResetGapFrames,
	// CounterHitDamageRatio / ExtraHitstunFrames.
}

UENUM(BlueprintType)
enum class EMoveId : uint8 { None, Light, Heavy, Special, Sweep };

UENUM(BlueprintType)
enum class EFighterState : uint8
{
	Idle, Attack, Hitstun, Blockstun, Knockdown, GuardBreak, KO
};

USTRUCT(BlueprintType)
struct FMoveData
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Damage = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Startup = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Active = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Recovery = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RangeCm = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Hitstun = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Blockstun = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GuardDamage = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PushbackCm = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 CancelStart = -1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 CancelEnd = -1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bKnockdown = false;
	int32 TotalFrames() const { return Startup + Active + Recovery; }
};

// TODO: GetMoveTable() with the four moves from moves.template.json.
// TODO: FStageData + GetStageTable() for the three stages.
