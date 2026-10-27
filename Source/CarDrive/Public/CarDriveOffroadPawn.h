#pragma once

#include "CoreMinimal.h"
#include "CarDrivePawn.h"
#include "CarDriveOffroadPawn.generated.h"

/** Arazi aracı: 4x4, uzun süspansiyon, düşük devirli turbo dizel V6. Mesh'ler BP_Car_Offroad'da. */
UCLASS()
class CARDRIVE_API ACarDriveOffroadPawn : public ACarDrivePawn
{
	GENERATED_BODY()

public:
	ACarDriveOffroadPawn();
};
