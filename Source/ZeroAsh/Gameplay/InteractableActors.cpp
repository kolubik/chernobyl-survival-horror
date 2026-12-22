#include "Gameplay/InteractableActors.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Gameplay/SaveLoadSubsystem.h"
#include "Gameplay/ShelterComponent.h"

ANoiseDoor::ANoiseDoor()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(Root);
	Panel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Panel"));
	Panel->SetupAttachment(Hinge);
	Panel->SetMobility(EComponentMobility::Movable);
	Panel->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void ANoiseDoor::BeginPlay()
{
	Super::BeginPlay();
	USaveLoadSubsystem::RegisterSaveable(this);
	SetOpen(bIsOpen);
}

void ANoiseDoor::SetOpen(bool bNewOpen)
{
	const bool bChanged = bIsOpen != bNewOpen;
	bIsOpen = bNewOpen;
	Hinge->SetRelativeRotation(FRotator(0.0, bIsOpen ? OpenYawDegrees : 0.0f, 0.0));
	if (bChanged)
	{
		OnDoorChanged.Broadcast(bIsOpen);
	}
}

float ANoiseDoor::GetNoiseMultiplier() const
{
	return bIsOpen ? 1.0f : ClosedNoiseMultiplier;
}

FInteractPrompt ANoiseDoor::GetInteractPrompt() const
{
	FInteractPrompt Prompt;
	Prompt.Icon = EInteractIcon::Hand;
	Prompt.TextKey = bIsOpen ? TEXT("Interact.Door.Close") : TEXT("Interact.Door.Open");
	return Prompt;
}

void ANoiseDoor::Interact(AActor* Interactor)
{
	SetOpen(!bIsOpen);
}

FName ANoiseDoor::GetSaveId() const
{
	return GetFName();
}

void ANoiseDoor::CaptureState(FSaveSnapshot& OutSnapshot) const
{
	OutSnapshot.DoorStates.Add(GetSaveId(), bIsOpen);
}

void ANoiseDoor::ApplyState(const FSaveSnapshot& Snapshot)
{
	if (const bool* bSavedOpen = Snapshot.DoorStates.Find(GetSaveId()))
	{
		SetOpen(*bSavedOpen);
	}
}

AShelterSpot::AShelterSpot()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	HidePoint = CreateDefaultSubobject<USceneComponent>(TEXT("HidePoint"));
	HidePoint->SetupAttachment(Mesh);
}

FInteractPrompt AShelterSpot::GetInteractPrompt() const
{
	FInteractPrompt Prompt;
	Prompt.Icon = EInteractIcon::Hand;
	Prompt.TextKey = TEXT("Interact.Shelter.Enter");
	return Prompt;
}

void AShelterSpot::Interact(AActor* Interactor)
{
	if (UShelterComponent* Shelter = Interactor ? Interactor->FindComponentByClass<UShelterComponent>() : nullptr)
	{
		Shelter->EnterShelter(HidePoint->GetComponentLocation());
	}
}
