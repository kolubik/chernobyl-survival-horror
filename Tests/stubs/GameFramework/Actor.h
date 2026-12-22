#pragma once
#include "UObject/Object.h"
#include "Engine/EngineTypes.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
struct FActorTickFunction { bool bCanEverTick = false; };
class AActor : public UObject {
public:
	FActorTickFunction PrimaryActorTick; UWorld* WorldStub = nullptr; FVector L; FRotator R; TSet<UActorComponent*> Comps; TObjectPtr<USceneComponent> RootComponent; bool Killed = false;
	UWorld* GetWorld() const override { return WorldStub; } FVector GetActorLocation() const { return L; } FRotator GetActorRotation() const { return R; } FTransform GetActorTransform() const { return FTransform(L); } bool SetActorLocation(const FVector& P) { L = P; return true; } bool SetActorTransform(const FTransform& T) { L = T.L; return true; }
	virtual void GetActorEyesViewPoint(FVector& OL, FRotator& OR) const { OL = L; OR = R; } const TSet<UActorComponent*>& GetComponents() const { return Comps; } void SetRootComponent(USceneComponent* C) { RootComponent = C; } bool Destroy() { return Killed = true; } void AddActorLocalRotation(const FRotator&) {} void SetActorRelativeRotation(const FRotator&) {}
	template<class T> T* FindComponentByClass() const { for (auto* C : Comps) if (T* X = dynamic_cast<T*>(C)) return X; return nullptr; }
	virtual void PostInitializeComponents() {} virtual void BeginPlay() {} virtual void EndPlay(const EEndPlayReason::Type) {} virtual void Tick(float) {} FVector GetActorForwardVector() const { return R.Vector(); } FVector GetActorRightVector() const { return FRotator(0, R.Yaw + 90).Vector(); }
	void StartStub() { PostInitializeComponents(); for (auto* C : Comps) C->BeginPlay(); BeginPlay(); }
};
inline UWorld* UActorComponent::GetWorld() const { return OwnerStub ? OwnerStub->GetWorld() : nullptr; }
template<class T> T* UObject::CreateDefaultSubobject(FName N) { T* C = new T(); C->OuterStub = this; C->NameStub = N; C->OwnerStub = static_cast<AActor*>(this); static_cast<AActor*>(this)->Comps.Add(C); return C; }
