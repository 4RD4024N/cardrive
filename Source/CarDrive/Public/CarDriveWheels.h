#pragma once

#include "CoreMinimal.h"
#include "ChaosVehicleWheel.h"
#include "CarDriveWheels.generated.h"

/** Ön tekerlek: direksiyonla döner, el freninden etkilenmez. */
UCLASS()
class CARDRIVE_API UCarDriveWheelFront : public UChaosVehicleWheel
{
	GENERATED_BODY()

public:
	UCarDriveWheelFront();
};

/** Arka tekerlek: el freninden etkilenir, direksiyonla dönmez. */
UCLASS()
class CARDRIVE_API UCarDriveWheelRear : public UChaosVehicleWheel
{
	GENERATED_BODY()

public:
	UCarDriveWheelRear();
};
