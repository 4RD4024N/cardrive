#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "CarDriveGameUserSettings.generated.h"

/** Kenar yumuşatma yöntemi; değerler r.AntiAliasingMethod ile aynı. */
UENUM(BlueprintType)
enum class ECarDriveAntiAliasing : uint8
{
	None = 0,
	FXAA = 1,
	TAA = 2,
	TSR = 4
};

/**
 * Motorun kalite/çözünürlük ayarlarına ek olarak hareket bulanıklığı, AA yöntemi ve
 * Lumen donanımsal ışın izlemeyi saklar. DefaultEngine.ini > GameUserSettingsClassName ile etkin.
 */
UCLASS(config = GameUserSettings, configdonotcheckdefaults)
class CARDRIVE_API UCarDriveGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UCarDriveGameUserSettings();

	static UCarDriveGameUserSettings* Get();

	/** GPU + RHI ışın izlemeyi destekliyor ve r.RayTracing açık mı (başlangıçta belirlenir). */
	static bool IsHardwareRayTracingSupported();

	virtual void SetToDefaults() override;
	virtual void LoadSettings(bool bForceReload = false) override;
	virtual void ApplyNonResolutionSettings() override;

	/** Uygulanmamış değişiklikleri geri al (menü "Uygula" denmeden kapatıldığında). */
	void RevertUnappliedChanges();

	UFUNCTION(BlueprintCallable, Category = "Settings")
	void SetMotionBlurEnabled(bool bEnabled) { bMotionBlur = bEnabled; }

	UFUNCTION(BlueprintPure, Category = "Settings")
	bool IsMotionBlurEnabled() const { return bMotionBlur; }

	UFUNCTION(BlueprintCallable, Category = "Settings")
	void SetHardwareRayTracingEnabled(bool bEnabled) { bHardwareRayTracing = bEnabled; }

	UFUNCTION(BlueprintPure, Category = "Settings")
	bool IsHardwareRayTracingEnabled() const { return bHardwareRayTracing; }

	UFUNCTION(BlueprintCallable, Category = "Settings")
	void SetAntiAliasingMethod(ECarDriveAntiAliasing Method) { AntiAliasingMethod = Method; }

	UFUNCTION(BlueprintPure, Category = "Settings")
	ECarDriveAntiAliasing GetAntiAliasingMethod() const { return AntiAliasingMethod; }

	/** ACarDriveGameMode::AvailableCars içindeki indeks; grafik ayarlarından bağımsız, hemen kaydedilir. */
	UFUNCTION(BlueprintCallable, Category = "Settings")
	void SetSelectedCar(int32 Index) { SelectedCar = Index; }

	UFUNCTION(BlueprintPure, Category = "Settings")
	int32 GetSelectedCar() const { return SelectedCar; }

private:
	UPROPERTY(config)
	int32 SelectedCar = 0;

	UPROPERTY(config)
	bool bMotionBlur;

	UPROPERTY(config)
	bool bHardwareRayTracing;

	UPROPERTY(config)
	ECarDriveAntiAliasing AntiAliasingMethod;

	// Son uygulanan değerler (RevertUnappliedChanges için)
	bool bAppliedMotionBlur = true;
	bool bAppliedHardwareRayTracing = true;
	ECarDriveAntiAliasing AppliedAntiAliasingMethod = ECarDriveAntiAliasing::TSR;
};
