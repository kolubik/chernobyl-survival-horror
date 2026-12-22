#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DosimeterComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroGeigerRateSignature, float, ClicksPerSecond);

// ДП-5В в левой руке (ТЗ-13, ТЗ-51). Показывает фон, а не накопленную дозу (П-07).
UCLASS(ClassGroup = (ZeroAsh), meta = (BlueprintSpawnableComponent))
class ZEROASH_API UDosimeterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDosimeterComponent();

	// Частота треска. Звук воспроизводит Blueprint или MetaSound: к аудиодвижку код не привязан.
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Dosimeter")
	FZeroGeigerRateSignature OnGeigerRateChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Dosimeter", meta = (ClampMin = "0.0"))
	float MinClicksPerSecond = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Dosimeter", meta = (ClampMin = "0.0"))
	float MaxClicksPerSecond = 40.0f;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void ApplyReading(float RawNeedle);

	// Вопль «Эхо-Матери» (Alpha) приходит сюда через UZeroCoreHub.
	UFUNCTION()
	void DisableFor(float Seconds);

	// 0..1.
	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Dosimeter")
	float GetNeedle() const { return Needle; }

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Dosimeter")
	bool IsOperational() const;

private:
	float Needle = 0.0f;
	float ClicksPerSecond = -1.0f;
	double DisabledUntil = 0.0;
};
