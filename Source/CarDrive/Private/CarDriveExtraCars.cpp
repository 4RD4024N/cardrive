#include "CarDriveExtraCars.h"
#include "CarDriveEngineSoundComponent.h"

// Sıra: SetupDrivetrain(tork, maks devir, rölanti, tork eğrisi, diferansiyel, ön/arka, son oran, vites yükselt/düşür)
//       SetupEngineSound(banka, kaydın zirvesi/maks devir, silindir, düzensizlik, harmonik, gürültü, sertlik, filtre rölanti/tam, turbo)

ACarDriveV12Pawn::ACarDriveV12Pawn()
{
	DisplayName = NSLOCTEXT("CarDrive", "V12Car", "Süper (V12)");
	SetupDrivetrain(720.f, 8500.f, 1000.f, { { 0.f, 450.f }, { 4000.f, 650.f }, { 6750.f, 720.f }, { 8500.f, 620.f } },
		EVehicleDifferential::AllWheelDrive, 0.3f, 3.3f, 8200.f, 4500.f);
	SetupEngineSound(FName("V12"), 1.f, 12, 0.05f, 0.75f, 0.1f, 1.6f, 1200.f, 7000.f, 0.f);
}

ACarDriveSupraPawn::ACarDriveSupraPawn()
{
	DisplayName = NSLOCTEXT("CarDrive", "SupraCar", "Drag (Supra 2JZ)");
	// Büyük turbo: düşük devirde boş, 5000 üstünde patlıyor
	SetupDrivetrain(1400.f, 9000.f, 1000.f, { { 0.f, 350.f }, { 4000.f, 700.f }, { 5500.f, 1350.f }, { 7500.f, 1400.f }, { 9000.f, 1100.f } },
		EVehicleDifferential::RearWheelDrive, 0.f, 3.2f, 8500.f, 5000.f);
	SetupEngineSound(FName("Supra"), 1.f, 6, 0.05f, 0.7f, 0.2f, 1.6f, 1000.f, 6000.f, 0.9f);
}

ACarDriveSedanPawn::ACarDriveSedanPawn()
{
	DisplayName = NSLOCTEXT("CarDrive", "SedanCar", "Sedan (V10)");
	SetupDrivetrain(520.f, 8250.f, 900.f, { { 0.f, 380.f }, { 4000.f, 480.f }, { 6100.f, 520.f }, { 8250.f, 450.f } },
		EVehicleDifferential::RearWheelDrive, 0.f, 3.6f, 7900.f, 4000.f);
	SetupEngineSound(FName("M5"), 1.f, 10, 0.1f, 0.72f, 0.12f, 1.7f, 900.f, 5500.f, 0.f);
}

ACarDriveGTPawn::ACarDriveGTPawn()
{
	DisplayName = NSLOCTEXT("CarDrive", "GTCar", "GT (Boxer 6)");
	SetupDrivetrain(470.f, 9000.f, 950.f, { { 0.f, 330.f }, { 4000.f, 420.f }, { 6250.f, 470.f }, { 9000.f, 420.f } },
		EVehicleDifferential::RearWheelDrive, 0.f, 3.9f, 8800.f, 5500.f);
	// Kayıt ~5000-8000 devir arası gaz patlatmaları
	SetupEngineSound(FName("GT3"), 0.9f, 6, 0.12f, 0.75f, 0.15f, 1.6f, 1100.f, 6500.f, 0.f);
}

ACarDriveClassicPawn::ACarDriveClassicPawn()
{
	DisplayName = NSLOCTEXT("CarDrive", "ClassicCar", "Klasik yarış");
	SetupDrivetrain(380.f, 7000.f, 1100.f, { { 0.f, 250.f }, { 3500.f, 380.f }, { 7000.f, 300.f } },
		EVehicleDifferential::RearWheelDrive, 0.f, 3.4f, 6600.f, 3500.f);
	SetupEngineSound(FName("Classic"), 0.9f, 8, 0.55f, 0.55f, 0.3f, 2.2f, 600.f, 3500.f, 0.f);
	EngineSound->SampleGain = 0.65f;
}

ACarDriveBoxerPawn::ACarDriveBoxerPawn()
{
	DisplayName = NSLOCTEXT("CarDrive", "BoxerCar", "Kompakt (Boxer 4)");
	SetupDrivetrain(260.f, 7500.f, 800.f, { { 0.f, 180.f }, { 4000.f, 220.f }, { 6600.f, 260.f }, { 7500.f, 230.f } },
		EVehicleDifferential::RearWheelDrive, 0.f, 4.1f, 7200.f, 4000.f);
	// Dyno çekişleri ~7200 devire kadar
	SetupEngineSound(FName("Boxer"), 0.96f, 4, 0.3f, 0.68f, 0.2f, 1.6f, 900.f, 5000.f, 0.f);
}

ACarDriveTunerPawn::ACarDriveTunerPawn()
{
	DisplayName = NSLOCTEXT("CarDrive", "TunerCar", "Tuner (turbo)");
	SetupDrivetrain(450.f, 8000.f, 900.f, { { 0.f, 250.f }, { 3500.f, 420.f }, { 6000.f, 450.f }, { 8000.f, 380.f } },
		EVehicleDifferential::AllWheelDrive, 0.5f, 3.5f, 7600.f, 4200.f);
	SetupEngineSound(FName("Tuner"), 1.f, 4, 0.06f, 0.72f, 0.22f, 1.5f, 1100.f, 6500.f, 0.8f);
}

ACarDriveMusclePawn::ACarDriveMusclePawn()
{
	DisplayName = NSLOCTEXT("CarDrive", "MuscleCar", "Kas (V8)");
	SetupDrivetrain(850.f, 6800.f, 750.f, { { 0.f, 600.f }, { 3000.f, 850.f }, { 5000.f, 800.f }, { 6800.f, 650.f } },
		EVehicleDifferential::RearWheelDrive, 0.f, 3.2f, 6400.f, 3000.f);
	// Kayıtlar gaz patlatmaları; zirve ~6000 devir
	SetupEngineSound(FName("Muscle"), 0.9f, 8, 0.6f, 0.6f, 0.15f, 2.f, 600.f, 3800.f, 0.f);
	EngineSound->SampleGain = 0.5f;
}
