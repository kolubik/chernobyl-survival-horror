#pragma once
#include "Engine/EngineTypes.h"
class AActor;
struct FCollisionQueryParams { bool bReturnPhysicalMaterial = false; std::vector<const AActor*> Ignored; FCollisionQueryParams(FName = NAME_None, bool = false, const AActor* I = nullptr) { if (I) Ignored.push_back(I); } void AddIgnoredActor(const AActor* A) { Ignored.push_back(A); } };
struct FCollisionObjectQueryParams { std::set<int> Types; void AddObjectTypesToQuery(ECollisionChannel C) { Types.insert(C); } };
