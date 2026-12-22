#include "Core/ZeroCoreHub.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace
{
	TArray<UObject*> CollectValid(const TArray<TWeakObjectPtr<UObject>>& Source)
	{
		TArray<UObject*> Result;
		for (const TWeakObjectPtr<UObject>& Item : Source)
		{
			if (UObject* Object = Item.Get())
			{
				Result.Add(Object);
			}
		}
		return Result;
	}

	void AddAndPrune(TArray<TWeakObjectPtr<UObject>>& Target, UObject* Object)
	{
		Target.RemoveAll([](const TWeakObjectPtr<UObject>& Item) { return !Item.IsValid(); });
		if (Object)
		{
			Target.AddUnique(TWeakObjectPtr<UObject>(Object));
		}
	}

	void RemoveObject(TArray<TWeakObjectPtr<UObject>>& Target, const UObject* Object)
	{
		Target.RemoveAll([Object](const TWeakObjectPtr<UObject>& Item) { return !Item.IsValid() || Item.Get() == Object; });
	}
}

UZeroCoreHub* UZeroCoreHub::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UZeroCoreHub>() : nullptr;
}

void UZeroCoreHub::PublishInteractPrompt(const FInteractPrompt& Prompt)
{
	CurrentPrompt = Prompt;
	OnInteractPromptChanged.Broadcast(CurrentPrompt);
}

void UZeroCoreHub::PublishPlayerCondition(const FPlayerConditionState& Condition)
{
	CurrentCondition = Condition;
	OnPlayerConditionChanged.Broadcast(CurrentCondition);
}

void UZeroCoreHub::PublishPlayerShelter(bool bIsInShelter)
{
	bPlayerInShelter = bIsInShelter;
	OnPlayerShelterChanged.Broadcast(bPlayerInShelter);
}

void UZeroCoreHub::RegisterNoiseListener(UObject* Listener)
{
	AddAndPrune(NoiseListeners, Listener);
}

void UZeroCoreHub::UnregisterNoiseListener(UObject* Listener)
{
	RemoveObject(NoiseListeners, Listener);
}

TArray<UObject*> UZeroCoreHub::GetNoiseListeners() const
{
	return CollectValid(NoiseListeners);
}

void UZeroCoreHub::RegisterDosimeterTarget(UObject* Target)
{
	AddAndPrune(DosimeterTargets, Target);
}

void UZeroCoreHub::UnregisterDosimeterTarget(UObject* Target)
{
	RemoveObject(DosimeterTargets, Target);
}

TArray<UObject*> UZeroCoreHub::GetDosimeterTargets() const
{
	return CollectValid(DosimeterTargets);
}

void UZeroCoreHub::SetInputRouter(UObject* Router)
{
	InputRouter = TWeakObjectPtr<UObject>(Router);
}

IInputRouter* UZeroCoreHub::GetInputRouter() const
{
	return Cast<IInputRouter>(InputRouter.Get());
}
