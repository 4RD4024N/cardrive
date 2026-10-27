#pragma once

#include "CoreMinimal.h"
#include "CarDrivePawn.h"
#include "CarDriveRallyPawn.generated.h"

/** Ralli: Spor gövdesi, dört çeker, yüksek devirli turbo 4 silindir, kısa vites geçişleri. */
UCLASS()
class CARDRIVE_API ACarDriveRallyPawn : public ACarDrivePawn
{
	GENERATED_BODY()

public:
	ACarDriveRallyPawn();
};
