#include "CarDriveWeatherController.h"
#include "CarDrive.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "CarDriveWeather"

namespace CarDriveWeather
{
	struct FTimePreset
	{
		float SunPitch;
		float SunYaw;
		float SunIntensity;    // lux
		float SunTemperature;  // K
		float ExposureMin;     // EV100
		float ExposureMax;
		float FogInscatteringScale;
		float ExposureOffsetScale; // havanın pozlama ofsetinin bu saatteki etkisi
	};

	struct FWeatherPreset
	{
		float CloudCoverage;
		float CloudDensity;
		float StormClouds;
		float SunMultiplier;
		float SunSourceAngle;
		float SkyLightIntensity;
		float FogDensity;
		float FogHeightFalloff;
		float VolumetricFogExtinction;
		float ExposureOffset;
		float Wetness;
		float Rain;
		float Snow;
	};

	// Gece: güneş ışığı ay ışığı gibi kullanılır (düşük şiddet, soğuk renk).
	const FTimePreset TimePresets[] = {
		/* Morning   */ { -12.f,  80.f,  30000.f, 4600.f, 12.0f, 13.5f, 0.6f,   1.0f },
		/* Noon      */ { -65.f, 160.f, 100000.f, 6000.f, 14.5f, 15.5f, 1.0f,   1.0f },
		/* Afternoon */ { -22.f,  35.f,  75000.f, 6200.f, 13.5f, 15.0f, 1.0f,   1.0f },
		/* Sunset    */ {  -3.f, 250.f,  12000.f, 3000.f, 10.5f, 12.0f, 0.25f,  0.8f },
		/* Night     */ { -45.f, 200.f,      0.5f, 9500.f,  1.5f,  2.5f, 0.002f, 0.35f },
	};

	const FWeatherPreset WeatherPresets[] = {
		//                 Cover  Dens    Storm Sun   Angle Sky   Fog    Falloff VolExt ExpOff Wet   Rain  Snow
		/* Clear        */ { -0.5f, 0.008f, 0.f, 1.00f,  1.f, 1.0f, 0.010f, 0.20f, 0.6f,  0.0f, 0.0f, 0.0f, 0.f },
		/* PartlyCloudy */ { -0.1f, 0.010f, 0.f, 0.90f,  1.5f, 1.0f, 0.014f, 0.20f, 0.8f, -0.4f, 0.0f, 0.0f, 0.f },
		/* Overcast     */ {  0.7f, 0.020f, 0.f, 0.12f,  8.f, 1.2f, 0.025f, 0.15f, 1.0f, -2.5f, 0.0f, 0.0f, 0.f },
		/* Foggy        */ {  0.4f, 0.015f, 0.f, 0.25f,  5.f, 1.2f, 0.120f, 0.08f, 3.0f, -2.0f, 0.25f, 0.0f, 0.f },
		/* Rain         */ { 0.85f, 0.025f, 0.f, 0.06f, 10.f, 1.2f, 0.050f, 0.12f, 1.5f, -3.0f, 1.0f, 0.75f, 0.f },
		/* Storm        */ {  1.0f, 0.030f, 1.f, 0.03f, 12.f, 1.1f, 0.070f, 0.10f, 2.0f, -3.5f, 1.0f, 1.0f, 0.f },
		/* Snow         */ {  0.7f, 0.020f, 0.f, 0.15f,  8.f, 1.2f, 0.050f, 0.12f, 1.5f, -1.8f, 0.15f, 0.0f, 1.f },
	};

	static_assert(UE_ARRAY_COUNT(TimePresets) == static_cast<int32>(ECarDriveTimeOfDay::Count));
	static_assert(UE_ARRAY_COUNT(WeatherPresets) == static_cast<int32>(ECarDriveWeather::Count));

	const FName CloudCoverageParam(TEXT("Cloud_GlobalCoverage"));
	const FName CloudDensityParam(TEXT("Cloud_GlobalDensity"));
	const FName StormCloudsParam(TEXT("StormClouds"));
	const FName WetnessParam(TEXT("Wetness"));
	const FName RainParam(TEXT("Rain"));
	const FName SnowParam(TEXT("Snow"));

	template <typename T>
	T* FindFirstActor(UWorld* World)
	{
		TActorIterator<T> It(World);
		return It ? *It : nullptr;
	}
}

