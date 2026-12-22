#pragma once
#include "Components/SceneComponent.h"
class UPrimitiveComponent : public USceneComponent { public: std::map<int, int> Resp; void SetCollisionEnabled(ECollisionEnabled::Type) {} void SetCollisionResponseToChannel(ECollisionChannel C, ECollisionResponse R) { Resp[C] = R; } void SetCollisionObjectType(ECollisionChannel) {} void SetCollisionProfileName(FName, bool = true) {} };
