#pragma once
#include "GameFramework/Pawn.h"
class AController : public AActor { public: APawn* P = nullptr; APawn* GetPawn() const { return P; } };
