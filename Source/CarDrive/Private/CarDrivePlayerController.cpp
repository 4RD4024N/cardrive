#include "CarDrivePlayerController.h"
#include "CarDrive.h"
#include "CarDriveEngineSoundComponent.h"
#include "CarDriveGameMode.h"
#include "CarDriveGameUserSettings.h"
#include "CarDrivePauseMenuWidget.h"
#include "CarDrivePawn.h"
#include "CarDriveSettingsWidget.h"
#include "CarDriveWeatherController.h"

#include "ChaosVehicleMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "WheeledVehiclePawn.h"

namespace WeatherTourSteps
{
	struct FStep
	{
		ECarDriveWeather Weather;
		ECarDriveTimeOfDay Time;
		const TCHAR* Name;
	};

	const FStep Steps[] = {
		{ ECarDriveWeather::Clear,        ECarDriveTimeOfDay::Afternoon, TEXT("01_Clear_Afternoon") },
		{ ECarDriveWeather::PartlyCloudy, ECarDriveTimeOfDay::Morning,   TEXT("02_PartlyCloudy_Morning") },
		{ ECarDriveWeather::Overcast,     ECarDriveTimeOfDay::Noon,      TEXT("03_Overcast_Noon") },
		{ ECarDriveWeather::Foggy,        ECarDriveTimeOfDay::Morning,   TEXT("04_Foggy_Morning") },
		{ ECarDriveWeather::Rain,         ECarDriveTimeOfDay::Afternoon, TEXT("05_Rain_Afternoon") },
		{ ECarDriveWeather::Storm,        ECarDriveTimeOfDay::Afternoon, TEXT("06_Storm_Afternoon") },
		{ ECarDriveWeather::Snow,         ECarDriveTimeOfDay::Noon,      TEXT("07_Snow_Noon") },
		{ ECarDriveWeather::Clear,        ECarDriveTimeOfDay::Sunset,    TEXT("08_Clear_Sunset") },
		{ ECarDriveWeather::Clear,        ECarDriveTimeOfDay::Night,     TEXT("09_Clear_Night") },
		{ ECarDriveWeather::Rain,         ECarDriveTimeOfDay::Night,     TEXT("10_Rain_Night") },
	};
}

void ACarDrivePlayerController::CreateDefaultInputIfMissing()
{
	if (UIMappingContext)
	{
		return;
	}

	TogglePauseMenuAction = NewObject<UInputAction>(this, TEXT("IA_TogglePauseMenu"));
	TogglePauseMenuAction->ValueType = EInputActionValueType::Boolean;
	// Menü açıkken oyun duraklatılıyor; kapatabilmek için duraklamada da çalışmalı.
	TogglePauseMenuAction->bTriggerWhenPaused = true;

	UInputMappingContext* Context = NewObject<UInputMappingContext>(this, TEXT("IMC_UI"));
	// PIE'de Esc oturumu kapatır; orada F10 kullanılır. Paketlenmiş oyunda Esc menüyü açar.
	Context->MapKey(TogglePauseMenuAction, EKeys::Escape);
	Context->MapKey(TogglePauseMenuAction, EKeys::F10);
	Context->MapKey(TogglePauseMenuAction, EKeys::Gamepad_Special_Right);

	UIMappingContext = Context;
}

void ACarDrivePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	CreateDefaultInputIfMissing();

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(UIMappingContext, 1);
	}
}

void ACarDrivePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	CreateDefaultInputIfMissing();

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent))
	{
		Input->BindAction(TogglePauseMenuAction, ETriggerEvent::Started, this, &ACarDrivePlayerController::TogglePauseMenu);
	}
}

void ACarDrivePlayerController::SelectCar(int32 CarIndex)
{
	if (UCarDriveGameUserSettings* Settings = UCarDriveGameUserSettings::Get())
	{
		Settings->SetSelectedCar(CarIndex);
		Settings->SaveSettings();
	}

	if (ACarDriveGameMode* GameMode = GetWorld()->GetAuthGameMode<ACarDriveGameMode>())
	{
		GameMode->SwitchCar(this, CarIndex);
	}
}

void ACarDrivePlayerController::CarDriveCar(int32 Index)
{
	SelectCar(Index);
}

void ACarDrivePlayerController::CarDriveCarTour()
{
	const UCarDriveGameUserSettings* Settings = UCarDriveGameUserSettings::Get();
	CarTourOriginalSelection = Settings ? Settings->GetSelectedCar() : 0;
	CarTourIndex = 0;
	CarTourTime = 0.f;
	bCarTourShotTaken = false;
	GetWorldTimerManager().SetTimer(CarTourTimer, this, &ACarDrivePlayerController::StepCarTour, 0.05f, true, 12.f);
}

