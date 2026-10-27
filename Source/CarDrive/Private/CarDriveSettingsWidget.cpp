#include "CarDriveSettingsWidget.h"
#include "CarDriveGameUserSettings.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/KismetSystemLibrary.h"
#include "CarDriveUIStyle.h"

#define LOCTEXT_NAMESPACE "CarDriveSettings"

namespace CarDriveSettingsUI
{
	using namespace CarDriveUI;

	const TArray<int32> FrameRates = { 30, 60, 120, 144, 240, 0 };
	const TArray<float> ResolutionScales = { 50.f, 67.f, 75.f, 85.f, 100.f };
	const TArray<ECarDriveAntiAliasing> AntiAliasingMethods = {
		ECarDriveAntiAliasing::TSR, ECarDriveAntiAliasing::TAA, ECarDriveAntiAliasing::FXAA, ECarDriveAntiAliasing::None };
	const TArray<EWindowMode::Type> WindowModes = { EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed };

	template <typename T>
	int32 NearestIndex(const TArray<T>& Values, T Current)
	{
		int32 Best = 0;
		for (int32 i = 1; i < Values.Num(); ++i)
		{
			if (FMath::Abs(Values[i] - Current) < FMath::Abs(Values[Best] - Current))
			{
				Best = i;
			}
		}
		return Best;
	}

	TArray<FText> QualityLevelNames()
	{
		return {
			LOCTEXT("Low", "Düşük"),
			LOCTEXT("Medium", "Orta"),
			LOCTEXT("High", "Yüksek"),
			LOCTEXT("Epic", "Epik"),
			LOCTEXT("Cinematic", "Sinematik") };
	}

	TArray<FText> OffOn()
	{
		return { LOCTEXT("Off", "Kapalı"), LOCTEXT("On", "Açık") };
	}
}

// ---------------------------------------------------------------------------
// UCarDriveOptionRow

void UCarDriveOptionRow::Setup(const FText& InLabel, const TArray<FText>& InChoices)
{
	Label = InLabel;
	Choices = InChoices;
	SelectedIndex = FMath::Clamp(SelectedIndex, 0, FMath::Max(0, Choices.Num() - 1));
	RefreshText();
}

void UCarDriveOptionRow::SetSelectedIndex(int32 NewIndex)
{
	SelectedIndex = FMath::Clamp(NewIndex, 0, FMath::Max(0, Choices.Num() - 1));
	RefreshText();
}

UWidget* UCarDriveOptionRow::GetFocusTarget() const
{
	return NextButton;
}

TSharedRef<SWidget> UCarDriveOptionRow::RebuildWidget()
{
	using namespace CarDriveSettingsUI;

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		WidgetTree->RootWidget = Row;

		LabelText = MakeText(WidgetTree, Label, 16, TextColor);
		UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelText);
		LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		LabelSlot->SetVerticalAlignment(VAlign_Center);

		UButton* PrevButton = MakeButton(WidgetTree, FText::FromString(TEXT("‹")), 18);
		PrevButton->OnClicked.AddDynamic(this, &UCarDriveOptionRow::HandlePrevious);
		Row->AddChildToHorizontalBox(PrevButton)->SetVerticalAlignment(VAlign_Center);

		ValueText = MakeText(WidgetTree, FText::GetEmpty(), 16, AccentColor, "Bold");
		ValueText->SetJustification(ETextJustify::Center);
		USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>();
		ValueBox->SetWidthOverride(230.f);
		ValueBox->AddChild(ValueText);
		UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(ValueBox);
		ValueSlot->SetVerticalAlignment(VAlign_Center);
		ValueSlot->SetPadding(FMargin(8.f, 0.f));

		NextButton = MakeButton(WidgetTree, FText::FromString(TEXT("›")), 18);
		NextButton->OnClicked.AddDynamic(this, &UCarDriveOptionRow::HandleNext);
		Row->AddChildToHorizontalBox(NextButton)->SetVerticalAlignment(VAlign_Center);

		RefreshText();
	}

	return Super::RebuildWidget();
}

