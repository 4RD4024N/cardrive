#include "CarDrivePauseMenuWidget.h"
#include "CarDriveGameMode.h"
#include "CarDrivePawn.h"
#include "CarDrivePlayerController.h"
#include "CarDriveSettingsWidget.h"
#include "CarDriveUIStyle.h"
#include "CarDriveWeatherController.h"

#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"

#define LOCTEXT_NAMESPACE "CarDrivePauseMenu"

TSharedRef<SWidget> UCarDrivePauseMenuWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildLayout();
	}

	return Super::RebuildWidget();
}

void UCarDrivePauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshFromWorld();
}

void UCarDrivePauseMenuWidget::BuildLayout()
{
	using namespace CarDriveUI;

	// Hafif karartma; panel solda, sahne (hava geçişi) sağda görünür kalır
	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>();
	Backdrop->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.2f));
	Backdrop->SetHorizontalAlignment(HAlign_Left);
	Backdrop->SetVerticalAlignment(VAlign_Center);
	Backdrop->SetPadding(FMargin(72.f, 0.f));
	WidgetTree->RootWidget = Backdrop;

	USizeBox* PanelSize = WidgetTree->ConstructWidget<USizeBox>();
	PanelSize->SetWidthOverride(560.f);
	Backdrop->SetContent(PanelSize);

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(PanelColor);
	Panel->SetPadding(FMargin(36.f, 28.f));
	PanelSize->AddChild(Panel);

	UVerticalBox* Layout = WidgetTree->ConstructWidget<UVerticalBox>();
	Panel->SetContent(Layout);

	Layout->AddChildToVerticalBox(MakeText(WidgetTree, LOCTEXT("Title", "DURAKLATILDI"), 30, TextColor, "Bold"));
	Layout->AddChildToVerticalBox(MakeText(WidgetTree, LOCTEXT("Hint", "Esc / F10 / Start: devam et"), 12, DimTextColor))
		->SetPadding(FMargin(0.f, 2.f, 0.f, 18.f));

	Layout->AddChildToVerticalBox(MakeText(WidgetTree, LOCTEXT("Vehicle", "ARAÇ"), 13, DimTextColor, "Bold"))
		->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));

	TArray<FText> CarNames;
	if (const ACarDriveGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ACarDriveGameMode>() : nullptr)
	{
		for (const TSubclassOf<ACarDrivePawn>& Car : GameMode->GetAvailableCars())
		{
			CarNames.Add(Car ? Car->GetDefaultObject<ACarDrivePawn>()->GetDisplayName() : FText::GetEmpty());
		}
	}
	CarRow = CreateWidget<UCarDriveOptionRow>(this, UCarDriveOptionRow::StaticClass());
	CarRow->Setup(LOCTEXT("Car", "Araç"), CarNames);
	CarRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		if (ACarDrivePlayerController* PlayerController = Cast<ACarDrivePlayerController>(GetOwningPlayer()))
		{
			PlayerController->SelectCar(Index);
		}
	});
	Layout->AddChildToVerticalBox(CarRow)->SetPadding(FMargin(0.f, 3.f, 0.f, 18.f));

	Layout->AddChildToVerticalBox(MakeText(WidgetTree, LOCTEXT("Environment", "ORTAM"), 13, DimTextColor, "Bold"))
		->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));

	TArray<FText> WeatherNames;
	for (int32 i = 0; i < static_cast<int32>(ECarDriveWeather::Count); ++i)
	{
		WeatherNames.Add(ACarDriveWeatherController::GetWeatherDisplayName(static_cast<ECarDriveWeather>(i)));
	}
	WeatherRow = CreateWidget<UCarDriveOptionRow>(this, UCarDriveOptionRow::StaticClass());
	WeatherRow->Setup(LOCTEXT("Weather", "Hava durumu"), WeatherNames);
	WeatherRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		if (ACarDriveWeatherController* Controller = ACarDriveWeatherController::Find(this))
		{
			Controller->SetWeather(static_cast<ECarDriveWeather>(Index));
		}
	});
	Layout->AddChildToVerticalBox(WeatherRow)->SetPadding(FMargin(0.f, 3.f));

	TArray<FText> TimeNames;
	for (int32 i = 0; i < static_cast<int32>(ECarDriveTimeOfDay::Count); ++i)
	{
		TimeNames.Add(ACarDriveWeatherController::GetTimeOfDayDisplayName(static_cast<ECarDriveTimeOfDay>(i)));
	}
	TimeOfDayRow = CreateWidget<UCarDriveOptionRow>(this, UCarDriveOptionRow::StaticClass());
	TimeOfDayRow->Setup(LOCTEXT("TimeOfDay", "Günün saati"), TimeNames);
	TimeOfDayRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		if (ACarDriveWeatherController* Controller = ACarDriveWeatherController::Find(this))
		{
			Controller->SetTimeOfDay(static_cast<ECarDriveTimeOfDay>(Index));
		}
	});
	Layout->AddChildToVerticalBox(TimeOfDayRow)->SetPadding(FMargin(0.f, 3.f, 0.f, 22.f));

	UVerticalBox* Buttons = WidgetTree->ConstructWidget<UVerticalBox>();
	Layout->AddChildToVerticalBox(Buttons);
	ResumeButton = AddMenuButton(Buttons, LOCTEXT("Resume", "Devam et"));
	ResumeButton->OnClicked.AddDynamic(this, &UCarDrivePauseMenuWidget::HandleResume);
	AddMenuButton(Buttons, LOCTEXT("Settings", "Grafik ayarları"))->OnClicked.AddDynamic(this, &UCarDrivePauseMenuWidget::HandleSettings);
	AddMenuButton(Buttons, LOCTEXT("Quit", "Oyundan çık"))->OnClicked.AddDynamic(this, &UCarDrivePauseMenuWidget::HandleQuit);
}

UButton* UCarDrivePauseMenuWidget::AddMenuButton(UVerticalBox* Box, const FText& Text)
{
	UButton* Button = CarDriveUI::MakeButton(WidgetTree, Text, 17);
	Box->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.f, 4.f));
	return Button;
}

void UCarDrivePauseMenuWidget::RefreshFromWorld()
{
	const ACarDriveGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<ACarDriveGameMode>() : nullptr;
	const APawn* Pawn = GetOwningPlayerPawn();
	if (CarRow && GameMode && Pawn)
	{
		const int32 CarIndex = GameMode->GetAvailableCars().IndexOfByKey(Pawn->GetClass());
		CarRow->SetSelectedIndex(FMath::Max(0, CarIndex));
	}

	const ACarDriveWeatherController* Controller = ACarDriveWeatherController::Find(this);
	if (!Controller || !WeatherRow)
	{
		return;
	}

	WeatherRow->SetSelectedIndex(static_cast<int32>(Controller->GetWeather()));
	TimeOfDayRow->SetSelectedIndex(static_cast<int32>(Controller->GetTimeOfDay()));
}

UWidget* UCarDrivePauseMenuWidget::GetInitialFocusWidget() const
{
	return ResumeButton;
}

void UCarDrivePauseMenuWidget::HandleResume()
{
	OnResumeRequested.ExecuteIfBound();
}

void UCarDrivePauseMenuWidget::HandleSettings()
{
	OnSettingsRequested.ExecuteIfBound();
}

void UCarDrivePauseMenuWidget::HandleQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

#undef LOCTEXT_NAMESPACE
