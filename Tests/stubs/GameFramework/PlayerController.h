#pragma once
#include "GameFramework/Controller.h"
class ULocalPlayer;
class APlayerController : public AController { public: ULocalPlayer* LP = nullptr; FVector Gyro; ULocalPlayer* GetLocalPlayer() const { return LP; } void GetInputMotionState(FVector& T, FVector& RR, FVector& G, FVector& A) const { T = G = A = FVector(); RR = Gyro; } };