void UCarDriveOptionRow::HandlePrevious()
{
	Step(-1);
}

void UCarDriveOptionRow::HandleNext()
{
	Step(1);
}

void UCarDriveOptionRow::Step(int32 Delta)
{
	if (Choices.Num() == 0)
	{
		return;
	}

	SelectedIndex = (SelectedIndex + Delta + Choices.Num()) % Choices.Num();
	RefreshText();
	OnChanged.ExecuteIfBound(SelectedIndex);
}

void UCarDriveOptionRow::RefreshText()
{
	if (LabelText)
	{
		LabelText->SetText(Label);
	}
	if (ValueText)
	{
		ValueText->SetText(Choices.IsValidIndex(SelectedIndex) ? Choices[SelectedIndex] : FText::GetEmpty());
	}
}

// ---------------------------------------------------------------------------
// UCarDriveSettingsWidget

UCarDriveGameUserSettings* UCarDriveSettingsWidget::GetSettings() const
{
	return UCarDriveGameUserSettings::Get();
}

TSharedRef<SWidget> UCarDriveSettingsWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildLayout();
	}

	return Super::RebuildWidget();
}

void UCarDriveSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshFromSettings();
}

void UCarDriveSettingsWidget::BuildLayout()
{
	using namespace CarDriveSettingsUI;

	// Tam ekran karartma, ortada panel
	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>();
	Backdrop->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.55f));
	Backdrop->SetHorizontalAlignment(HAlign_Center);
	Backdrop->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Backdrop;

	USizeBox* PanelSize = WidgetTree->ConstructWidget<USizeBox>();
	PanelSize->SetWidthOverride(820.f);
	PanelSize->SetMaxDesiredHeight(980.f);
	Backdrop->SetContent(PanelSize);

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(PanelColor);
	Panel->SetPadding(FMargin(36.f, 28.f));
	PanelSize->AddChild(Panel);

	UVerticalBox* Layout = WidgetTree->ConstructWidget<UVerticalBox>();
	Panel->SetContent(Layout);

	Layout->AddChildToVerticalBox(MakeText(WidgetTree, LOCTEXT("Title", "GRAFİK AYARLARI"), 30, TextColor, "Bold"));
	Layout->AddChildToVerticalBox(MakeText(WidgetTree,
		LOCTEXT("Hint", "Esc / F10 / Start: menüye dön  ·  ‹ › ile değiştir, Uygula ile kaydet"), 12, DimTextColor))
		->SetPadding(FMargin(0.f, 2.f, 0.f, 16.f));

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	UVerticalBoxSlot* ScrollSlot = Layout->AddChildToVerticalBox(Scroll);
	ScrollSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UVerticalBox* Rows = WidgetTree->ConstructWidget<UVerticalBox>();
	Scroll->AddChild(Rows);

	// --- Ekran
	AddSection(Rows, LOCTEXT("Display", "EKRAN"));

	WindowModeRow = AddRow(Rows, LOCTEXT("WindowMode", "Ekran modu"),
		{ LOCTEXT("Fullscreen", "Tam ekran"), LOCTEXT("WindowedFullscreen", "Pencereli tam ekran"), LOCTEXT("Windowed", "Pencere") });
	WindowModeRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		GetSettings()->SetFullscreenMode(WindowModes[Index]);
	});

	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
	Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X * A.Y > B.X * B.Y; });
	{
		const FIntPoint Current = GetSettings()->GetScreenResolution();
		if (!Resolutions.Contains(Current))
		{
			Resolutions.Insert(Current, 0);
		}
	}
	TArray<FText> ResolutionNames;
	for (const FIntPoint& Resolution : Resolutions)
	{
		ResolutionNames.Add(FText::FromString(FString::Printf(TEXT("%d × %d"), Resolution.X, Resolution.Y)));
	}
	ResolutionRow = AddRow(Rows, LOCTEXT("Resolution", "Çözünürlük"), ResolutionNames);
	ResolutionRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		GetSettings()->SetScreenResolution(Resolutions[Index]);
	});

	TArray<FText> ScaleNames;
	for (float Scale : ResolutionScales)
	{
		ScaleNames.Add(FText::FromString(FString::Printf(TEXT("%%%d"), FMath::RoundToInt(Scale))));
	}
	ResolutionScaleRow = AddRow(Rows, LOCTEXT("ResolutionScale", "Render çözünürlüğü (TSR ile)"), ScaleNames);
	ResolutionScaleRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		GetSettings()->SetResolutionScaleValueEx(ResolutionScales[Index]);
	});

	VSyncRow = AddRow(Rows, LOCTEXT("VSync", "Dikey senkronizasyon (VSync)"), OffOn());
	VSyncRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		GetSettings()->SetVSyncEnabled(Index == 1);
	});

	TArray<FText> FrameRateNames;
	for (int32 Rate : FrameRates)
	{
		FrameRateNames.Add(Rate > 0 ? FText::AsNumber(Rate) : LOCTEXT("Unlimited", "Sınırsız"));
	}
	FrameRateRow = AddRow(Rows, LOCTEXT("FrameRate", "FPS limiti"), FrameRateNames);
	FrameRateRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		GetSettings()->SetFrameRateLimit(static_cast<float>(FrameRates[Index]));
	});

	// --- Kalite
	AddSection(Rows, LOCTEXT("Quality", "KALİTE"));

	TArray<FText> PresetNames = QualityLevelNames();
	PresetNames.Add(LOCTEXT("Custom", "Özel"));
	PresetRow = AddRow(Rows, LOCTEXT("Preset", "Genel kalite"), PresetNames);
	PresetRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		if (Index < 5)
		{
			GetSettings()->SetOverallScalabilityLevel(Index);
			RefreshFromSettings();
		}
	});

	QualityGroups = {
		{ LOCTEXT("ViewDistance", "Görüş mesafesi"), &UGameUserSettings::GetViewDistanceQuality, &UGameUserSettings::SetViewDistanceQuality },
		{ LOCTEXT("Shadows", "Gölgeler"), &UGameUserSettings::GetShadowQuality, &UGameUserSettings::SetShadowQuality },
		{ LOCTEXT("GI", "Global aydınlatma (Lumen)"), &UGameUserSettings::GetGlobalIlluminationQuality, &UGameUserSettings::SetGlobalIlluminationQuality },
		{ LOCTEXT("Reflections", "Yansımalar"), &UGameUserSettings::GetReflectionQuality, &UGameUserSettings::SetReflectionQuality },
		{ LOCTEXT("Textures", "Dokular"), &UGameUserSettings::GetTextureQuality, &UGameUserSettings::SetTextureQuality },
		{ LOCTEXT("Effects", "Efektler"), &UGameUserSettings::GetVisualEffectQuality, &UGameUserSettings::SetVisualEffectQuality },
		{ LOCTEXT("PostProcess", "Post-process"), &UGameUserSettings::GetPostProcessingQuality, &UGameUserSettings::SetPostProcessingQuality },
		{ LOCTEXT("Foliage", "Bitki örtüsü"), &UGameUserSettings::GetFoliageQuality, &UGameUserSettings::SetFoliageQuality },
		{ LOCTEXT("Shading", "Gölgelendirme"), &UGameUserSettings::GetShadingQuality, &UGameUserSettings::SetShadingQuality },
		{ LOCTEXT("AAQuality", "Kenar yumuşatma kalitesi"), &UGameUserSettings::GetAntiAliasingQuality, &UGameUserSettings::SetAntiAliasingQuality },
	};
	for (int32 GroupIndex = 0; GroupIndex < QualityGroups.Num(); ++GroupIndex)
	{
		UCarDriveOptionRow* Row = AddRow(Rows, QualityGroups[GroupIndex].Label, QualityLevelNames());
		Row->OnChanged.BindWeakLambda(this, [this, GroupIndex](int32 Index)
		{
			(GetSettings()->*QualityGroups[GroupIndex].Setter)(Index);
			SyncPresetRow();
		});
		QualityRows.Add(Row);
	}

	// --- Efektler
	AddSection(Rows, LOCTEXT("Rendering", "GÖRÜNTÜ İŞLEME"));

	AntiAliasingMethodRow = AddRow(Rows, LOCTEXT("AAMethod", "Kenar yumuşatma yöntemi"),
		{ LOCTEXT("TSR", "TSR (önerilen)"), LOCTEXT("TAA", "TAA"), LOCTEXT("FXAA", "FXAA"), LOCTEXT("AANone", "Kapalı") });
	AntiAliasingMethodRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		GetSettings()->SetAntiAliasingMethod(AntiAliasingMethods[Index]);
	});

	MotionBlurRow = AddRow(Rows, LOCTEXT("MotionBlur", "Hareket bulanıklığı"), OffOn());
	MotionBlurRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
	{
		GetSettings()->SetMotionBlurEnabled(Index == 1);
	});

	if (UCarDriveGameUserSettings::IsHardwareRayTracingSupported())
	{
		RayTracingRow = AddRow(Rows, LOCTEXT("RayTracing", "Donanımsal ışın izleme (Lumen)"), OffOn());
		RayTracingRow->OnChanged.BindWeakLambda(this, [this](int32 Index)
		{
			GetSettings()->SetHardwareRayTracingEnabled(Index == 1);
		});
	}
	else
	{
		Rows->AddChildToVerticalBox(MakeText(WidgetTree,
			LOCTEXT("NoRayTracing", "Donanımsal ışın izleme bu sistemde kullanılamıyor (yazılımsal Lumen etkin)."), 13, DimTextColor))
			->SetPadding(FMargin(0.f, 6.f));
	}

	// --- Durum ve butonlar
	StatusText = MakeText(WidgetTree, FText::GetEmpty(), 13, AccentColor);
	Layout->AddChildToVerticalBox(StatusText)->SetPadding(FMargin(0.f, 14.f, 0.f, 8.f));

	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>();
	Layout->AddChildToVerticalBox(Buttons);
	AddButton(Buttons, LOCTEXT("AutoDetect", "Otomatik algıla"))->OnClicked.AddDynamic(this, &UCarDriveSettingsWidget::HandleAutoDetect);
	AddButton(Buttons, LOCTEXT("Defaults", "Varsayılan"))->OnClicked.AddDynamic(this, &UCarDriveSettingsWidget::HandleDefaults);
	AddButton(Buttons, LOCTEXT("Apply", "Uygula"))->OnClicked.AddDynamic(this, &UCarDriveSettingsWidget::HandleApply);
	AddButton(Buttons, LOCTEXT("Close", "Kapat"))->OnClicked.AddDynamic(this, &UCarDriveSettingsWidget::HandleClose);
}

