#include "CarDrivePawn.h"
#include "CarDrive.h"
#include "CarDriveWheels.h"

#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

ACarDrivePawn::ACarDrivePawn()
{
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetCollisionProfileName(FName("Vehicle"));

	ChaseSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("ChaseSpringArm"));
	ChaseSpringArm->SetupAttachment(GetMesh());
	ChaseSpringArm->SetRelativeLocation(FVector(0.f, 0.f, 75.f));
	ChaseSpringArm->SetRelativeRotation(FRotator(-10.f, 0.f, 0.f));
	ChaseSpringArm->TargetArmLength = 650.f;
	ChaseSpringArm->SocketOffset = FVector(0.f, 0.f, 60.f);
	ChaseSpringArm->bInheritPitch = false;
	ChaseSpringArm->bInheritRoll = false;
	ChaseSpringArm->bEnableCameraRotationLag = true;
	ChaseSpringArm->CameraRotationLagSpeed = 4.f;
	ChaseSpringArm->CameraLagMaxDistance = 50.f;

	ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
	ChaseCamera->SetupAttachment(ChaseSpringArm, USpringArmComponent::SocketName);
	ChaseCamera->bUsePawnControlRotation = false;

	InteriorCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("InteriorCamera"));
	InteriorCamera->SetupAttachment(GetMesh());
	InteriorCamera->SetRelativeLocation(FVector(-20.f, -35.f, 115.f));
	InteriorCamera->bUsePawnControlRotation = false;
	InteriorCamera->SetAutoActivate(false);

	UChaosWheeledVehicleMovementComponent* Movement = GetChaosMovement();
	Movement->ChassisHeight = 144.f;
	Movement->DragCoefficient = 0.31f;
	Movement->DownforceCoefficient = 0.3f;

	// Kemik isimleri Unreal Vehicle Template'teki araç iskeletiyle aynı; farklı bir mesh'te BP'den değiştir.
	Movement->WheelSetups.SetNum(4);
	Movement->WheelSetups[0].WheelClass = UCarDriveWheelFront::StaticClass();
	Movement->WheelSetups[0].BoneName = FName("Phys_Wheel_FL");
	Movement->WheelSetups[1].WheelClass = UCarDriveWheelFront::StaticClass();
	Movement->WheelSetups[1].BoneName = FName("Phys_Wheel_FR");
	Movement->WheelSetups[2].WheelClass = UCarDriveWheelRear::StaticClass();
	Movement->WheelSetups[2].BoneName = FName("Phys_Wheel_BL");
	Movement->WheelSetups[3].WheelClass = UCarDriveWheelRear::StaticClass();
	Movement->WheelSetups[3].BoneName = FName("Phys_Wheel_BR");

	Movement->EngineSetup.MaxTorque = 750.f;
	Movement->EngineSetup.MaxRPM = 7000.f;
	Movement->EngineSetup.EngineIdleRPM = 900.f;
	Movement->EngineSetup.EngineBrakeEffect = 0.2f;
	Movement->EngineSetup.EngineRevUpMOI = 5.f;
	Movement->EngineSetup.EngineRevDownRate = 600.f;
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->Reset();
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->AddKey(0.f, 400.f);
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->AddKey(1890.f, 500.f);
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->AddKey(5730.f, 400.f);

	Movement->TransmissionSetup.bUseAutomaticGears = true;
	Movement->TransmissionSetup.bUseAutoReverse = true;
	Movement->TransmissionSetup.FinalRatio = 2.81f;
	Movement->TransmissionSetup.ChangeUpRPM = 6000.f;
	Movement->TransmissionSetup.ChangeDownRPM = 2000.f;
	Movement->TransmissionSetup.GearChangeTime = 0.2f;

	Movement->DifferentialSetup.DifferentialType = EVehicleDifferential::RearWheelDrive;

	Movement->SteeringSetup.SteeringType = ESteeringType::Ackermann;
	Movement->SteeringSetup.AngleRatio = 0.7f;
}

UChaosWheeledVehicleMovementComponent* ACarDrivePawn::GetChaosMovement() const
{
	return CastChecked<UChaosWheeledVehicleMovementComponent>(GetVehicleMovement());
}

float ACarDrivePawn::GetSpeedKmh() const
{
	// GetForwardSpeed cm/s döner -> km/s
	return GetChaosMovement()->GetForwardSpeed() * 0.036f;
}

int32 ACarDrivePawn::GetCurrentGear() const
{
	return GetChaosMovement()->GetCurrentGear();
}

float ACarDrivePawn::GetEngineRPM() const
{
	return GetChaosMovement()->GetEngineRotationSpeed();
}

void ACarDrivePawn::ResetVehicle()
{
	const FVector Location = GetActorLocation() + FVector(0.f, 0.f, 50.f);
	const FRotator Rotation(0.f, GetActorRotation().Yaw, 0.f);
	SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
	GetMesh()->SetPhysicsLinearVelocity(FVector::ZeroVector);
	GetMesh()->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
}

void ACarDrivePawn::ToggleCamera()
{
	bInteriorCameraActive = !bInteriorCameraActive;
	ChaseCamera->SetActive(!bInteriorCameraActive);
	InteriorCamera->SetActive(bInteriorCameraActive);
}

