#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CarDrivePauseMenuWidget.generated.h"

class UButton;
class UCarDriveOptionRow;
class UVerticalBox;

/**
 * Esc menüsü: devam, araç, hava durumu, günün saati, grafik ayarları, çıkış.
 * Hava değişiklikleri anında başlar; kontrolcü duraklamada da çalıştığı için arkada izlenebilir.
 */
UCLASS()
class CARDRIVE_API UCarDrivePauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	DECLARE_DELEGATE(FOnMenuAction);
	FOnMenuAction OnResumeRequested;
	FOnMenuAction OnSettingsRequested;

	/** Hava/saat satırlarını sahnedeki kontrolcüden okur. */
	void RefreshFromWorld();

	UWidget* GetInitialFocusWidget() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	void BuildLayout();
	UButton* AddMenuButton(UVerticalBox* Box, const FText& Text);

	UFUNCTION()
	void HandleResume();

	UFUNCTION()
	void HandleSettings();

	UFUNCTION()
	void HandleQuit();

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> CarRow;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> WeatherRow;

	UPROPERTY()
	TObjectPtr<UCarDriveOptionRow> TimeOfDayRow;

	UPROPERTY()
	TObjectPtr<UButton> ResumeButton;
};
