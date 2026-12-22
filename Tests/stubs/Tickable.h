#pragma once
#include "CoreMinimal.h"
#include "Stats/Stats.h"
enum class ETickableTickType : uint8 { Conditional, Always, Never };
class UWorld;
class FTickableGameObject { public: virtual ~FTickableGameObject() = default; virtual void Tick(float) = 0; virtual TStatId GetStatId() const = 0; virtual bool IsTickable() const { return true; } virtual ETickableTickType GetTickableTickType() const { return ETickableTickType::Conditional; } virtual UWorld* GetTickableGameObjectWorld() const { return nullptr; } };
