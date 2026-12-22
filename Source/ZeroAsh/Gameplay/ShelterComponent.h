#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ZeroCoreInterfaces.h"
#include "ShelterComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroShelterSignature, bool, bIsInShelter);

// Игрок в шкафу или под столом (ТЗ-16). Тварь читает это через IShelterOccupant.
UCLASS(ClassGroup = (ZeroAsh), meta = (BlueprintSpawnableComponent))
class ZEROASH_API UShelterComponent : public UActorComponent, public IShelterOccupant
{
	GENERATED_BODY()

public:
	UShelterComponent();

	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Shelter")
	FZeroShelterSignature OnShelterChanged;

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Shelter")
	void EnterShelter(const FVector& InShelterLocation);

	// Выход прекращает задержку дыхания.
	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Shelter")
	void ExitShelter();

	// --- IShelterOccupant ---
	virtual bool IsInShelter() const override { return bInShelter; }
	virtual bool IsHoldingBreath() const override;
	virtual FVector GetShelterLocation() const override { return ShelterLocation; }

private:
	void NotifyChanged();

	FVector ShelterLocation = FVector::ZeroVector;
	bool bInShelter = false;
};
