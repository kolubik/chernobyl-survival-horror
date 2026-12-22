#include "Gameplay/BreathComponent.h"

#include "GameFramework/Actor.h"
#include "Core/ZeroCoreHub.h"
#include "Gameplay/ShelterComponent.h"

UBreathComponent::UBreathComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UBreathComponent::BeginPlay()
{
	Super::BeginPlay();
	ReserveSeconds = MaxReserveSeconds;
}

bool UBreathComponent::StartHolding()
{
	if (bIsHolding)
	{
		return true;
	}
	const UShelterComponent* Shelter = GetOwner() ? GetOwner()->FindComponentByClass<UShelterComponent>() : nullptr;
	if (ReserveSeconds < MinReserveToHoldSeconds || (Shelter && !Shelter->IsInShelter()))
	{
		return false;
	}
	bIsHolding = true;
	NotifyChanged();
	return true;
}

void UBreathComponent::StopHolding()
{
	if (bIsHolding)
	{
		bIsHolding = false;
		RecoveryDelayLeft = RecoveryDelaySeconds;
		NotifyChanged();
	}
}

void UBreathComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsHolding)
	{
		ReserveSeconds = FMath::Max(ReserveSeconds - DeltaTime, 0.0f);
		if (ReserveSeconds > 0.0f)
		{
			NotifyChanged();
			return;
		}

		// Принудительный вдох: AI сам решит, достаточно ли близко тварь.
		StopHolding();
		if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
		{
			Hub->OnForcedInhale.Broadcast(GetOwner()->GetActorLocation());
		}
		return;
	}

	float RecoveryTime = DeltaTime;
	if (RecoveryDelayLeft > 0.0f)
	{
		RecoveryTime = FMath::Max(DeltaTime - RecoveryDelayLeft, 0.0f);
		RecoveryDelayLeft = FMath::Max(RecoveryDelayLeft - DeltaTime, 0.0f);
	}
	ReserveSeconds = FMath::Min(ReserveSeconds + RecoveryRate * RecoveryTime, MaxReserveSeconds);
}

void UBreathComponent::NotifyChanged() const
{
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->OnBreathChanged.Broadcast(ReserveSeconds / MaxReserveSeconds, bIsHolding);
	}
}
