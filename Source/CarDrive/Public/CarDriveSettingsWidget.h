#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/GameUserSettings.h"
#include "CarDriveSettingsWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;
class UCarDriveGameUserSettings;

DECLARE_DELEGATE_OneParam(FOnCarDriveOptionChanged, int32 /*NewIndex*/);

/** "Etiket   ‹ Değer ›" biçiminde tek satırlık seçici. */
UCLASS()
class CARDRIVE_API UCarDriveOptionRow : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FText& InLabel, const TArray<FText>& InChoices);
	void SetSelectedIndex(int32 NewIndex);
	int32 GetSelectedIndex() const { return SelectedIndex; }

	/** Gamepad/klavye odağı için. */
	UWidget* GetFocusTarget() const;

	FOnCarDriveOptionChanged OnChanged;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UFUNCTION()
	void HandlePrevious();

	UFUNCTION()
	void HandleNext();

	void Step(int32 Delta);
	void RefreshText();

	UPROPERTY()
	TObjectPtr<UTextBlock> LabelText;

	UPROPERTY()
	TObjectPtr<UTextBlock> ValueText;

	UPROPERTY()
	TObjectPtr<UButton> NextButton;

	FText Label;
	TArray<FText> Choices;
	int32 SelectedIndex = 0;
};

/**
 * Grafik ayarları menüsü. Değişiklikler "Uygula" ile uygulanıp GameUserSettings.ini'ye kaydedilir;
 * uygulanmadan kapatılırsa geri alınır.
 */
UCLASS()
class CARDRIVE_API UCarDriveSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	DECLARE_DELEGATE(FOnCloseRequested);
	FOnCloseRequested OnCloseRequested;

	/** Satırları geçerli ayarlarla yeniden doldurur. */
	void RefreshFromSettings();

	/** Uygulanmamış değişiklikleri geri alır (kapatırken çağrılır). */
	void DiscardUnappliedChanges();

	UWidget* GetInitialFocusWidget() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	struct FQualityGroup
	{
		FText Label;
		int32 (UGameUserSettings::*Getter)() const;
		void (UGameUserSettings::*Setter)(int32);
	};

	void BuildLayout();
	void AddSection(UVerticalBox* Box, const FText& Title);
	UCarDriveOptionRow* AddRow(UVerticalBox* Box, const FText& Label, const TArray<FText>& Choices);
	UButton* AddButton(class UHorizontalBox* Box, const FText& Text);
	void SyncPresetRow();

	UFUNCTION()
	void HandleApply();

	UFUNCTION()
	void HandleAutoDetect();

	UFUNCTION()
	void HandleDefaults();

	UFUNCTION()
	void HandleClose();

	UCarDriveGameUserSettings* GetSettings() const;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> PresetRow;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> WindowModeRow;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> ResolutionRow;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> ResolutionScaleRow;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> VSyncRow;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> FrameRateRow;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> AntiAliasingMethodRow;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> MotionBlurRow;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> RayTracingRow;

	UPROPERTY()
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY()
	TArray<TObjectPtr<UCarDriveOptionRow>> QualityRows;

	TArray<FQualityGroup> QualityGroups;
	TArray<FIntPoint> Resolutions;
};
