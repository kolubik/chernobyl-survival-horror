#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ZeroCoreInterfaces.h"
#include "Core/ZeroCoreTypes.h"
#include "AlphaCreatureContracts.generated.h"

// Слоты для тварей Alpha. Логики здесь намеренно нет: классы абстрактные,
// чтобы их нельзя было случайно поставить на уровень Vertical Slice.

// «Эхо-Мать» (ТЗ-25): граф сплайнов по стенам и потолку.
UCLASS(Abstract)
class ZEROASH_API USplineGraphLocomotion : public UActorComponent, public ICreatureLocomotion
{
	GENERATED_BODY()

public:
	virtual bool RequestMoveTo(const FVector& TargetLocation, float SpeedCmPerSecond) override { return false; }
	virtual void StopLocomotion() override {}
	virtual bool HasReachedTarget() const override { return false; }
};

// «Пустотник» (ТЗ-28): скачок 5-10 м, не ближе 3 м к игроку, через 0.7 с вне кадра.
UCLASS(Abstract)
class ZEROASH_API UTeleportLocomotion : public UActorComponent, public ICreatureLocomotion
{
	GENERATED_BODY()

public:
	virtual bool RequestMoveTo(const FVector& TargetLocation, float SpeedCmPerSecond) override { return false; }
	virtual void StopLocomotion() override {}
	virtual bool HasReachedTarget() const override { return false; }
};

// Взгляд игрока. Пороги П-03 и П-16 уже лежат в UCreatureProfile::GazeThresholds:
//   до 2.0 с безопасно, 2.0-3.0 с предупреждение,
//   дольше 3.0 с или ближе 3 м: +1 Зв, пси-фон 100%, исчезновение на 60 с (GazePenalty);
//   разрыв от 12 м за преградой 4 с, отсчёт только после первого обнаружения (ContactBroken);
//   незамеченный уходит сам через 30 с.
UCLASS(Abstract)
class ZEROASH_API UGazeSensorComponent : public UActorComponent, public ICreatureSense
{
	GENERATED_BODY()

public:
	virtual ECreatureStimulusType GetSenseType() const override { return ECreatureStimulusType::Gaze; }
	virtual void DrainStimuli(TArray<FCreatureStimulus>& OutStimuli) override {}
	virtual void SetSenseEnabled(bool bEnabled) override {}
};
