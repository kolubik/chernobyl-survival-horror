#pragma once
#include "Subsystems/LocalPlayerSubsystem.h"
#include "InputAction.h"
class UInputMappingContext;
class UEnhancedInputLocalPlayerSubsystem : public ULocalPlayerSubsystem { public: std::vector<std::pair<const UInputAction*, FInputActionValue>> Inj; int Ctx = 0; void InjectInputForAction(const UInputAction* A, FInputActionValue V, const TArray<UInputModifier*>&, const TArray<UInputTrigger*>&) { Inj.push_back({ A, V }); } void AddMappingContext(const UInputMappingContext*, int32) { ++Ctx; } void RemoveMappingContext(const UInputMappingContext*) { --Ctx; } };
