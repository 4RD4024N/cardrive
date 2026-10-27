#include "CarDriveGameMode.h"
#include "CarDriveHUD.h"
#include "CarDrivePawn.h"

ACarDriveGameMode::ACarDriveGameMode()
{
	// Mesh atanmış bir BP_Car oluşturduktan sonra BP_CarDriveGameMode'da DefaultPawnClass'ı ona çevir.
	DefaultPawnClass = ACarDrivePawn::StaticClass();
	HUDClass = ACarDriveHUD::StaticClass();
}
