#pragma once
#include "CoreMinimal.h"
struct FInputActionValue { FVector2D V; bool B = false; FInputActionValue() = default; explicit FInputActionValue(bool b) : B(b) { V.X = b; } explicit FInputActionValue(const FVector2D& v) : V(v), B(!v.IsNearlyZero()) {} template<class T> T Get() const { if constexpr (std::is_same_v<T, bool>) return B; else return V; } };
