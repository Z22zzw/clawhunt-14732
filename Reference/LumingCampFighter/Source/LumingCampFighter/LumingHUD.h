// Copyright: original work for ClawHunt #14732. See ../../../SOURCE_AND_RIGHTS.md.
// ALumingHUD - procedural Canvas HUD (no UMG assets required):
// HP/guard bars, stage banner, streak + bonus-unlock indicator, controls.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "LumingHUD.generated.h"

UCLASS()
class LUMINGCAMPFIGHTER_API ALumingHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawBar(float X, float Y, float W, float H, float Ratio,
		const FLinearColor& Color, bool bRightAligned);
};
