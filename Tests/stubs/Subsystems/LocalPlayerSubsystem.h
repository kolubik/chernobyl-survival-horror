#pragma once
#include "Subsystems/Subsystem.h"
class ULocalPlayer;
class ULocalPlayerSubsystem : public USubsystem { public: ULocalPlayer* LP = nullptr; template<class T = ULocalPlayer> T* GetLocalPlayer() const { return LP; } };
