#include "Gameplay/ShelterComponent.h"

#include "GameFramework/Actor.h"
#include "Gameplay/BreathComponent.h"

UShelterComponent::UShelterComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UShelterComponent::EnterShelter(const FVector& InShelterLocation)
{
	if (!bInShelter)
	{
		bInShelter = true;
		ShelterLocation = InShelterLocation;
		OnShelterChanged.Broadcast(true);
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
	OnShelterChanged.Broadcast(false);
}

bool UShelterComponent::IsHoldingBreath() const
{
	const UBreathComponent* Breath = GetOwner() ? GetOwner()->FindComponentByClass<UBreathComponent>() : nullptr;
	return Breath && Breath->IsHolding();
}
