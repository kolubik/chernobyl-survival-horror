#include "Gameplay/RadiationActors.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Gameplay/RadiationZoneSubsystem.h"
#include "Gameplay/ZeroGameplayRules.h"

ARadiationSource::ARadiationSource()
{
	PrimaryActorTick.bCanEverTick = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
}

float ARadiationSource::GetDoseRateAt(const FVector& Location) const
{
	const float DistanceCm = static_cast<float>(FVector::Dist(GetActorLocation(), Location));
	return ZeroGameplayRules::ComputeDoseRate(DistanceCm, DoseRateAtOneMeter, MinDistanceCm, MaxDistanceCm);
}

void ARadiationSource::BeginPlay()
{
	Super::BeginPlay();
	if (URadiationZoneSubsystem* Radiation = GetWorld()->GetSubsystem<URadiationZoneSubsystem>())
	{
		Radiation->RegisterSource(this);
	}
}

void ARadiationSource::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (URadiationZoneSubsystem* Radiation = GetWorld() ? GetWorld()->GetSubsystem<URadiationZoneSubsystem>() : nullptr)
	{
		Radiation->UnregisterSource(this);
	}
	Super::EndPlay(EndPlayReason);
}

AContaminatedAirVolume::AContaminatedAirVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	Volume = CreateDefaultSubobject<UBoxComponent>(TEXT("Volume"));
	Volume->InitBoxExtent(FVector(200.0, 200.0, 150.0));
	Volume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetRootComponent(Volume);
}

bool AContaminatedAirVolume::ContainsPoint(const FVector& Location) const
{
	const FVector Local = Volume->GetComponentTransform().InverseTransformPosition(Location);
	const FVector Extent = Volume->GetUnscaledBoxExtent();
	return FMath::Abs(static_cast<float>(Local.X)) <= Extent.X
		&& FMath::Abs(static_cast<float>(Local.Y)) <= Extent.Y
		&& FMath::Abs(static_cast<float>(Local.Z)) <= Extent.Z;
}

void AContaminatedAirVolume::BeginPlay()
{
	Super::BeginPlay();
	if (URadiationZoneSubsystem* Radiation = GetWorld()->GetSubsystem<URadiationZoneSubsystem>())
	{
		Radiation->RegisterAirVolume(this);
	}
}

void AContaminatedAirVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (URadiationZoneSubsystem* Radiation = GetWorld() ? GetWorld()->GetSubsystem<URadiationZoneSubsystem>() : nullptr)
	{
		Radiation->UnregisterAirVolume(this);
	}
	Super::EndPlay(EndPlayReason);
}
