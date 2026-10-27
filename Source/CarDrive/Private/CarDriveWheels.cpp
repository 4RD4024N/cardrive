#include "CarDriveWheels.h"

UCarDriveWheelFront::UCarDriveWheelFront()
{
	AxleType = EAxleType::Front;
	bAffectedBySteering = true;
	bAffectedByHandbrake = false;
	bAffectedByEngine = true;
	MaxSteerAngle = 40.f;
	// Ölçüler /Game/Vehicles/SportsCar mesh'ine göre
	WheelRadius = 39.f;
	WheelWidth = 35.f;
	FrictionForceMultiplier = 3.f;
	MaxBrakeTorque = 4500.f;
	MaxHandBrakeTorque = 6000.f;
	CorneringStiffness = 750.f;
	SuspensionMaxRaise = 8.f;
	SuspensionMaxDrop = 12.f;
}

namespace
{
	// /Game/Vehicles/OffroadCar ölçüleri (UE Vehicle template değerleri)
	void SetupOffroadWheel(UChaosVehicleWheel& Wheel)
	{
		Wheel.WheelRadius = 50.f;
		Wheel.WheelWidth = 38.f;
		Wheel.CorneringStiffness = 750.f;
		Wheel.FrictionForceMultiplier = 4.f;
		Wheel.bAffectedByEngine = true;
		Wheel.SuspensionMaxRaise = 20.f;
		Wheel.SuspensionMaxDrop = 20.f;
		Wheel.WheelLoadRatio = 1.f;
		Wheel.SpringRate = 100.f;
		Wheel.SpringPreload = 100.f;
		Wheel.SweepShape = ESweepShape::Shapecast;
		Wheel.MaxBrakeTorque = 3000.f;
		Wheel.MaxHandBrakeTorque = 6000.f;
	}
}

UCarDriveWheelOffroadFront::UCarDriveWheelOffroadFront()
{
	SetupOffroadWheel(*this);
	AxleType = EAxleType::Front;
	bAffectedBySteering = true;
	bAffectedByHandbrake = false;
	MaxSteerAngle = 40.f;
}

UCarDriveWheelOffroadRear::UCarDriveWheelOffroadRear()
{
	SetupOffroadWheel(*this);
	AxleType = EAxleType::Rear;
	bAffectedBySteering = false;
	bAffectedByHandbrake = true;
	MaxSteerAngle = 0.f;
}

UCarDriveWheelRear::UCarDriveWheelRear()
{
	AxleType = EAxleType::Rear;
	bAffectedBySteering = false;
	bAffectedByHandbrake = true;
	bAffectedByEngine = true;
	MaxSteerAngle = 0.f;
	WheelRadius = 40.f;
	WheelWidth = 40.f;
	FrictionForceMultiplier = 4.f;
	SlipThreshold = 100.f;
	SkidThreshold = 100.f;
	MaxHandBrakeTorque = 6000.f;
	CorneringStiffness = 750.f;
	SuspensionMaxRaise = 8.f;
	SuspensionMaxDrop = 12.f;
}
