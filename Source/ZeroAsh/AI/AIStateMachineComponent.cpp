#include "AI/AIStateMachineComponent.h"

#include "CollisionQueryParams.h"
#include "Engine/DataTable.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "AI/AIStateBase.h"
#include "AI/FireflyTransitions.h"
#include "Core/ZeroCoreDataAssets.h"
#include "Core/ZeroCoreHub.h"
#include "Core/ZeroCoreInterfaces.h"

UAIStateMachineComponent::UAIStateMachineComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UAIStateMachineComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!Profile)
	{
		Profile = NewObject<UCreatureProfile>(this);
	}

	Transitions.Reset();
	if (Profile->TransitionTable)
	{
		TArray<FStateTransitionRow*> Rows;
		Profile->TransitionTable->GetAllRows<FStateTransitionRow>(TEXT("AIStateMachine"), Rows);
		for (const FStateTransitionRow* Row : Rows)
		{
			if (Row)
			{
				Transitions.Add(*Row);
			}
		}
	}
	else
	{
		Transitions = ZeroFirefly::MakeTransitions();
	}

	States.Add(ECreatureState::Patrol, NewObject<UPatrolState>(this));
	States.Add(ECreatureState::Stalk, NewObject<UStalkState>(this));
	States.Add(ECreatureState::Investigate, NewObject<UInvestigateState>(this));
	States.Add(ECreatureState::Hunt, NewObject<UHuntState>(this));
	States.Add(ECreatureState::Stunned, NewObject<UStunnedState>(this));
	States.Add(ECreatureState::Retreat, NewObject<URetreatState>(this));

	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->OnForcedInhale.AddDynamic(this, &UAIStateMachineComponent::HandleForcedInhale);
	}

	// «Пустотник» патруля не имеет: тварь начинает с первого разрешённого состояния.
	CurrentState = Profile->AllowedStates.IsEmpty() ? ECreatureState::Patrol : Profile->AllowedStates[0];
	States[CurrentState]->EnterState(*this, CurrentState);
}

void UAIStateMachineComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->OnForcedInhale.RemoveDynamic(this, &UAIStateMachineComponent::HandleForcedInhale);
	}
	Super::EndPlay(EndPlayReason);
}

void UAIStateMachineComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bHasCaughtPlayer)
	{
		return;
	}
	ProcessStimuli();
	States[CurrentState]->TickState(*this, DeltaTime);
}

void UAIStateMachineComponent::ProcessStimuli()
{
	TArray<FCreatureStimulus> Stimuli;
	for (UActorComponent* Component : GetOwner()->GetComponents())
	{
		if (ICreatureSense* Sense = Cast<ICreatureSense>(Component))
		{
			Sense->DrainStimuli(Stimuli);
		}
	}

	// Сначала переходы: из одновременных сигналов побеждает самый важный.
	const FStateTransitionRow* BestRow = nullptr;
	const FCreatureStimulus* BestStimulus = nullptr;
	const FCreatureStimulus* LatestRefresh = nullptr;
	const ECreatureTrigger RefreshTrigger = CurrentState == ECreatureState::Hunt ? ECreatureTrigger::HuntRefresh
		: CurrentState == ECreatureState::Investigate ? ECreatureTrigger::SearchRefresh
		: ECreatureTrigger::None;
	for (const FCreatureStimulus& Stimulus : Stimuli)
	{
		if (const FStateTransitionRow* Row = FindTransition(Stimulus.Trigger, Stimulus.Strength))
		{
			if (!BestRow || Row->Priority > BestRow->Priority
				|| (Row->Priority == BestRow->Priority && Stimulus.TimeSeconds >= BestStimulus->TimeSeconds))
			{
				BestRow = Row;
				BestStimulus = &Stimulus;
			}
		}
		else if (RefreshTrigger != ECreatureTrigger::None && Stimulus.Trigger == RefreshTrigger
			&& (!LatestRefresh || Stimulus.TimeSeconds >= LatestRefresh->TimeSeconds))
		{
			LatestRefresh = &Stimulus;
		}
	}

	if (BestRow)
	{
		TargetLocation = BestStimulus->Location;
		ChangeState(BestRow->ToState, BestStimulus->Trigger);
	}
	else if (LatestRefresh)
	{
		TargetLocation = LatestRefresh->Location;
		States[CurrentState]->RefreshState(*this);
	}
}

const FStateTransitionRow* UAIStateMachineComponent::FindTransition(ECreatureTrigger Trigger, float Strength) const
{
	const FStateTransitionRow* Best = nullptr;
	for (const FStateTransitionRow& Row : Transitions)
	{
		if (Row.FromState == CurrentState && Row.Trigger == Trigger && Strength >= Row.Threshold
			&& GetProfile().IsTransitionAllowed(Row.FromState, Row.ToState)
			&& (!Best || Row.Priority > Best->Priority))
		{
			Best = &Row;
		}
	}
	return Best;
}

