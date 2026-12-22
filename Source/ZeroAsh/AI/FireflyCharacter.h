#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/ZeroCoreInterfaces.h"
#include "FireflyCharacter.generated.h"

class UAIListenerComponent;
class UAIStateMachineComponent;
class UBeamSensorComponent;
class UNavMeshLocomotionComponent;

// «Светляк» (ТЗ-22). Только сборка компонентов, правила лежат в профиле и автомате.
UCLASS()
class ZEROASH_API AFireflyCharacter : public ACharacter, public IDosimeterTarget
{
	GENERATED_BODY()

public:
	AFireflyCharacter();

	// Точки патруля на уровне, обход по кругу.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "ZeroAsh|AI")
	TArray<TObjectPtr<AActor>> PatrolPoints;

	// --- IDosimeterTarget ---
	virtual FVector GetDosimeterTargetLocation() const override;
	virtual float GetNeedleReactionRadiusCm() const override;

	// До BeginPlay компонентов: им нужен готовый маршрут.
	virtual void PostInitializeComponents() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZeroAsh|AI")
	TObjectPtr<UAIStateMachineComponent> StateMachine;

	UPROPERTY(VisibleAnywhere, Category = "ZeroAsh|AI")
	TObjectPtr<UAIListenerComponent> Listener;

	UPROPERTY(VisibleAnywhere, Category = "ZeroAsh|AI")
	TObjectPtr<UBeamSensorComponent> BeamSensor;

	UPROPERTY(VisibleAnywhere, Category = "ZeroAsh|AI")
	TObjectPtr<UNavMeshLocomotionComponent> Locomotion;
};
