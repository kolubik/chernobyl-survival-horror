#pragma once
#include "UObject/Object.h"
#include "Engine/EngineTypes.h"
class AActor;
struct FActorComponentTickFunction { bool bCanEverTick = false, bStartWithTickEnabled = true; float TickInterval = 0; };
class UActorComponent : public UObject {
public:
	FActorComponentTickFunction PrimaryComponentTick; AActor* OwnerStub = nullptr; bool TickOn = true; AActor* GetOwner() const { return OwnerStub; } UWorld* GetWorld() const override;
	virtual void BeginPlay() {} virtual void EndPlay(const EEndPlayReason::Type) {} virtual void TickComponent(float, ELevelTick, FActorComponentTickFunction*) {} void SetComponentTickEnabled(bool b) { TickOn = b; } bool IsComponentTickEnabled() const { return TickOn; }
};
