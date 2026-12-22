#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ZeroCoreInterfaces.h"
#include "Core/ZeroCoreTypes.h"
#include "FlashlightComponent.generated.h"

class USpotLightComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroFlashlightSignature, const FFlashlightState&, State);

// Фонарик «Жучок» (ТЗ-14, ТЗ-52). Управляет первым USpotLightComponent владельца.
UCLASS(ClassGroup = (ZeroAsh), meta = (BlueprintSpawnableComponent))
class ZEROASH_API UFlashlightComponent : public UActorComponent, public IBeamSource, public ISaveable
{
	GENERATED_BODY()

public:
	UFlashlightComponent();

	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Flashlight")
	FZeroFlashlightSignature OnFlashlightChanged;

	// Полный заряд при непрерывной работе.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Flashlight", meta = (ClampMin = "1.0", Units = "s"))
	float FullChargeSeconds = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Flashlight", meta = (ClampMin = "0.0"))
	float DynamoChargePerSecond = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Flashlight", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FlickerBelowCharge = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Flashlight", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DimBelowCharge = 0.10f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Flashlight", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DimBrightness = 0.4f;

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Flashlight")
	void ToggleSwitch();

	// Удержание кнопки. Шум идёт сразу и затем каждые 0.5 с.
	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Flashlight")
	void StartDynamo();

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Flashlight")
	void StopDynamo();

	// Батарейка: полный заряд без шума (П-02).
	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Flashlight")
	void InsertBattery();

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Flashlight")
	const FFlashlightState& GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Flashlight")
	bool IsEmittingLight() const { return State.bIsOn && State.Charge > 0.0f; }

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- IBeamSource ---
	virtual bool GetBeamSample(FBeamSample& OutSample) const override;

	// --- ISaveable ---
	virtual FName GetSaveId() const override;
	virtual void CaptureState(FSaveSnapshot& OutSnapshot) const override;
	virtual void ApplyState(const FSaveSnapshot& Snapshot) override;

private:
	void EmitDynamoNoise() const;
	void RefreshLight();

	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> Light = nullptr;

	FFlashlightState State;
	float BaseIntensity = 0.0f;
	float DynamoNoiseCountdown = 0.0f;
	float FlickerTime = 0.0f;
};
