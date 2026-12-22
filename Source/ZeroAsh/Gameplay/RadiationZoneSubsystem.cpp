#include "Gameplay/RadiationZoneSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Core/ZeroCoreHub.h"
#include "Core/ZeroCoreInterfaces.h"
#include "Gameplay/DosimeterComponent.h"
#include "Gameplay/PlayerConditionComponent.h"
#include "Gameplay/RadiationActors.h"
#include "Gameplay/ZeroGameplayRules.h"

void URadiationZoneSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(UpdateTimer, this, &URadiationZoneSubsystem::UpdatePlayer, UpdateIntervalSeconds, true);
}

void URadiationZoneSubsystem::Deinitialize()
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(UpdateTimer);
	}
	Super::Deinitialize();
}

void URadiationZoneSubsystem::RegisterSource(ARadiationSource* Source)
{
	Sources.AddUnique(TWeakObjectPtr<ARadiationSource>(Source));
}

void URadiationZoneSubsystem::UnregisterSource(ARadiationSource* Source)
{
	Sources.Remove(TWeakObjectPtr<ARadiationSource>(Source));
}

void URadiationZoneSubsystem::RegisterAirVolume(AContaminatedAirVolume* AirVolume)
{
	AirVolumes.AddUnique(TWeakObjectPtr<AContaminatedAirVolume>(AirVolume));
}

void URadiationZoneSubsystem::UnregisterAirVolume(AContaminatedAirVolume* AirVolume)
{
	AirVolumes.Remove(TWeakObjectPtr<AContaminatedAirVolume>(AirVolume));
}

FRadiationSample URadiationZoneSubsystem::SampleAt(const FVector& Location, bool bHasFilter) const
{
	FRadiationSample Sample;
	for (const TWeakObjectPtr<ARadiationSource>& Source : Sources)
	{
		if (const ARadiationSource* SourceActor = Source.Get())
		{
			Sample.DoseRateSvPerSecond += SourceActor->GetDoseRateAt(Location);
		}
	}
	for (const TWeakObjectPtr<AContaminatedAirVolume>& AirVolume : AirVolumes)
	{
		const AContaminatedAirVolume* VolumeActor = AirVolume.Get();
		if (VolumeActor && VolumeActor->ContainsPoint(Location))
		{
			Sample.bInContaminatedAir = true;
			break;
		}
	}
	if (Sample.bInContaminatedAir && !bHasFilter)
	{
		Sample.DoseRateSvPerSecond += ContaminatedAirDoseRate;
	}

	// Тварь двигает только стрелку. Берём ближайшую, то есть с наибольшим вкладом.
	if (const UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		for (UObject* TargetObject : Hub->GetDosimeterTargets())
		{
			if (const IDosimeterTarget* Target = Cast<IDosimeterTarget>(TargetObject))
			{
				const float DistanceCm = static_cast<float>(FVector::Dist(Location, Target->GetDosimeterTargetLocation()));
				Sample.CreatureNeedleContribution = FMath::Max(
					Sample.CreatureNeedleContribution,
					ZeroGameplayRules::CreatureToNeedle(DistanceCm, Target->GetNeedleReactionRadiusCm()));
			}
		}
	}
	return Sample;
}

void URadiationZoneSubsystem::UpdatePlayer()
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!Pawn)
	{
		return;
	}

	UPlayerConditionComponent* Condition = Pawn->FindComponentByClass<UPlayerConditionComponent>();
	const FRadiationSample Sample = SampleAt(Pawn->GetActorLocation(), Condition && Condition->HasFilter());

	if (!FMath::IsNearlyEqual(Sample.DoseRateSvPerSecond, LastDoseRate))
	{
		LastDoseRate = Sample.DoseRateSvPerSecond;
		OnDoseRateChanged.Broadcast(LastDoseRate);
	}

	if (UDosimeterComponent* Dosimeter = Pawn->FindComponentByClass<UDosimeterComponent>())
	{
		const float RawNeedle = FMath::Clamp(
			ZeroGameplayRules::DoseRateToNeedle(Sample.DoseRateSvPerSecond, NeedleFullScaleRate) + Sample.CreatureNeedleContribution,
			0.0f, 1.0f);
		Dosimeter->ApplyReading(RawNeedle);
		const float Needle = Dosimeter->GetNeedle();
		const bool bOperational = Dosimeter->IsOperational();
		if (!FMath::IsNearlyEqual(Needle, LastNeedle, 0.002f) || bOperational != bLastOperational)
		{
			LastNeedle = Needle;
			bLastOperational = bOperational;
			OnNeedleReadingChanged.Broadcast(Needle, bOperational);
		}
	}

	// Последним: смерть игрока может перезапустить сцену.
	if (Condition)
	{
		Condition->AdvanceCondition(Sample, UpdateIntervalSeconds);
	}
}
