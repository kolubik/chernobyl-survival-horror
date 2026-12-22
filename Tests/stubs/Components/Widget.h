#pragma once
#include "UObject/Object.h"
#include "Input/Reply.h"
enum class ESlateVisibility : uint8 { Visible, Collapsed, Hidden, HitTestInvisible, SelfHitTestInvisible };
class UWidget : public UObject { public: ESlateVisibility Vis = ESlateVisibility::Visible; float Op = 1; FVector2D Tr; void SetVisibility(ESlateVisibility V) { Vis = V; } ESlateVisibility GetVisibility() const { return Vis; } void SetRenderOpacity(float O) { Op = O; } void SetRenderTranslation(FVector2D T) { Tr = T; } TSharedRef<SWidget> TakeWidget() { return {}; } };
