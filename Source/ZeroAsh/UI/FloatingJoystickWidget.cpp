#include "UI/FloatingJoystickWidget.h"

#include "Components/Image.h"
#include "Core/ZeroCoreInterfaces.h"

void UFloatingJoystickWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetJoystickVisible(false);
}

void UFloatingJoystickWidget::OnPointerPressed(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition)
{
	Center = LocalPosition;
	if (JoystickBase)
	{
		JoystickBase->SetRenderTranslation(Center);
	}
	if (JoystickKnob)
	{
		JoystickKnob->SetRenderTranslation(Center);
	}
	SetJoystickVisible(true);
}

void UFloatingJoystickWidget::OnPointerMoved(IInputRouter& Router, int32 PointerIndex, const FVector2D& LocalPosition)
{
	const FVector2D Offset = (LocalPosition - Center).GetClampedToMaxSize(RadiusSlateUnits);
	if (JoystickKnob)
	{
		JoystickKnob->SetRenderTranslation(Center + Offset);
	}

	// На экране ось Y направлена вниз, а «вперёд» у персонажа вверх.
	const FVector2D Axis(Offset.X / RadiusSlateUnits, -Offset.Y / RadiusSlateUnits);
	Router.SetMoveAxis(PointerIndex, Axis.Size() < DeadZone ? FVector2D::ZeroVector : Axis);
}

void UFloatingJoystickWidget::OnPointerReleased()
{
	SetJoystickVisible(false);
}

void UFloatingJoystickWidget::SetJoystickVisible(bool bIsVisible)
{
	const ESlateVisibility NewVisibility = bIsVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
	if (JoystickBase)
	{
		JoystickBase->SetVisibility(NewVisibility);
	}
	if (JoystickKnob)
	{
		JoystickKnob->SetVisibility(NewVisibility);
	}
}
