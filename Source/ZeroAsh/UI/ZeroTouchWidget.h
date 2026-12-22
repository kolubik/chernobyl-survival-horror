#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ZeroCoreTypes.h"
#include "ZeroTouchWidget.generated.h"

class IInputRouter;
class UZeroCoreHub;

// Общая часть экранного управления: один палец закрепляется за виджетом от касания до отпускания.
UCLASS(Abstract)
class ZEROASH_API UZeroTouchWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual FReply NativeOnTouchMoved(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual FReply NativeOnTouchEnded(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent) override;
	virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;

	virtual ETouchRole GetTouchRole() const { return ETouchRole::None; }

	// Координаты локальные, в единицах Slate: не зависят от плотности пикселей.
	virtual void OnPointerPressed(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition) {}
	virtual void OnPointerMoved(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition) {}
	virtual void OnPointerReleased() {}

	void ReleaseActivePointer();
	UZeroCoreHub* GetHub() const;

private:
	int32 ActivePointer = INDEX_NONE;
};
