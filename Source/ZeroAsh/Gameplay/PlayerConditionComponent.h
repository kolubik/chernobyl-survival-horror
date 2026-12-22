#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ZeroCoreInterfaces.h"
#include "Core/ZeroCoreTypes.h"
#include "PlayerConditionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroDoseSymptomSignature, EDoseSymptom, Symptom);

// Доза, скрытое здоровье, кровотечение и фильтр (ТЗ-19, ТЗ-53, П-06).
// Обновляет URadiationZoneSubsystem 10 раз в секунду, собственного Tick нет.
UCLASS(ClassGroup = (ZeroAsh), meta = (BlueprintSpawnableComponent))
class ZEROASH_API UPlayerConditionComponent : public UActorComponent, public ISaveable
{
	GENERATED_BODY()

public:
	UPlayerConditionComponent();

	// Срабатывает при переходе к более тяжёлому симптому. Для кашля и звуков.
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Player")
	FZeroDoseSymptomSignature OnDoseSymptomReached;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player", meta = (ClampMin = "0.0"))
	float BleedHealthPerSecond = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player", meta = (ClampMin = "0.0"))
	float BandageHealth = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player", meta = (ClampMin = "0.0"))
	float AntiradDoseSv = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player", meta = (ClampMin = "0.0", Units = "s"))
	float FilterSeconds = 180.0f;

	virtual void BeginPlay() override;

	// Доза от воздуха без фильтра уже включена в замер.
	void AdvanceCondition(const FRadiationSample& Sample, float DeltaTime);

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Player")
	void UseBandage();

	// Снижает дозу, но открытое кровотечение останавливает только бинт.
	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Player")
	void UseAntirad();

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Player")
	void ReplaceFilter();

	// Пси-фон (ТЗ-20) рассчитывается в Alpha, здесь только хранение.
	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Player")
	void SetPsiPercent(float NewPsiPercent);

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Player")
	bool HasFilter() const { return State.FilterSecondsRemaining > 0.0f; }

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Player")
	const FPlayerConditionState& GetState() const { return State; }

	// --- ISaveable ---
	virtual FName GetSaveId() const override;
	virtual void CaptureState(FSaveSnapshot& OutSnapshot) const override;
	virtual void ApplyState(const FSaveSnapshot& Snapshot) override;

private:
	void AddDose(float DoseSv);
	void NotifyChanged() const;
	void NotifyLost(EPlayerLossReason Reason);

	FPlayerConditionState State;
	float NextBleedDoseSv = 2.0f;
	EDoseSymptom LastSymptom = EDoseSymptom::None;
	bool bIsLost = false;
};
