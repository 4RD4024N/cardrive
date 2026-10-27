#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CarDriveHUD.generated.h"

/** Geçici debug HUD: hız, vites, devir. İleride UMG widget ile değiştirilecek. */
UCLASS()
class CARDRIVE_API ACarDriveHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
