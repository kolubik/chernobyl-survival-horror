#include "Gameplay/ShelterComponent.h"

#include "GameFramework/Actor.h"
#include "Core/ZeroCoreHub.h"
#include "Gameplay/BreathComponent.h"

UShelterComponent::UShelterComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UShelterComponent::BeginPlay()
{
	Super::BeginPlay();
	// После перезапуска уровня в UZeroCoreHub могло остаться прежнее значение.
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->PublishPlayerShelter(bInShelter);
	}
}

void UShelterComponent::NotifyChanged()
{
	OnShelterChanged.Broadcast(bInShelter);
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->PublishPlayerShelter(bInShelter);
	}
}

void UShelterComponent::EnterShelter(const FVector& InShelterLocation)
{
	if (!bInShelter)
	{
		bInShelter = true;
		ShelterLocation = InShelterLocation;
		NotifyChanged();
	}
}

void UShelterComponent::ExitShelter()
{
	if (!bInShelter)
	{
		return;
	}
	bInShelter = false;
	if (UBreathComponent* Breath = GetOwner()->FindComponentByClass<UBreathComponent>())
	{
		Breath->StopHolding();
	}
	NotifyChanged();
}

bool UShelterComponent::IsHoldingBreath() const
{
	const UBreathComponent* Breath = GetOwner() ? GetOwner()->FindComponentByClass<UBreathComponent>() : nullptr;
	return Breath && Breath->IsHolding();
}
