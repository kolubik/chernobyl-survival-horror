#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "Tickable.h"
#include "Core/ZeroCoreHub.h"
#include "Core/ZeroCoreInterfaces.h"
#include "Core/ZeroCoreTypes.h"
#include "InputManagerSubsystem.generated.h"

class UEnhancedInputComponent;
class UGyroInputAdapter;
class UInputAction;
class UInputMappingContext;
struct FInputActionInstance;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FZeroInputActionSignature, EZeroInputAction, Action, EZeroInputPhase, Phase, const FVector2D&, Value);

// Move и Look: Value Type = Axis2D. Остальные действия: Digital (bool).
UCLASS(BlueprintType)
class ZEROASH_API UZeroInputConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	// Клавиатура и мышь для проверки в редакторе. На телефоне не обязателен.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Input")
	TObjectPtr<UInputMappingContext> MappingContext = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Input")
	TMap<EZeroInputAction, TObjectPtr<UInputAction>> Actions;

	// Градусы поворота на единицу Slate (не зависит от плотности пикселей).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Input", meta = (ClampMin = "0.01"))
	float LookDegreesPerSlateUnit = 0.15f;
};

// InputManager (ТЗ-57). Касания виджетов превращаются в действия Enhanced Input,
// поэтому телефон и клавиатура проходят один и тот же путь.
UCLASS()
class ZEROASH_API UInputManagerSubsystem : public ULocalPlayerSubsystem, public FTickableGameObject, public IInputRouter
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Input")
	FZeroInputActionSignature OnInputActionChanged;

	UPROPERTY(BlueprintAssignable, Category = "ZeroAsh|Input")
	FZeroInteractPromptSignature OnInteractPromptChanged;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// Вызывает персонаж из SetupPlayerInputComponent.
	void SetupInput(UZeroInputConfig* InConfig, UEnhancedInputComponent* EnhancedInput);

	// Рассылает подсказку, только если она изменилась.
	void SetInteractPrompt(const FInteractPrompt& Prompt);

	UFUNCTION(BlueprintPure, Category = "ZeroAsh|Input")
	UGyroInputAdapter* GetGyroAdapter() const { return GyroAdapter; }

	// При сворачивании приложения Android может не прислать отпускание пальцев.
	void ReleaseAllPointers();

	// --- IInputRouter ---
	virtual bool TryClaimPointer(int32 PointerIndex, ETouchRole TouchRole, const FVector2D& StartPosition) override;
	virtual void ReleasePointer(int32 PointerIndex) override;
	virtual void SetMoveAxis(int32 PointerIndex, const FVector2D& Axis) override;
	virtual void AddLookDelta(int32 PointerIndex, const FVector2D& DeltaSlateUnits) override;
	virtual void PressAction(int32 PointerIndex, EZeroInputAction Action) override;

	// --- FTickableGameObject: Enhanced Input ждёт впрыск значения каждый кадр ---
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual TStatId GetStatId() const override;

private:
	void HandleEnhancedInput(const FInputActionInstance& Instance, EZeroInputAction Action);
	void Inject(EZeroInputAction Action, const FVector2D& Axis, bool bDigital) const;

	UPROPERTY(Transient)
	TObjectPtr<UZeroInputConfig> Config = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UGyroInputAdapter> GyroAdapter = nullptr;

	FTouchPointerMap Pointers;
	TMap<int32, EZeroInputAction> HeldActions;

	// Касание короче кадра всё равно должно дойти до Enhanced Input.
	TArray<EZeroInputAction> PendingTaps;

	FVector2D MoveAxis = FVector2D::ZeroVector;
	FVector2D PendingLook = FVector2D::ZeroVector;
	FInteractPrompt CurrentPrompt;
};
