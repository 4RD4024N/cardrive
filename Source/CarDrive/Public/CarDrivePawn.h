#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "CarDrivePawn.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UChaosWheeledVehicleMovementComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Oyuncunun sürdüğü temel araç.
 * Bir Blueprint'te (BP_Car) Skeletal Mesh atanarak kullanılır.
 * Input asset'leri atanmazsa çalışma anında klavye/gamepad için varsayılan kontroller oluşturulur.
 */
UCLASS()
class CARDRIVE_API ACarDrivePawn : public AWheeledVehiclePawn
{
	GENERATED_BODY()

public:
	ACarDrivePawn();

	/** İleri hız (km/s). Geri giderken negatif. */
	UFUNCTION(BlueprintPure, Category = "CarDrive")
	float GetSpeedKmh() const;

	UFUNCTION(BlueprintPure, Category = "CarDrive")
	int32 GetCurrentGear() const;

	UFUNCTION(BlueprintPure, Category = "CarDrive")
	float GetEngineRPM() const;

	/** Aracı olduğu yerde dik konuma getirir (takla atınca vb.). */
	UFUNCTION(BlueprintCallable, Category = "CarDrive")
	void ResetVehicle();

	UFUNCTION(BlueprintCallable, Category = "CarDrive")
	void ToggleCamera();

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> ChaseSpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> ChaseCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> InteriorCamera;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = "0", ClampMax = "89"))
	float MaxLookPitch = 60.f;

	// --- Input (boş bırakılırsa varsayılanlar oluşturulur) ---
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ThrottleAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> BrakeAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> SteeringAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> HandbrakeAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ResetAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ToggleCameraAction;

private:
	UChaosWheeledVehicleMovementComponent* GetChaosMovement() const;

	void CreateDefaultInputIfMissing();

	void OnThrottle(const FInputActionValue& Value);
	void OnBrake(const FInputActionValue& Value);
	void OnSteering(const FInputActionValue& Value);
	void OnHandbrakeStarted(const FInputActionValue& Value);
	void OnHandbrakeCompleted(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnReset(const FInputActionValue& Value);
	void OnToggleCamera(const FInputActionValue& Value);

	bool bInteriorCameraActive = false;
};
