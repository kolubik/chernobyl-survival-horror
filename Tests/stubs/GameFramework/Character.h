#pragma once
#include "GameFramework/Pawn.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
class ACharacter : public APawn { public: UCharacterMovementComponent* CM; UCapsuleComponent* Cap; bool bIsCrouched = false; ACharacter() { CM = CreateDefaultSubobject<UCharacterMovementComponent>("CM"); Cap = CreateDefaultSubobject<UCapsuleComponent>("Cap"); RootComponent = Cap; } UCharacterMovementComponent* GetCharacterMovement() const { return CM; } UCapsuleComponent* GetCapsuleComponent() const { return Cap; } virtual void Crouch(bool = false) { bIsCrouched = true; } virtual void UnCrouch(bool = false) { bIsCrouched = false; } FVector GetVelocity() const { return CM->Velocity; } };
