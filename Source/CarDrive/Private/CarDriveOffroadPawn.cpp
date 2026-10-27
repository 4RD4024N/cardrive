#include "CarDriveOffroadPawn.h"
#include "CarDriveEngineSoundComponent.h"
#include "CarDriveWheels.h"

#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

ACarDriveOffroadPawn::ACarDriveOffroadPawn()
{
	DisplayName = NSLOCTEXT("CarDrive", "OffroadCar", "Arazi (4x4)");
	EngineSound->SampleBank = FName("Offroad");
	// 4WD kaydı kesmeye kadar çıkmıyor; zirvesi ~2750 devir (5000'in %55'i)
	EngineSound->SampleMaxRPMFraction = 0.55f;
	EngineSound->SampleGain = 0.7f;

	// /Game/Vehicles/OffroadCar: fizik kemikleri PhysWheel_*, görsel lastikler VisWheel_* soketlerinde
	const FName VisualWheelSockets[4] = { FName("VisWheel_FL"), FName("VisWheel_FR"), FName("VisWheel_BL"), FName("VisWheel_BR") };
	SetupVisualWheels(VisualWheelSockets, FRotator::ZeroRotator, FRotator(0.f, 180.f, 0.f));

	ChaseSpringArm->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	ChaseSpringArm->TargetArmLength = 750.f;
	InteriorCamera->SetRelativeLocation(FVector(-5.f, -30.f, 135.f));

	UChaosWheeledVehicleMovementComponent* Movement = GetChaosMovement();
	Movement->ChassisHeight = 160.f;
	Movement->DragCoefficient = 0.1f;
	Movement->DownforceCoefficient = 0.1f;
	Movement->bEnableCenterOfMassOverride = true;
	Movement->CenterOfMassOverride = FVector(0.f, 0.f, 75.f);
	Movement->bLegacyWheelFrictionPosition = false;

	const FName PhysicsWheelBones[4] = { FName("PhysWheel_FL"), FName("PhysWheel_FR"), FName("PhysWheel_BL"), FName("PhysWheel_BR") };
	for (int32 i = 0; i < 4; ++i)
	{
		Movement->WheelSetups[i].BoneName = PhysicsWheelBones[i];
		Movement->WheelSetups[i].WheelClass = i < 2 ? UCarDriveWheelOffroadFront::StaticClass() : UCarDriveWheelOffroadRear::StaticClass();
	}

	Movement->EngineSetup.MaxTorque = 600.f;
	Movement->EngineSetup.MaxRPM = 5000.f;
	Movement->EngineSetup.EngineIdleRPM = 1200.f;
	Movement->EngineSetup.EngineBrakeEffect = 0.05f;
	Movement->EngineSetup.EngineRevUpMOI = 5.f;
	Movement->EngineSetup.EngineRevDownRate = 600.f;
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->Reset();
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->AddKey(0.f, 450.f);
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->AddKey(2000.f, 600.f);
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->AddKey(4500.f, 450.f);

	Movement->TransmissionSetup.ChangeUpRPM = 4300.f;
	Movement->TransmissionSetup.ChangeDownRPM = 1800.f;

	Movement->DifferentialSetup.DifferentialType = EVehicleDifferential::AllWheelDrive;
	Movement->DifferentialSetup.FrontRearSplit = 0.5f;

	Movement->SteeringSetup.SteeringType = ESteeringType::AngleRatio;
	Movement->SteeringSetup.AngleRatio = 0.7f;

	// Turbo dizel V6: kalın, takırtılı, karanlık tını
	EngineSound->Profile.Cylinders = 6;
	EngineSound->Profile.Lumpiness = 0.15f;
	EngineSound->Profile.HarmonicDecay = 0.7f;
	EngineSound->Profile.CombustionNoise = 0.55f;
	EngineSound->Profile.Drive = 2.4f;
	EngineSound->Profile.CutoffIdle = 500.f;
	EngineSound->Profile.CutoffFull = 2600.f;
	EngineSound->Profile.Turbo = 0.25f;
	EngineSound->Profile.Volume = 1.f;
}
