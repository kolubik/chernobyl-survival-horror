#pragma once
#include "Components/Widget.h"
#include "Input/Events.h"
#include "Layout/Geometry.h"
class ULocalPlayer; class APlayerController;
class UUserWidget : public UWidget { public: ULocalPlayer* LPS = nullptr; UWorld* WS = nullptr; UWorld* GetWorld() const override { return WS; } ULocalPlayer* GetOwningLocalPlayer() const { return LPS; }
	virtual void NativeOnInitialized() {} virtual void NativeConstruct() {} virtual void NativeDestruct() {} virtual FReply NativeOnTouchStarted(const FGeometry&, const FPointerEvent&) { return FReply::Unhandled(); } virtual FReply NativeOnTouchMoved(const FGeometry&, const FPointerEvent&) { return FReply::Unhandled(); } virtual FReply NativeOnTouchEnded(const FGeometry&, const FPointerEvent&) { return FReply::Unhandled(); } virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent&) {} };
