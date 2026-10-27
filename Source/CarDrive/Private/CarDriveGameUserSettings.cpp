#include "CarDriveGameUserSettings.h"

#include "HAL/IConsoleManager.h"
#include "RenderUtils.h"

namespace
{
	// Proje ayarlarındaki (ProjectSetting öncelikli) değerleri ezebilmek için SetByCode.
	void SetCVar(const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByCode);
		}
	}

	void SetCVar(const TCHAR* Name, float Value)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, ECVF_SetByCode);
		}
	}
}

UCarDriveGameUserSettings::UCarDriveGameUserSettings()
{
	bMotionBlur = true;
	bHardwareRayTracing = true;
	AntiAliasingMethod = ECarDriveAntiAliasing::TSR;
}

UCarDriveGameUserSettings* UCarDriveGameUserSettings::Get()
{
	return Cast<UCarDriveGameUserSettings>(UGameUserSettings::GetGameUserSettings());
}

bool UCarDriveGameUserSettings::IsHardwareRayTracingSupported()
{
	return IsRayTracingEnabled();
}

void UCarDriveGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();

	bMotionBlur = true;
	bHardwareRayTracing = true;
	AntiAliasingMethod = ECarDriveAntiAliasing::TSR;
}

void UCarDriveGameUserSettings::LoadSettings(bool bForceReload)
{
	Super::LoadSettings(bForceReload);

	bAppliedMotionBlur = bMotionBlur;
	bAppliedHardwareRayTracing = bHardwareRayTracing;
	AppliedAntiAliasingMethod = AntiAliasingMethod;
}

void UCarDriveGameUserSettings::ApplyNonResolutionSettings()
{
	Super::ApplyNonResolutionSettings();

	// -1: post-process volume'daki miktarı kullan, 0: kapalı
	SetCVar(TEXT("r.MotionBlur.Amount"), bMotionBlur ? -1.f : 0.f);
	SetCVar(TEXT("r.AntiAliasingMethod"), static_cast<int32>(AntiAliasingMethod));
	SetCVar(TEXT("r.Lumen.HardwareRayTracing"), (bHardwareRayTracing && IsHardwareRayTracingSupported()) ? 1 : 0);

	bAppliedMotionBlur = bMotionBlur;
	bAppliedHardwareRayTracing = bHardwareRayTracing;
	AppliedAntiAliasingMethod = AntiAliasingMethod;
}

void UCarDriveGameUserSettings::RevertUnappliedChanges()
{
	ResetToCurrentSettings();

	bMotionBlur = bAppliedMotionBlur;
	bHardwareRayTracing = bAppliedHardwareRayTracing;
	AntiAliasingMethod = AppliedAntiAliasingMethod;
}
