#include "AI/AIListenerComponent.h"

#include "GameFramework/Actor.h"
#include "AI/AIStateMachineComponent.h"
#include "Core/ZeroCoreDataAssets.h"
#include "Core/ZeroCoreHub.h"

UAIListenerComponent::UAIListenerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UAIListenerComponent::BeginPlay()
{
	Super::BeginPlay();
	StateMachine = GetOwner()->FindComponentByClass<UAIStateMachineComponent>();
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->RegisterNoiseListener(this);
	}
}

void UAIListenerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->UnregisterNoiseListener(this);
	}
	Super::EndPlay(EndPlayReason);
}

FVector UAIListenerComponent::GetNoiseListenerLocation() const
{
	return GetOwner()->GetActorLocation();
}

void UAIListenerComponent::ReceiveNoise(const FNoiseEvent& NoiseEvent, float BarrierMultiplier)
{
	// Профиль готов после BeginPlay автомата: порядок компонентов не гарантирован.
	if (!bIsEnabled || !StateMachine || !StateMachine->Profile)
	{
		return;
	}

	const FVector ListenerLocation = GetNoiseListenerLocation();
	const float DepthCm = NoiseEvent.ComputeDepthCm(ListenerLocation, BarrierMultiplier);
	const float DistanceCm = static_cast<float>(FVector::Dist(NoiseEvent.Location, ListenerLocation));

	FCreatureStimulus Stimulus;
	Stimulus.Type = ECreatureStimulusType::Noise;
	Stimulus.Trigger = StateMachine->GetProfile().ClassifyNoise(StateMachine->GetCurrentState(), NoiseEvent, DepthCm, DistanceCm);
	Stimulus.Location = NoiseEvent.Location;
	Stimulus.Strength = FMath::Max(DepthCm, 0.0f);
	Stimulus.TimeSeconds = NoiseEvent.TimeSeconds;
	if (Stimulus.Trigger != ECreatureTrigger::None)
	{
		PendingStimuli.Add(Stimulus);
	}
}

void UAIListenerComponent::DrainStimuli(TArray<FCreatureStimulus>& OutStimuli)
{
	OutStimuli.Append(PendingStimuli);
	PendingStimuli.Reset();
}

void UAIListenerComponent::SetSenseEnabled(bool bEnabled)
{
	bIsEnabled = bEnabled;
	if (!bIsEnabled)
	{
		PendingStimuli.Reset();
	}
}
