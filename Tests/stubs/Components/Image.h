#pragma once
#include "Components/Widget.h"
class UTexture2D; class UMaterialInstanceDynamic;
class UImage : public UWidget { public: UMaterialInstanceDynamic* M = nullptr; UTexture2D* T = nullptr; UMaterialInstanceDynamic* GetDynamicMaterial() { return M; } void SetBrushFromTexture(UTexture2D* X, bool = false) { T = X; } };
