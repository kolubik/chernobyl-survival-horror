#include "Gameplay/InputManagerSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/CoreDelegates.h"
#include "Core/ZeroCoreLog.h"
#include "Gameplay/GyroInputAdapter.h"

void UInputManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	GyroAdapter = NewObject<UGyroInputAdapter>(this);
	FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this, &UInputManagerSubsystem::ReleaseAllPointers);
}

void UInputManagerSubsystem::Deinitialize()
{
	FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
	Super::Deinitialize();
}

void UInputManagerSubsystem::SetupInput(UZeroInputConfig* InConfig, UEnhancedInputComponent* EnhancedInput)
{
	ReleaseAllPointers();
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	UEnhancedInputLocalPlayerSubsystem* EnhancedSubsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;

	// Перезапуск уровня приводит нас сюда снова: старый контекст снимаем.
	if (EnhancedSubsystem && Config && Config->MappingContext)
	{
		EnhancedSubsystem->RemoveMappingContext(Config->MappingContext);
	}

	Config = InConfig;
	if (const UGameInstance* GameInstance = LocalPlayer ? LocalPlayer->GetGameInstance() : nullptr)
	{
		if (UZeroCoreHub* Hub = GameInstance->GetSubsystem<UZeroCoreHub>())
		{
			Hub->SetInputRouter(this);
		}
	}

	// Подсистема переживает перезапуск уровня: старая подсказка не должна остаться на экране.
	SetInteractPrompt(FInteractPrompt());

	if (!Config || !EnhancedInput || !EnhancedSubsystem)
	{
		UE_LOG(LogZeroAsh, Error, TEXT("InputManager: no UZeroInputConfig or Enhanced Input. Check the EnhancedInput plugin and the default input classes."));
		return;
	}

	if (Config->MappingContext)
	{
		EnhancedSubsystem->AddMappingContext(Config->MappingContext, 0);
	}
	for (const auto& Pair : Config->Actions)
	{
		const UInputAction* InputAction = Pair.Value;
		if (!InputAction)
		{
			continue;
		}
		const EZeroInputAction Action = Pair.Key;
		EnhancedInput->BindAction(InputAction, ETriggerEvent::Started, this, &UInputManagerSubsystem::HandleEnhancedInput, Action);
		EnhancedInput->BindAction(InputAction, ETriggerEvent::Triggered, this, &UInputManagerSubsystem::HandleEnhancedInput, Action);
		EnhancedInput->BindAction(InputAction, ETriggerEvent::Completed, this, &UInputManagerSubsystem::HandleEnhancedInput, Action);
		EnhancedInput->BindAction(InputAction, ETriggerEvent::Canceled, this, &UInputManagerSubsystem::HandleEnhancedInput, Action);
	}
}

void UInputManagerSubsystem::HandleEnhancedInput(const FInputActionInstance& Instance, EZeroInputAction Action)
{
	EZeroInputPhase Phase = EZeroInputPhase::Ended;
	switch (Instance.GetTriggerEvent())
	{
	case ETriggerEvent::Started:
		Phase = EZeroInputPhase::Started;
		break;
	case ETriggerEvent::Triggered:
		Phase = EZeroInputPhase::Ongoing;
		break;
	default:
		break;
	}
	OnInputActionChanged.Broadcast(Action, Phase, Instance.GetValue().Get<FVector2D>());
}

void UInputManagerSubsystem::SetInteractPrompt(const FInteractPrompt& Prompt)
{
	if (Prompt.IsSameAs(CurrentPrompt))
	{
		return;
	}
	CurrentPrompt = Prompt;
	OnInteractPromptChanged.Broadcast(CurrentPrompt);

	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	const UGameInstance* GameInstance = LocalPlayer ? LocalPlayer->GetGameInstance() : nullptr;
	if (UZeroCoreHub* Hub = GameInstance ? GameInstance->GetSubsystem<UZeroCoreHub>() : nullptr)
	{
		Hub->PublishInteractPrompt(CurrentPrompt);
	}
}

