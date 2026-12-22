#include "UI/ZeroTouchWidget.h"

#include "Input/Events.h"
#include "Input/Reply.h"
#include "Layout/Geometry.h"
#include "Core/ZeroCoreHub.h"
#include "Core/ZeroCoreInterfaces.h"

void UZeroTouchWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// По умолчанию UserWidget касания не ловит, их получают только дочерние виджеты.
	SetVisibility(ESlateVisibility::Visible);
}

void UZeroTouchWidget::NativeDestruct()
{
	ReleaseActivePointer();
	Super::NativeDestruct();
}

UZeroCoreHub* UZeroTouchWidget::GetHub() const
{
	return UZeroCoreHub::Get(this);
}

FReply UZeroTouchWidget::NativeOnTouchStarted(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	const UZeroCoreHub* Hub = GetHub();
	IInputRouter* Router = Hub ? Hub->GetInputRouter() : nullptr;
	const int32 PointerIndex = static_cast<int32>(InGestureEvent.GetPointerIndex());
	const FVector2D LocalPosition = FVector2D(InGeometry.AbsoluteToLocal(InGestureEvent.GetScreenSpacePosition()));
	if (ActivePointer != INDEX_NONE || !Router || !Router->TryClaimPointer(PointerIndex, GetTouchRole(), LocalPosition))
	{
		return FReply::Unhandled();
	}

	ActivePointer = PointerIndex;
	OnPointerPressed(*Router, PointerIndex, LocalPosition);
	// Захват: палец остаётся за виджетом, даже если выйдет за его границы.
	return FReply::Handled().CaptureMouse(TakeWidget());
}

FReply UZeroTouchWidget::NativeOnTouchMoved(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	const int32 PointerIndex = static_cast<int32>(InGestureEvent.GetPointerIndex());
	if (ActivePointer == INDEX_NONE || PointerIndex != ActivePointer)
	{
		return FReply::Unhandled();
	}
	const UZeroCoreHub* Hub = GetHub();
	if (IInputRouter* Router = Hub ? Hub->GetInputRouter() : nullptr)
	{
		OnPointerMoved(*Router, PointerIndex, FVector2D(InGeometry.AbsoluteToLocal(InGestureEvent.GetScreenSpacePosition())));
	}
	return FReply::Handled();
}

FReply UZeroTouchWidget::NativeOnTouchEnded(const FGeometry& InGeometry, const FPointerEvent& InGestureEvent)
{
	if (ActivePointer == INDEX_NONE || static_cast<int32>(InGestureEvent.GetPointerIndex()) != ActivePointer)
	{
		return FReply::Unhandled();
	}
	ReleaseActivePointer();
	return FReply::Handled().ReleaseMouseCapture();
}

void UZeroTouchWidget::NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	Super::NativeOnMouseCaptureLost(CaptureLostEvent);
	// Система забрала палец (звонок, шторка уведомлений): отпускания не будет.
	if (CaptureLostEvent.PointerIndex == ActivePointer)
	{
		ReleaseActivePointer();
	}
}

void UZeroTouchWidget::ReleaseActivePointer()
{
	if (ActivePointer == INDEX_NONE)
	{
		return;
	}
	const UZeroCoreHub* Hub = GetHub();
	if (IInputRouter* Router = Hub ? Hub->GetInputRouter() : nullptr)
	{
		Router->ReleasePointer(ActivePointer);
	}
	ActivePointer = INDEX_NONE;
	OnPointerReleased();
}
