#pragma once
#include "CoreMinimal.h"
struct FGeometry { FVector2D Off, Sz{ 1000, 1000 }; FVector2D AbsoluteToLocal(const FVector2D& A) const { return A - Off; } FVector2D GetLocalSize() const { return Sz; } };