void UInputManagerSubsystem::ReleaseAllPointers()
{
	Pointers.ReleaseAll();
	HeldActions.Reset();
	PendingTaps.Reset();
	MoveAxis = FVector2D::ZeroVector;
	PendingLook = FVector2D::ZeroVector;
}

bool UInputManagerSubsystem::TryClaimPointer(int32 PointerIndex, ETouchRole TouchRole, const FVector2D& StartPosition)
{
	return Pointers.TryBind(PointerIndex, TouchRole, StartPosition);
}

void UInputManagerSubsystem::ReleasePointer(int32 PointerIndex)
{
	if (Pointers.FindRole(PointerIndex) == ETouchRole::Move)
	{
		MoveAxis = FVector2D::ZeroVector;
	}
	HeldActions.Remove(PointerIndex);
	Pointers.Release(PointerIndex);
}

void UInputManagerSubsystem::SetMoveAxis(int32 PointerIndex, const FVector2D& Axis)
{
	if (Pointers.FindRole(PointerIndex) == ETouchRole::Move)
	{
		MoveAxis = Axis.GetClampedToMaxSize(1.0);
	}
}

void UInputManagerSubsystem::AddLookDelta(int32 PointerIndex, const FVector2D& DeltaSlateUnits)
{
	if (Pointers.FindRole(PointerIndex) == ETouchRole::Look)
	{
		PendingLook += DeltaSlateUnits;
	}
}

void UInputManagerSubsystem::PressAction(int32 PointerIndex, EZeroInputAction Action)
{
	if (Pointers.FindRole(PointerIndex) == ETouchRole::Action)
	{
		HeldActions.Add(PointerIndex, Action);
		PendingTaps.AddUnique(Action);
	}
}

void UInputManagerSubsystem::Tick(float DeltaTime)
{
	if (!MoveAxis.IsNearlyZero())
	{
		Inject(EZeroInputAction::Move, MoveAxis, false);
	}

	// Движение пальца вниз по экрану опускает взгляд.
	const float Sensitivity = Config->LookDegreesPerSlateUnit;
	FVector2D Look(PendingLook.X * Sensitivity, -PendingLook.Y * Sensitivity);
	PendingLook = FVector2D::ZeroVector;
	if (GyroAdapter)
	{
		const ULocalPlayer* LocalPlayer = GetLocalPlayer();
		Look += GyroAdapter->ReadLookDegrees(LocalPlayer ? LocalPlayer->GetPlayerController(GetTickableGameObjectWorld()) : nullptr, DeltaTime);
	}
	if (!Look.IsNearlyZero())
	{
		Inject(EZeroInputAction::Look, Look, false);
	}

	TArray<EZeroInputAction> ActiveActions = PendingTaps;
	PendingTaps.Reset();
	for (const auto& Pair : HeldActions)
	{
		ActiveActions.AddUnique(Pair.Value);
	}
	for (const EZeroInputAction Action : ActiveActions)
	{
		Inject(Action, FVector2D::ZeroVector, true);
	}
}

void UInputManagerSubsystem::Inject(EZeroInputAction Action, const FVector2D& Axis, bool bDigital) const
{
	const TObjectPtr<UInputAction>* InputAction = Config->Actions.Find(Action);
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	UEnhancedInputLocalPlayerSubsystem* EnhancedSubsystem = LocalPlayer ? LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (InputAction && *InputAction && EnhancedSubsystem)
	{
		const FInputActionValue Value = bDigital ? FInputActionValue(true) : FInputActionValue(Axis);
		EnhancedSubsystem->InjectInputForAction(*InputAction, Value, {}, {});
	}
}

bool UInputManagerSubsystem::IsTickable() const
{
	return Config != nullptr;
}

ETickableTickType UInputManagerSubsystem::GetTickableTickType() const
{
	return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional;
}

UWorld* UInputManagerSubsystem::GetTickableGameObjectWorld() const
{
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	return LocalPlayer ? LocalPlayer->GetWorld() : nullptr;
}

TStatId UInputManagerSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UInputManagerSubsystem, STATGROUP_Tickables);
}
