#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CarDriveGameMode.generated.h"

class ACarDrivePawn;

UCLASS()
class CARDRIVE_API ACarDriveGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACarDriveGameMode();

	virtual void StartPlay() override;
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;

	const TArray<TSubclassOf<ACarDrivePawn>>& GetAvailableCars() const { return AvailableCars; }

	/** Oyuncunun aracını, mevcut konumunda (yoksa başlangıç noktasında) seçilen araçla değiştirir. */
	void SwitchCar(APlayerController* PlayerController, int32 CarIndex);

protected:
	/** Seçilebilir araçlar (menü sırası). Boşsa DefaultPawnClass kullanılır. */
	UPROPERTY(EditDefaultsOnly, Category = "CarDrive")
	TArray<TSubclassOf<ACarDrivePawn>> AvailableCars;
};
