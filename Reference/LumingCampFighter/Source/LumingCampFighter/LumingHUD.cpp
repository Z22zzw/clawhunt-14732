// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
#include "LumingHUD.h"
#include "LumingGameMode.h"
#include "FighterActor.h"
#include "StageProgression.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

#include "LanternStage.inl"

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
	LanternCamp::Sheet art(Canvas,GetWorld()->GetTimeSeconds());
    const int32 StageId=FMath::Clamp(GM->GetCurrentStage(),1,3);
    art.Back(StageId,GM->IsBonusMode());
    art.Fighter(E,false,GM->IsBonusMode()?4:StageId);
    art.Fighter(P,true,StageId);
    art.Overlay(GM,P,E);
}
