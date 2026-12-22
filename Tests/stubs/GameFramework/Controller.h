#pragma once
#include "GameFramework/Pawn.h"
class AController : public AActor { public: APawn* P = nullptr; APawn* GetPawn() const { return P; } FRotator CR; FRotator GetControlRotation() const { return CR; } void SetControlRotation(const FRotator& X) { CR = X; if (P) P->R = X; } };
