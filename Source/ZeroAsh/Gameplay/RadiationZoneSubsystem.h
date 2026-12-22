#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/ZeroCoreTypes.h"
#include "RadiationZoneSubsystem.generated.h"

class AActor;
class AContaminatedAirVolume;
class ARadiationSource;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroDoseRateSignature, float, DoseRateSvPerSecond);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FZeroNeedleSignature, float, Needle, bool, bIsOperational);

// RadiationZoneSystem (ТЗ-59). Таймер 10 раз в секунду, без Tick.
UCLASS()
class ZEROASH_API URadiationZoneSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static constexpr float UpdateIntervalSeconds = 0.1f;

	// Доза без фильтра в заражённом воздухе, Зв/с.
	static constexpr float ContaminatedAirDoseRate = 0.02f;

	// Полное отклонение стрелки: 0.04 Зв/с на 1 м при минимальной дистанции 0.5 м.
	static constexpr float NeedleFullScaleRate = 0.16f;

	// Канал дозы: только излучение и заражённый воздух.
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Radiation")
	FZeroDoseRateSignature OnDoseRateChanged;

	// Канал стрелки: фон плюс ближайшая тварь. false: дозиметр оглушён воплем.
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Radiation")
	FZeroNeedleSignature OnNeedleReadingChanged;

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	void RegisterSource(ARadiationSource* Source);
	void UnregisterSource(ARadiationSource* Source);
	void RegisterAirVolume(AContaminatedAirVolume* AirVolume);
	void UnregisterAirVolume(AContaminatedAirVolume* AirVolume);

	// Чистый замер в точке. Доза от воздуха добавляется, только если фильтра нет.
	FRadiationSample SampleAt(const FVector& Location, bool bHasFilter) const;

private:
	void UpdatePlayer();

	TArray<TWeakObjectPtr<ARadiationSource>> Sources;
	TArray<TWeakObjectPtr<AContaminatedAirVolume>> AirVolumes;
	FTimerHandle UpdateTimer;
	float LastDoseRate = -1.0f;
	float LastNeedle = -1.0f;
	bool bLastOperational = true;
};
