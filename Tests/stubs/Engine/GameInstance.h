#pragma once
#include "Subsystems/GameInstanceSubsystem.h"
class UGameInstance : public UObject { public: std::vector<UGameInstanceSubsystem*> Subs; template<class T> T* GetSubsystem() const { for (auto* S : Subs) if (T* X = dynamic_cast<T*>(S)) return X; return nullptr; } template<class T> T* AddStub() { T* S = NewObject<T>(this); Subs.push_back(S); FSubsystemCollectionBase C; S->Initialize(C); return S; } UWorld* W = nullptr; UWorld* GetWorld() const override { return W; } };
inline UGameInstance* UGameInstanceSubsystem::GetGameInstance() const { return dynamic_cast<UGameInstance*>(OuterStub); }