bool UAIStateMachineComponent::FireTrigger(ECreatureTrigger Trigger, float Strength)
{
	const FStateTransitionRow* Row = FindTransition(Trigger, Strength);
	if (!Row)
	{
		return false;
	}
	ChangeState(Row->ToState, Trigger);
	return true;
}

void UAIStateMachineComponent::ChangeState(ECreatureState NewState, ECreatureTrigger Reason)
{
	const ECreatureState OldState = CurrentState;
	States[OldState]->ExitState(*this);
	CurrentState = NewState;
	States[NewState]->EnterState(*this, OldState);
	OnStateChanged.Broadcast(OldState, NewState, Reason);
}

void UAIStateMachineComponent::HandleForcedInhale(const FVector& Location)
{
	if (bHasCaughtPlayer || FVector::Dist(GetOwner()->GetActorLocation(), Location) > GetProfile().ShelterCheckRadiusCm)
	{
		return;
	}
	if (CurrentState == ECreatureState::Hunt)
	{
		TargetLocation = Location;
		States[CurrentState]->RefreshState(*this);
	}
	else if (FindTransition(ECreatureTrigger::ForcedInhale, 0.0f))
	{
		TargetLocation = Location;
		FireTrigger(ECreatureTrigger::ForcedInhale);
	}
}

const UCreatureProfile& UAIStateMachineComponent::GetProfile() const
{
	return *Profile;
}

ICreatureLocomotion* UAIStateMachineComponent::GetLocomotion() const
{
	return ZeroCore::FindInterface<ICreatureLocomotion>(GetOwner());
}

int32 UAIStateMachineComponent::FindNearestPatrolPoint() const
{
	int32 Nearest = INDEX_NONE;
	double NearestDistance = 0.0;
	for (int32 Index = 0; Index < PatrolPoints.Num(); ++Index)
	{
		const double Distance = FVector::DistSquared(PatrolPoints[Index], GetOwner()->GetActorLocation());
		if (Nearest == INDEX_NONE || Distance < NearestDistance)
		{
			Nearest = Index;
			NearestDistance = Distance;
		}
	}
	return Nearest;
}

APawn* UAIStateMachineComponent::GetPlayerPawn() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
	return PlayerController ? PlayerController->GetPawn() : nullptr;
}

FVector UAIStateMachineComponent::GetPlayerLocation() const
{
	const APawn* Player = GetPlayerPawn();
	return Player ? Player->GetActorLocation() : TargetLocation;
}

const IShelterOccupant* UAIStateMachineComponent::GetShelterOccupant() const
{
	return ZeroCore::FindInterface<IShelterOccupant>(GetPlayerPawn());
}

bool UAIStateMachineComponent::IsNearOccupiedShelter() const
{
	const IShelterOccupant* Occupant = GetShelterOccupant();
	return Occupant && Occupant->IsInShelter()
		&& FVector::Dist(GetOwner()->GetActorLocation(), Occupant->GetShelterLocation()) <= GetProfile().ShelterCheckRadiusCm;
}

bool UAIStateMachineComponent::IsPlayerHidden() const
{
	const IShelterOccupant* Occupant = GetShelterOccupant();
	return Occupant && Occupant->IsInShelter() && Occupant->IsHoldingBreath();
}

bool UAIStateMachineComponent::TryCatchPlayer()
{
	const APawn* Player = GetPlayerPawn();
	if (!Player || IsPlayerHidden())
	{
		return false;
	}
	const FVector CreatureLocation = GetOwner()->GetActorLocation();
	const FVector PlayerLocation = Player->GetActorLocation();
	if (FVector::Dist(CreatureLocation, PlayerLocation) >= GetProfile().CatchDistanceCm)
	{
		return false;
	}

	// Через тонкую стену не ловит. Стенки укрытия при этом не защищают.
	const IShelterOccupant* Occupant = GetShelterOccupant();
	if (!Occupant || !Occupant->IsInShelter())
	{
		FCollisionQueryParams Params(TEXT("ZeroCatch"), false, GetOwner());
		Params.AddIgnoredActor(Player);
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, CreatureLocation, PlayerLocation, ECC_Visibility, Params))
		{
			return false;
		}
	}

	bHasCaughtPlayer = true;
	if (ICreatureLocomotion* Locomotion = GetLocomotion())
	{
		Locomotion->StopLocomotion();
	}
	if (UZeroCoreHub* Hub = UZeroCoreHub::Get(this))
	{
		Hub->OnPlayerLost.Broadcast(EPlayerLossReason::CaughtByCreature);
	}
	return true;
}

void UAIStateMachineComponent::StartStunCooldown()
{
	StunCooldownUntil = GetWorld()->GetTimeSeconds() + GetProfile().StunCooldownSeconds;
}

bool UAIStateMachineComponent::IsStunOnCooldown() const
{
	return GetWorld()->GetTimeSeconds() < StunCooldownUntil;
}
