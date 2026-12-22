#pragma once
#include "Components/ActorComponent.h"
class USceneComponent : public UActorComponent { public: FVector Loc; bool Vis = true; void SetupAttachment(USceneComponent*, FName = NAME_None) {} void SetVisibility(bool b, bool = false) { Vis = b; } FTransform GetComponentTransform() const { return FTransform(Loc); } void SetRelativeLocation(const FVector&) {} void SetRelativeRotation(const FRotator&) {} FVector GetForwardVector() const { return { 1, 0, 0 }; } FVector GetComponentLocation() const { return Loc; } void SetMobility(EComponentMobility::Type) {} };