void ACarDrivePlayerController::StepCarTour()
{
	// Araç başına: 0-1.5 sn rölanti, 1.5-5.5 sn tam gaz (4.5 sn'de kare), 5.5-8 sn gaz bırakılmış
	constexpr float Step = 0.05f;
	const ACarDriveGameMode* GameMode = GetWorld()->GetAuthGameMode<ACarDriveGameMode>();
	if (!GameMode || CarTourIndex >= GameMode->GetAvailableCars().Num())
	{
		GetWorldTimerManager().ClearTimer(CarTourTimer);
		if (UCarDriveGameUserSettings* Settings = UCarDriveGameUserSettings::Get())
		{
			Settings->SetSelectedCar(CarTourOriginalSelection);
			Settings->SaveSettings();
		}
		ConsoleCommand(TEXT("quit"));
		return;
	}

	FString ClassName = GameMode->GetAvailableCars()[CarTourIndex]->GetName();
	ClassName.RemoveFromEnd(TEXT("_C"));
	const FString Name = FString::Printf(TEXT("Car%d_%s"), CarTourIndex, *ClassName);

	UCarDriveEngineSoundComponent* EngineSound = GetPawn() ? GetPawn()->FindComponentByClass<UCarDriveEngineSoundComponent>() : nullptr;
	if (CarTourTime == 0.f)
	{
		SelectCar(CarTourIndex);
		EngineSound = GetPawn() ? GetPawn()->FindComponentByClass<UCarDriveEngineSoundComponent>() : nullptr;
		if (EngineSound)
		{
			EngineSound->StartDebugCapture();
		}
	}

	if (const AWheeledVehiclePawn* Vehicle = Cast<AWheeledVehiclePawn>(GetPawn()))
	{
		const bool bThrottle = CarTourTime > 1.5f && CarTourTime < 5.5f;
		Vehicle->GetVehicleMovementComponent()->SetThrottleInput(bThrottle ? 1.f : 0.f);
	}

	if (!bCarTourShotTaken && CarTourTime >= 4.5f)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/CarTour") / Name + TEXT(".png"), false, false);
		bCarTourShotTaken = true;

		if (const ACarDrivePawn* Car = Cast<ACarDrivePawn>(GetPawn()))
		{
			const UCarDriveEngineSoundComponent* Sound = Car->FindComponentByClass<UCarDriveEngineSoundComponent>();
			UE_LOG(LogCarDrive, Log, TEXT("Araç turu %s: %.0f km/s, %.0f RPM, vites %d | ses: aktif=%d çalıyor=%d kayıt=%d buffer=%d tepe=%.3f"),
				*Name, Car->GetSpeedKmh(), Car->GetEngineRPM(), Car->GetCurrentGear(),
				Sound ? Sound->IsActive() : -1, Sound ? Sound->IsPlaying() : -1, Sound ? Sound->IsUsingSamples() : -1,
				Sound ? Sound->GetGeneratedBufferCount() : -1, Sound ? Sound->GetLastPeak() : -1.f);
		}
	}

	CarTourTime += Step;
	if (CarTourTime >= 8.f)
	{
		// Miksaj kaydı NonRealtime modda boş çıkıyor; sentez çıktısı doğrudan yazılır.
		if (EngineSound)
		{
			EngineSound->StopDebugCaptureToWav(FPaths::ProjectSavedDir() / TEXT("Audio/CarTour") / Name + TEXT(".wav"));
		}
		++CarTourIndex;
		CarTourTime = 0.f;
		bCarTourShotTaken = false;
	}
}

void ACarDrivePlayerController::CarDriveWeather(int32 Index)
{
	if (ACarDriveWeatherController* Controller = ACarDriveWeatherController::Find(this))
	{
		Controller->SetWeather(static_cast<ECarDriveWeather>(FMath::Clamp(Index, 0, static_cast<int32>(ECarDriveWeather::Count) - 1)), true);
	}
}

void ACarDrivePlayerController::CarDriveTime(int32 Index)
{
	if (ACarDriveWeatherController* Controller = ACarDriveWeatherController::Find(this))
	{
		Controller->SetTimeOfDay(static_cast<ECarDriveTimeOfDay>(FMath::Clamp(Index, 0, static_cast<int32>(ECarDriveTimeOfDay::Count) - 1)), true);
	}
}

