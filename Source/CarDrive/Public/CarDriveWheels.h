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

/** Arazi aracı ön tekerleği: büyük, uzun süspansiyonlu, motordan güç alır (4x4). */
UCLASS()
class CARDRIVE_API UCarDriveWheelOffroadFront : public UChaosVehicleWheel
{
	GENERATED_BODY()

public:
	UCarDriveWheelOffroadFront();
};

/** Arazi aracı arka tekerleği. */
UCLASS()
class CARDRIVE_API UCarDriveWheelOffroadRear : public UChaosVehicleWheel
{
	GENERATED_BODY()

public:
	UCarDriveWheelOffroadRear();
};