bool FCarDriveAtmosphere::InterpTo(const FCarDriveAtmosphere& To, float DeltaTime, float Speed)
{
	bool bDone = true;
	auto Step = [&](float& Value, float Goal, float Tolerance)
	{
		Value = FMath::FInterpTo(Value, Goal, DeltaTime, Speed);
		if (FMath::Abs(Value - Goal) > Tolerance)
		{
			bDone = false;
		}
		else
		{
			Value = Goal;
		}
	};

	Step(SunPitch, To.SunPitch, 0.05f);
	Step(SunYaw, To.SunYaw, 0.05f);
	// Şiddet logaritmik algılanır; gece/gündüz geçişinde göreli tolerans
	Step(SunIntensity, To.SunIntensity, FMath::Max(0.01f, To.SunIntensity * 0.005f));
	Step(SunTemperature, To.SunTemperature, 5.f);
	Step(SunSourceAngle, To.SunSourceAngle, 0.01f);
	Step(SkyLightIntensity, To.SkyLightIntensity, 0.005f);
	Step(CloudCoverage, To.CloudCoverage, 0.002f);
	Step(CloudDensity, To.CloudDensity, 0.0001f);
	Step(StormClouds, To.StormClouds, 0.002f);
	Step(FogDensity, To.FogDensity, 0.0002f);
	Step(FogHeightFalloff, To.FogHeightFalloff, 0.001f);
	Step(VolumetricFogExtinction, To.VolumetricFogExtinction, 0.005f);
	Step(FogInscatteringScale, To.FogInscatteringScale, FMath::Max(0.0005f, To.FogInscatteringScale * 0.01f));
	Step(ExposureMin, To.ExposureMin, 0.01f);
	Step(ExposureMax, To.ExposureMax, 0.01f);
	Step(Wetness, To.Wetness, 0.002f);
	Step(Rain, To.Rain, 0.002f);
	Step(Snow, To.Snow, 0.002f);
	return bDone;
}

ACarDriveWeatherController::ACarDriveWeatherController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	WeatherParameters = TSoftObjectPtr<UMaterialParameterCollection>(FSoftObjectPath(TEXT("/Game/CarDrive/Materials/MPC_Weather.MPC_Weather")));
	PrecipitationMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/CarDrive/Materials/M_Precipitation.M_Precipitation")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	// İki katman (6 m ve 15 m yarıçap): desen dünya koordinatlı olduğu için katmanlar arası paralaks oluşur.
	auto MakeLayer = [this](const TCHAR* Name, const FVector& Scale)
	{
		UStaticMeshComponent* Layer = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Layer->SetupAttachment(RootComponent);
		Layer->SetStaticMesh(Cylinder.Object);
		Layer->SetRelativeScale3D(Scale);
		Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Layer->SetCastShadow(false);
		Layer->SetVisibility(false);
		Layer->bVisibleInRayTracing = false;
		Layer->SetGenerateOverlapEvents(false);
		return Layer;
	};
	PrecipitationNear = MakeLayer(TEXT("PrecipitationNear"), FVector(12.f, 12.f, 16.f));
	PrecipitationFar = MakeLayer(TEXT("PrecipitationFar"), FVector(30.f, 30.f, 24.f));
}

ACarDriveWeatherController* ACarDriveWeatherController::Find(const UObject* WorldContextObject)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return nullptr;
	}

	return CarDriveWeather::FindFirstActor<ACarDriveWeatherController>(World);
}

FText ACarDriveWeatherController::GetWeatherDisplayName(ECarDriveWeather InWeather)
{
	switch (InWeather)
	{
	case ECarDriveWeather::Clear:        return LOCTEXT("Clear", "Açık");
	case ECarDriveWeather::PartlyCloudy: return LOCTEXT("PartlyCloudy", "Parçalı bulutlu");
	case ECarDriveWeather::Overcast:     return LOCTEXT("Overcast", "Kapalı");
	case ECarDriveWeather::Foggy:        return LOCTEXT("Foggy", "Sisli");
	case ECarDriveWeather::Rain:         return LOCTEXT("Rain", "Yağmurlu");
	case ECarDriveWeather::Storm:        return LOCTEXT("Storm", "Fırtına");
	case ECarDriveWeather::Snow:         return LOCTEXT("Snow", "Karlı");
	default:                             return FText::GetEmpty();
	}
}

FText ACarDriveWeatherController::GetTimeOfDayDisplayName(ECarDriveTimeOfDay InTimeOfDay)
{
	switch (InTimeOfDay)
	{
	case ECarDriveTimeOfDay::Morning:   return LOCTEXT("Morning", "Sabah");
	case ECarDriveTimeOfDay::Noon:      return LOCTEXT("Noon", "Öğle");
	case ECarDriveTimeOfDay::Afternoon: return LOCTEXT("Afternoon", "Akşamüstü");
	case ECarDriveTimeOfDay::Sunset:    return LOCTEXT("Sunset", "Gün batımı");
	case ECarDriveTimeOfDay::Night:     return LOCTEXT("Night", "Gece");
	default:                            return FText::GetEmpty();
	}
}

