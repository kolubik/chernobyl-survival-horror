#include "AI/AIStateBase.h"

#include "AI/AIStateMachineComponent.h"
#include "Core/ZeroCoreDataAssets.h"
#include "Core/ZeroCoreInterfaces.h"

// --- Patrol ---

void UPatrolState::EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState)
{
	PointIndex = Machine.FindNearestPatrolPoint();
	MoveToCurrentPoint(Machine);
}

void UPatrolState::TickState(UAIStateMachineComponent& Machine, float DeltaTime)
{
	const TArray<FVector>& Points = Machine.GetPatrolPoints();
	const ICreatureLocomotion* Locomotion = Machine.GetLocomotion();
	if (Points.Num() > 1 && Locomotion && Locomotion->HasReachedTarget())
	{
		PointIndex = (PointIndex + 1) % Points.Num();
		MoveToCurrentPoint(Machine);
	}
}

void UPatrolState::MoveToCurrentPoint(UAIStateMachineComponent& Machine) const
{
	const TArray<FVector>& Points = Machine.GetPatrolPoints();
	if (Points.IsValidIndex(PointIndex) && Machine.GetLocomotion())
	{
		Machine.GetLocomotion()->RequestMoveTo(Points[PointIndex], Machine.GetProfile().PatrolSpeed);
	}
}

// --- Stalk ---

void UStalkState::EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState)
{
	if (ICreatureLocomotion* Locomotion = Machine.GetLocomotion())
	{
		Locomotion->StopLocomotion();
	}
}

// --- Investigate ---

void UInvestigateState::EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState)
{
	StartApproach(Machine);
}

void UInvestigateState::RefreshState(UAIStateMachineComponent& Machine)
{
	StartApproach(Machine);
}

void UInvestigateState::StartApproach(UAIStateMachineComponent& Machine)
{
	SearchSeconds = 0.0f;
	ICreatureLocomotion* Locomotion = Machine.GetLocomotion();
	// До точки не дойти: ищем там, где стоим.
	bHasArrived = !Locomotion || !Locomotion->RequestMoveTo(Machine.GetTargetLocation(), Machine.GetProfile().InvestigateSpeed);
}

void UInvestigateState::TickState(UAIStateMachineComponent& Machine, float DeltaTime)
{
	const bool bNearShelter = Machine.IsNearOccupiedShelter();
	if (bNearShelter && !Machine.IsPlayerHidden())
	{
		// Игрок в укрытии рядом и дышит (П-17).
		Machine.SetTargetLocation(Machine.GetPlayerLocation());
		Machine.FireTrigger(ECreatureTrigger::ForcedInhale);
		return;
	}

	if (!bHasArrived)
	{
		const ICreatureLocomotion* Locomotion = Machine.GetLocomotion();
		bHasArrived = !Locomotion || Locomotion->HasReachedTarget();
		return;
	}

	SearchSeconds += DeltaTime;
	if (SearchSeconds >= Machine.GetProfile().InvestigateTimings.GetDuration(bNearShelter))
	{
		Machine.FireTrigger(ECreatureTrigger::SearchFinished);
	}
}

// --- Hunt ---

void UHuntState::EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState)
{
	SecondsWithoutSignal = 0.0f;
	const UCreatureProfile& Profile = Machine.GetProfile();
	ICreatureLocomotion* Locomotion = Machine.GetLocomotion();
	if (!Locomotion)
	{
		return;
	}

	// Единственное место, где запускается рывок. Цель: игрок в момент старта.
	if (Profile.ShouldStartRush(PreviousState, ECreatureState::Hunt))
	{
		Machine.SetTargetLocation(Machine.GetPlayerLocation());
		Locomotion->StartRush(Machine.GetTargetLocation(), Profile.RushSpeed, Profile.RushMaxDistanceCm);
	}
	// Во время рывка и паузы передвижение отложит этот запрос само.
	Locomotion->RequestMoveTo(Machine.GetTargetLocation(), Profile.HuntSpeed);
}

void UHuntState::RefreshState(UAIStateMachineComponent& Machine)
{
	SecondsWithoutSignal = 0.0f;
	if (ICreatureLocomotion* Locomotion = Machine.GetLocomotion())
	{
		Locomotion->RequestMoveTo(Machine.GetTargetLocation(), Machine.GetProfile().HuntSpeed);
	}
}

void UHuntState::TickState(UAIStateMachineComponent& Machine, float DeltaTime)
{
	if (Machine.TryCatchPlayer())
	{
		return;
	}
	SecondsWithoutSignal += DeltaTime;
	if (SecondsWithoutSignal >= Machine.GetProfile().HuntLostSeconds)
	{
		Machine.FireTrigger(ECreatureTrigger::HuntLost);
	}
}

// --- Stunned ---

void UStunnedState::EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState)
{
	SecondsLeft = Machine.GetProfile().StunDurationSeconds;
	if (ICreatureLocomotion* Locomotion = Machine.GetLocomotion())
	{
		Locomotion->StopLocomotion();
	}
}

void UStunnedState::TickState(UAIStateMachineComponent& Machine, float DeltaTime)
{
	SecondsLeft -= DeltaTime;
	if (SecondsLeft <= 0.0f)
	{
		Machine.FireTrigger(ECreatureTrigger::StunFinished);
	}
}

void UStunnedState::ExitState(UAIStateMachineComponent& Machine)
{
	Machine.StartStunCooldown();
}

// --- Retreat ---

void URetreatState::EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState)
{
	const TArray<FVector>& Points = Machine.GetPatrolPoints();
	const int32 PointIndex = Machine.FindNearestPatrolPoint();
	ICreatureLocomotion* Locomotion = Machine.GetLocomotion();
	bIsMoving = Locomotion && Points.IsValidIndex(PointIndex)
		&& Locomotion->RequestMoveTo(Points[PointIndex], Machine.GetProfile().PatrolSpeed);
}

void URetreatState::TickState(UAIStateMachineComponent& Machine, float DeltaTime)
{
	if (!bIsMoving || Machine.GetLocomotion()->HasReachedTarget())
	{
		Machine.FireTrigger(ECreatureTrigger::RetreatFinished);
	}
}
