#pragma once

#include "CoreMinimal.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "WheeledVehiclePawn.h"
#include "CarDrivePawn.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UCarDriveEngineSoundComponent;
class UChaosWheeledVehicleMovementComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Oyuncunun sürdüğü temel araç; varsayılan ayarlar Spor (V8) içindir, diğer araçlar alt sınıflarda.
 * Bir Blueprint'te (BP_Car*) mesh'ler atanarak kullanılır.
 * Input asset'leri atanmazsa çalışma anında klavye/gamepad için varsayılan kontroller oluşturulur.
 */
UCLASS()
class CARDRIVE_API ACarDrivePawn : public AWheeledVehiclePawn
{
	GENERATED_BODY()

public:
	ACarDrivePawn();

	virtual void Tick(float DeltaSeconds) override;

	/** Araç seçim menüsünde görünen ad. */
	UFUNCTION(BlueprintPure, Category = "CarDrive")
	FText GetDisplayName() const { return DisplayName; }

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

	UChaosWheeledVehicleMovementComponent* GetChaosMovement() const;

	/** Görsel tekerlekleri soketlere bağlar (sıra: FL, FR, BL, BR). Yalnız constructor'da çağrılır. */
	void SetupVisualWheels(const FName (&Sockets)[4], const FRotator& LeftRotation, const FRotator& RightRotation);

	/** Motor + şanzıman + diferansiyel (constructor). TorqueCurve: (devir, Nm) noktaları. */
	void SetupDrivetrain(float MaxTorque, float MaxRPM, float IdleRPM, std::initializer_list<FVector2f> TorqueCurve,
		EVehicleDifferential Differential, float FrontRearSplit, float FinalRatio, float ShiftUpRPM, float ShiftDownRPM);

	/** Kayıt bankası (yoksa/kapsam dışında kullanılan sentez profiliyle birlikte). */
	void SetupEngineSound(FName Bank, float SampleMaxRPMFraction, int32 Cylinders, float Lumpiness, float HarmonicDecay,
		float CombustionNoise, float Drive, float CutoffIdle, float CutoffFull, float Turbo);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CarDrive")
	FText DisplayName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UCarDriveEngineSoundComponent> EngineSound;

	// --- Görsel parçalar: iskelet mesh'i sadece fizik/kemik taşır; gövde ve tekerlekler statik mesh ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> GlassMesh;

	/** Tekerlek kemiklerine bağlı; AnimBP kemikleri döndürdükçe birlikte döner. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> WheelMeshFL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> WheelMeshFR;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> WheelMeshBL;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> WheelMeshBR;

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
