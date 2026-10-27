#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CarDriveWeatherController.generated.h"

class ADirectionalLight;
class AExponentialHeightFog;
class APostProcessVolume;
class ASkyLight;
class AVolumetricCloud;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMaterialParameterCollection;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ECarDriveWeather : uint8
{
	Clear,
	PartlyCloudy,
	Overcast,
	Foggy,
	Rain,
	Storm,
	Snow,
	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class ECarDriveTimeOfDay : uint8
{
	Morning,
	Noon,
	Afternoon,
	Sunset,
	Night,
	Count UMETA(Hidden)
};

/** Hava + saatten türetilen sahne değerleri; geçişlerde alan alan yumuşatılır. */
struct FCarDriveAtmosphere
{
	float SunPitch = -22.f;
	float SunYaw = 35.f;
	float SunIntensity = 75000.f;
	float SunTemperature = 6200.f;
	float SunSourceAngle = 1.f;
	float SkyLightIntensity = 1.f;
	float CloudCoverage = -0.5f;
	float CloudDensity = 0.008f;
	float StormClouds = 0.f;
	float FogDensity = 0.02f;
	float FogHeightFalloff = 0.2f;
	float VolumetricFogExtinction = 0.6f;
	/** Sisin sabit saçılma renginin çarpanı; ışıktan bağımsız olduğu için gece kısılmalı. */
	float FogInscatteringScale = 1.f;
	float ExposureMin = 13.5f;
	float ExposureMax = 15.f;
	float Wetness = 0.f;
	float Rain = 0.f;
	float Snow = 0.f;

	/** Her alanı Target'a yaklaştırır; hepsi yeterince yakınsa true döner. */
	bool InterpTo(const FCarDriveAtmosphere& Target, float DeltaTime, float Speed);
};

/**
 * Sahnedeki güneş, gökyüzü ışığı, sis, bulut ve post-process'i hava durumu + günün saatine göre sürer.
 * Yağmur/karı kamerayı takip eden iki silindir katmanla, ıslaklık/kar örtüsünü MPC_Weather üzerinden yüzey
 * malzemelerine verir. GameMode haritada yoksa otomatik oluşturur. Duraklatılmışken de çalışır (menüde önizleme).
 */
UCLASS()
class CARDRIVE_API ACarDriveWeatherController : public AActor
{
	GENERATED_BODY()

public:
	ACarDriveWeatherController();

	static ACarDriveWeatherController* Find(const UObject* WorldContextObject);

	static FText GetWeatherDisplayName(ECarDriveWeather InWeather);
	static FText GetTimeOfDayDisplayName(ECarDriveTimeOfDay InTimeOfDay);

	UFUNCTION(BlueprintCallable, Category = "CarDrive|Weather")
	void SetWeather(ECarDriveWeather NewWeather, bool bInstant = false);

	UFUNCTION(BlueprintCallable, Category = "CarDrive|Weather")
	void SetTimeOfDay(ECarDriveTimeOfDay NewTimeOfDay, bool bInstant = false);

	UFUNCTION(BlueprintPure, Category = "CarDrive|Weather")
	ECarDriveWeather GetWeather() const { return Weather; }

	UFUNCTION(BlueprintPure, Category = "CarDrive|Weather")
	ECarDriveTimeOfDay GetTimeOfDay() const { return TimeOfDay; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Weather")
	ECarDriveWeather InitialWeather = ECarDriveWeather::Clear;

	UPROPERTY(EditAnywhere, Category = "Weather")
	ECarDriveTimeOfDay InitialTimeOfDay = ECarDriveTimeOfDay::Afternoon;

	/** Geçiş hızı (FInterpTo); 0.7 ≈ birkaç saniyede tamamlanır. */
	UPROPERTY(EditAnywhere, Category = "Weather", meta = (ClampMin = "0.05"))
	float TransitionSpeed = 0.7f;

	UPROPERTY(EditAnywhere, Category = "Weather")
	TSoftObjectPtr<UMaterialParameterCollection> WeatherParameters;

	UPROPERTY(EditAnywhere, Category = "Weather")
	TSoftObjectPtr<UMaterialInterface> PrecipitationMaterial;

	UPROPERTY(VisibleAnywhere, Category = "Weather")
	TObjectPtr<UStaticMeshComponent> PrecipitationNear;

	UPROPERTY(VisibleAnywhere, Category = "Weather")
	TObjectPtr<UStaticMeshComponent> PrecipitationFar;

private:
	void FindSceneActors();
	void ApplyAtmosphere(const FCarDriveAtmosphere& State);
	FCarDriveAtmosphere ComputeTarget() const;
	void UpdateLightning(float DeltaSeconds);
	void FollowCamera();

	UPROPERTY()
	TObjectPtr<ADirectionalLight> Sun;

	UPROPERTY()
	TObjectPtr<ASkyLight> SkyLight;

	UPROPERTY()
	TObjectPtr<AExponentialHeightFog> HeightFog;

	UPROPERTY()
	TObjectPtr<AVolumetricCloud> Clouds;

	UPROPERTY()
	TObjectPtr<APostProcessVolume> PostProcess;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CloudMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialParameterCollection> LoadedWeatherParameters;

	FLinearColor BaseFogInscattering = FLinearColor::Black;
	FLinearColor BaseFogDirectionalInscattering = FLinearColor::Black;

	FCarDriveAtmosphere Current;
	FCarDriveAtmosphere Target;
	bool bTransitioning = false;

	ECarDriveWeather Weather = ECarDriveWeather::Clear;
	ECarDriveTimeOfDay TimeOfDay = ECarDriveTimeOfDay::Afternoon;

	float NextLightningTime = 6.f;
	float LightningFlash = 0.f;
};
