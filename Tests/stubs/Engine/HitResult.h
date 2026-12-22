#pragma once
#include "CoreMinimal.h"
class AActor; class UPrimitiveComponent; class UPhysicalMaterial;
struct FHitResult { bool bBlockingHit = false; FVector Location, ImpactPoint; TWeakObjectPtr<UPhysicalMaterial> PhysMaterial; AActor* A = nullptr; UPrimitiveComponent* C = nullptr; AActor* GetActor() const { return A; } UPrimitiveComponent* GetComponent() const { return C; } };
