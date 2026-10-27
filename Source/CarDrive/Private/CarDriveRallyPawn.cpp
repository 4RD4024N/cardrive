#include "CarDriveRallyPawn.h"
#include "CarDriveEngineSoundComponent.h"

#include "ChaosWheeledVehicleMovementComponent.h"

ACarDriveRallyPawn::ACarDriveRallyPawn()
{
	DisplayName = NSLOCTEXT("CarDrive", "RallyCar", "Ralli (V6 biturbo)");
	EngineSound->SampleBank = FName("Rally");

	UChaosWheeledVehicleMovementComponent* Movement = GetChaosMovement();
	Movement->EngineSetup.MaxTorque = 520.f;
	Movement->EngineSetup.MaxRPM = 8200.f;
	Movement->EngineSetup.EngineIdleRPM = 1000.f;
	Movement->EngineSetup.EngineRevUpMOI = 3.f;
	Movement->EngineSetup.EngineRevDownRate = 1200.f;
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->Reset();
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->AddKey(0.f, 300.f);
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->AddKey(3000.f, 480.f);
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->AddKey(6500.f, 520.f);
	Movement->EngineSetup.TorqueCurve.GetRichCurve()->AddKey(8200.f, 420.f);

	Movement->TransmissionSetup.FinalRatio = 3.6f;
	Movement->TransmissionSetup.ChangeUpRPM = 7600.f;
	Movement->TransmissionSetup.ChangeDownRPM = 4200.f;
	Movement->TransmissionSetup.GearChangeTime = 0.12f;

	// Arkaya ağırlıklı dört çeker
	Movement->DifferentialSetup.DifferentialType = EVehicleDifferential::AllWheelDrive;
	Movement->DifferentialSetup.FrontRearSplit = 0.4f;

	// Turbo sıralı 4: pürüzsüz, sert, tiz; belirgin turbo ıslığı
	EngineSound->Profile.Cylinders = 4;
	EngineSound->Profile.Lumpiness = 0.08f;
	EngineSound->Profile.HarmonicDecay = 0.72f;
	EngineSound->Profile.CombustionNoise = 0.22f;
	EngineSound->Profile.Drive = 1.5f;
	EngineSound->Profile.CutoffIdle = 1100.f;
	EngineSound->Profile.CutoffFull = 6500.f;
	EngineSound->Profile.Turbo = 0.7f;
	EngineSound->Profile.Volume = 0.85f;
}
