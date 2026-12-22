#include "Gameplay/GyroInputAdapter.h"

#include "GameFramework/PlayerController.h"

FVector2D UGyroInputAdapter::ReadLookDegrees(const APlayerController* PlayerController, float DeltaTime) const
{
	if (!bGyroEnabled || !PlayerController)
	{
		return FVector2D::ZeroVector;
	}

	FVector Tilt;
	FVector RotationRate;
	FVector Gravity;
	FVector Acceleration;
	PlayerController->GetInputMotionState(Tilt, RotationRate, Gravity, Acceleration);

	const float YawRate = static_cast<float>(FVector::DotProduct(RotationRate, YawAxisWeights));
	const float PitchRate = static_cast<float>(FVector::DotProduct(RotationRate, PitchAxisWeights));
	const float Scale = DegreesPerUnit * DeltaTime;
	return FVector2D(
		FMath::Abs(YawRate) > DeadZone ? YawRate * Scale : 0.0f,
		FMath::Abs(PitchRate) > DeadZone ? PitchRate * Scale : 0.0f);
}
