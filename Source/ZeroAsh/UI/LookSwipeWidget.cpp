#include "UI/LookSwipeWidget.h"

#include "Core/ZeroCoreInterfaces.h"

void ULookSwipeWidget::OnPointerPressed(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition)
{
	LastPosition = LocalPosition;
}

void ULookSwipeWidget::OnPointerMoved(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition)
{
	Router.AddLookDelta(PointerIndex, LocalPosition - LastPosition);
	LastPosition = LocalPosition;
}
