#pragma once
#include "CoreMinimal.h"
struct FKey {}; struct FPointerEvent { uint32 I = 0; FVector2D P; uint32 GetPointerIndex() const { return I; } FVector2D GetScreenSpacePosition() const { return P; } };
struct FCaptureLostEvent { int32 UserIndex = 0, PointerIndex = 0; };