void ACarDrivePawn::CreateDefaultInputIfMissing()
{
	if (DefaultMappingContext)
	{
		return;
	}

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};

	ThrottleAction = MakeAction(TEXT("IA_Throttle"), EInputActionValueType::Axis1D);
	BrakeAction = MakeAction(TEXT("IA_Brake"), EInputActionValueType::Axis1D);
	SteeringAction = MakeAction(TEXT("IA_Steering"), EInputActionValueType::Axis1D);
	HandbrakeAction = MakeAction(TEXT("IA_Handbrake"), EInputActionValueType::Boolean);
	LookAction = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	ResetAction = MakeAction(TEXT("IA_Reset"), EInputActionValueType::Boolean);
	ToggleCameraAction = MakeAction(TEXT("IA_ToggleCamera"), EInputActionValueType::Boolean);

	UInputMappingContext* Context = NewObject<UInputMappingContext>(this, TEXT("IMC_Vehicle"));

	Context->MapKey(ThrottleAction, EKeys::W);
	Context->MapKey(ThrottleAction, EKeys::Up);
	Context->MapKey(ThrottleAction, EKeys::Gamepad_RightTriggerAxis);

	Context->MapKey(BrakeAction, EKeys::S);
	Context->MapKey(BrakeAction, EKeys::Down);
	Context->MapKey(BrakeAction, EKeys::Gamepad_LeftTriggerAxis);

	Context->MapKey(SteeringAction, EKeys::D);
	Context->MapKey(SteeringAction, EKeys::Right);
	Context->MapKey(SteeringAction, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(Context));
	Context->MapKey(SteeringAction, EKeys::Left).Modifiers.Add(NewObject<UInputModifierNegate>(Context));
	Context->MapKey(SteeringAction, EKeys::Gamepad_LeftX);

	Context->MapKey(HandbrakeAction, EKeys::SpaceBar);
	Context->MapKey(HandbrakeAction, EKeys::Gamepad_FaceButton_Bottom);

	Context->MapKey(LookAction, EKeys::Mouse2D);
	Context->MapKey(LookAction, EKeys::Gamepad_Right2D);

	Context->MapKey(ResetAction, EKeys::R);
	Context->MapKey(ResetAction, EKeys::Gamepad_Special_Left);

	Context->MapKey(ToggleCameraAction, EKeys::C);
	Context->MapKey(ToggleCameraAction, EKeys::Gamepad_FaceButton_Top);

	DefaultMappingContext = Context;
}

void ACarDrivePawn::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	CreateDefaultInputIfMissing();

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void ACarDrivePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	CreateDefaultInputIfMissing();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogCarDrive, Error, TEXT("'%s' Enhanced Input bekliyor; DefaultInputComponentClass ayarını kontrol et."), *GetNameSafe(this));
		return;
	}

	Input->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &ACarDrivePawn::OnThrottle);
	Input->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &ACarDrivePawn::OnThrottle);

	Input->BindAction(BrakeAction, ETriggerEvent::Triggered, this, &ACarDrivePawn::OnBrake);
	Input->BindAction(BrakeAction, ETriggerEvent::Completed, this, &ACarDrivePawn::OnBrake);

	Input->BindAction(SteeringAction, ETriggerEvent::Triggered, this, &ACarDrivePawn::OnSteering);
	Input->BindAction(SteeringAction, ETriggerEvent::Completed, this, &ACarDrivePawn::OnSteering);

	Input->BindAction(HandbrakeAction, ETriggerEvent::Started, this, &ACarDrivePawn::OnHandbrakeStarted);
	Input->BindAction(HandbrakeAction, ETriggerEvent::Completed, this, &ACarDrivePawn::OnHandbrakeCompleted);

	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ACarDrivePawn::OnLook);
	Input->BindAction(ResetAction, ETriggerEvent::Started, this, &ACarDrivePawn::OnReset);
	Input->BindAction(ToggleCameraAction, ETriggerEvent::Started, this, &ACarDrivePawn::OnToggleCamera);
}

// Completed olayında Value sıfır gelir, böylece tuş bırakılınca girdi sıfırlanır.
void ACarDrivePawn::OnThrottle(const FInputActionValue& Value)
{
	GetChaosMovement()->SetThrottleInput(Value.Get<float>());
}

void ACarDrivePawn::OnBrake(const FInputActionValue& Value)
{
	GetChaosMovement()->SetBrakeInput(Value.Get<float>());
}

void ACarDrivePawn::OnSteering(const FInputActionValue& Value)
{
	GetChaosMovement()->SetSteeringInput(Value.Get<float>());
}

void ACarDrivePawn::OnHandbrakeStarted(const FInputActionValue& Value)
{
	GetChaosMovement()->SetHandbrakeInput(true);
}

void ACarDrivePawn::OnHandbrakeCompleted(const FInputActionValue& Value)
{
	GetChaosMovement()->SetHandbrakeInput(false);
}

void ACarDrivePawn::OnLook(const FInputActionValue& Value)
{
	const FVector2D Delta = Value.Get<FVector2D>();
	FRotator Rotation = ChaseSpringArm->GetRelativeRotation();
	Rotation.Yaw += Delta.X;
	Rotation.Pitch = FMath::Clamp(Rotation.Pitch + Delta.Y, -MaxLookPitch, MaxLookPitch);
	ChaseSpringArm->SetRelativeRotation(Rotation);
}

void ACarDrivePawn::OnReset(const FInputActionValue& Value)
{
	ResetVehicle();
}

void ACarDrivePawn::OnToggleCamera(const FInputActionValue& Value)
{
	ToggleCamera();
}
