#pragma once
#include "UObject/Object.h"
#include "TimerManager.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Subsystems/WorldSubsystem.h"
class UGameInstance; class APlayerController;
class UWorld : public UObject {
public:
	double Time = 0; FTimerManager TM; UGameInstance* GI = nullptr; APlayerController* PC = nullptr; std::vector<UWorldSubsystem*> Subs;
	std::function<bool(FHitResult&, const FVector&, const FVector&, ECollisionChannel, const FCollisionQueryParams&)> Trace;
	std::function<bool(TArray<FHitResult>&, const FVector&, const FVector&)> ObjTrace;
	UWorld* GetWorld() const override { return const_cast<UWorld*>(this); } double GetTimeSeconds() const { return Time; } FTimerManager& GetTimerManager() const { return const_cast<FTimerManager&>(TM); }
	UGameInstance* GetGameInstance() const { return GI; } APlayerController* GetFirstPlayerController() const { return PC; }
	template<class T> T* GetSubsystem() const { for (auto* S : Subs) if (T* X = dynamic_cast<T*>(S)) return X; return nullptr; } template<class T> T* AddStub() { T* S = NewObject<T>(this); Subs.push_back(S); FSubsystemCollectionBase C; S->Initialize(C); S->OnWorldBeginPlay(*this); return S; }
	bool LineTraceSingleByChannel(FHitResult& H, const FVector& A, const FVector& B, ECollisionChannel C, const FCollisionQueryParams& P = FCollisionQueryParams()) const { return Trace && Trace(H, A, B, C, P); }
	bool LineTraceMultiByObjectType(TArray<FHitResult>& H, const FVector& A, const FVector& B, const FCollisionObjectQueryParams&, const FCollisionQueryParams& = FCollisionQueryParams()) const { return ObjTrace && ObjTrace(H, A, B); }
};