void ACarDriveWeatherController::BeginPlay()
{
	Super::BeginPlay();

	FindSceneActors();

	LoadedWeatherParameters = WeatherParameters.LoadSynchronous();
	if (UMaterialInterface* Material = PrecipitationMaterial.LoadSynchronous())
	{
		PrecipitationNear->SetMaterial(0, Material);
		PrecipitationFar->SetMaterial(0, Material);
	}
	else
	{
		UE_LOG(LogCarDrive, Warning, TEXT("Yağış malzemesi bulunamadı: %s"), *PrecipitationMaterial.ToString());
	}

	Weather = InitialWeather;
	TimeOfDay = InitialTimeOfDay;
	Target = ComputeTarget();
	Current = Target;
	ApplyAtmosphere(Current);
}

void ACarDriveWeatherController::FindSceneActors()
{
	using CarDriveWeather::FindFirstActor;

	UWorld* World = GetWorld();
	Sun = FindFirstActor<ADirectionalLight>(World);
	SkyLight = FindFirstActor<ASkyLight>(World);
	Clouds = FindFirstActor<AVolumetricCloud>(World);
	HeightFog = FindFirstActor<AExponentialHeightFog>(World);
	if (HeightFog)
	{
		BaseFogInscattering = HeightFog->GetComponent()->FogInscatteringLuminance;
		BaseFogDirectionalInscattering = HeightFog->GetComponent()->DirectionalInscatteringLuminance;
	}
	for (TActorIterator<APostProcessVolume> It(World); It; ++It)
	{
		if (It->bUnbound)
		{
			PostProcess = *It;
			break;
		}
	}

	if (Clouds)
	{
		if (UVolumetricCloudComponent* CloudComponent = Clouds->FindComponentByClass<UVolumetricCloudComponent>())
		{
			if (UMaterialInterface* Base = CloudComponent->GetMaterial())
			{
				CloudMaterial = UMaterialInstanceDynamic::Create(Base, this);
				CloudComponent->SetMaterial(CloudMaterial);
			}
		}
	}

	UE_LOG(LogCarDrive, Log, TEXT("Hava: güneş=%s gökyüzü=%s sis=%s bulut=%s postprocess=%s"),
		*GetNameSafe(Sun), *GetNameSafe(SkyLight), *GetNameSafe(HeightFog), *GetNameSafe(Clouds), *GetNameSafe(PostProcess));
}

FCarDriveAtmosphere ACarDriveWeatherController::ComputeTarget() const
{
	using namespace CarDriveWeather;

	const FTimePreset& Time = TimePresets[static_cast<int32>(TimeOfDay)];
	const FWeatherPreset& Sky = WeatherPresets[static_cast<int32>(Weather)];

	FCarDriveAtmosphere State;
	State.SunPitch = Time.SunPitch;
	State.SunYaw = Time.SunYaw;
	State.SunIntensity = Time.SunIntensity * Sky.SunMultiplier;
	State.SunTemperature = Time.SunTemperature;
	State.SunSourceAngle = Sky.SunSourceAngle;
	State.SkyLightIntensity = Sky.SkyLightIntensity;
	State.CloudCoverage = Sky.CloudCoverage;
	State.CloudDensity = Sky.CloudDensity;
	State.StormClouds = Sky.StormClouds;
	State.FogDensity = Sky.FogDensity;
	State.FogHeightFalloff = Sky.FogHeightFalloff;
	State.VolumetricFogExtinction = Sky.VolumetricFogExtinction;
	State.FogInscatteringScale = Time.FogInscatteringScale;
	State.ExposureMin = Time.ExposureMin + Sky.ExposureOffset * Time.ExposureOffsetScale;
	State.ExposureMax = Time.ExposureMax + Sky.ExposureOffset * Time.ExposureOffsetScale;
	State.Wetness = Sky.Wetness;
	State.Rain = Sky.Rain;
	State.Snow = Sky.Snow;
	return State;
}

void ACarDriveWeatherController::SetWeather(ECarDriveWeather NewWeather, bool bInstant)
{
	Weather = NewWeather;
	Target = ComputeTarget();
	bTransitioning = true;
	if (bInstant)
	{
		Current = Target;
		ApplyAtmosphere(Current);
		bTransitioning = false;
	}
}

