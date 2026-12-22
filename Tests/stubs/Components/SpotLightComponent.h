#pragma once
#include "Components/SceneComponent.h"
class USpotLightComponent : public USceneComponent { public: float Intensity = 5000; void SetIntensity(float I) { Intensity = I; } void SetInnerConeAngle(float) {} void SetOuterConeAngle(float) {} void SetAttenuationRadius(float) {} void SetCastShadows(bool) {} };