void UCarDriveSettingsWidget::AddSection(UVerticalBox* Box, const FText& Title)
{
	using namespace CarDriveSettingsUI;

	Box->AddChildToVerticalBox(MakeText(WidgetTree, Title, 13, DimTextColor, "Bold"))->SetPadding(FMargin(0.f, 14.f, 0.f, 4.f));
}

UCarDriveOptionRow* UCarDriveSettingsWidget::AddRow(UVerticalBox* Box, const FText& Label, const TArray<FText>& Choices)
{
	UCarDriveOptionRow* Row = CreateWidget<UCarDriveOptionRow>(this, UCarDriveOptionRow::StaticClass());
	Row->Setup(Label, Choices);
	Box->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 3.f));
	return Row;
}

UButton* UCarDriveSettingsWidget::AddButton(UHorizontalBox* Box, const FText& Text)
{
	UButton* Button = CarDriveSettingsUI::MakeButton(WidgetTree, Text, 15);
	UHorizontalBoxSlot* ButtonSlot = Box->AddChildToHorizontalBox(Button);
	ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	ButtonSlot->SetPadding(FMargin(4.f, 0.f));
	return Button;
}

void UCarDriveSettingsWidget::RefreshFromSettings()
{
	using namespace CarDriveSettingsUI;

	UCarDriveGameUserSettings* Settings = GetSettings();
	if (!Settings || !PresetRow)
	{
		return;
	}

	WindowModeRow->SetSelectedIndex(FMath::Max(0, WindowModes.IndexOfByKey(Settings->GetFullscreenMode())));
	ResolutionRow->SetSelectedIndex(FMath::Max(0, Resolutions.IndexOfByKey(Settings->GetScreenResolution())));

	float ScaleNormalized = 1.f, ScaleValue = 100.f, MinScale = 0.f, MaxScale = 100.f;
	Settings->GetResolutionScaleInformationEx(ScaleNormalized, ScaleValue, MinScale, MaxScale);
	ResolutionScaleRow->SetSelectedIndex(NearestIndex(ResolutionScales, ScaleValue));

	VSyncRow->SetSelectedIndex(Settings->IsVSyncEnabled() ? 1 : 0);

	const int32 FrameRate = FMath::RoundToInt(Settings->GetFrameRateLimit());
	FrameRateRow->SetSelectedIndex(FrameRate <= 0 ? FrameRates.Num() - 1 : NearestIndex(FrameRates, FrameRate));

	for (int32 GroupIndex = 0; GroupIndex < QualityGroups.Num(); ++GroupIndex)
	{
		QualityRows[GroupIndex]->SetSelectedIndex(FMath::Clamp((Settings->*QualityGroups[GroupIndex].Getter)(), 0, 4));
	}
	SyncPresetRow();

	AntiAliasingMethodRow->SetSelectedIndex(FMath::Max(0, AntiAliasingMethods.IndexOfByKey(Settings->GetAntiAliasingMethod())));
	MotionBlurRow->SetSelectedIndex(Settings->IsMotionBlurEnabled() ? 1 : 0);
	if (RayTracingRow)
	{
		RayTracingRow->SetSelectedIndex(Settings->IsHardwareRayTracingEnabled() ? 1 : 0);
	}
}

