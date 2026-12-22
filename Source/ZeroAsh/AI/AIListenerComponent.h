#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ZeroCoreInterfaces.h"
#include "Core/ZeroCoreTypes.h"
#include "AIListenerComponent.generated.h"

class UAIStateMachineComponent;

// Слух. Преграды уже учтены множителем, решение принимает UCreatureProfile::ClassifyNoise.
UCLASS(ClassGroup = (ZeroAsh), meta = (BlueprintSpawnableComponent))
class ZEROASH_API UAIListenerComponent : public UActorComponent, public INoiseListener, public ICreatureSense
{
	GENERATED_BODY()

public:
	UAIListenerComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// --- INoiseListener ---
	virtual FVector GetNoiseListenerLocation() const override;
	virtual void ReceiveNoise(const FNoiseEvent& NoiseEvent, float BarrierMultiplier) override;

	// --- ICreatureSense ---
	virtual ECreatureStimulusType GetSenseType() const override { return ECreatureStimulusType::Noise; }
	virtual void DrainStimuli(TArray<FCreatureStimulus>& OutStimuli) override;
	virtual void SetSenseEnabled(bool bEnabled) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UAIStateMachineComponent> StateMachine = nullptr;

	TArray<FCreatureStimulus> PendingStimuli;
	bool bIsEnabled = true;
};
