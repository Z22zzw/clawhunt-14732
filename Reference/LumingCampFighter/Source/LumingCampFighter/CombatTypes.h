// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
//
// CombatTypes.h - frame data, stage data and shared constants.
// These values MIRROR Content/Data/moves.json + stages.json (the single
// source of truth also loaded by tests/headless/combat_sim.py).
// tests/headless/test_combat.py::TestDataConsistency greps this header
// and fails if the two drift apart.
#pragma once

#include "CoreMinimal.h"
#include "CombatTypes.generated.h"

namespace LumingCombat
{
	// Simulation
	constexpr int32 FramesPerSecond = 60;
	// Defense
	constexpr int32 ParryWindowFrames = 6;          // moves.json defense.parry_window_frames
	constexpr float ChipDamageRatio = 0.1f;         // moves.json defense.chip_damage_ratio
	constexpr int32 ChipDamageMin = 1;
	constexpr float GuardMax = 100.0f;
	constexpr float GuardRegenPerSecond = 8.0f;
	constexpr int32 GuardBreakStunFrames = 90;
	// Repeat hits / combo
	constexpr float ComboScalingPerHit = 0.15f;     // moves.json combo.scaling_per_hit
	constexpr float ComboScalingFloor = 0.4f;       // moves.json combo.scaling_floor
	constexpr int32 MaxComboHitsBeforeBlowback = 8;
	constexpr int32 ComboResetGapFrames = 45;
	constexpr float CounterHitDamageRatio = 1.25f;
	constexpr int32 CounterHitExtraHitstunFrames = 6;
	// Arena (centimetres, UE units)
	constexpr float ArenaHalfWidth = 450.0f;
	constexpr float GroundZ = 90.0f;
	constexpr float WalkSpeedPerFrame = 5.5f;
}

UENUM(BlueprintType)
enum class EMoveId : uint8
{
	None,
	Light,    // 营地快拳 6f startup, cancel into Special on hit
	Heavy,    // 鹿角重击 16f startup, guard-break pressure
	Special,  // 鸣笛突进 long range, cancel target
	Sweep     // 绊索扫腿 knockdown
};

UENUM(BlueprintType)
enum class EFighterState : uint8
{
	Idle,
	Attack,
	Hitstun,
	Blockstun,
	Knockdown,
	GuardBreak,
	KO
};

UENUM(BlueprintType)
enum class EHitOutcome : uint8
{
	None,
	Hit,
	Blocked,
	Parried,
	GuardBreak,
	AlreadyKO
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

/** Frame-data table. Must stay identical to Content/Data/moves.json. */
inline const TMap<EMoveId, FMoveData>& GetMoveTable()
{
	static const TMap<EMoveId, FMoveData> Table = []()
	{
		TMap<EMoveId, FMoveData> T;
		auto Make = [](const TCHAR* Name, float Dmg, int32 Su, int32 Act, int32 Rec,
			float Range, int32 Hs, int32 Bs, float Guard, float Push,
			int32 CxlS, int32 CxlE, bool bKd)
		{
			FMoveData M;
			M.DisplayName = Name; M.Damage = Dmg; M.Startup = Su; M.Active = Act;
			M.Recovery = Rec; M.RangeCm = Range; M.Hitstun = Hs; M.Blockstun = Bs;
			M.GuardDamage = Guard; M.PushbackCm = Push;
			M.CancelStart = CxlS; M.CancelEnd = CxlE; M.bKnockdown = bKd;
			return M;
		};
		//            name          dmg  su act rec range   hs  bs guard  push   cxlS cxlE kd
		T.Add(EMoveId::Light,   Make(TEXT("营地快拳"), 6.0f,  6, 4, 10, 115.0f, 14,  9,  8.0f, 18.0f,  8, 14, false));
		T.Add(EMoveId::Heavy,   Make(TEXT("鹿角重击"), 13.0f, 16, 5, 24, 130.0f, 24, 16, 22.0f, 42.0f, -1, -1, false));
		T.Add(EMoveId::Special, Make(TEXT("鸣笛突进"), 10.0f, 12, 8, 20, 210.0f, 20, 13, 16.0f, 30.0f, -1, -1, false));
		T.Add(EMoveId::Sweep,   Make(TEXT("绊索扫腿"), 8.0f,  11, 4, 22, 125.0f, 30, 11, 12.0f, 25.0f, -1, -1, true));
		return T;
	}();
	return Table;
}

USTRUCT(BlueprintType)
struct FStageData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 StageId = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString StageName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Focus; // defense|timing|repeat_hits
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString EnemyName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EnemyHp = 70.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EnemyAggression = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EnemyBlockChance = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 EnemyReactionFrames = 22;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EnemyDamageScale = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TimeLimitSeconds = 90;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TargetScore = 600;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString ObjectiveLabel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ObjectiveThreshold = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor EnemyColor = FLinearColor::Red;
};

