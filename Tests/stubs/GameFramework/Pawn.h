#pragma once
#include "GameFramework/Actor.h"
class AController; class UInputComponent;
enum class EAutoPossessAI : uint8 { Disabled, PlacedInWorld, Spawned, PlacedInWorldOrSpawned };
class APawn : public AActor { public: AController* Ctrl = nullptr; TSubclassOf<AController> AIControllerClass; EAutoPossessAI AutoPossessAI = EAutoPossessAI::PlacedInWorld; bool bUseControllerRotationYaw = true; FVector LastMove; float YawIn = 0, PitchIn = 0; AController* GetController() const { return Ctrl; } virtual void SetupPlayerInputComponent(UInputComponent*) {} void AddMovementInput(FVector D, float S = 1, bool = false) { LastMove = D * S; } void AddControllerYawInput(float V) { YawIn += V; } void AddControllerPitchInput(float V) { PitchIn += V; } virtual void PossessedBy(AController* C) { Ctrl = C; } bool IsLocallyControlled() const { return true; } };
