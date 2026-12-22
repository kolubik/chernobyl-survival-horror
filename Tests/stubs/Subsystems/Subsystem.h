#pragma once
#include "UObject/Object.h"
class FSubsystemCollectionBase { public: template<class T> T* InitializeDependency() { return nullptr; } };
class USubsystem : public UObject { public: virtual bool ShouldCreateSubsystem(UObject*) const { return true; } virtual void Initialize(FSubsystemCollectionBase&) {} virtual void Deinitialize() {} };