/** Stage table. Must stay identical to Content/Data/stages.json. */
inline const TArray<FStageData>& GetStageTable()
{
	static const TArray<FStageData> Table = []()
	{
		TArray<FStageData> T;
		FStageData S1; S1.StageId = 1; S1.StageName = TEXT("第一阶段·守营门");
		S1.Focus = TEXT("defense"); S1.EnemyName = TEXT("闯营野猪傀儡");
		S1.EnemyHp = 70.0f; S1.EnemyAggression = 0.35f; S1.EnemyBlockChance = 0.15f;
		S1.EnemyReactionFrames = 22; S1.EnemyDamageScale = 0.8f;
		S1.TimeLimitSeconds = 90; S1.TargetScore = 600;
		S1.ObjectiveLabel = TEXT("成功防御（格挡或完美格挡）至少 3 次");
		S1.ObjectiveThreshold = 3; S1.EnemyColor = FLinearColor(0.55f, 0.30f, 0.15f);
		T.Add(S1);

		FStageData S2; S2.StageId = 2; S2.StageName = TEXT("第二阶段·林间试炼");
		S2.Focus = TEXT("timing"); S2.EnemyName = TEXT("林间猎手傀儡");
		S2.EnemyHp = 95.0f; S2.EnemyAggression = 0.55f; S2.EnemyBlockChance = 0.35f;
		S2.EnemyReactionFrames = 15; S2.EnemyDamageScale = 1.0f;
		S2.TimeLimitSeconds = 90; S2.TargetScore = 750;
		S2.ObjectiveLabel = TEXT("打出反击命中（Counter Hit）至少 2 次");
		S2.ObjectiveThreshold = 2; S2.EnemyColor = FLinearColor(0.15f, 0.45f, 0.25f);
		T.Add(S2);

		FStageData S3; S3.StageId = 3; S3.StageName = TEXT("第三阶段·夜巡首领");
		S3.Focus = TEXT("repeat_hits"); S3.EnemyName = TEXT("夜巡首领·老獾");
		S3.EnemyHp = 130.0f; S3.EnemyAggression = 0.75f; S3.EnemyBlockChance = 0.50f;
		S3.EnemyReactionFrames = 10; S3.EnemyDamageScale = 1.2f;
		S3.TimeLimitSeconds = 99; S3.TargetScore = 900;
		S3.ObjectiveLabel = TEXT("单次连段至少 4 连击");
		S3.ObjectiveThreshold = 4; S3.EnemyColor = FLinearColor(0.25f, 0.20f, 0.55f);
		T.Add(S3);
		return T;
	}();
	return Table;
}

USTRUCT(BlueprintType)
struct FLumingStrikeResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) EHitOutcome Outcome = EHitOutcome::None;
	UPROPERTY(BlueprintReadOnly) float Damage = 0.0f;
	UPROPERTY(BlueprintReadOnly) bool bCounterHit = false;
	UPROPERTY(BlueprintReadOnly) int32 ComboCount = 0;
	UPROPERTY(BlueprintReadOnly) bool bGuardBroken = false;
	UPROPERTY(BlueprintReadOnly) bool bBlowback = false;
	UPROPERTY(BlueprintReadOnly) bool bKO = false;
};

USTRUCT(BlueprintType)
struct FFighterStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) int32 HitsLanded = 0;
	UPROPERTY(BlueprintReadOnly) int32 CounterHits = 0;
	UPROPERTY(BlueprintReadOnly) int32 Blocks = 0;
	UPROPERTY(BlueprintReadOnly) int32 Parries = 0;
	UPROPERTY(BlueprintReadOnly) int32 MaxCombo = 0;
	UPROPERTY(BlueprintReadOnly) float DamageDealt = 0.0f;
};
