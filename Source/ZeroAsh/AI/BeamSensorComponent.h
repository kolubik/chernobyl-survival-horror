#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ZeroCoreInterfaces.h"
#include "Core/ZeroCoreTypes.h"
#include "BeamSensorComponent.generated.h"

class UAIStateMachineComponent;

// Луч фонарика «в упор» и издалека (ТЗ-22). Опрашивает IBeamSource игрока.
UCLASS(ClassGroup = (ZeroAsh), meta = (BlueprintSpawnableComponent))
class ZEROASH_API UBeamSensorComponent : public UActorComponent, public ICreatureSense
{
	GENERATED_BODY()

public:
	UBeamSensorComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Сколько секунд подряд луч держится на твари в упор.
	UFUNCTION(BlueprintPure, Category = "ZeroAsh|AI")
	float GetHeldSeconds() const { return HeldSeconds; }

	// --- ICreatureSense ---
	virtual ECreatureStimulusType GetSenseType() const override { return ECreatureStimulusType::LightBeam; }
	virtual void DrainStimuli(TArray<FCreatureStimulus>& OutStimuli) override;
	virtual void SetSenseEnabled(bool bEnabled) override;

private:
	bool HasLineOfSight(const FVector& Start, const AActor* PlayerActor) const;

	UPROPERTY(Transient)
	TObjectPtr<UAIStateMachineComponent> StateMachine = nullptr;

	TArray<FCreatureStimulus> PendingStimuli;
	float HeldSeconds = 0.0f;
};
