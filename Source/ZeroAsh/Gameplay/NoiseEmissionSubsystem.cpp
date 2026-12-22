#include "Gameplay/NoiseEmissionSubsystem.h"

#include "CollisionQueryParams.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/ZeroCoreDataAssets.h"
#include "Core/ZeroCoreHub.h"
#include "Core/ZeroCoreInterfaces.h"
#include "Core/ZeroCoreLog.h"

void UNoiseEmissionSubsystem::SetProfileSet(UNoiseProfileSet* InProfileSet)
{
	ProfileSet = InProfileSet;
	Profiles.Reset();
	if (!ProfileSet || !ProfileSet->NoiseProfileTable)
	{
		UE_LOG(LogZeroAsh, Error, TEXT("NoiseEmissionSystem: DT_NoiseProfiles is not set, creatures will hear nothing."));
		return;
	}

	TArray<FNoiseProfileRow*> Rows;
	ProfileSet->NoiseProfileTable->GetAllRows<FNoiseProfileRow>(TEXT("NoiseEmissionSystem"), Rows);
	for (const FNoiseProfileRow* Row : Rows)
	{
		if (Row)
		{
			Profiles.Add(*Row);
		}
	}
}

float UNoiseEmissionSubsystem::GetDynamoIntervalSeconds() const
{
	return ProfileSet ? ProfileSet->DynamoNoiseIntervalSeconds : 0.5f;
}

const FNoiseProfileRow* UNoiseEmissionSubsystem::FindProfile(ENoiseAction Action, ENoiseSurface Surface) const
{
	for (const FNoiseProfileRow& Row : Profiles)
	{
		if (Row.Action == Action && Row.Surface == Surface)
		{
			return &Row;
		}
	}
	return nullptr;
}

bool UNoiseEmissionSubsystem::EmitNoise(ENoiseAction Action, ENoiseSurface Surface, const FVector& Location, AActor* NoiseInstigator, FGameplayTag SourceTag, AActor* HitActor)
{
	const FNoiseProfileRow* Profile = FindProfile(Action, Surface);
	const UWorld* World = GetWorld();
	if (!Profile || !World)
	{
		UE_LOG(LogZeroAsh, Warning, TEXT("NoiseEmissionSystem: no profile for action %d on surface %d."), static_cast<int32>(Action), static_cast<int32>(Surface));
		return false;
	}

	FNoiseEvent NoiseEvent;
	NoiseEvent.SourceTag = SourceTag;
	NoiseEvent.Action = Action;
	NoiseEvent.Surface = Surface;
	NoiseEvent.Loudness = Profile->Loudness;
	NoiseEvent.Location = Location;
	NoiseEvent.RadiusCm = Profile->RadiusCm;
	NoiseEvent.TimeSeconds = World->GetTimeSeconds();
	NoiseEvent.Instigator = NoiseInstigator;
	OnNoiseEmitted.Broadcast(NoiseEvent);

	const UZeroCoreHub* Hub = UZeroCoreHub::Get(this);
	if (!Hub)
	{
		return true;
	}

	for (UObject* ListenerObject : Hub->GetNoiseListeners())
	{
		INoiseListener* Listener = Cast<INoiseListener>(ListenerObject);
		if (!Listener)
		{
			continue;
		}

		const UActorComponent* ListenerComponent = Cast<UActorComponent>(ListenerObject);
		const AActor* ListenerActor = ListenerComponent ? ListenerComponent->GetOwner() : Cast<AActor>(ListenerObject);
		const FVector ListenerLocation = Listener->GetNoiseListenerLocation();

		FNoiseEvent ListenerEvent = NoiseEvent;
		ListenerEvent.bDirectHit = HitActor != nullptr && HitActor == ListenerActor;

		// Преграды только уменьшают радиус: за его пределами луч не нужен.
		if (!ListenerEvent.bDirectHit && FVector::Dist(Location, ListenerLocation) > NoiseEvent.RadiusCm)
		{
			continue;
		}

		// Порядок обязателен: сначала преграды, затем слушатель считает глубину.
		const float BarrierMultiplier = MeasureBarriers(Location, ListenerLocation, NoiseInstigator, ListenerActor);
		Listener->ReceiveNoise(ListenerEvent, BarrierMultiplier);
	}
	return true;
}

float UNoiseEmissionSubsystem::MeasureBarriers(const FVector& Start, const FVector& End, const AActor* NoiseInstigator, const AActor* ListenerActor) const
{
	// Запрос по типам объектов возвращает все пересечения, а не только первое:
	// стена перед дверью не должна прятать дверь.
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	FCollisionQueryParams Params(TEXT("ZeroNoiseBarrier"), false, NoiseInstigator);
	if (ListenerActor)
	{
		Params.AddIgnoredActor(ListenerActor);
	}

	TArray<FHitResult> Hits;
	GetWorld()->LineTraceMultiByObjectType(Hits, Start, End, ObjectParams, Params);

	float Multiplier = 1.0f;
	TArray<const AActor*> Counted;
	for (const FHitResult& Hit : Hits)
	{
		// Одна дверь из нескольких мешей считается один раз.
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || Counted.Contains(HitActor))
		{
			continue;
		}
		if (const INoiseBarrier* Barrier = ZeroCore::FindInterface<INoiseBarrier>(HitActor))
		{
			Counted.Add(HitActor);
			Multiplier *= FMath::Clamp(Barrier->GetNoiseMultiplier(), 0.0f, 1.0f);
		}
	}
	return Multiplier;
}
