#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ZeroCoreInterfaces.h"
#include "NavMeshLocomotionComponent.generated.h"

class AAIController;

UENUM(BlueprintType)
enum class ERushPhase : uint8
{
	None,
	Rushing,
	Recovering
};

// Передвижение «Светляка»: NavMesh и прямой рывок с паузой после него.
UCLASS(ClassGroup = (ZeroAsh), meta = (BlueprintSpawnableComponent))
class ZEROASH_API UNavMeshLocomotionComponent : public UActorComponent, public ICreatureLocomotion
{
	GENERATED_BODY()

public:
	UNavMeshLocomotionComponent();

	// Сборщик твари берёт значение из UCreatureProfile::RushRecoverySeconds.
	UPROPERTY(BlueprintReadWrite, Category = "ZeroAsh|AI", meta = (Units = "s"))
	float RushRecoverySeconds = 2.0f;

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|AI")
	ERushPhase GetRushPhase() const { return RushPhase; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- ICreatureLocomotion ---

	// Во время рывка и паузы запрос запоминается и выполняется после них.
	virtual bool RequestMoveTo(const FVector& TargetLocation, float SpeedCmPerSecond) override;
	virtual void StopLocomotion() override;
	virtual bool HasReachedTarget() const override;
	virtual bool StartRush(const FVector& TargetLocation, float SpeedCmPerSecond, float MaxDistanceCm) override;

private:
	AAIController* GetAIController() const;
	bool MoveTo(const FVector& TargetLocation, float SpeedCmPerSecond, bool bUsePathfinding) const;
	void EndRush();

	FVector PendingTarget = FVector::ZeroVector;
	float PendingSpeed = 0.0f;
	float PhaseSecondsLeft = 0.0f;
	bool bHasPendingMove = false;
	ERushPhase RushPhase = ERushPhase::None;
};
