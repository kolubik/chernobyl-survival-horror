#pragma once
#include "Subsystems/LocalPlayerSubsystem.h"
class UGameInstance; class APlayerController;
class ULocalPlayer : public UObject { public: std::vector<ULocalPlayerSubsystem*> Subs; UGameInstance* GI = nullptr; APlayerController* PC = nullptr; UWorld* W = nullptr; UWorld* GetWorld() const override { return W; } UGameInstance* GetGameInstance() const { return GI; } APlayerController* GetPlayerController(const UWorld*) const { return PC; }
	template<class T> T* GetSubsystem() const { for (auto* S : Subs) if (T* X = dynamic_cast<T*>(S)) return X; return nullptr; } template<class T> T* AddStub() { T* S = NewObject<T>(this); S->LP = this; Subs.push_back(S); FSubsystemCollectionBase C; S->Initialize(C); return S; } };
