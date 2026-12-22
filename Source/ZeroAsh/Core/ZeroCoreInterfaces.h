#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Core/ZeroCoreTypes.h"
#include "ZeroCoreInterfaces.generated.h"

class AActor;

// Все интерфейсы реализуются в C++ и вызываются через Cast<IИмя>(Object).
// Blueprint-классы получают их, наследуясь от C++-класса.

// ---------------------------------------------------------------------------
// ICreatureLocomotion: автомат не знает, как именно движется тварь
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UCreatureLocomotion : public UInterface
{
	GENERATED_BODY()
};

// «Светляк»: NavMesh. «Эхо-Мать»: граф сплайнов (Alpha). «Пустотник»: телепортация (Alpha).
class ZEROASH_API ICreatureLocomotion
{
	GENERATED_BODY()

public:
	// false: точка недостижима.
	virtual bool RequestMoveTo(const FVector& TargetLocation, float SpeedCmPerSecond) = 0;

	virtual void StopLocomotion() = 0;

	virtual bool HasReachedTarget() const = 0;

	// Прямой рывок «Светляка». Вызывать только после UCreatureProfile::ShouldStartRush().
	// false: тварь рывок не поддерживает.
	virtual bool StartRush(const FVector& TargetLocation, float SpeedCmPerSecond, float MaxDistanceCm)
	{
		return false;
	}
};

// ---------------------------------------------------------------------------
// ICreatureSense: любой сенсор отдаёт FCreatureStimulus
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UCreatureSense : public UInterface
{
	GENERATED_BODY()
};

class ZEROASH_API ICreatureSense
{
	GENERATED_BODY()

public:
	virtual ECreatureStimulusType GetSenseType() const = 0;

	// Дописывает накопленные сигналы в массив и очищает свою очередь.
	virtual void DrainStimuli(TArray<FCreatureStimulus>& OutStimuli) = 0;

	virtual void SetSenseEnabled(bool bEnabled) = 0;
};

// ---------------------------------------------------------------------------
// INoiseBarrier: двери
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UNoiseBarrier : public UInterface
{
	GENERATED_BODY()
};

class ZEROASH_API INoiseBarrier
{
	GENERATED_BODY()

public:
	// Закрытая дверь: 0.5. Открытая: 1.0.
	// NoiseEmissionSystem собирает множители лучом от источника к слушателю ДО расчёта глубины.
	virtual float GetNoiseMultiplier() const = 0;
};

// ---------------------------------------------------------------------------
// INoiseListener: Gameplay передаёт шум в AI, не подключая заголовки AI
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UNoiseListener : public UInterface
{
	GENERATED_BODY()
};

// Реализует UAIListenerComponent.
class ZEROASH_API INoiseListener
{
	GENERATED_BODY()

public:
	// Конец луча для проверки преград и точка отсчёта расстояния.
	virtual FVector GetNoiseListenerLocation() const = 0;

	// BarrierMultiplier уже собран лучом. Глубина: NoiseEvent.ComputeDepthCm(...).
	virtual void ReceiveNoise(const FNoiseEvent& NoiseEvent, float BarrierMultiplier) = 0;
};

// ---------------------------------------------------------------------------
// IBeamSource: AI читает луч фонарика, не подключая заголовки Gameplay
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBeamSource : public UInterface
{
	GENERATED_BODY()
};

// Реализует UFlashlightComponent.
class ZEROASH_API IBeamSource
{
	GENERATED_BODY()

public:
	// false: фонарик выключен или разряжен.
	virtual bool GetBeamSample(FBeamSample& OutSample) const = 0;
};

// ---------------------------------------------------------------------------
// IShelterOccupant: AI узнаёт об укрытии и дыхании, не подключая заголовки Gameplay
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UShelterOccupant : public UInterface
{
	GENERATED_BODY()
};

// Реализует UShelterComponent.
class ZEROASH_API IShelterOccupant
{
	GENERATED_BODY()

public:
	virtual bool IsInShelter() const = 0;

	virtual bool IsHoldingBreath() const = 0;

	virtual FVector GetShelterLocation() const = 0;
};

// ---------------------------------------------------------------------------
// IDosimeterTarget: на что реагирует стрелка ДП-5В, кроме фона
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UDosimeterTarget : public UInterface
{
	GENERATED_BODY()
};

class ZEROASH_API IDosimeterTarget
{
	GENERATED_BODY()

public:
	virtual FVector GetDosimeterTargetLocation() const = 0;

	virtual float GetNeedleReactionRadiusCm() const = 0;
};

// ---------------------------------------------------------------------------
// IInputRouter: UI передаёт касания, не подключая заголовки Gameplay
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UInputRouter : public UInterface
{
	GENERATED_BODY()
};

// Реализует UInputManagerSubsystem. Виджеты получают его через UZeroCoreHub::GetInputRouter().
class ZEROASH_API IInputRouter
{
	GENERATED_BODY()

public:
	// true: палец закреплён за ролью до ReleasePointer. false: виджет должен вернуть Unhandled.
	virtual bool TryClaimPointer(int32 PointerIndex, ETouchRole TouchRole, const FVector2D& StartPosition) = 0;

	virtual void ReleasePointer(int32 PointerIndex) = 0;

	// Значения от пальца без нужной роли игнорируются.
	virtual void SetMoveAxis(int32 PointerIndex, const FVector2D& Axis) = 0;

	virtual void AddLookDelta(int32 PointerIndex, const FVector2D& DeltaSlateUnits) = 0;

	virtual void PressAction(int32 PointerIndex, EZeroInputAction Action) = 0;
};

// ---------------------------------------------------------------------------
// IInteractable: предметы под прицелом взгляда (ТЗ-56)
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UInteractable : public UInterface
{
	GENERATED_BODY()
};

class ZEROASH_API IInteractable
{
	GENERATED_BODY()

public:
	virtual FInteractPrompt GetInteractPrompt() const = 0;

	virtual void Interact(AActor* Interactor) = 0;
};

// ---------------------------------------------------------------------------
// ISaveable
// ---------------------------------------------------------------------------

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USaveable : public UInterface
{
	GENERATED_BODY()
};

class ZEROASH_API ISaveable
{
	GENERATED_BODY()

public:
	// Постоянный уникальный ключ объекта в снимке.
	virtual FName GetSaveId() const = 0;

	virtual void CaptureState(FSaveSnapshot& OutSnapshot) const = 0;

	virtual void ApplyState(const FSaveSnapshot& Snapshot) = 0;
};
