#include "Gameplay/SaveLoadSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Core/ZeroCoreHub.h"
#include "Core/ZeroCoreInterfaces.h"

void USaveLoadSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UZeroCoreHub>();
	if (UZeroCoreHub* Hub = GetGameInstance()->GetSubsystem<UZeroCoreHub>())
	{
		Hub->OnPlayerLost.AddDynamic(this, &USaveLoadSubsystem::HandlePlayerLost);
	}
}

void USaveLoadSubsystem::Deinitialize()
{
	if (UZeroCoreHub* Hub = GetGameInstance()->GetSubsystem<UZeroCoreHub>())
	{
		Hub->OnPlayerLost.RemoveDynamic(this, &USaveLoadSubsystem::HandlePlayerLost);
	}
	Super::Deinitialize();
}

void USaveLoadSubsystem::RegisterSaveable(UObject* Saveable)
{
	const UWorld* World = Saveable ? Saveable->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	if (USaveLoadSubsystem* SaveLoad = GameInstance ? GameInstance->GetSubsystem<USaveLoadSubsystem>() : nullptr)
	{
		SaveLoad->Saveables.RemoveAll([](const TWeakObjectPtr<UObject>& Item) { return !Item.IsValid(); });
		SaveLoad->Saveables.AddUnique(TWeakObjectPtr<UObject>(Saveable));
	}
}

bool USaveLoadSubsystem::CaptureSnapshot()
{
	Snapshot = FSaveSnapshot();
	Snapshot.LevelName = FName(*UGameplayStatics::GetCurrentLevelName(this, true));

	bHasSnapshot = false;
	for (const TWeakObjectPtr<UObject>& Item : Saveables)
	{
		if (const ISaveable* Saveable = Cast<ISaveable>(Item.Get()))
		{
			Saveable->CaptureState(Snapshot);
			bHasSnapshot = true;
		}
	}
	OnSaveCompleted.Broadcast(bHasSnapshot);
	return bHasSnapshot;
}

bool USaveLoadSubsystem::ApplySnapshot()
{
	if (bHasSnapshot)
	{
		for (const TWeakObjectPtr<UObject>& Item : Saveables)
		{
			if (ISaveable* Saveable = Cast<ISaveable>(Item.Get()))
			{
				Saveable->ApplyState(Snapshot);
			}
		}
	}
	OnLoadCompleted.Broadcast(bHasSnapshot);
	return bHasSnapshot;
}

void USaveLoadSubsystem::RestartScene()
{
	UWorld* World = GetGameInstance()->GetWorld();
	// Поимка и смерть от дозы могут прийти в одном кадре: перезапускаем один раз.
	if (!World || RestartingWorld.Get() == World)
	{
		return;
	}
	RestartingWorld = World;
	bHasSnapshot = false;
	UGameplayStatics::OpenLevel(World, FName(*UGameplayStatics::GetCurrentLevelName(World, true)));
}

void USaveLoadSubsystem::HandlePlayerLost(EPlayerLossReason Reason)
{
	RestartScene();
}
