#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/ZeroCoreInterfaces.h"
#include "Core/ZeroCoreTypes.h"
#include "ZeroCoreHub.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroInteractPromptSignature, const FInteractPrompt&, Prompt);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FZeroBreathSignature, float, NormalizedReserve, bool, bIsHolding);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroPlayerShelterSignature, bool, bIsInShelter);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroForcedInhaleSignature, const FVector&, Location);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroPlayerConditionSignature, const FPlayerConditionState&, Condition);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroDisableDosimeterSignature, float, Seconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FZeroPlayerLostSignature, EPlayerLossReason, Reason);

namespace ZeroCore
{
	// Ищет интерфейс у самого актора, затем у его компонентов.
	template <class TInterface>
	TInterface* FindInterface(AActor* Actor)
	{
		if (!Actor)
		{
			return nullptr;
		}
		if (TInterface* OnActor = Cast<TInterface>(Actor))
		{
			return OnActor;
		}
		for (UActorComponent* Component : Actor->GetComponents())
		{
			if (TInterface* OnComponent = Cast<TInterface>(Component))
			{
				return OnComponent;
			}
		}
		return nullptr;
	}
}

// Единственное место, через которое Gameplay, AI и UI узнают друг о друге.
// Логики здесь нет: события и слабые ссылки на участников.
UCLASS()
class ZEROASH_API UZeroCoreHub : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UZeroCoreHub* Get(const UObject* WorldContext);

	// --- События ---

	// Gameplay -> UI
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Events")
	FZeroInteractPromptSignature OnInteractPromptChanged;

	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Events")
	FZeroBreathSignature OnBreathChanged;

	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Events")
	FZeroPlayerConditionSignature OnPlayerConditionChanged;

	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Events")
	FZeroPlayerShelterSignature OnPlayerShelterChanged;

	// Запоминают последнее значение и рассылают событие. HUD появляется позже игрока,
	// поэтому виджет при создании сначала читает текущее состояние.
	void PublishInteractPrompt(const FInteractPrompt& Prompt);
	void PublishPlayerCondition(const FPlayerConditionState& Condition);
	void PublishPlayerShelter(bool bIsInShelter);

	const FInteractPrompt& GetInteractPrompt() const { return CurrentPrompt; }
	const FPlayerConditionState& GetPlayerCondition() const { return CurrentCondition; }
	bool IsPlayerInShelter() const { return bPlayerInShelter; }

	// Gameplay -> AI. Проверка укрытия, а не шум (П-17).
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Events")
	FZeroForcedInhaleSignature OnForcedInhale;

	// AI -> Gameplay. Вопль «Эхо-Матери», Alpha.
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Events")
	FZeroDisableDosimeterSignature OnDosimeterDisableRequested;

	// AI или Gameplay -> SaveLoadManager
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Events")
	FZeroPlayerLostSignature OnPlayerLost;

	// --- Участники. Хранятся слабыми ссылками, перезапуск уровня их не удерживает ---

	void RegisterNoiseListener(UObject* Listener);
	void UnregisterNoiseListener(UObject* Listener);
	TArray<UObject*> GetNoiseListeners() const;

	void RegisterDosimeterTarget(UObject* Target);
	void UnregisterDosimeterTarget(UObject* Target);
	TArray<UObject*> GetDosimeterTargets() const;

	void SetInputRouter(UObject* Router);
	IInputRouter* GetInputRouter() const;

private:
	TArray<TWeakObjectPtr<UObject>> NoiseListeners;
	TArray<TWeakObjectPtr<UObject>> DosimeterTargets;
	TWeakObjectPtr<UObject> InputRouter;
	FInteractPrompt CurrentPrompt;
	FPlayerConditionState CurrentCondition;
	bool bPlayerInShelter = false;
};
