#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CarDrivePlayerController.generated.h"

class UCarDrivePauseMenuWidget;
class UCarDriveSettingsWidget;
class UInputAction;
class UInputMappingContext;
class UUserWidget;

/** Araçtan bağımsız arayüz girdileri: Esc menüsü ve ondan açılan grafik ayarları. */
UCLASS()
class CARDRIVE_API ACarDrivePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Kapalıysa menüyü açar; ayarlardaysa menüye döner; menüdeyse oyuna döner. */
	UFUNCTION(BlueprintCallable, Category = "CarDrive|UI")
	void TogglePauseMenu();

	UFUNCTION(BlueprintPure, Category = "CarDrive|UI")
	bool IsMenuOpen() const;

	/** Seçimi kaydeder ve aracı yerinde değiştirir (GameMode::AvailableCars indeksi). */
	UFUNCTION(BlueprintCallable, Category = "CarDrive")
	void SelectCar(int32 CarIndex);

	/** CarDriveCar 0-2: Spor, Arazi, Ralli */
	UFUNCTION(Exec)
	void CarDriveCar(int32 Index);

	/** Her aracı sırayla seçip gaz programı uygular; Saved/Screenshots/CarTour'a kare, Saved/Audio/CarTour'a WAV yazar, sonra çıkar. */
	UFUNCTION(Exec)
	void CarDriveCarTour();

	// --- Konsol komutları (geliştirme) ---
	/** CarDriveWeather 0-6: Açık, Parçalı, Kapalı, Sisli, Yağmurlu, Fırtına, Karlı (anında) */
	UFUNCTION(Exec)
	void CarDriveWeather(int32 Index);

	/** CarDriveTime 0-4: Sabah, Öğle, Akşamüstü, Gün batımı, Gece (anında) */
	UFUNCTION(Exec)
	void CarDriveTime(int32 Index);

	/** Hava/saat kombinasyonlarını sırayla uygulayıp Saved/Screenshots/WeatherTour'a kare alır, sonra çıkar. */
	UFUNCTION(Exec)
	void CarDriveWeatherTour();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UCarDrivePauseMenuWidget> PauseMenuWidgetClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UCarDriveSettingsWidget> SettingsWidgetClass;

	// --- Input (boş bırakılırsa varsayılanlar oluşturulur) ---
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputMappingContext> UIMappingContext;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> TogglePauseMenuAction;

private:
	void CreateDefaultInputIfMissing();

	void OpenPauseMenu();
	void ClosePauseMenu();
	void OpenSettings();
	void CloseSettings();

	/** Widget'ı gösterir, UI girdi moduna geçer ve oyunu duraklatır. */
	void ShowMenuWidget(UUserWidget* Widget);

	void StepWeatherTour();
	void StepCarTour();

	FTimerHandle WeatherTourTimer;
	int32 WeatherTourStep = 0;

	FTimerHandle CarTourTimer;
	int32 CarTourIndex = 0;
	int32 CarTourOriginalSelection = 0;
	float CarTourTime = 0.f;
	bool bCarTourShotTaken = false;

	UPROPERTY()
	TObjectPtr<UCarDrivePauseMenuWidget> PauseMenuWidget;

	UPROPERTY()
	TObjectPtr<UCarDriveSettingsWidget> SettingsWidget;
};