void ACarDrivePlayerController::CarDriveWeatherTour()
{
	// İlk adımdan önce shader/streaming'in oturması için bekle. Her adım: havayı uygula, 3.5 sn sonra kare al.
	WeatherTourStep = 0;
	GetWorldTimerManager().SetTimer(WeatherTourTimer, this, &ACarDrivePlayerController::StepWeatherTour, 4.f, true, 15.f);
}

void ACarDrivePlayerController::StepWeatherTour()
{
	using namespace WeatherTourSteps;

	if (WeatherTourStep >= static_cast<int32>(UE_ARRAY_COUNT(Steps)))
	{
		GetWorldTimerManager().ClearTimer(WeatherTourTimer);
		ConsoleCommand(TEXT("quit"));
		return;
	}

	if (ACarDriveWeatherController* Controller = ACarDriveWeatherController::Find(this))
	{
		Controller->SetWeather(Steps[WeatherTourStep].Weather, true);
		Controller->SetTimeOfDay(Steps[WeatherTourStep].Time, true);
	}

	// Kare, bu adımın havası bulut/TSR geçmişi oturduktan sonra ve bir sonraki adımdan önce alınır.
	const FString File = FPaths::ProjectSavedDir() / TEXT("Screenshots/WeatherTour") / FString(Steps[WeatherTourStep].Name) + TEXT(".png");
	FTimerHandle ShotTimer;
	GetWorldTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateLambda([File]()
	{
		FScreenshotRequest::RequestScreenshot(File, false, false);
	}), 3.5f, false);

	++WeatherTourStep;
}

bool ACarDrivePlayerController::IsMenuOpen() const
{
	return (PauseMenuWidget && PauseMenuWidget->IsInViewport()) || (SettingsWidget && SettingsWidget->IsInViewport());
}

void ACarDrivePlayerController::TogglePauseMenu()
{
	if (SettingsWidget && SettingsWidget->IsInViewport())
	{
		CloseSettings();
	}
	else if (PauseMenuWidget && PauseMenuWidget->IsInViewport())
	{
		ClosePauseMenu();
	}
	else
	{
		OpenPauseMenu();
	}
}

void ACarDrivePlayerController::ShowMenuWidget(UUserWidget* Widget)
{
	Widget->AddToViewport(100);

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
	SetPause(true);
}

void ACarDrivePlayerController::OpenPauseMenu()
{
	if (!PauseMenuWidget)
	{
		const TSubclassOf<UCarDrivePauseMenuWidget> WidgetClass = PauseMenuWidgetClass ? PauseMenuWidgetClass : TSubclassOf<UCarDrivePauseMenuWidget>(UCarDrivePauseMenuWidget::StaticClass());
		PauseMenuWidget = CreateWidget<UCarDrivePauseMenuWidget>(this, WidgetClass);
		PauseMenuWidget->OnResumeRequested.BindUObject(this, &ACarDrivePlayerController::ClosePauseMenu);
		PauseMenuWidget->OnSettingsRequested.BindUObject(this, &ACarDrivePlayerController::OpenSettings);
	}

	ShowMenuWidget(PauseMenuWidget);
	PauseMenuWidget->RefreshFromWorld();
	if (UWidget* Focus = PauseMenuWidget->GetInitialFocusWidget())
	{
		Focus->SetKeyboardFocus();
	}
}

void ACarDrivePlayerController::ClosePauseMenu()
{
	if (PauseMenuWidget)
	{
		PauseMenuWidget->RemoveFromParent();
	}

	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	SetPause(false);
}

void ACarDrivePlayerController::OpenSettings()
{
	if (!SettingsWidget)
	{
		const TSubclassOf<UCarDriveSettingsWidget> WidgetClass = SettingsWidgetClass ? SettingsWidgetClass : TSubclassOf<UCarDriveSettingsWidget>(UCarDriveSettingsWidget::StaticClass());
		SettingsWidget = CreateWidget<UCarDriveSettingsWidget>(this, WidgetClass);
		SettingsWidget->OnCloseRequested.BindUObject(this, &ACarDrivePlayerController::CloseSettings);
	}

	if (PauseMenuWidget)
	{
		PauseMenuWidget->RemoveFromParent();
	}

	ShowMenuWidget(SettingsWidget);
	SettingsWidget->RefreshFromSettings();
	if (UWidget* Focus = SettingsWidget->GetInitialFocusWidget())
	{
		Focus->SetKeyboardFocus();
	}
}

void ACarDrivePlayerController::CloseSettings()
{
	if (SettingsWidget)
	{
		SettingsWidget->DiscardUnappliedChanges();
		SettingsWidget->RemoveFromParent();
	}

	// Ayarlar Esc menüsünden açılır; kapatınca menüye dön
	OpenPauseMenu();
}
