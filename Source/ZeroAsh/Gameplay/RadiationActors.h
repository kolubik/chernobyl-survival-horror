#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RadiationActors.generated.h"

class UBoxComponent;
class USceneComponent;

// Точечный очаг излучения (ТЗ-59). Стены его не ослабляют: такого правила в ТЗ нет.
UCLASS()
class ZEROASH_API ARadiationSource : public AActor
{
	GENERATED_BODY()

public:
	ARadiationSource();

	// Зв/с на расстоянии 1 м.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Radiation", meta = (ClampMin = "0.0"))
	float DoseRateAtOneMeter = 0.04f;

	// Ближе доза не растёт: максимум 0.16 Зв/с.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Radiation", meta = (ClampMin = "1.0", Units = "cm"))
	float MinDistanceCm = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Radiation", meta = (ClampMin = "1.0", Units = "cm"))
	float MaxDistanceCm = 800.0f;

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Radiation")
	float GetDoseRateAt(const FVector& Location) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "ZeroAsh|Radiation")
	TObjectPtr<USceneComponent> SceneRoot;
};

// Заражённый воздух: тратит фильтр, без фильтра даёт дозу (П-06).
// Столкновений у объёма нет: попадание считается по координатам, лучи он не перехватывает.
UCLASS()
class ZEROASH_API AContaminatedAirVolume : public AActor
{
	GENERATED_BODY()

public:
	AContaminatedAirVolume();

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Radiation")
	bool ContainsPoint(const FVector& Location) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "ZeroAsh|Radiation")
	TObjectPtr<UBoxComponent> Volume;
};
