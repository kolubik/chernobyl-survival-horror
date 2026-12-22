#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ZeroCoreTypes.h"
#include "AIStateMachineComponent.generated.h"

class APawn;
class ICreatureLocomotion;
class IShelterOccupant;
class UAIStateBase;
class UCreatureProfile;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FZeroCreatureStateSignature, ECreatureState, OldState, ECreatureState, NewState, ECreatureTrigger, Reason);

// AIStateMachine (ТЗ-60): общее ядро для всех трёх тварей.
// Тварь отличается профилем, таблицей переходов, сенсорами и компонентом передвижения.
UCLASS(ClassGroup = (ZeroAsh), meta = (BlueprintSpawnableComponent))
class ZEROASH_API UAIStateMachineComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAIStateMachineComponent();

	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|AI")
	FZeroCreatureStateSignature OnStateChanged;

	// Пусто: значения UCreatureProfile по умолчанию, то есть «Светляк».
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|AI")
	TObjectPtr<UCreatureProfile> Profile = nullptr;

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|AI")
	ECreatureState GetCurrentState() const { return CurrentState; }

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetPatrolPoints(const TArray<FVector>& InPatrolPoints) { PatrolPoints = InPatrolPoints; }

	// --- Для состояний и сенсоров ---

	const UCreatureProfile& GetProfile() const;
	ICreatureLocomotion* GetLocomotion() const;
	const TArray<FVector>& GetPatrolPoints() const { return PatrolPoints; }

	// INDEX_NONE: маршрута нет.
	int32 FindNearestPatrolPoint() const;

	const FVector& GetTargetLocation() const { return TargetLocation; }
	void SetTargetLocation(const FVector& NewTarget) { TargetLocation = NewTarget; }

	APawn* GetPlayerPawn() const;
	FVector GetPlayerLocation() const;

	// Игрок в укрытии не дальше ShelterCheckRadiusCm.
	bool IsNearOccupiedShelter() const;

	// Игрок в укрытии и задержал дыхание.
	bool IsPlayerHidden() const;

	bool TryCatchPlayer();

	void StartStunCooldown();
	bool IsStunOnCooldown() const;

	// Переход по таблице. false: для текущего состояния такого перехода нет.
	bool FireTrigger(ECreatureTrigger Trigger, float Strength = 0.0f);

private:
	UFUNCTION()
	void HandleForcedInhale(const FVector& Location);

	void ProcessStimuli();
	const FStateTransitionRow* FindTransition(ECreatureTrigger Trigger, float Strength) const;
	void ChangeState(ECreatureState NewState, ECreatureTrigger Reason);
	const IShelterOccupant* GetShelterOccupant() const;

	UPROPERTY(Transient)
	TMap<ECreatureState, TObjectPtr<UAIStateBase>> States;

	TArray<FStateTransitionRow> Transitions;
	TArray<FVector> PatrolPoints;
	FVector TargetLocation = FVector::ZeroVector;
	double StunCooldownUntil = 0.0;
	ECreatureState CurrentState = ECreatureState::Patrol;
	bool bHasCaughtPlayer = false;
};
