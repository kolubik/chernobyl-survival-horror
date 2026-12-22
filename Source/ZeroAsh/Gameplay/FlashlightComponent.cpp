#include "Gameplay/FlashlightComponent.h"

#include "Components/SpotLightComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Gameplay/NoiseEmissionSubsystem.h"
#include "Gameplay/SaveLoadSubsystem.h"
#include "Gameplay/SurfaceProbeComponent.h"
#include "Gameplay/ZeroGameplayRules.h"

UFlashlightComponent::UFlashlightComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UFlashlightComponent::BeginPlay()
{
	Super::BeginPlay();
	Light = GetOwner()->FindComponentByClass<USpotLightComponent>();
	if (Light)
	{
		BaseIntensity = Light->Intensity;
	}
	USaveLoadSubsystem::RegisterSaveable(this);
	RefreshLight();
}

void UFlashlightComponent::ToggleSwitch()
{
	State.bIsOn = !State.bIsOn;
	RefreshLight();
	OnFlashlightChanged.Broadcast(State);
}

void UFlashlightComponent::StartDynamo()
{
	if (State.bIsCrankingDynamo)
	{
		return;
	}
	State.bIsCrankingDynamo = true;
	DynamoNoiseCountdown = 0.0f;
	OnFlashlightChanged.Broadcast(State);
}

void UFlashlightComponent::StopDynamo()
{
	if (State.bIsCrankingDynamo)
	{
		State.bIsCrankingDynamo = false;
		OnFlashlightChanged.Broadcast(State);
	}
}

void UFlashlightComponent::InsertBattery()
{
	State.Charge = 1.0f;
	RefreshLight();
	OnFlashlightChanged.Broadcast(State);
}

void UFlashlightComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const bool bWasEmitting = IsEmittingLight();
	const bool bWasFlickering = State.bIsFlickering;

	if (bWasEmitting)
	{
		State.Charge -= DeltaTime / FullChargeSeconds;
	}
	if (State.bIsCrankingDynamo)
	{
		State.Charge += DynamoChargePerSecond * DeltaTime;
		DynamoNoiseCountdown -= DeltaTime;
		if (DynamoNoiseCountdown <= 0.0f)
		{
			const UNoiseEmissionSubsystem* Noise = GetWorld()->GetSubsystem<UNoiseEmissionSubsystem>();
			DynamoNoiseCountdown += Noise ? Noise->GetDynamoIntervalSeconds() : 0.5f;
			EmitDynamoNoise();
		}
	}
	State.Charge = FMath::Clamp(State.Charge, 0.0f, 1.0f);

	FlickerTime += DeltaTime;
	RefreshLight();
	if (bWasEmitting != IsEmittingLight() || bWasFlickering != State.bIsFlickering)
	{
		OnFlashlightChanged.Broadcast(State);
	}
}

void UFlashlightComponent::EmitDynamoNoise() const
{
	AActor* OwnerActor = GetOwner();
	if (UNoiseEmissionSubsystem* Noise = GetWorld()->GetSubsystem<UNoiseEmissionSubsystem>())
	{
		const USurfaceProbeComponent* Probe = OwnerActor->FindComponentByClass<USurfaceProbeComponent>();
		const ENoiseSurface Surface = Probe ? Probe->ProbeSurface() : ENoiseSurface::ConcreteDry;
		Noise->EmitNoise(ENoiseAction::Dynamo, Surface, OwnerActor->GetActorLocation(), OwnerActor, FGameplayTag());
	}
}

void UFlashlightComponent::RefreshLight()
{
	State.bIsFlickering = IsEmittingLight() && State.Charge < FlickerBelowCharge;
	if (!Light)
	{
		return;
	}

	float Brightness = State.bIsOn ? ZeroGameplayRules::FlashlightBrightness(State.Charge, DimBelowCharge, DimBrightness) : 0.0f;
	if (State.bIsFlickering && FMath::Sin(FlickerTime * 23.0f) + FMath::Sin(FlickerTime * 37.7f) > 1.2f)
	{
		Brightness *= 0.35f;
	}
	Light->SetVisibility(Brightness > 0.0f);
	Light->SetIntensity(BaseIntensity * Brightness);
}

bool UFlashlightComponent::GetBeamSample(FBeamSample& OutSample) const
{
	const AActor* OwnerActor = GetOwner();
	if (!IsEmittingLight() || !OwnerActor)
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	OwnerActor->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	OutSample.Origin = ViewLocation;
	OutSample.Direction = ViewRotation.Vector();
	OutSample.Intensity = ZeroGameplayRules::FlashlightBrightness(State.Charge, DimBelowCharge, DimBrightness);
	return true;
}

FName UFlashlightComponent::GetSaveId() const
{
	return FName(TEXT("Flashlight"));
}

void UFlashlightComponent::CaptureState(FSaveSnapshot& OutSnapshot) const
{
	OutSnapshot.ItemCharges.Add(GetSaveId(), State.Charge);
}

void UFlashlightComponent::ApplyState(const FSaveSnapshot& Snapshot)
{
	if (const float* SavedCharge = Snapshot.ItemCharges.Find(GetSaveId()))
	{
		State.Charge = FMath::Clamp(*SavedCharge, 0.0f, 1.0f);
		State.bIsCrankingDynamo = false;
		RefreshLight();
		OnFlashlightChanged.Broadcast(State);
	}
}
