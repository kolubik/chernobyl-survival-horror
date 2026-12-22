#include "AI/BeamSensorComponent.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "AI/AIStateMachineComponent.h"
#include "Core/ZeroCoreDataAssets.h"
#include "Core/ZeroCoreHub.h"

UBeamSensorComponent::UBeamSensorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void UBeamSensorComponent::BeginPlay()
{
	Super::BeginPlay();
	StateMachine = GetOwner()->FindComponentByClass<UAIStateMachineComponent>();
}

void UBeamSensorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!StateMachine || !StateMachine->Profile)
	{
		return;
	}

	APawn* Player = StateMachine->GetPlayerPawn();
	const IBeamSource* BeamSource = ZeroCore::FindInterface<IBeamSource>(Player);
	const UCreatureProfile& Profile = StateMachine->GetProfile();
	FBeamSample Beam;
	if (!BeamSource || !BeamSource->GetBeamSample(Beam))
	{
		HeldSeconds = 0.0f;
		return;
	}

	const FVector CreatureLocation = GetOwner()->GetActorLocation();
	const float DistanceCm = static_cast<float>(FVector::Dist(Beam.Origin, CreatureLocation));
	const float AngleDegrees = Beam.GetAngleToPointDegrees(CreatureLocation);

	// Дешёвые проверки раньше трассировки.
	if (DistanceCm > Profile.BeamFarDistanceCm || AngleDegrees > Profile.BeamMaxAngleDegrees || !HasLineOfSight(Beam.Origin, Player))
	{
		HeldSeconds = 0.0f;
		return;
	}

	HeldSeconds = DistanceCm <= Profile.BeamPointBlankDistanceCm ? HeldSeconds + DeltaTime : 0.0f;

	FCreatureStimulus Stimulus;
	Stimulus.Type = ECreatureStimulusType::LightBeam;
	Stimulus.Trigger = Profile.ClassifyBeam(StateMachine->GetCurrentState(), DistanceCm, AngleDegrees, HeldSeconds, StateMachine->IsStunOnCooldown());
	Stimulus.Location = Player->GetActorLocation();
	Stimulus.Strength = Beam.Intensity;
	Stimulus.TimeSeconds = GetWorld()->GetTimeSeconds();
	if (Stimulus.Trigger != ECreatureTrigger::None)
	{
		PendingStimuli.Add(Stimulus);
	}
}

bool UBeamSensorComponent::HasLineOfSight(const FVector& Start, const AActor* PlayerActor) const
{
	FCollisionQueryParams Params(TEXT("ZeroBeamSight"), false, GetOwner());
	Params.AddIgnoredActor(PlayerActor);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, Start, GetOwner()->GetActorLocation(), ECC_Visibility, Params);
}

void UBeamSensorComponent::DrainStimuli(TArray<FCreatureStimulus>& OutStimuli)
{
	OutStimuli.Append(PendingStimuli);
	PendingStimuli.Reset();
}

void UBeamSensorComponent::SetSenseEnabled(bool bEnabled)
{
	SetComponentTickEnabled(bEnabled);
	HeldSeconds = 0.0f;
	PendingStimuli.Reset();
}
