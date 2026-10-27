#include "CarDriveHUD.h"
#include "CarDrivePawn.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

void ACarDriveHUD::DrawHUD()
{
	Super::DrawHUD();

	const ACarDrivePawn* Car = Cast<ACarDrivePawn>(GetOwningPawn());
	if (!Car || !Canvas)
	{
		return;
	}

	const int32 Gear = Car->GetCurrentGear();
	const FString GearText = Gear < 0 ? TEXT("R") : (Gear == 0 ? TEXT("N") : FString::FromInt(Gear));
	const FString Text = FString::Printf(TEXT("%d km/s   Vites: %s   %d RPM"),
		FMath::RoundToInt(FMath::Abs(Car->GetSpeedKmh())), *GearText, FMath::RoundToInt(Car->GetEngineRPM()));

	DrawText(Text, FLinearColor::White, 40.f, Canvas->SizeY - 80.f, GEngine->GetLargeFont());
}
