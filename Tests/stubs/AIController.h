#pragma once
#include "GameFramework/Controller.h"
#include "Navigation/PathFollowingComponent.h"
#include "GameFramework/Character.h"
class AAIController : public AController { public: static UClass* StaticClass() { static UClass C; return &C; } FVector Goal; bool Path = true, Fail = false; EPathFollowingStatus::Type St = EPathFollowingStatus::Idle;
	EPathFollowingRequestResult::Type MoveToLocation(const FVector& D, float = -1, bool = true, bool bPath = true, bool = false, bool = true, UClass* = nullptr, bool = true) { if (Fail) return EPathFollowingRequestResult::Failed; Goal = D; Path = bPath; if (FVector::Dist(D, P->L) < 1) { St = EPathFollowingStatus::Idle; return EPathFollowingRequestResult::AlreadyAtGoal; } St = EPathFollowingStatus::Moving; return EPathFollowingRequestResult::RequestSuccessful; }
	virtual void StopMovement() { St = EPathFollowingStatus::Idle; } EPathFollowingStatus::Type GetMoveStatus() const { return St; }
	void StepStub(float Dt) { if (St != EPathFollowingStatus::Moving) return; float S = static_cast<ACharacter*>(P)->CM->MaxWalkSpeed * Dt; double D = FVector::Dist(P->L, Goal); if (D <= S) { P->L = Goal; St = EPathFollowingStatus::Idle; } else P->L = P->L + (Goal - P->L).GetSafeNormal() * S; } };
