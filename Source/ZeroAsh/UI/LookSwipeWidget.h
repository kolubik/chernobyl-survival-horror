#pragma once

#include "CoreMinimal.h"
#include "UI/ZeroTouchWidget.h"
#include "LookSwipeWidget.generated.h"

// Обзор свайпом (ТЗ-55): правая часть экрана. Чувствительность задаёт UZeroInputConfig.
UCLASS()
class ZEROASH_API ULookSwipeWidget : public UZeroTouchWidget
{
	GENERATED_BODY()

protected:
	virtual ETouchRole GetTouchRole() const override { return ETouchRole::Look; }
	virtual void OnPointerPressed(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition) override;
	virtual void OnPointerMoved(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition) override;

private:
	FVector2D LastPosition = FVector2D::ZeroVector;
};
