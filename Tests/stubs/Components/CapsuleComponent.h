#pragma once
#include "Components/PrimitiveComponent.h"
class UCapsuleComponent : public UPrimitiveComponent { public: float GetScaledCapsuleHalfHeight() const { return 88; } void InitCapsuleSize(float, float) {} };
