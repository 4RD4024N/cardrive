#include "CarDriveGameMode.h"
#include "CarDriveEngineSampleBank.h"
#include "CarDriveEngineSoundComponent.h"
#include "CarDriveGameUserSettings.h"
#include "CarDriveHUD.h"
#include "CarDrivePawn.h"
#include "CarDrivePlayerController.h"
#include "CarDriveWeatherController.h"

#include "Async/Async.h"
#include "Engine/World.h"

ACarDriveGameMode::ACarDriveGameMode()
{
	// Mesh'li araç için BP_CarDriveGameMode kullanılır (DefaultPawnClass = BP_Car).
	DefaultPawnClass = ACarDrivePawn::StaticClass();
	PlayerControllerClass = ACarDrivePlayerController::StaticClass();
	HUDClass = ACarDriveHUD::StaticClass();
}

void ACarDriveGameMode::StartPlay()
{
	// Haritaya elle yerleştirilmemişse hava kontrolcüsünü oluştur (BeginPlay, StartPlay içinde dağıtılır).
	if (!ACarDriveWeatherController::Find(this))
	{
		GetWorld()->SpawnActor<ACarDriveWeatherController>();
	}

	// Motor sesi kayıtlarının analizi birkaç saniye sürer: tüm araçlarınkini şimdiden arka planda yükle,
	// araç değişince hemen hazır olsun (sonuçlar önbellekte kalır)
	// Tek görevde sırayla: önce oyuncunun başlangıç aracı, sonra menü sırası
	const UCarDriveGameUserSettings* Settings = UCarDriveGameUserSettings::Get();
	const int32 First = Settings && AvailableCars.IsValidIndex(Settings->GetSelectedCar()) ? Settings->GetSelectedCar() : 0;
	TArray<FName> Banks;
	for (int32 Offset = 0; Offset < AvailableCars.Num(); ++Offset)
	{
		const TSubclassOf<ACarDrivePawn>& Car = AvailableCars[(First + Offset) % AvailableCars.Num()];
		const UCarDriveEngineSoundComponent* Sound = Car ? Car->GetDefaultObject<ACarDrivePawn>()->FindComponentByClass<UCarDriveEngineSoundComponent>() : nullptr;
		if (Sound && !Sound->SampleBank.IsNone())
		{
			Banks.AddUnique(Sound->SampleBank);
		}
	}
	Async(EAsyncExecution::ThreadPool, [Banks]()
	{
		for (const FName Bank : Banks)
		{
			FCarDriveEngineSampleBank::LoadBank(Bank);
		}
	});

	Super::StartPlay();
}

UClass* ACarDriveGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	const UCarDriveGameUserSettings* Settings = UCarDriveGameUserSettings::Get();
	const int32 Selected = Settings ? Settings->GetSelectedCar() : 0;
	if (AvailableCars.IsValidIndex(Selected) && AvailableCars[Selected])
	{
		return AvailableCars[Selected];
	}
	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

void ACarDriveGameMode::SwitchCar(APlayerController* PlayerController, int32 CarIndex)
{
	if (!PlayerController || !AvailableCars.IsValidIndex(CarIndex) || !AvailableCars[CarIndex])
	{
		return;
	}

	FTransform SpawnTransform;
	if (APawn* OldPawn = PlayerController->GetPawn())
	{
		// Yerinde, dik ve biraz yukarıda (farklı yükseklikteki araçlar zemine gömülmesin)
		SpawnTransform = FTransform(FRotator(0.f, OldPawn->GetActorRotation().Yaw, 0.f), OldPawn->GetActorLocation() + FVector(0.f, 0.f, 80.f));
		PlayerController->UnPossess();
		OldPawn->Destroy();
	}
	else if (AActor* Start = FindPlayerStart(PlayerController))
	{
		SpawnTransform = Start->GetActorTransform();
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (APawn* NewPawn = GetWorld()->SpawnActor<APawn>(AvailableCars[CarIndex], SpawnTransform, Params))
	{
		PlayerController->Possess(NewPawn);
	}
}
