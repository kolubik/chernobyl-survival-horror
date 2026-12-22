#pragma once
#include "Components/ActorComponent.h"
enum EMovementMode { MOVE_None, MOVE_Walking };
struct FNavAgentStub { bool bCanCrouch = false; };
class UCharacterMovementComponent : public UActorComponent { public: float MaxWalkSpeed = 600, MaxWalkSpeedCrouched = 300, MaxAcceleration = 2048, BrakingDecelerationWalking = 2048; FVector Velocity; bool bOrientRotationToMovement = false, Ground = true; FNavAgentStub N; FNavAgentStub& GetNavAgentPropertiesRef() { return N; } bool IsMovingOnGround() const { return Ground; } void DisableMovement() { Ground = false; } void SetMovementMode(EMovementMode M) { Ground = M == MOVE_Walking; } void StopMovementImmediately() { Velocity = FVector(); } };
