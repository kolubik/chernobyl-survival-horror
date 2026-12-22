#pragma once
#include "Components/Widget.h"
class UTextBlock : public UWidget { public: FText T; virtual void SetText(FText X) { T = X; } };
