#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ZeroCoreInterfaces.h"
#include "InteractableActors.generated.h"

class USceneComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroDoorSignature, bool, bIsOpen);

// Дверь: закрытая вдвое уменьшает радиус шума (ТЗ-58).
UCLASS()
class ZEROASH_API ANoiseDoor : public AActor, public INoiseBarrier, public IInteractable, public ISaveable
{
	GENERATED_BODY()

public:
	ANoiseDoor();

	// Для звука и анимации в Blueprint.
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Door")
	FZeroDoorSignature OnDoorChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Door", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ClosedNoiseMultiplier = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Door", meta = (Units = "deg"))
	float OpenYawDegrees = 95.0f;

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Door")
	void SetOpen(bool bNewOpen);

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Door")
	bool IsOpen() const { return bIsOpen; }

	// --- INoiseBarrier ---
	virtual float GetNoiseMultiplier() const override;

	// --- IInteractable ---
	virtual FInteractPrompt GetInteractPrompt() const override;
	virtual void Interact(AActor* Interactor) override;

	// --- ISaveable. Id равен имени актора: у дверей на уровне имена уникальны ---
	virtual FName GetSaveId() const override;
	virtual void CaptureState(FSaveSnapshot& OutSnapshot) const override;
	virtual void ApplyState(const FSaveSnapshot& Snapshot) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "ZeroAsh|Door")
	TObjectPtr<USceneComponent> Hinge;

	// Полотно двери. Object Type = WorldDynamic, иначе луч шума может её не найти.
	UPROPERTY(VisibleAnywhere, Category = "ZeroAsh|Door")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(EditAnywhere, Category = "ZeroAsh|Door")
	bool bIsOpen = false;
};

// Шкаф или стол (ТЗ-16).
UCLASS()
class ZEROASH_API AShelterSpot : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AShelterSpot();

	// --- IInteractable ---
	virtual FInteractPrompt GetInteractPrompt() const override;
	virtual void Interact(AActor* Interactor) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "ZeroAsh|Shelter")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// Здесь окажется центр капсулы игрока.
	UPROPERTY(VisibleAnywhere, Category = "ZeroAsh|Shelter")
	TObjectPtr<USceneComponent> HidePoint;
};
