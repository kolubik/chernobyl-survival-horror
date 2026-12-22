#pragma once
#include "Components/PrimitiveComponent.h"
class UBoxComponent : public UPrimitiveComponent { public: FVector Ext{ 100, 100, 100 }; void SetBoxExtent(const FVector& E, bool = true) { Ext = E; } FVector GetUnscaledBoxExtent() const { return Ext; } void InitBoxExtent(const FVector& E) { Ext = E; } };
