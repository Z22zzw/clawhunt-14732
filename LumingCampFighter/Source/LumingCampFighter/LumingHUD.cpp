// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
#include "LumingHUD.h"
#include "LumingGameMode.h"
#include "FighterActor.h"
#include "StageProgression.h"
#include "Engine/Canvas.h"

void ALumingHUD::DrawBar(float X, float Y, float W, float H, float Ratio,
	const FLinearColor& Color, bool bRightAligned)
{
	Ratio = FMath::Clamp(Ratio, 0.0f, 1.0f);
	DrawRect(FLinearColor(0.05f, 0.05f, 0.05f, 0.75f), X, Y, W, H);
	const float FillW = W * Ratio;
	DrawRect(Color, bRightAligned ? X + (W - FillW) : X, Y, FillW, H);
}

void ALumingHUD::DrawHUD()
{
	Super::DrawHUD();
	ALumingGameMode* GM = Cast<ALumingGameMode>(GetWorld()->GetAuthGameMode());
	if (!GM || !GM->GetPlayer() || !GM->GetEnemy() || !Canvas) { return; }
	AFighterActor* P = GM->GetPlayer();
	AFighterActor* E = GM->GetEnemy();
	const float W = Canvas->SizeX;
	UFont* Font = GEngine->GetSmallFont();

	// HP bars (player left, enemy right-aligned)
	DrawBar(40.0f, 36.0f, W * 0.38f, 22.0f,
		P->GetHp() / P->GetMaxHp(), FLinearColor(0.25f, 0.75f, 0.35f), false);
	DrawBar(W * 0.58f, 36.0f, W * 0.38f, 22.0f,
		E->GetHp() / E->GetMaxHp(), FLinearColor(0.85f, 0.30f, 0.25f), true);
	// Guard bars
	DrawBar(40.0f, 62.0f, W * 0.38f, 10.0f,
		P->GetGuard() / LumingCombat::GuardMax,
		FLinearColor(0.30f, 0.55f, 0.95f), false);
	DrawBar(W * 0.58f, 62.0f, W * 0.38f, 10.0f,
		E->GetGuard() / LumingCombat::GuardMax,
		FLinearColor(0.30f, 0.55f, 0.95f), true);

	DrawText(P->GetDisplayName(), FLinearColor::White, 40.0f, 80.0f, Font, 1.2f);
	DrawText(E->GetDisplayName(), FLinearColor::White,
		W * 0.58f, 80.0f, Font, 1.2f);
	DrawText(FString::Printf(TEXT("%d"), GM->GetTimeRemainingSeconds()),
		FLinearColor::Yellow, W * 0.49f, 36.0f, Font, 1.8f);

	// Combo / stats line
	const FFighterStats& S = P->GetStats();
	DrawText(FString::Printf(
		TEXT("命中 %d｜反击 %d｜格挡 %d｜完美格挡 %d｜最高连击 %d"),
		S.HitsLanded, S.CounterHits, S.Blocks, S.Parries, S.MaxCombo),
		FLinearColor::White, 40.0f, 108.0f, Font, 1.1f);

	// Streak / unlock indicator
	if (UStageProgression* Prog = GM->GetProgression())
	{
		DrawText(FString::Printf(TEXT("连达 %d/3｜附加挑战：%s"),
			Prog->GetStreak(),
			Prog->CanPlayBonus() ? TEXT("已解锁（结算后按 B）") : TEXT("未解锁")),
			Prog->CanPlayBonus() ? FLinearColor::Yellow : FLinearColor::Gray,
			40.0f, 132.0f, Font, 1.1f);
	}

	// Banner + sub-banner (stage intro / result)
	DrawText(GM->GetBanner(), FLinearColor::White,
		W * 0.5f - 160.0f, 170.0f, Font, 2.0f);
	DrawText(GM->GetSubBanner(), FLinearColor(0.9f, 0.9f, 0.7f),
		W * 0.5f - 260.0f, 212.0f, Font, 1.2f);

	DrawText(TEXT("A/D 移动｜S/L 防御（6帧内起防=完美格挡）｜J 快拳 K 重击 "
		"U 必杀 I 扫腿｜轻拳命中中按 U 取消必杀"),
		FLinearColor(0.75f, 0.75f, 0.75f), 40.0f, Canvas->SizeY - 40.0f,
		Font, 1.0f);
}