void UCarDriveSettingsWidget::SyncPresetRow()
{
	const int32 Overall = GetSettings()->GetOverallScalabilityLevel();
	PresetRow->SetSelectedIndex(Overall < 0 ? 5 : Overall);
}

void UCarDriveSettingsWidget::DiscardUnappliedChanges()
{
	if (UCarDriveGameUserSettings* Settings = GetSettings())
	{
		Settings->RevertUnappliedChanges();
	}
}

UWidget* UCarDriveSettingsWidget::GetInitialFocusWidget() const
{
	return WindowModeRow ? WindowModeRow->GetFocusTarget() : nullptr;
}

void UCarDriveSettingsWidget::HandleApply()
{
	GetSettings()->ApplySettings(false);
	RefreshFromSettings();
	StatusText->SetText(LOCTEXT("Applied", "Ayarlar uygulandı ve kaydedildi."));
}

void UCarDriveSettingsWidget::HandleAutoDetect()
{
	UCarDriveGameUserSettings* Settings = GetSettings();
	Settings->RunHardwareBenchmark();
	Settings->ApplyHardwareBenchmarkResults();
	RefreshFromSettings();
	StatusText->SetText(LOCTEXT("AutoDetected", "Kalite donanıma göre ayarlandı ve uygulandı."));
}

void UCarDriveSettingsWidget::HandleDefaults()
{
	GetSettings()->SetToDefaults();
	RefreshFromSettings();
	StatusText->SetText(LOCTEXT("DefaultsLoaded", "Varsayılanlar yüklendi; kaydetmek için Uygula'ya bas."));
}

void UCarDriveSettingsWidget::HandleClose()
{
	OnCloseRequested.ExecuteIfBound();
}

#undef LOCTEXT_NAMESPACE
