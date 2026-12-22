#pragma once
#include "Subsystems/Subsystem.h"
class UGameInstance;
class UGameInstanceSubsystem : public USubsystem { public: UGameInstance* GetGameInstance() const; };
