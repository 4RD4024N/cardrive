#pragma once

#include "CoreMinimal.h"
#include "CarDrivePawn.h"
#include "CarDriveExtraCars.generated.h"

// SportsCar gövdesini kullanan ek araçlar: fizik, motor ve ses bankası farklı; boya BP'de (setup_test_track.py → CARS).

/** Lamborghini tipi V12: dört çeker, 8500 devir. Banka: V12 (Aventador S + SVJ). */
UCLASS()
class CARDRIVE_API ACarDriveV12Pawn : public ACarDrivePawn
{
	GENERATED_BODY()

public:
	ACarDriveV12Pawn();
};

/** Drag Supra: 2JZ sıralı 6, büyük turbo, çok yüksek tork. Banka: Supra. */
UCLASS()
class CARDRIVE_API ACarDriveSupraPawn : public ACarDrivePawn
{
	GENERATED_BODY()

public:
	ACarDriveSupraPawn();
};

/** Sedan: atmosferik V10, arkadan itiş. Banka: M5 (E60). */
UCLASS()
class CARDRIVE_API ACarDriveSedanPawn : public ACarDrivePawn
{
	GENERATED_BODY()

public:
	ACarDriveSedanPawn();
};

/** GT: yüksek devirli boxer 6. Banka: GT3 (sadece gaz patlatmaları, düşük devir sentezle). */
UCLASS()
class CARDRIVE_API ACarDriveGTPawn : public ACarDrivePawn
{
	GENERATED_BODY()

public:
	ACarDriveGTPawn();
};

/** Klasik yarış arabası: kaba, düzensiz V8. Banka: Classic. */
UCLASS()
class CARDRIVE_API ACarDriveClassicPawn : public ACarDrivePawn
{
	GENERATED_BODY()

public:
	ACarDriveClassicPawn();
};

/** Kompakt boxer 4 (FR-S/GT86 tipi): hafif, düşük tork. Banka: Boxer. */
UCLASS()
class CARDRIVE_API ACarDriveBoxerPawn : public ACarDrivePawn
{
	GENERATED_BODY()

public:
	ACarDriveBoxerPawn();
};

/** Tuner: turbolu 4 silindir, dört çeker. Banka: Tuner. */
UCLASS()
class CARDRIVE_API ACarDriveTunerPawn : public ACarDrivePawn
{
	GENERATED_BODY()

public:
	ACarDriveTunerPawn();
};

/** Kas arabası: büyük hacimli V8, arkadan itiş. Banka: Muscle. */
UCLASS()
class CARDRIVE_API ACarDriveMusclePawn : public ACarDrivePawn
{
	GENERATED_BODY()

public:
	ACarDriveMusclePawn();
};
