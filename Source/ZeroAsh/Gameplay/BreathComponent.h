#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BreathComponent.generated.h"

// Задержка дыхания в укрытии (ТЗ-16, П-17). К NoiseEmissionSystem не обращается намеренно.
UCLASS(ClassGroup = (ZeroAsh), meta = (BlueprintSpawnableComponent))
class ZEROASH_API UBreathComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBreathComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Breath", meta = (ClampMin = "0.1", Units = "s"))
	float MaxReserveSeconds = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Breath", meta = (ClampMin = "0.0", Units = "s"))
	float RecoveryDelaySeconds = 1.0f;

	// Секунд запаса за секунду: полное восстановление за 8 с.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Breath", meta = (ClampMin = "0.0"))
	float RecoveryRate = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Breath", meta = (ClampMin = "0.0", Units = "s"))
	float MinReserveToHoldSeconds = 4.0f;

	// false: запаса меньше 4 с или игрок не в укрытии.
	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Breath")
	bool StartHolding();

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Breath")
	void StopHolding();

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Breath")
	bool IsHolding() const { return bIsHolding; }

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Breath")
	float GetReserveSeconds() const { return ReserveSeconds; }

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void NotifyChanged() const;

	float ReserveSeconds = 12.0f;
	float RecoveryDelayLeft = 0.0f;
	bool bIsHolding = false;
};
