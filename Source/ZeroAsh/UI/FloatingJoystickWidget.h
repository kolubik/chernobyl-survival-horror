#pragma once

#include "CoreMinimal.h"
#include "UI/ZeroTouchWidget.h"
#include "FloatingJoystickWidget.generated.h"

class UImage;

// Плавающий джойстик (ТЗ-54): левая часть экрана, центр появляется под пальцем.
UCLASS()
class ZEROASH_API UFloatingJoystickWidget : public UZeroTouchWidget
{
	GENERATED_BODY()

public:
	// Отклонение на это расстояние даёт полную скорость.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|UI", meta = (ClampMin = "1.0"))
	float RadiusSlateUnits = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ZeroAsh|UI", meta = (ClampMin = "0.0", ClampMax = "0.9"))
	float DeadZone = 0.12f;

protected:
	virtual void NativeConstruct() override;
	virtual ETouchRole GetTouchRole() const override { return ETouchRole::Move; }
	virtual void OnPointerPressed(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition) override;
	virtual void OnPointerMoved(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition) override;
	virtual void OnPointerReleased() override;

	// Картинки с якорем в левом верхнем углу и Alignment (0.5, 0.5).
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> JoystickBase = nullptr;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> JoystickKnob = nullptr;

private:
	void SetJoystickVisible(bool bIsVisible);

	FVector2D Center = FVector2D::ZeroVector;
};
