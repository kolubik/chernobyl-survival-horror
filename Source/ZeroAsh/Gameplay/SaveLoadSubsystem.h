#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ZeroCoreTypes.h"
#include "SaveLoadSubsystem.generated.h"

class UWorld;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroSaveSignature, bool, bSuccess);

// SaveLoadManager (ТЗ-61), каркас. Снимок живёт в памяти: JSON и шифрование появятся в Alpha.
UCLASS()
class ZEROASH_API USaveLoadSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Save")
	FZeroSaveSignature OnSaveCompleted;

	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Save")
	FZeroSaveSignature OnLoadCompleted;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// Вызывать из BeginPlay объекта с ISaveable.
	static void RegisterSaveable(UObject* Saveable);

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Save")
	bool CaptureSnapshot();

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Save")
	bool ApplySnapshot();

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Save")
	const FSaveSnapshot& GetSnapshot() const { return Snapshot; }

	// Смерть в Vertical Slice: сцена начинается заново.
	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Save")
	void RestartScene();

private:
	UFUNCTION()
	void HandlePlayerLost(EPlayerLossReason Reason);

	TArray<TWeakObjectPtr<UObject>> Saveables;
	TWeakObjectPtr<UWorld> RestartingWorld;
	FSaveSnapshot Snapshot;
	bool bHasSnapshot = false;
};
