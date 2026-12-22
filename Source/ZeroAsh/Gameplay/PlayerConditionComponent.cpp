#include "Gameplay/PlayerConditionComponent.h"

#include "Core/ZeroCoreHub.h"
#include "Gameplay/SaveLoadSubsystem.h"
#include "Gameplay/ZeroGameplayRules.h"

UPlayerConditionComponent::UPlayerConditionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPlayerConditionComponent::BeginPlay()
{
	Super::BeginPlay();
	State.FilterSecondsRemaining = FilterSeconds;
	USaveLoadSubsystem::RegisterSaveable(this);
	NotifyChanged();
}

void UPlayerConditionComponent::AdvanceCondition(const FRadiationSample& Sample, float DeltaTime)
{
	if (bIsLost)
	{
		return;
	}

	const FPlayerConditionState Before = State;
	if (Sample.bInContaminatedAir)
	{
		State.FilterSecondsRemaining = FMath::Max(State.FilterSecondsRemaining - DeltaTime, 0.0f);
	}
	AddDose(Sample.DoseRateSvPerSecond * DeltaTime);
	if (State.bIsBleeding)
	{
		State.Health = FMath::Max(State.Health - BleedHealthPerSecond * DeltaTime, 0.0f);
	}

	if (State.DoseSv != Before.DoseSv || State.Health != Before.Health
		|| State.FilterSecondsRemaining != Before.FilterSecondsRemaining || State.bIsBleeding != Before.bIsBleeding)
	{
		NotifyChanged();
	}

	if (ZeroGameplayRules::GetSymptom(State.DoseSv) == EDoseSymptom::Death)
	{
		NotifyLost(EPlayerLossReason::RadiationDose);
	}
	else if (State.Health <= 0.0f)
	{
		NotifyLost(EPlayerLossReason::BloodLoss);
	}
}

void UPlayerConditionComponent::AddDose(float DoseSv)
{
	State.DoseSv += DoseSv;
	if (State.DoseSv >= NextBleedDoseSv)
	{
		State.bIsBleeding = true;
		NextBleedDoseSv = ZeroGameplayRules::NextBleedThreshold(State.DoseSv);
	}

	const EDoseSymptom Symptom = ZeroGameplayRules::GetSymptom(State.DoseSv);
	if (Symptom > LastSymptom)
	{
		OnDoseSymptomReached.Broadcast(Symptom);
	}
	LastSymptom = Symptom;
}

void UPlayerConditionComponent::UseBandage()
{
	State.bIsBleeding = false;
	State.Health = FMath::Min(State.Health + BandageHealth, 100.0f);
	NotifyChanged();
}

void UPlayerConditionComponent::UseAntirad()
{
	State.DoseSv = FMath::Max(State.DoseSv - AntiradDoseSv, 0.0f);
	NextBleedDoseSv = ZeroGameplayRules::NextBleedThreshold(State.DoseSv);
	LastSymptom = ZeroGameplayRules::GetSymptom(State.DoseSv);
	NotifyChanged();
}

void UPlayerConditionComponent::ReplaceFilter()
{
	State.FilterSecondsRemaining = FilterSeconds;
	NotifyChanged();
}

void UPlayerConditionComponent::SetPsiPercent(float NewPsiPercent)
{
	State.PsiPercent = FMath::Clamp(NewPsiPercent, 0.0f, 100.0f);
	NotifyChanged();
}

void UPlayerConditionComponent::NotifyChanged() const
{
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->OnPlayerConditionChanged.Broadcast(State);
	}
}

void UPlayerConditionComponent::NotifyLost(EPlayerLossReason Reason)
{
	bIsLost = true;
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->OnPlayerLost.Broadcast(Reason);
	}
}

FName UPlayerConditionComponent::GetSaveId() const
{
	return FName(TEXT("PlayerCondition"));
}

void UPlayerConditionComponent::CaptureState(FSaveSnapshot& OutSnapshot) const
{
	OutSnapshot.DoseSv = State.DoseSv;
	OutSnapshot.HealthHp = State.Health;
	OutSnapshot.PsiPercent = State.PsiPercent;
	OutSnapshot.FilterSecondsRemaining = State.FilterSecondsRemaining;
	OutSnapshot.bIsBleeding = State.bIsBleeding;
}

void UPlayerConditionComponent::ApplyState(const FSaveSnapshot& Snapshot)
{
	State.DoseSv = Snapshot.DoseSv;
	State.Health = Snapshot.HealthHp;
	State.PsiPercent = Snapshot.PsiPercent;
	State.FilterSecondsRemaining = Snapshot.FilterSecondsRemaining;
	State.bIsBleeding = Snapshot.bIsBleeding;
	NextBleedDoseSv = ZeroGameplayRules::NextBleedThreshold(State.DoseSv);
	LastSymptom = ZeroGameplayRules::GetSymptom(State.DoseSv);
	bIsLost = false;
	NotifyChanged();
}
