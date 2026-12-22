#pragma once
#include "Engine/DataAsset.h"
#include "InputActionValue.h"
#include "InputTriggers.h"
#include "InputModifiers.h"
class UInputAction : public UDataAsset {};
struct FInputActionInstance { FInputActionValue V; ETriggerEvent E = ETriggerEvent::None; FInputActionValue GetValue() const { return V; } ETriggerEvent GetTriggerEvent() const { return E; } };
