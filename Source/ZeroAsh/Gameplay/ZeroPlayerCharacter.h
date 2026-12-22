#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/ZeroCoreInterfaces.h"
#include "Core/ZeroCoreTypes.h"
#include "ZeroPlayerCharacter.generated.h"

class UBreathComponent;
class UCameraComponent;
class UDosimeterComponent;
class UFlashlightComponent;
class UNoiseProfileSet;
class UPlayerConditionComponent;
class UShelterComponent;
class USpotLightComponent;
class USurfaceProbeComponent;
class UZeroInputConfig;

// Скорости по поверхностям, см/с (спецификация пролога, раздел 3).
USTRUCT(BlueprintType)
struct ZEROASH_API FZeroMoveSpeeds
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Movement", meta = (Units = "cm/s"))
	float Crouch = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Movement", meta = (Units = "cm/s"))
	float Walk = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Movement", meta = (Units = "cm/s"))
	float Run = 360.0f;
};

// Сборщик игрока: соединяет компоненты с вводом. Правил самих систем здесь нет.
UCLASS()
class ZEROASH_API AZeroPlayerCharacter : public ACharacter, public ISaveable
{
	GENERATED_BODY()

public:
	AZeroPlayerCharacter();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Player")
	TObjectPtr<UZeroInputConfig> InputConfig = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Player")
	TObjectPtr<UNoiseProfileSet> NoiseProfiles = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Movement")
	FZeroMoveSpeeds DrySpeeds;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Movement")
	FZeroMoveSpeeds WaterSpeeds;

	// Для серой сцены без анимаций: шаг через каждый StrideCm пути.
	// Когда появятся анимации, выключить и вызывать EmitFootstep из Anim Notify.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Movement")
	bool bStepsByDistance = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Movement", meta = (ClampMin = "10.0", Units = "cm"))
	float StrideCm = 75.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ZeroAsh|Player", meta = (ClampMin = "0.0", Units = "cm"))
	float InteractDistanceCm = 200.0f;

	UFUNCTION(BlueprintCallable, Category = "ZeroAsh|Player")
	void EmitFootstep();

	// Отладочный болт для L_VS_Greybox: удар туда, куда смотрит камера, до 12 м. Консоль: ZeroBolt
	UFUNCTION(Exec, BlueprintCallable, Category = "ZeroAsh|Debug")
	void ZeroBolt();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// --- ISaveable ---
	virtual FName GetSaveId() const override;
	virtual void CaptureState(FSaveSnapshot& OutSnapshot) const override;
	virtual void ApplyState(const FSaveSnapshot& Snapshot) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player")
	TObjectPtr<USpotLightComponent> FlashlightBeam;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player")
	TObjectPtr<UFlashlightComponent> Flashlight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player")
	TObjectPtr<UDosimeterComponent> Dosimeter;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player")
	TObjectPtr<USurfaceProbeComponent> SurfaceProbe;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player")
	TObjectPtr<UBreathComponent> Breath;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player")
	TObjectPtr<UShelterComponent> Shelter;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ZeroAsh|Player")
	TObjectPtr<UPlayerConditionComponent> Condition;

private:
	UFUNCTION()
	void HandleInputAction(EZeroInputAction Action, EZeroInputPhase Phase, const FVector2D& Value);

	UFUNCTION()
	void HandleShelterChanged(bool bIsInShelter);

	// 10 раз в секунду: скорость по поверхности и подсказка взаимодействия.
	void RefreshSurroundings();
	void ApplyLook(const FVector2D& Degrees);
	void Interact();
	AActor* FindInteractable() const;

	FVector LocationBeforeShelter = FVector::ZeroVector;
	float RefreshCountdown = 0.0f;
	float DistanceSinceStep = 0.0f;
	bool bWantsToRun = false;
};
