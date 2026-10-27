#include "CarDriveWheels.h"

UCarDriveWheelFront::UCarDriveWheelFront()
{
	AxleType = EAxleType::Front;
	bAffectedBySteering = true;
	bAffectedByHandbrake = false;
	bAffectedByEngine = true;
	MaxSteerAngle = 40.f;
	WheelRadius = 35.f;
	WheelWidth = 22.f;
	FrictionForceMultiplier = 3.f;
	CorneringStiffness = 750.f;
	SuspensionMaxRaise = 8.f;
	SuspensionMaxDrop = 12.f;
}

UCarDriveWheelRear::UCarDriveWheelRear()
{
	AxleType = EAxleType::Rear;
	bAffectedBySteering = false;
	bAffectedByHandbrake = true;
	bAffectedByEngine = true;
	MaxSteerAngle = 0.f;
	WheelRadius = 35.f;
	WheelWidth = 24.f;
	FrictionForceMultiplier = 3.f;
	CorneringStiffness = 750.f;
	SuspensionMaxRaise = 8.f;
	SuspensionMaxDrop = 12.f;
}
