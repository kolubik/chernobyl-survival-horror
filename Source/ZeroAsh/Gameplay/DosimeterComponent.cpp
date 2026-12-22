#include "Gameplay/DosimeterComponent.h"

#include "Engine/World.h"
#include "Core/ZeroCoreHub.h"

UDosimeterComponent::UDosimeterComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDosimeterComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->OnDosimeterDisableRequested.AddDynamic(this, &UDosimeterComponent::DisableFor);
	}
}

void UDosimeterComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->OnDosimeterDisableRequested.RemoveDynamic(this, &UDosimeterComponent::DisableFor);
	}
	Super::EndPlay(EndPlayReason);
}

bool UDosimeterComponent::IsOperational() const
{
	const UWorld* World = GetWorld();
	return !World || World->GetTimeSeconds() >= DisabledUntil;
}

void UDosimeterComponent::DisableFor(float Seconds)
{
	if (const UWorld* World = GetWorld())
	{
		DisabledUntil = FMath::Max(DisabledUntil, static_cast<double>(World->GetTimeSeconds()) + Seconds);
	}
}

void UDosimeterComponent::ApplyReading(float RawNeedle)
{
	const bool bOperational = IsOperational();
	Needle = bOperational ? FMath::Clamp(RawNeedle, 0.0f, 1.0f) : 0.0f;

	const float NewRate = bOperational ? FMath::Lerp(MinClicksPerSecond, MaxClicksPerSecond, Needle) : 0.0f;
	if (!FMath::IsNearlyEqual(NewRate, ClicksPerSecond, 0.05f))
	{
		ClicksPerSecond = NewRate;
		OnGeigerRateChanged.Broadcast(ClicksPerSecond);
	}
}
