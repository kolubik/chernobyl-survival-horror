#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTagContainer.h"
#include "Core/ZeroCoreTypes.h"
#include "NoiseEmissionSubsystem.generated.h"

class AActor;
class UNoiseProfileSet;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroNoiseSignature, const FNoiseEvent&, NoiseEvent);

// NoiseEmissionSystem (ТЗ-58). Работает только по событиям, без Tick.
UCLASS()
class ZEROASH_API UNoiseEmissionSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// Для звука и отладки. Твари получают шум через INoiseListener.
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Noise")
	FZeroNoiseSignature OnNoiseEmitted;

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Noise")
	void SetProfileSet(UNoiseProfileSet* InProfileSet);

	// HitActor: тварь, в которую болт попал прямо. Для неё одной событие станет прямым попаданием.
	// false: в DT_NoiseProfiles нет строки для этой пары.
	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Noise")
	bool EmitNoise(ENoiseAction Action, ENoiseSurface Surface, const FVector& Location, AActor* NoiseInstigator, FGameplayTag SourceTag, AActor* HitActor = nullptr);

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Noise")
	float GetDynamoIntervalSeconds() const;

private:
	const FNoiseProfileRow* FindProfile(ENoiseAction Action, ENoiseSurface Surface) const;

	// Произведение множителей всех преград на луче. 1: преград нет.
	float MeasureBarriers(const FVector& Start, const FVector& End, const AActor* NoiseInstigator, const AActor* ListenerActor) const;

	UPROPERTY(Transient)
	TObjectPtr<UNoiseProfileSet> ProfileSet = nullptr;

	TArray<FNoiseProfileRow> Profiles;
};
