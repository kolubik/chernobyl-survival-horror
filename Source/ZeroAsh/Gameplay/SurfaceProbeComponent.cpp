#include "Gameplay/SurfaceProbeComponent.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

USurfaceProbeComponent::USurfaceProbeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

ENoiseSurface USurfaceProbeComponent::ProbeSurface() const
{
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return ENoiseSurface::ConcreteDry;
	}
	FVector Point;
	return ProbeDown(GetWorld(), OwnerActor->GetActorLocation() + FVector(0.0, 0.0, StartOffsetCm), ProbeLengthCm, OwnerActor, Point);
}

ENoiseSurface USurfaceProbeComponent::ProbeDown(const UWorld* World, const FVector& Start, float LengthCm, const AActor* IgnoredActor, FVector& OutPoint)
{
	if (!World)
	{
		return ENoiseSurface::ConcreteDry;
	}

	FCollisionQueryParams Params(TEXT("ZeroSurfaceProbe"), false, IgnoredActor);
	Params.bReturnPhysicalMaterial = true;
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, Start, Start - FVector(0.0, 0.0, LengthCm), ZeroCollision::SurfaceProbe, Params))
	{
		return ENoiseSurface::ConcreteDry;
	}
	OutPoint = Hit.ImpactPoint;
	return UPhysicalMaterial::DetermineSurfaceType(Hit.PhysMaterial.Get()) == SurfaceType1
		? ENoiseSurface::WaterDeep
		: ENoiseSurface::ConcreteDry;
}
