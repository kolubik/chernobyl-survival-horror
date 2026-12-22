#include "AI/NavMeshLocomotionComponent.h"

#include "AIController.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"

namespace
{
	constexpr float AcceptanceRadiusCm = 10.0f;

	// Рывок упёрся в стену: ждём не дольше этого запаса сверх расчётного времени.
	constexpr float RushTimeMarginSeconds = 0.5f;
}

UNavMeshLocomotionComponent::UNavMeshLocomotionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

AAIController* UNavMeshLocomotionComponent::GetAIController() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
}

bool UNavMeshLocomotionComponent::MoveTo(const FVector& TargetLocation, float SpeedCmPerSecond, bool bUsePathfinding) const
{
	AAIController* Controller = GetAIController();
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Controller || !Character)
	{
		return false;
	}
	Character->GetCharacterMovement()->MaxWalkSpeed = SpeedCmPerSecond;
	return Controller->MoveToLocation(TargetLocation, AcceptanceRadiusCm, false, bUsePathfinding, bUsePathfinding)
		!= EPathFollowingRequestResult::Failed;
}

bool UNavMeshLocomotionComponent::RequestMoveTo(const FVector& TargetLocation, float SpeedCmPerSecond)
{
	if (RushPhase != ERushPhase::None)
	{
		PendingTarget = TargetLocation;
		PendingSpeed = SpeedCmPerSecond;
		bHasPendingMove = true;
		return true;
	}
	return MoveTo(TargetLocation, SpeedCmPerSecond, true);
}

void UNavMeshLocomotionComponent::StopLocomotion()
{
	RushPhase = ERushPhase::None;
	bHasPendingMove = false;
	if (AAIController* Controller = GetAIController())
	{
		Controller->StopMovement();
	}
}

bool UNavMeshLocomotionComponent::HasReachedTarget() const
{
	const AAIController* Controller = GetAIController();
	return RushPhase == ERushPhase::None && Controller && Controller->GetMoveStatus() == EPathFollowingStatus::Idle;
}

bool UNavMeshLocomotionComponent::StartRush(const FVector& TargetLocation, float SpeedCmPerSecond, float MaxDistanceCm)
{
	if (RushPhase != ERushPhase::None || SpeedCmPerSecond <= 0.0f)
	{
		return false;
	}

	// Рывок горизонтальный: высота цели не должна поднимать тварь над полом.
	const FVector Start = GetOwner()->GetActorLocation();
	FVector Offset = TargetLocation - Start;
	Offset.Z = 0.0;
	Offset = Offset.GetClampedToMaxSize(MaxDistanceCm);
	if (!MoveTo(Start + Offset, SpeedCmPerSecond, false))
	{
		return false;
	}
	RushPhase = ERushPhase::Rushing;
	PhaseSecondsLeft = static_cast<float>(Offset.Size()) / SpeedCmPerSecond + RushTimeMarginSeconds;
	return true;
}

void UNavMeshLocomotionComponent::EndRush()
{
	RushPhase = ERushPhase::Recovering;
	PhaseSecondsLeft = RushRecoverySeconds;
	if (AAIController* Controller = GetAIController())
	{
		Controller->StopMovement();
	}
}

void UNavMeshLocomotionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (RushPhase == ERushPhase::None)
	{
		return;
	}

	PhaseSecondsLeft -= DeltaTime;
	if (RushPhase == ERushPhase::Rushing)
	{
		const AAIController* Controller = GetAIController();
		if (PhaseSecondsLeft <= 0.0f || !Controller || Controller->GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			EndRush();
		}
	}
	else if (PhaseSecondsLeft <= 0.0f)
	{
		RushPhase = ERushPhase::None;
		if (bHasPendingMove)
		{
			bHasPendingMove = false;
			MoveTo(PendingTarget, PendingSpeed, true);
		}
	}
}
