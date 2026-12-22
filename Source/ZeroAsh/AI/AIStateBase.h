#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Core/ZeroCoreTypes.h"
#include "AIStateBase.generated.h"

class UAIStateMachineComponent;

// Контракт состояния (ТЗ-60). Состояние не знает, какая это тварь и как она движется:
// числа берёт из профиля, движение через ICreatureLocomotion.
UCLASS(Abstract)
class ZEROASH_API UAIStateBase : public UObject
{
	GENERATED_BODY()

public:
	virtual void EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState) {}

	virtual void TickState(UAIStateMachineComponent& Machine, float DeltaTime) {}

	virtual void ExitState(UAIStateMachineComponent& Machine) {}

	// Сигнал SearchRefresh или HuntRefresh: цель уже обновлена, состояние прежнее.
	virtual void RefreshState(UAIStateMachineComponent& Machine) {}
};

UCLASS()
class ZEROASH_API UPatrolState : public UAIStateBase
{
	GENERATED_BODY()

public:
	virtual void EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState) override;
	virtual void TickState(UAIStateMachineComponent& Machine, float DeltaTime) override;

private:
	void MoveToCurrentPoint(UAIStateMachineComponent& Machine) const;

	int32 PointIndex = 0;
};

// Засада «Эхо-Матери» и «Пустотника». В Vertical Slice только ожидание на месте.
UCLASS()
class ZEROASH_API UStalkState : public UAIStateBase
{
	GENERATED_BODY()

public:
	virtual void EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState) override;
};

UCLASS()
class ZEROASH_API UInvestigateState : public UAIStateBase
{
	GENERATED_BODY()

public:
	virtual void EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState) override;
	virtual void TickState(UAIStateMachineComponent& Machine, float DeltaTime) override;
	virtual void RefreshState(UAIStateMachineComponent& Machine) override;

private:
	void StartApproach(UAIStateMachineComponent& Machine);

	// Отсчёт начинается, когда тварь дошла до точки.
	float SearchSeconds = 0.0f;
	bool bHasArrived = false;
};

UCLASS()
class ZEROASH_API UHuntState : public UAIStateBase
{
	GENERATED_BODY()

public:
	virtual void EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState) override;
	virtual void TickState(UAIStateMachineComponent& Machine, float DeltaTime) override;
	virtual void RefreshState(UAIStateMachineComponent& Machine) override;

private:
	float SecondsWithoutSignal = 0.0f;
};

UCLASS()
class ZEROASH_API UStunnedState : public UAIStateBase
{
	GENERATED_BODY()

public:
	virtual void EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState) override;
	virtual void TickState(UAIStateMachineComponent& Machine, float DeltaTime) override;
	virtual void ExitState(UAIStateMachineComponent& Machine) override;

private:
	float SecondsLeft = 0.0f;
};

UCLASS()
class ZEROASH_API URetreatState : public UAIStateBase
{
	GENERATED_BODY()

public:
	virtual void EnterState(UAIStateMachineComponent& Machine, ECreatureState PreviousState) override;
	virtual void TickState(UAIStateMachineComponent& Machine, float DeltaTime) override;

private:
	bool bIsMoving = false;
};