void ACarDriveWeatherController::SetTimeOfDay(ECarDriveTimeOfDay NewTimeOfDay, bool bInstant)
{
	TimeOfDay = NewTimeOfDay;
	Target = ComputeTarget();
	bTransitioning = true;
	if (bInstant)
	{
		Current = Target;
		ApplyAtmosphere(Current);
		bTransitioning = false;
	}
}

void ACarDriveWeatherController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	FollowCamera();

	const bool bWasFlashing = LightningFlash > 0.f;
	UpdateLightning(DeltaSeconds);

	if (bTransitioning)
	{
		bTransitioning = !Current.InterpTo(Target, DeltaSeconds, TransitionSpeed);
		ApplyAtmosphere(Current);
	}
	else if (bWasFlashing || LightningFlash > 0.f)
	{
		ApplyAtmosphere(Current);
	}
}

void ACarDriveWeatherController::UpdateLightning(float DeltaSeconds)
{
	LightningFlash = FMath::Max(0.f, LightningFlash - DeltaSeconds * 6.f);

	if (Current.StormClouds < 0.5f)
	{
		return;
	}

	NextLightningTime -= DeltaSeconds;
	if (NextLightningTime <= 0.f)
	{
		LightningFlash = 1.f;
		// Bazen çift çakma
		NextLightningTime = FMath::RandBool() ? FMath::FRandRange(0.12f, 0.3f) : FMath::FRandRange(5.f, 14.f);
	}
}

void ACarDriveWeatherController::FollowCamera()
{
	if (Current.Rain <= 0.01f && Current.Snow <= 0.01f)
	{
		return;
	}

	if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		SetActorLocation(Camera->GetCameraLocation());
	}
}

void ACarDriveWeatherController::ApplyAtmosphere(const FCarDriveAtmosphere& State)
{
	using namespace CarDriveWeather;

	const float Flash = LightningFlash * LightningFlash;

	if (Sun)
	{
		Sun->SetActorRotation(FRotator(State.SunPitch, State.SunYaw, 0.f));
		if (UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			Light->SetIntensity(State.SunIntensity);
			Light->SetTemperature(State.SunTemperature);
			Light->SetLightSourceAngle(State.SunSourceAngle);
		}
	}

	if (SkyLight)
	{
		// Şimşek: gökyüzü ışığını kısa süre güçlü artır (pozlama sabit olduğu için belirgin parlar)
		SkyLight->GetLightComponent()->SetIntensity(State.SkyLightIntensity * (1.f + Flash * 12.f));
	}

	if (HeightFog)
	{
		UExponentialHeightFogComponent* Fog = HeightFog->GetComponent();
		Fog->SetFogDensity(State.FogDensity);
		Fog->SetFogHeightFalloff(State.FogHeightFalloff);
		Fog->SetVolumetricFogExtinctionScale(State.VolumetricFogExtinction);
		Fog->SetFogInscatteringColor(BaseFogInscattering * State.FogInscatteringScale);
		Fog->SetDirectionalInscatteringColor(BaseFogDirectionalInscattering * State.FogInscatteringScale);
	}

	if (CloudMaterial)
	{
		CloudMaterial->SetScalarParameterValue(CloudCoverageParam, State.CloudCoverage);
		CloudMaterial->SetScalarParameterValue(CloudDensityParam, State.CloudDensity);
		CloudMaterial->SetScalarParameterValue(StormCloudsParam, State.StormClouds);
	}

	if (PostProcess)
	{
		FPostProcessSettings& Settings = PostProcess->Settings;
		Settings.bOverride_AutoExposureMinBrightness = true;
		Settings.bOverride_AutoExposureMaxBrightness = true;
		Settings.AutoExposureMinBrightness = State.ExposureMin;
		Settings.AutoExposureMaxBrightness = State.ExposureMax;
	}

	if (LoadedWeatherParameters)
	{
		UKismetMaterialLibrary::SetScalarParameterValue(this, LoadedWeatherParameters, WetnessParam, State.Wetness);
		UKismetMaterialLibrary::SetScalarParameterValue(this, LoadedWeatherParameters, RainParam, State.Rain);
		UKismetMaterialLibrary::SetScalarParameterValue(this, LoadedWeatherParameters, SnowParam, State.Snow);
	}

	const bool bPrecipitation = State.Rain > 0.01f || State.Snow > 0.01f;
	PrecipitationNear->SetVisibility(bPrecipitation);
	PrecipitationFar->SetVisibility(bPrecipitation);
}

#undef LOCTEXT_NAMESPACE
